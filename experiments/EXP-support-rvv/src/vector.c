/**
 * @file vector.c
 * @brief Implementation of vectors sampling and some utilities for the HQC scheme.
 *
 * vect_write_support_to_vector is a constant-time masked scan over all
 * VEC_N_SIZE_64 words (same access pattern as the vendor reference), with an
 * RVV path (vmseq + masked vor, both Zvkt DIEL) and a branchless scalar path.
 * The earlier O(weight) direct scatter (EXP-target2-bitmanip-scatter) wrote to
 * v[support[i] >> 6], a secret-dependent address for every caller (x, y in
 * KeyGen; r1, r2, e in Encaps/Decaps re-encryption), and was removed.
 *
 * EXP-support-rvv: copy of src/vector.c; only the RVV path of
 * vect_write_support_to_vector changes, selected by SUPPORT_MODE:
 *   0  shipped (one m8 strip at a time, vmseq + masked vor per entry)
 *   1  SC: shared lane compare. A pass keeps SUP_G strips of VLMAX(e64, m<SUP_LMUL>)
 *      words in registers. Per entry: one vmseq of the lane index against vid,
 *      then per strip one masked vor whose scalar bit is zero unless the entry's
 *      word falls in that strip (strip index compared with seqz, no branch).
 *   2  A2: shipped loop with two accumulators per m8 strip (even / odd entries),
 *      the same vector work with the vor dependency chain halved (control).
 */
#ifndef SUPPORT_MODE
#define SUPPORT_MODE 0
#endif
#ifndef SUP_LMUL
#define SUP_LMUL 4
#endif
#ifndef SUP_G
#define SUP_G 6
#endif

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
 * @brief Constant-time check whether `value` appears in support[begin, end).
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

static inline support_match_t support_contains_value(const uint32_t *support, size_t begin, size_t end, uint32_t value) {
    support_match_t global_match = 0;
    for (size_t i = begin; i < end; i++) {
        global_match |= (support[i] == value);
    }
    return global_match;
}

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

        inc = (uint8_t)!support_contains_value(support, 0, i, support[i]);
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

    for (int32_t i = (weight - 1); i-- > 0;) {
        uint32_t found = support_contains_value(support, (size_t)i + 1, weight, support[i]);

        uint32_t mask = ct_barrier_u32(-found);   /* else GCC branches on found */
        support[i] = (mask & i) ^ (~mask & support[i]);
    }
}

/**
 * @brief Sets bits in a vector based on a support set, in constant time.
 *
 * Every word of v is visited once and every support entry is compared against
 * it, so the memory access pattern and instruction trace depend only on
 * PARAM_N and weight, never on the support values (cf. vendor ref/AVX2).
 *
 * Scalar path: for word i, support entry s sets bit (s & 63) iff (s >> 6) == i,
 * i.e. iff (s ^ (i << 6)) < 64.  That gives xor + sltiu + sll + or per
 * (word, entry) pair; RISC-V sll uses only rs2[5:0], so (s & 63) is free.
 * Eight words share each support load.
 *
 * RVV path: one strip of words per vsetvl; per entry a vmseq.vx against the
 * word-index vector and a masked vor.vx of the bit.  Both are on the Zvkt
 * data-independent-latency list.
 *
 * @param[in,out] v       Output vector; bits are OR-ed in.
 * @param[in]     support Array of bit indices to set.
 * @param[in]     weight  Number of positions to set.
 */
#if defined(__riscv_vector) && SUPPORT_MODE == 1
#if SUP_LMUL == 1
typedef vuint64m1_t sup_vt;
typedef vbool64_t sup_bt;
#define SUP_VSETVLMAX() __riscv_vsetvlmax_e64m1()
#define SUP_VID(vl) __riscv_vid_v_u64m1(vl)
#define SUP_VMVX(x, vl) __riscv_vmv_v_x_u64m1(x, vl)
#define SUP_VLE_TU(d, p, vl) __riscv_vle64_v_u64m1_tu(d, p, vl)
#define SUP_VSE(p, x, vl) __riscv_vse64_v_u64m1(p, x, vl)
#define SUP_VMSEQ(a, x, vl) __riscv_vmseq_vx_u64m1_b64(a, x, vl)
#define SUP_VOR_MU(m, a, x, vl) __riscv_vor_vx_u64m1_mu(m, a, a, x, vl)
#elif SUP_LMUL == 2
typedef vuint64m2_t sup_vt;
typedef vbool32_t sup_bt;
#define SUP_VSETVLMAX() __riscv_vsetvlmax_e64m2()
#define SUP_VID(vl) __riscv_vid_v_u64m2(vl)
#define SUP_VMVX(x, vl) __riscv_vmv_v_x_u64m2(x, vl)
#define SUP_VLE_TU(d, p, vl) __riscv_vle64_v_u64m2_tu(d, p, vl)
#define SUP_VSE(p, x, vl) __riscv_vse64_v_u64m2(p, x, vl)
#define SUP_VMSEQ(a, x, vl) __riscv_vmseq_vx_u64m2_b32(a, x, vl)
#define SUP_VOR_MU(m, a, x, vl) __riscv_vor_vx_u64m2_mu(m, a, a, x, vl)
#elif SUP_LMUL == 4
typedef vuint64m4_t sup_vt;
typedef vbool16_t sup_bt;
#define SUP_VSETVLMAX() __riscv_vsetvlmax_e64m4()
#define SUP_VID(vl) __riscv_vid_v_u64m4(vl)
#define SUP_VMVX(x, vl) __riscv_vmv_v_x_u64m4(x, vl)
#define SUP_VLE_TU(d, p, vl) __riscv_vle64_v_u64m4_tu(d, p, vl)
#define SUP_VSE(p, x, vl) __riscv_vse64_v_u64m4(p, x, vl)
#define SUP_VMSEQ(a, x, vl) __riscv_vmseq_vx_u64m4_b16(a, x, vl)
#define SUP_VOR_MU(m, a, x, vl) __riscv_vor_vx_u64m4_mu(m, a, a, x, vl)
#elif SUP_LMUL == 8
typedef vuint64m8_t sup_vt;
typedef vbool8_t sup_bt;
#define SUP_VSETVLMAX() __riscv_vsetvlmax_e64m8()
#define SUP_VID(vl) __riscv_vid_v_u64m8(vl)
#define SUP_VMVX(x, vl) __riscv_vmv_v_x_u64m8(x, vl)
#define SUP_VLE_TU(d, p, vl) __riscv_vle64_v_u64m8_tu(d, p, vl)
#define SUP_VSE(p, x, vl) __riscv_vse64_v_u64m8(p, x, vl)
#define SUP_VMSEQ(a, x, vl) __riscv_vmseq_vx_u64m8_b8(a, x, vl)
#define SUP_VOR_MU(m, a, x, vl) __riscv_vor_vx_u64m8_mu(m, a, a, x, vl)
#else
#error "SUP_LMUL must be 1, 2, 4 or 8"
#endif
#if SUP_G < 1 || SUP_G > 16
#error "SUP_G must be 1..16"
#endif
/* X(k) for k = 0..15; each use is guarded by k < SUP_G, so the unused ones fold away. */
#define SUP_REP(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) \
                   X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15)
#endif

void vect_write_support_to_vector(uint64_t *v, uint32_t *support, uint16_t weight) {
#if defined(__riscv_vector) && SUPPORT_MODE == 1
    const size_t n = VEC_N_SIZE_64;
    const size_t VL = SUP_VSETVLMAX();      /* a power of two */
    unsigned lg = 0;
    while (((size_t)1 << lg) < VL) {        /* public: log2(VL) */
        lg++;
    }
    const sup_vt vid = SUP_VID(VL);
    const sup_vt zero = SUP_VMVX(0, VL);
    for (size_t base = 0; base < n; base += (size_t)SUP_G * VL) {
        /* Strip k of this pass holds words base + k*VL ... + VL - 1 (len l<k> <= VL,
         * 0 past the end); lanes past the length stay zero and are never stored. */
#define SUP_LOAD(k)                                                                   \
        sup_vt a##k = zero;                                                           \
        size_t l##k = 0;                                                              \
        if ((k) < SUP_G) {                                                            \
            size_t st = base + (size_t)(k) * VL;                                      \
            l##k = st < n ? (n - st < VL ? n - st : VL) : 0;                          \
            a##k = SUP_VLE_TU(zero, v + (l##k ? st : 0), l##k);                       \
        }
        SUP_REP(SUP_LOAD)
#undef SUP_LOAD
        for (size_t j = 0; j < weight; j++) {
            const uint32_t s = support[j];
            /* Word offset from the pass base; wraps to a huge value below the base,
             * so its strip index then matches no k. */
            const size_t d = (size_t)(s >> 6) - base;
            const size_t strip = d >> lg;
            const sup_bt hit = SUP_VMSEQ(vid, d & (VL - 1), VL);
#define SUP_OR(k)                                                                     \
            if ((k) < SUP_G) {                                                        \
                a##k = SUP_VOR_MU(hit, a##k, (uint64_t)(strip == (size_t)(k)) << (s & 63), VL); \
            }
            SUP_REP(SUP_OR)
#undef SUP_OR
        }
#define SUP_STORE(k)                                                                  \
        if ((k) < SUP_G && l##k) {                                                    \
            SUP_VSE(v + base + (size_t)(k) * VL, a##k, l##k);                         \
        }
        SUP_REP(SUP_STORE)
#undef SUP_STORE
    }
#elif defined(__riscv_vector) && SUPPORT_MODE == 2
    size_t n = VEC_N_SIZE_64;
    for (size_t i = 0; i < n;) {
        size_t vl = __riscv_vsetvl_e64m8(n - i);
        vuint64m8_t widx = __riscv_vadd_vx_u64m8(__riscv_vid_v_u64m8(vl), i, vl);
        vuint64m8_t acc0 = __riscv_vle64_v_u64m8(&v[i], vl);
        vuint64m8_t acc1 = __riscv_vmv_v_x_u64m8(0, vl);
        size_t j = 0;
        for (; j + 2 <= weight; j += 2) {
            uint32_t s0 = support[j], s1 = support[j + 1];
            vbool8_t h0 = __riscv_vmseq_vx_u64m8_b8(widx, s0 >> 6, vl);
            vbool8_t h1 = __riscv_vmseq_vx_u64m8_b8(widx, s1 >> 6, vl);
            acc0 = __riscv_vor_vx_u64m8_mu(h0, acc0, acc0, UINT64_C(1) << (s0 & 63), vl);
            acc1 = __riscv_vor_vx_u64m8_mu(h1, acc1, acc1, UINT64_C(1) << (s1 & 63), vl);
        }
        if (j < weight) {   /* weight is public */
            uint32_t s = support[j];
            vbool8_t h = __riscv_vmseq_vx_u64m8_b8(widx, s >> 6, vl);
            acc0 = __riscv_vor_vx_u64m8_mu(h, acc0, acc0, UINT64_C(1) << (s & 63), vl);
        }
        __riscv_vse64_v_u64m8(&v[i], __riscv_vor_vv_u64m8(acc0, acc1, vl), vl);
        i += vl;
    }
#elif defined(__riscv_vector)
    size_t n = VEC_N_SIZE_64;
    for (size_t i = 0; i < n;) {
        size_t vl = __riscv_vsetvl_e64m8(n - i);
        vuint64m8_t widx = __riscv_vadd_vx_u64m8(__riscv_vid_v_u64m8(vl), i, vl);
        vuint64m8_t acc = __riscv_vle64_v_u64m8(&v[i], vl);
        for (size_t j = 0; j < weight; j++) {
            uint32_t s = support[j];
            vbool8_t hit = __riscv_vmseq_vx_u64m8_b8(widx, s >> 6, vl);
            acc = __riscv_vor_vx_u64m8_mu(hit, acc, acc, UINT64_C(1) << (s & 63), vl);
        }
        __riscv_vse64_v_u64m8(&v[i], acc, vl);
        i += vl;
    }
#else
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
