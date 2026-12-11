/* src/decode/reed_muller_scalar.c
 *
 * Vendor RM(1,7) decoder (vendor/hqc-ref src/ref/reed_muller.c, commit f46e542)
 * with a SWAR Hadamard transform and a one-key peak search (EXP-rm-swar
 * RMSP). The encoder is the vendor's. Used by the scalar_zb track;
 * scalar_ref keeps the vendor file as the unmodified baseline. Pre-change
 * copy (vendor expand_and_sum/hadamard plus a barriered find_peaks):
 * experiments/dropped/snapshots/reed_muller_scalar_pre_swar/.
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
 * in the vendor strict-> loop. Keys are distinct, so the maximum does not
 * depend on the order of evaluation: four running maxima break the dependency
 * chain. The max is a mask select (sub, sra, and, xor), not Zbb max, which is
 * not on the Zkt data-independent-latency list.
 *
 * Constant time: all loop bounds, shifts and addresses are public. Secret data
 * only flows through add/sub/and/or/xor/shifts by public amounts and the
 * masked select, whose mask goes through ct_barrier_u32.
 */
/**
 * @file reed_muller.c
 * @brief Constant time implementation of Reed-Muller code RM(1,7)
 */

#include "reed_muller.h"
#include <stdint.h>
#include <string.h>
#include "data_structures.h"
#include "parameters.h"
#include "ct_barrier.h"

/**
 * @brief Number of repeated 128-bit codeword blocks.
 *
 * Calculates the ceiling of PARAM_N2/128 to determine how many
 * copies of each 128-bit codeword are used in the code expansion.
 */
#define MULTIPLICITY CEIL_DIVIDE(PARAM_N2, 128)

/**
 * @typedef rm_expanded_cdw
 * @brief Internal representation of a codeword with each bit expanded to a 16-bit signed value.
 */
typedef int16_t rm_expanded_cdw[128];

// clang-format off
/**
 * @def BIT0MASK(x)
 * @brief Broadcast the least significant bit of \p x to a 32-bit mask.
 *
 * @param x  An integer expression; only bit 0 is examined.
 * @return   A 32-bit value of all ones (if \p x&1 == 1) or all zeros (if \p x&1 == 0).
 */
#define BIT0MASK(x) (int32_t)(-((x) & 1))
// clang-format on

void encode(rm_codeword_t *word, int32_t message);

/**
 * @brief Encode a single byte into a single codeword using RM(1,7)
 *
 * Encoding matrix of this code:
 * bit pattern (note that bits are numbered big endian)
 * 0   aaaaaaaa aaaaaaaa aaaaaaaa aaaaaaaa
 * 1   cccccccc cccccccc cccccccc cccccccc
 * 2   f0f0f0f0 f0f0f0f0 f0f0f0f0 f0f0f0f0
 * 3   ff00ff00 ff00ff00 ff00ff00 ff00ff00
 * 4   ffff0000 ffff0000 ffff0000 ffff0000
 * 5   ffffffff 00000000 ffffffff 00000000
 * 6   ffffffff ffffffff 00000000 00000000
 * 7   ffffffff ffffffff ffffffff ffffffff
 *
 * @param[out] word An RM(1,7) codeword
 * @param[in] message A message
 */
void encode(rm_codeword_t *word, int32_t message) {
    int32_t first_word;

    first_word = BIT0MASK(message >> 7);

    first_word ^= BIT0MASK(message >> 0) & 0xaaaaaaaa;
    first_word ^= BIT0MASK(message >> 1) & 0xcccccccc;
    first_word ^= BIT0MASK(message >> 2) & 0xf0f0f0f0;
    first_word ^= BIT0MASK(message >> 3) & 0xff00ff00;
    first_word ^= BIT0MASK(message >> 4) & 0xffff0000;

    word->u32[0] = first_word;

    first_word ^= BIT0MASK(message >> 5);
    word->u32[1] = first_word;
    first_word ^= BIT0MASK(message >> 6);
    word->u32[3] = first_word;
    first_word ^= BIT0MASK(message >> 5);
    word->u32[2] = first_word;
    return;
}

/**
 * @brief Encodes the received word
 *
 * The message consists of N1 bytes each byte is encoded into PARAM_N2 bits,
 * or MULTIPLICITY repeats of 128 bits
 *
 * @param[out] cdw Array of size VEC_N1N2_SIZE_64 receiving the encoded message
 * @param[in] msg Array of size VEC_N1_SIZE_64 storing the message
 */
void reed_muller_encode(uint64_t *cdw, const uint64_t *msg) {
    uint8_t *message_array = (uint8_t *)msg;
    rm_codeword_t *codeArray = (rm_codeword_t *)cdw;
    for (size_t i = 0; i < VEC_N1_SIZE_BYTES; i++) {
        // fill entries i * MULTIPLICITY to (i+1) * MULTIPLICITY
        int32_t pos = i * MULTIPLICITY;
        // encode first word
        encode(&codeArray[pos], message_array[i]);
        // copy to other identical codewords
        for (size_t copy = 1; copy < MULTIPLICITY; copy++) {
            memcpy(&codeArray[pos + copy], &codeArray[pos], sizeof(rm_codeword_t));
        }
    }
}

/* SWAR transform (layout and range argument in the header comment). */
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

/* One-key peak search: the largest key_i = |t_i| << 8 | (127 - i) << 1 | [t_i > 0]
 * (ties to the smallest i), via a mask select behind a value barrier. */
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
/**
 * @brief Decodes the received word
 *
 * Decoding uses fast hadamard transform, for a more complete picture on Reed-Muller decoding, see MacWilliams, Florence
 * Jessie, and Neil James Alexander Sloane. The theory of error-correcting codes codes @cite macwilliams1977theory
 *
 * @param[out] msg Array of size VEC_N1_SIZE_64 receiving the decoded message
 * @param[in] cdw Array of size VEC_N1N2_SIZE_64 storing the received word
 */
void reed_muller_decode(uint64_t *msg, const uint64_t *cdw) {
    uint8_t *message_array = (uint8_t *)msg;
    rm_codeword_t *codeArray = (rm_codeword_t *)cdw;
    for (size_t i = 0; i < VEC_N1_SIZE_BYTES; i++) {
        rm_expanded_cdw transform;
        uint64_t p[32];
        // collect the codewords (packed, four lanes per word)
        swar_expand(p, &codeArray[i * MULTIPLICITY]);
        // apply the hadamard transform
        swar_hadamard_words(p);
        swar_unpack(transform, p);
        // fix the first entry to get the half Hadamard transform
        transform[0] -= 64 * MULTIPLICITY;
        // finish the decoding
        message_array[i] = (uint8_t)find_peaks_key(transform);
    }
}
