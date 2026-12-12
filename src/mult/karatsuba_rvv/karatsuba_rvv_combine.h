#ifndef HQC_KARATSUBA_RVV_COMBINE_H
#define HQC_KARATSUBA_RVV_COMBINE_H

/* karatsuba_rvv_combine.h
 *
 * RVV helpers of the Karatsuba tree nodes above RVV_HYBRID_THRESHOLD (n > 29),
 * shared by vector_rvv (karatsuba_rvv/gf2x_clmul.c) and vector_zvk
 * (karatsuba_zvbc/gf2x_vclmul.c), whose trees both come from
 * scripts/gen/gen_karatsuba_specialized.py (--mode rvv / --mode zvbc).
 * Base RVV 1.0 only; control flow and addresses depend only on the sizes.
 */

#include <stddef.h>
#include <stdint.h>
#include <riscv_vector.h>

/* rvv_xor_u64: dst[i] = src1[i] ^ src2[i] for n_words elements (ta/tb prep).
 * LMUL=m4: 16 words per strip at VLEN=256. */
static inline void rvv_xor_u64(uint64_t * __restrict__ dst,
                               const uint64_t * __restrict__ src1,
                               const uint64_t * __restrict__ src2,
                               size_t n_words)
{
    size_t n = n_words;
    while (n > 0) {
        size_t vl = __riscv_vsetvl_e64m4(n);
        vuint64m4_t v1 = __riscv_vle64_v_u64m4(src1, vl);
        vuint64m4_t v2 = __riscv_vle64_v_u64m4(src2, vl);
        __riscv_vse64_v_u64m4(dst, __riscv_vxor_vv_u64m4(v1, v2, vl), vl);
        src1 += vl;
        src2 += vl;
        dst  += vl;
        n    -= vl;
    }
}

/* rvv_combine_refined: the refined one-pass combine of scalar_combine_refined,
 * in RVV, in place. On entry r[0..2n0) = z0, r[2n0..2n0+2n1) = z2,
 * zm[0..2n0) = zmid. A strip [i, i+vl) reads r[i], r[n0+i], r[2n0+i],
 * r[3n0+i] and writes r[n0+i], r[2n0+i]. vl <= n0, so the strip's own stores
 * never overlap its r[3n0+i..] loads, and no later strip reads a word that an
 * earlier strip wrote (same argument as the scalar version). LMUL=m2: six
 * live operand groups = 12 vector registers. The odd-n tail (z2 high absent,
 * at most 2 words) is scalar. */
static inline void rvv_combine_refined(uint64_t *r, const uint64_t *zm,
                                       size_t n0, size_t n1)
{
    const size_t m = 2 * n1 - n0;
    uint64_t *r1 = r + n0, *r2 = r + 2 * n0;
    const uint64_t *r3 = r + 3 * n0, *zh = zm + n0;
    size_t i = 0;
    while (i < m) {
        size_t vl = __riscv_vsetvl_e64m2(m - i);
        vuint64m2_t z0l = __riscv_vle64_v_u64m2(r + i, vl);
        vuint64m2_t z0h = __riscv_vle64_v_u64m2(r1 + i, vl);
        vuint64m2_t z2l = __riscv_vle64_v_u64m2(r2 + i, vl);
        vuint64m2_t z2h = __riscv_vle64_v_u64m2(r3 + i, vl);
        vuint64m2_t mlo = __riscv_vle64_v_u64m2(zm + i, vl);
        vuint64m2_t mhi = __riscv_vle64_v_u64m2(zh + i, vl);
        vuint64m2_t t = __riscv_vxor_vv_u64m2(z0h, z2l, vl);
        vuint64m2_t x = __riscv_vxor_vv_u64m2(__riscv_vxor_vv_u64m2(t, z0l, vl), mlo, vl);
        vuint64m2_t y = __riscv_vxor_vv_u64m2(__riscv_vxor_vv_u64m2(t, z2h, vl), mhi, vl);
        __riscv_vse64_v_u64m2(r1 + i, x, vl);
        __riscv_vse64_v_u64m2(r2 + i, y, vl);
        i += vl;
    }
    for (; i < n0; i++) {
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i] ^ zm[i];
        uint64_t y = t ^ zh[i];
        r1[i] = x;
        r2[i] = y;
    }
}

#endif /* HQC_KARATSUBA_RVV_COMBINE_H */
