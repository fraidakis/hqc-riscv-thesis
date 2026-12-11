/* experiments/EXP-rm-swar/reed_muller_swar.c
 *
 * Tier 1 (scalar) RM(1,7) decoder with SWAR Hadamard transform and a one-key
 * peak search. Drop-in for src/decode/reed_muller_scalar.c: this file
 * #includes the shipped source (renaming its reed_muller_decode to
 * reed_muller_decode_shipped) and reuses its encode, expand_and_sum,
 * hadamard and find_peaks. Only reed_muller_decode is new.
 *
 * Macros (0/1):
 *   RM_SWAR      packed expand + Hadamard transform, four 16-bit lanes per
 *                64-bit word (below). 0 = shipped expand_and_sum + hadamard.
 *   RM_KEYPEAKS  one-key peak search. 0 = shipped find_peaks.
 *   RM_SHIPPED_SRC  path of the shipped source, relative to this file. Default:
 *                the pre-promotion copy in experiments/dropped/snapshots/
 *                reed_muller_scalar_pre_swar/ (src/decode/ has carried RMSP
 *                since 2026-12-11).
 *
 * SWAR transform. The 128 coefficients of a codeword are packed into 32
 * words of four 16-bit lanes. Word W, lane k holds element
 *     e = (W & 15) | (k & 1) << 4 | (W >> 4) << 5 | (k >> 1) << 6,
 * a layout chosen so that expansion is one shift + one AND per word and copy.
 * The Walsh-Hadamard transform acts on each index bit separately and maps
 * index bits to the same positions, so the five word-index bits are
 * transformed with butterflies between whole words, and the two lane bits after
 * unpacking. The word butterflies are plain 64-bit add/sub with no lane
 * masking: add and sub are linear, so a word always equals sum_k v_k 2^(16k)
 * mod 2^64 whatever the carries between lanes. The lanes are recovered exactly
 * at the end because every v_k then lies in [-2^15, 2^15): |v_k| <= 32 * M,
 * M = MULTIPLICITY <= 5. Adding 0x8000 to every lane makes all lanes
 * non-negative, so they unpack with shift + mask.
 *
 * Key peak search (as in the Tier 2 RVV decoder). Each coefficient t_i becomes
 *     key_i = |t_i| << 8 | (127 - i) << 1 | [t_i > 0],
 * so the largest key has the largest |t_i|, ties going to the smallest i as
 * in the shipped strict-> loop. Keys are distinct, so the maximum does not
 * depend on the order of evaluation: four running maxima break the dependency
 * chain. The max is a mask select (sub, sra, and, xor), not Zbb max, which is
 * not on the Zkt data-independent-latency list.
 *
 * Constant time: all loop bounds, shifts and addresses are public. Secret data
 * only flows through add/sub/and/or/xor/shifts by public amounts and the
 * masked select, whose mask goes through ct_barrier_u32.
 */

#ifndef RM_SWAR
#define RM_SWAR 1
#endif
#ifndef RM_KEYPEAKS
#define RM_KEYPEAKS 1
#endif
#ifndef RM_SHIPPED_SRC
#define RM_SHIPPED_SRC "../dropped/snapshots/reed_muller_scalar_pre_swar/reed_muller_scalar.c"
#endif

#define reed_muller_decode reed_muller_decode_shipped
#include RM_SHIPPED_SRC
#undef reed_muller_decode

void reed_muller_decode(uint64_t *msg, const uint64_t *cdw);

#if RM_SWAR
#define RM_LANE_BITS UINT64_C(0x0001000100010001)
#define RM_LANE_BIAS UINT64_C(0x8000800080008000)
#define RM_ELEM(W, k) (((W) & 15) | (((k) & 1) << 4) | (((W) >> 4) << 5) | (((k) >> 1) << 6))

/* p[W] = sum over the copies of the 4 bits of word W, one per lane. */
static inline void swar_expand(uint64_t p[32], const rm_codeword_t *src) {
    for (int w = 0; w < 32; w++)
        p[w] = 0;
    for (int c = 0; c < MULTIPLICITY; c++) {
        uint64_t lo, hi;
        memcpy(&lo, &src[c].u8[0], 8);   /* u32[0] | u32[1] << 32 */
        memcpy(&hi, &src[c].u8[8], 8);   /* u32[2] | u32[3] << 32 */
        uint64_t a = (lo & 0xffffffffu) | (hi << 32);                    /* u32[0], u32[2] */
        uint64_t b = (lo >> 32) | (hi & UINT64_C(0xffffffff00000000));   /* u32[1], u32[3] */
#pragma GCC unroll 16
        for (int w = 0; w < 16; w++) {
            p[w] += (a >> w) & RM_LANE_BITS;
            p[w + 16] += (b >> w) & RM_LANE_BITS;
        }
    }
}

/* Hadamard butterflies over the five word-index bits. */
static inline void swar_hadamard_words(uint64_t p[32]) {
#pragma GCC unroll 5
    for (int h = 1; h < 32; h <<= 1) {
#pragma GCC unroll 16
        for (int i = 0; i < 32; i += 2 * h) {
#pragma GCC unroll 16
            for (int j = i; j < i + h; j++) {
                uint64_t x = p[j], y = p[j + h];
                p[j] = x + y;
                p[j + h] = x - y;
            }
        }
    }
}

/* Unpack the lanes and finish the transform over the two lane bits
 * (bit 0 = element bit 4, bit 1 = element bit 6). Output in natural order. */
static inline void swar_unpack(int16_t t[128], const uint64_t p[32]) {
#pragma GCC unroll 32
    for (int w = 0; w < 32; w++) {
        uint64_t q = p[w] + RM_LANE_BIAS;
        int32_t v0 = (int32_t)(q & 0xffff) - 0x8000;
        int32_t v1 = (int32_t)((q >> 16) & 0xffff) - 0x8000;
        int32_t v2 = (int32_t)((q >> 32) & 0xffff) - 0x8000;
        int32_t v3 = (int32_t)(q >> 48) - 0x8000;
        int32_t s0 = v0 + v1, d0 = v0 - v1;
        int32_t s1 = v2 + v3, d1 = v2 - v3;
        t[RM_ELEM(w, 0)] = (int16_t)(s0 + s1);
        t[RM_ELEM(w, 1)] = (int16_t)(d0 + d1);
        t[RM_ELEM(w, 2)] = (int16_t)(s0 - s1);
        t[RM_ELEM(w, 3)] = (int16_t)(d0 - d1);
    }
}
#endif /* RM_SWAR */

#if RM_KEYPEAKS
static inline uint32_t key_max(uint32_t best, uint32_t key) {
    uint32_t m = ct_barrier_u32((uint32_t)((int32_t)(best - key) >> 31));
    return best ^ ((best ^ key) & m);
}

static int32_t find_peaks_key(const int16_t t[128]) {
    uint32_t b0 = 0, b1 = 0, b2 = 0, b3 = 0;
#pragma GCC unroll 4
    for (int i = 0; i < 128; i += 4) {
        uint32_t k[4];
        for (int j = 0; j < 4; j++) {
            int32_t v = t[i + j];
            int32_t s = v >> 31;
            uint32_t a = (uint32_t)((v ^ s) - s);
            k[j] = (a << 8) | ((uint32_t)(127 - (i + j)) << 1) | (uint32_t)(v > 0);
        }
        b0 = key_max(b0, k[0]);
        b1 = key_max(b1, k[1]);
        b2 = key_max(b2, k[2]);
        b3 = key_max(b3, k[3]);
    }
    uint32_t best = key_max(key_max(b0, b1), key_max(b2, b3));
    return (int32_t)((127 - ((best >> 1) & 127)) | ((best & 1) << 7));
}
#endif /* RM_KEYPEAKS */

void reed_muller_decode(uint64_t *msg, const uint64_t *cdw) {
    uint8_t *message_array = (uint8_t *)msg;
    rm_codeword_t *codeArray = (rm_codeword_t *)cdw;
    for (size_t i = 0; i < VEC_N1_SIZE_BYTES; i++) {
        rm_expanded_cdw transform;
#if RM_SWAR
        uint64_t p[32];
        swar_expand(p, &codeArray[i * MULTIPLICITY]);
        swar_hadamard_words(p);
        swar_unpack(transform, p);
#else
        rm_expanded_cdw expanded;
        expand_and_sum(&expanded, &codeArray[i * MULTIPLICITY]);
        hadamard(&expanded, &transform);
#endif
        transform[0] -= 64 * MULTIPLICITY;
#if RM_KEYPEAKS
        message_array[i] = (uint8_t)find_peaks_key(transform);
#else
        message_array[i] = (uint8_t)find_peaks(&transform);
#endif
    }
}
