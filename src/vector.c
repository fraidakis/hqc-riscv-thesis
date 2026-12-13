/**
 * @file vector.c
 * @brief Implementation of vectors sampling and some utilities for the HQC scheme.
 *
 * vect_write_support_to_vector is a constant-time masked scan over all
 * VEC_N_SIZE_64 words (same access pattern as the vendor reference), with an
 * RVV path (one vmseq per entry shared by 12 register-resident strips, then a
 * masked vor per strip, both Zvkt DIEL) and a branchless scalar XOR-prefix path.
 * The earlier O(weight) direct scatter (EXP-target2-bitmanip-scatter) wrote to
 * v[support[i] >> 6], a secret-dependent address for every caller (x, y in
 * KeyGen; r1, r2, e in Encaps/Decaps re-encryption), and was removed.
 */

#include "vector.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "parameters.h"
#include "ct_barrier.h"

#if defined(__riscv_vector)
#include <riscv_vector.h>
#endif

/**
 * @brief Constant-time Barrett reduction modulo PARAM_N.
 *
 * Reduces \p x modulo PARAM_N using the precomputed value PARAM_N_MU = ⌊2^32 / PARAM_N⌋.
 *
 * @param[in] x Input value to reduce.
 * @return x mod PARAM_N in constant time.
 */
static inline uint32_t barrett_reduce(uint32_t x) {
    uint64_t q = ((uint64_t)x * PARAM_N_MU) >> 32;
    uint32_t r = x - (uint32_t)(q * PARAM_N);

    uint32_t reduce_flag = (((r - PARAM_N) >> 31) ^ 1);
    uint32_t mask = -reduce_flag;
    r -= mask & PARAM_N;
    return r;
}

/**
 * @brief Constant-time check whether `value` appears in support[begin, end)
 * (scalar_ref baseline only; the other tracks use swar_contains below).
 *
 * Always scans the whole range (no early exit). Returns 1 if found, else 0.
 *
 * Scalar on every track (EXP-sample-scalar): per entry lw, xor, seqz, or, all
 * Zkt. The earlier RVV path (LMUL=8 vmseq/masked vor, a log2(VLMAX)
 * vslidedown/vor fold, then vse32 + a scalar load per call) was 2.6x slower in
 * K3 cycles on these short ranges (at most `weight` entries); see
 * experiments/dropped/snapshots/vector_pre_sample_scalar/.
 *
 * With Zba (the vector marches) the accumulator is size_t: with a uint32_t
 * one, GCC zero-extends !found for `i += inc` in
 * vect_generate_random_support1 with zext.w (add.uw), which is not on the Zkt
 * list. Without Zba (scalar_zb) the extension is an slli/srli pair, which is,
 * and uint32_t keeps that build's code as it was (a size_t accumulator there
 * only moves the code after it by 4 bytes, which cost 1.7% of the L256 KEM).
 */
#if defined(__riscv_zba)
typedef size_t support_match_t;
#else
typedef uint32_t support_match_t;
#endif

#if defined(HQC_REF_SUPPORT_WRITE)
static inline support_match_t support_contains_value(const uint32_t *support, size_t begin, size_t end, uint32_t value) {
    support_match_t global_match = 0;
    for (size_t i = begin; i < end; i++) {
        global_match |= (support[i] == value);
    }
    return global_match;
}

#else
/*
 * Packed duplicate check (EXP-sample-swar), every track except the scalar_ref baseline
 * (-DHQC_REF_SUPPORT_WRITE, which keeps support_contains_value above). Every support entry
 * is < PARAM_N <= 57637 < 2^16, so the samplers keep a second copy of the support as 16-bit
 * lanes, four per 64-bit word (lane i = entry i); lanes not holding an entry are 0xFFFF,
 * which no entry equals. For x = word ^ (value * 0x0001000100010001), a lane of x is zero
 * iff it holds value, and ((x & 0x7FFF..) + 0x7FFF..) | x has the lane's top bit set iff the
 * lane is nonzero (each lane sum stays below 2^16, so no carry crosses lanes): exact, no
 * false positives. AND-ing that over the scanned words and testing the top bits gives
 * "found". Per word ld, xor, and, add, or, and (all Zkt) for 4 pairs, where the
 * one-entry loop needs ld, xor, seqz, or per pair: -4.5 to -5.2% of the vector_zvk KEM,
 * -4.1 to -4.9% vector_rvv, -2.8 to -3.1% scalar_zb on the K3. The one-entry loop is in
 * experiments/dropped/snapshots/vector_pre_sample_swar/.
 */
#define SWAR_WORDS ((PARAM_OMEGA_R + 3) / 4)
#define SWAR_LO    0x7FFF7FFF7FFF7FFFull
#define SWAR_HI    0x8000800080008000ull
#define SWAR_ONES  0x0001000100010001ull

static inline support_match_t swar_contains(const uint64_t *packed, size_t begin_w, size_t end_w, uint32_t value) {
    /* value < 2^16, so the mask changes nothing; it stops GCC zero-extending the 32-bit
     * value with Zba slli.uw / add.uw / zext.w (not on the Zkt list) on the vector marches. */
    const uint64_t c4 = (uint64_t)(value & 0xFFFFu) * SWAR_ONES;
    uint64_t nz = ~(uint64_t)0;
    for (size_t k = begin_w; k < end_w; k++) {
        const uint64_t x = packed[k] ^ c4;
        nz &= ((x & SWAR_LO) + SWAR_LO) | x;
    }
    return (support_match_t)((~nz & SWAR_HI) != 0);
}

/* Lane i (0xFFFF) := value when keep is 1, unchanged when 0. The empty asm pins the
 * masked 64-bit lane value: without it GCC folds (value & 0xFFFF) ^ 0xFFFF into
 * ~value & ..., which needs a Zba zext.w on the vector marches. */
static inline void swar_set(uint64_t *packed, size_t i, uint32_t value, uint64_t keep) {
    uint64_t lane = value & 0xFFFFu;
    __asm__("" : "+r"(lane));
    packed[i >> 2] ^= ((lane ^ 0xFFFFu) & -keep) << ((i & 3) * 16);
}
#endif

/**
 * @brief Generates a random support set with uniform and unbiased sampling.
 *
 * This function implements a rejection sampling algorithm to generate `weight`
 * distinct indices uniformly at random from the interval [0, PARAM_N).
 * It ensures that the output is non-biased and the values are uniformly distributed.
 *
 * Internally, it samples 24-bit random values and rejects any value ≥ UTILS_REJECTION_THRESHOLD,
 * where the threshold is precomputed as:
 * \f[
 * t = \left\lfloor \frac{2^{24}}{\text{PARAM\_N}} \right\rfloor \times \text{PARAM\_N}
 * \f]
 *
 * @param[in,out] ctx     SHAKE256 XOF context used for random byte generation.
 * @param[out]    support Output array to store the `weight` unique indices.
 * @param[in]     weight  Desired Hamming weight.
 */
void vect_generate_random_support1(shake256_xof_ctx *ctx, uint32_t *support, uint16_t weight) {
    size_t random_bytes_size = 3 * (size_t)weight;
    uint8_t rand_bytes[3 * PARAM_OMEGA_R] = {0};
    uint8_t inc;
    size_t i, j;
#if !defined(HQC_REF_SUPPORT_WRITE)
    uint64_t packed[SWAR_WORDS];
    for (size_t k = 0; k < SWAR_WORDS; k++) {
        packed[k] = ~(uint64_t)0;
    }
#endif

    i = 0;
    j = random_bytes_size;
    while (i < weight) {
        do {
            if (j == random_bytes_size) {
                xof_get_bytes(ctx, rand_bytes, random_bytes_size);
                j = 0;
            }

            support[i] = ((uint32_t)rand_bytes[j++]) << 16;
            support[i] |= ((uint32_t)rand_bytes[j++]) << 8;
            support[i] |= rand_bytes[j++];

        } while (support[i] >= UTILS_REJECTION_THRESHOLD);

        support[i] = barrett_reduce(support[i]);

#if !defined(HQC_REF_SUPPORT_WRITE)
        /* Lanes 0..i-1 hold the accepted entries, lane i and up are 0xFFFF. */
        inc = (uint8_t)!swar_contains(packed, 0, (i + 3) >> 2, support[i]);
        swar_set(packed, i, support[i], inc);
#else
        inc = (uint8_t)!support_contains_value(support, 0, i, support[i]);
#endif
        i += inc;
    }
}

/**
 * @brief Generates a random support set of distinct indices.
 *
 * This implements the **GenerateRandomSupport** algorithm from the specification.
 *
 * @param[in,out] ctx     Initialized SHAKE256 XOF context used for randomness.
 * @param[out]    support Output array of unique indices (the support set).
 * @param[in]     weight  Number of elements to generate (Hamming weight).
 */
void vect_generate_random_support2(shake256_xof_ctx *ctx, uint32_t *support, uint16_t weight) {
    uint32_t rand_u32[PARAM_OMEGA_R] = {0};

    xof_get_bytes(ctx, (uint8_t *)&rand_u32, 4 * weight);

    for (size_t i = 0; i < weight; ++i) {
        uint64_t buff = rand_u32[i];
        support[i] = i + ((buff * (PARAM_N - i)) >> 32);
    }

#if !defined(HQC_REF_SUPPORT_WRITE)
    /* Lane j holds the final support[j] for j > i; lanes 0..i are 0xFFFF. */
    uint64_t packed[SWAR_WORDS];
    for (size_t k = 0; k < SWAR_WORDS; k++) {
        packed[k] = ~(uint64_t)0;
    }
    const size_t end_w = ((size_t)weight + 3) >> 2;
    swar_set(packed, (size_t)weight - 1, support[weight - 1], 1);
#endif
    for (int32_t i = (weight - 1); i-- > 0;) {
#if !defined(HQC_REF_SUPPORT_WRITE)
        uint32_t found = (uint32_t)swar_contains(packed, ((size_t)i + 1) >> 2, end_w, support[i]);
#else
        uint32_t found = support_contains_value(support, (size_t)i + 1, weight, support[i]);
#endif

        uint32_t mask = ct_barrier_u32(-found);   /* else GCC branches on found */
        support[i] = (mask & i) ^ (~mask & support[i]);
#if !defined(HQC_REF_SUPPORT_WRITE)
        swar_set(packed, (size_t)i, support[i], 1);
#endif
    }
}

/**
 * @brief Sets bits in a vector based on a support set, in constant time.
 *
 * Every word of v is visited once and every support entry is compared against
 * it, so the memory access pattern and instruction trace depend only on
 * PARAM_N and weight, never on the support values (cf. vendor ref/AVX2).
 *
 * Scalar path (EXP-support-scalar P20s): XOR prefix over passes of
 * SUPPORT_PASS = 20 words. REQUIRES DISTINCT SUPPORT ENTRIES: both samplers
 * (vect_generate_random_support1/2) guarantee them, and then OR = XOR within a
 * word. For an entry s and the pass offset e = s - 64 * base (64-bit, so an
 * entry below the pass wraps to a huge value), acc[k] ^= (e < 64 * (k + 1)) << s
 * collects the entries of words 0..k of the pass, and word k is
 * acc[k] ^ acc[k - 1]. That is sltiu (immediate) + sll + xor per (word, entry)
 * pair, all Zkt; RISC-V sll uses only rs2[5:0], so (s & 63) is free. A repeated
 * entry would cancel instead of setting its bit. The 8-word loop it replaced
 * (xor + sltiu + sll + or, word bases in registers) needed 4.5 instructions
 * per pair and this needs 3.25: 0.74x the cycles of the write, -9 to -11% of the
 * scalar_zb KEM on the K3. scalar_ref (-DHQC_REF_SUPPORT_WRITE) keeps the 8-word
 * loop, which accepts repeated entries, so the vendor baseline is unchanged.
 * The K3's GCC (default -mtune=spacemit-x100) keeps acc[] in stack memory for
 * passes of 16+ words when pre-RA scheduling runs, so it is off for this
 * function. The old loop is in
 * experiments/dropped/snapshots/vector_pre_support_prefix/.
 *
 * RVV path (EXP-support-rvv SC2): shared lane compare. A pass keeps
 * SUPPORT_STRIPS strips of VLMAX(e64, m2) words in registers. A word's lane
 * inside its strip is the same for every strip, so per entry one vmseq.vx of
 * vid against that lane serves all strips; each strip then gets a masked
 * vor.vx whose scalar bit is zero unless the entry's word lies in that strip
 * (strip index compared with seqz, no branch). Both vector instructions are on
 * the Zvkt data-independent-latency list. Passes, strips, loads and stores
 * depend only on PARAM_N and VLEN. The X100 is throughput-bound here (~1.4
 * cycles per vector register operation), and this needs 26 register
 * operations per 96 words where one m8 vmseq + vor per strip and entry needed
 * 48: 0.54x the cycles, -8 to -10% of the vector_rvv KEM on the K3. 12 strips
 * is the most GCC 15.2 keeps in registers without a reload in the entry loop.
 * The single-strip loop it replaced is in
 * experiments/dropped/snapshots/vector_pre_support_sc/.
 *
 * @param[in,out] v       Output vector; bits are OR-ed in.
 * @param[in]     support Array of bit indices to set.
 * @param[in]     weight  Number of positions to set.
 */
#if defined(__riscv_vector)
#define SUPPORT_STRIPS 12
/* X(k) for each strip k of a pass. */
#define SUPPORT_REP(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11)
#elif !defined(HQC_REF_SUPPORT_WRITE)
#define SUPPORT_PASS 20
#if defined(__GNUC__) && !defined(__clang__)
#define SUPPORT_ATTR __attribute__((optimize("no-schedule-insns")))
#else
#define SUPPORT_ATTR
#endif
/* One pass of kn <= SUPPORT_PASS words starting at word base (kn is a constant at
 * every call). s < PARAM_N < 2^31, so the (int32_t) cast only spares GCC the
 * zero extension of the loaded entry. */
static inline __attribute__((always_inline)) SUPPORT_ATTR void support_pass(uint64_t *v, const uint32_t *support,
                                                                            uint16_t weight, size_t base,
                                                                            const unsigned kn) {
    uint64_t acc[SUPPORT_PASS] = {0};
    const uint64_t b = (uint64_t)base << 6;
    for (size_t j = 0; j < weight; j++) {
        const uint32_t s = support[j];
        const uint64_t e = (uint64_t)(int64_t)(int32_t)s - b;
#pragma GCC unroll 32
        for (unsigned k = 0; k < kn; k++) {
            acc[k] ^= (uint64_t)(e < 64u * (k + 1)) << (s & 63);
        }
    }
    uint64_t prev = 0;
#pragma GCC unroll 32
    for (unsigned k = 0; k < kn; k++) {
        v[base + k] |= acc[k] ^ prev;
        prev = acc[k];
    }
}
#endif

#if !defined(__riscv_vector) && !defined(HQC_REF_SUPPORT_WRITE)
SUPPORT_ATTR
#endif
void vect_write_support_to_vector(uint64_t *v, uint32_t *support, uint16_t weight) {
#if defined(__riscv_vector)
    const size_t n = VEC_N_SIZE_64;
    const size_t VL = __riscv_vsetvlmax_e64m2();   /* a power of two */
    unsigned lg = 0;
    while (((size_t)1 << lg) < VL) {               /* public: log2(VL) */
        lg++;
    }
    const vuint64m2_t vid = __riscv_vid_v_u64m2(VL);
    const vuint64m2_t zero = __riscv_vmv_v_x_u64m2(0, VL);
    for (size_t base = 0; base < n; base += (size_t)SUPPORT_STRIPS * VL) {
        /* Strip k of this pass holds words base + k*VL ... + VL - 1 (length
         * l<k> <= VL, 0 past the end); lanes past the length stay zero and are
         * never stored. */
#define SUPPORT_LOAD(k)                                                               \
        vuint64m2_t a##k;                                                             \
        size_t l##k;                                                                  \
        {                                                                             \
            size_t st = base + (size_t)(k) * VL;                                      \
            l##k = st < n ? (n - st < VL ? n - st : VL) : 0;                          \
            a##k = __riscv_vle64_v_u64m2_tu(zero, v + (l##k ? st : 0), l##k);         \
        }
        SUPPORT_REP(SUPPORT_LOAD)
#undef SUPPORT_LOAD
        for (size_t j = 0; j < weight; j++) {
            const uint32_t s = support[j];
            /* Word offset from the pass base; wraps to a huge value below the
             * base, so its strip index then matches no k. */
            const size_t d = (size_t)(s >> 6) - base;
            const size_t strip = d >> lg;
            const vbool32_t hit = __riscv_vmseq_vx_u64m2_b32(vid, d & (VL - 1), VL);
#define SUPPORT_OR(k) \
            a##k = __riscv_vor_vx_u64m2_mu(hit, a##k, a##k, (uint64_t)(strip == (size_t)(k)) << (s & 63), VL);
            SUPPORT_REP(SUPPORT_OR)
#undef SUPPORT_OR
        }
#define SUPPORT_STORE(k)                                                              \
        if (l##k) {                                                                   \
            __riscv_vse64_v_u64m2(v + base + (size_t)(k) * VL, a##k, l##k);           \
        }
        SUPPORT_REP(SUPPORT_STORE)
#undef SUPPORT_STORE
    }
#elif !defined(HQC_REF_SUPPORT_WRITE)
    size_t i = 0;
    for (; i + SUPPORT_PASS <= VEC_N_SIZE_64; i += SUPPORT_PASS) {
        support_pass(v, support, weight, i, SUPPORT_PASS);
    }
    if (VEC_N_SIZE_64 % SUPPORT_PASS) {            /* public, folds at compile time */
        support_pass(v, support, weight, i, VEC_N_SIZE_64 % SUPPORT_PASS);
    }
#else
    /* scalar_ref: the 8-word loop (accepts repeated entries). */
    size_t i = 0;
    for (; i + 8 <= VEC_N_SIZE_64; i += 8) {
        const uint32_t b = (uint32_t)i << 6;
        uint64_t acc[8] = {0};
        for (size_t j = 0; j < weight; j++) {
            const uint32_t s = support[j];
            const uint32_t sh = s & 63;
#pragma GCC unroll 8
            for (uint32_t k = 0; k < 8; k++) {
                acc[k] |= (uint64_t)((s ^ (b + 64 * k)) < 64) << sh;
            }
        }
#pragma GCC unroll 8
        for (size_t k = 0; k < 8; k++) {
            v[i + k] |= acc[k];
        }
    }
    for (; i < VEC_N_SIZE_64; i++) {
        uint32_t b = (uint32_t)i << 6;
        uint64_t a = 0;
        for (size_t j = 0; j < weight; j++) {
            uint32_t s = support[j];
            a |= (uint64_t)((s ^ b) < 64) << (s & 63);
        }
        v[i] |= a;
    }
#endif
}

/**
 * @brief Generate a random binary vector of fixed Hamming weight.
 *
 * It samples a binary vector with exactly `weight` bits set to 1, where the
 * positions are chosen **uniformly at random** without bias.
 *
 * This sampling procedure is used **exclusively during key generation** to generate
 * the vectors **x** and **y**
 *
 * @param[in,out] ctx     Pointer to a previously initialized SHAKE-256 XOF context.
 * @param[out]    v       Pointer to an array of ⌈PARAM_N/64⌉ 64-bit words.
 *                        On return, **v** is a bitmask with exactly `weight`
 *                        bits set to 1.
 * @param[in]     weight  Desired Hamming weight.
 */
void vect_sample_fixed_weight1(shake256_xof_ctx *ctx, uint64_t *v, uint16_t weight) {
    uint32_t support[PARAM_OMEGA_R] = {0};
    vect_generate_random_support1(ctx, support, weight);
    vect_write_support_to_vector(v, support, weight);
}

/**
 * @brief Generate a random binary vector of fixed Hamming weight.
 *
 * Implementation of Algorithm 5 in https://eprint.iacr.org/2021/1631.pdf
 * This sampling procedure is used **exclusively during encryption** to generate
 * the vectors **r1**, **r2**, and **e**.
 *
 * @param[in,out] ctx     Pointer to a previously initialized SHAKE-256 XOF context.
 * @param[out]    v       Pointer to an array of ⌈PARAM_N/64⌉ 64-bit words.
 *                        On return, **v** is a mask with exactly **weight**
 *                        bits set to 1.
 * @param[in]     weight  Desired Hamming weight.
 */
void vect_sample_fixed_weight2(shake256_xof_ctx *ctx, uint64_t *v, uint16_t weight) {
    uint32_t support[PARAM_OMEGA_R] = {0};
    vect_generate_random_support2(ctx, support, weight);
    vect_write_support_to_vector(v, support, weight);
}

/**
 * @brief Generates a random vector of dimension <b>PARAM_N</b>
 *
 * This function generates a random binary vector of dimension <b>PARAM_N</b>. It generates a random
 * array of bytes using the xof, and drop the extra bits using a mask.
 *
 * @param[in] ctx Pointer to the context of the xof
 * @param[in] v Pointer to an array
 */
void vect_set_random(shake256_xof_ctx *ctx, uint64_t *v) {
    xof_get_bytes(ctx, (uint8_t *)v, VEC_N_SIZE_BYTES);
    v[VEC_N_SIZE_64 - 1] &= BITMASK(PARAM_N, 64);
}

/**
 * @brief Adds two vectors
 *
 * @param[out] o Pointer to an array that is the result
 * @param[in] v1 Pointer to an array that is the first vector
 * @param[in] v2 Pointer to an array that is the second vector
 * @param[in] size Integer that is the size of the vectors
 */
void vect_add(uint64_t *o, const uint64_t *v1, const uint64_t *v2, uint32_t size) {
#if defined(__riscv_vector)
    size_t n = size;
    size_t i = 0;
    while (i < n) {
        size_t vl = __riscv_vsetvl_e64m8(n - i);
        vuint64m8_t a = __riscv_vle64_v_u64m8(v1 + i, vl);
        vuint64m8_t b = __riscv_vle64_v_u64m8(v2 + i, vl);
        vuint64m8_t c = __riscv_vxor_vv_u64m8(a, b, vl);
        __riscv_vse64_v_u64m8(o + i, c, vl);
        i += vl;
    }
#else
    for (uint32_t i = 0; i < size; ++i) {
        o[i] = v1[i] ^ v2[i];
    }
#endif
}

/**
 * @brief Compares two vectors
 *
 * Function borrowed from liboqs:
 * https://github.com/open-quantum-safe/liboqs/commit/cce1bfde4e52c524b087b9687020d283fbde0f24
 *
 * @param[in] v1 Pointer to an array that is first vector
 * @param[in] v2 Pointer to an array that is second vector
 * @param[in] size Integer that is the size of the vectors
 * @returns 0 if the vectors are equals and 1 otherwise
 */
uint8_t vect_compare(const uint8_t *v1, const uint8_t *v2, uint32_t size) {
    uint16_t r = 0x0100;

    for (size_t i = 0; i < size; i++) {
        r |= v1[i] ^ v2[i];
    }

    return (r - 1) >> 8;
}

/**
 * Truncate the bit-array v in-place to PARAM_N1N2 bits,
 * zeroing out all bits beyond that.
 *
 * @param[in,out] v         Pointer to the uint64_t array containing the bits.
 */
void vect_truncate(uint64_t *v) {
    size_t orig_words = (PARAM_N + 63) / 64;
    size_t new_full_words = PARAM_N1N2 / 64;
    size_t remaining_bits = PARAM_N1N2 % 64;

    /* Mask the last word if there's a partial word */
    if (remaining_bits > 0) {
        uint64_t mask = (UINT64_C(1) << remaining_bits) - 1;
        v[new_full_words] &= mask;
        new_full_words++;  /* keep that partial word */
    }

    /* Zero out all subsequent words up to the original length */
    for (size_t i = new_full_words; i < orig_words; i++) {
        v[i] = 0;
    }
}

/**
 * @brief Prints a given number of bytes
 *
 * @param[in] v Pointer to an array of bytes
 * @param[in] size Integer that is number of bytes to be displayed
 */
void vect_print(const uint64_t *v, const uint32_t size) {
    if (size == VEC_K_SIZE_BYTES) {
        uint8_t tmp[VEC_K_SIZE_BYTES] = {0};
        memcpy(tmp, v, VEC_K_SIZE_BYTES);
        for (uint32_t i = 0; i < VEC_K_SIZE_BYTES; ++i) {
            printf("%02x", tmp[i]);
        }
    } else if (size == VEC_N_SIZE_BYTES) {
        uint8_t tmp[VEC_N_SIZE_BYTES] = {0};
        memcpy(tmp, v, VEC_N_SIZE_BYTES);
        for (uint32_t i = 0; i < VEC_N_SIZE_BYTES; ++i) {
            printf("%02x", tmp[i]);
        }
    } else if (size == VEC_N1N2_SIZE_BYTES) {
        uint8_t tmp[VEC_N1N2_SIZE_BYTES] = {0};
        memcpy(tmp, v, VEC_N1N2_SIZE_BYTES);
        for (uint32_t i = 0; i < VEC_N1N2_SIZE_BYTES; ++i) {
            printf("%02x", tmp[i]);
        }
    } else if (size == VEC_N1_SIZE_BYTES) {
        uint8_t tmp[VEC_N1_SIZE_BYTES] = {0};
        memcpy(tmp, v, VEC_N1_SIZE_BYTES);
        for (uint32_t i = 0; i < VEC_N1_SIZE_BYTES; ++i) {
            printf("%02x", tmp[i]);
        }
    }
}
