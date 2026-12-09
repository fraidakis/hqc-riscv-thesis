/* experiments/EXP-zbc-regleaf/t2_tree_hooks.h
 *
 * Included by src/mult/karatsuba_rvv/gf2x_clmul.c through RVV_ABLATION_HEADER
 * (set by gf2x_rvv_regleaf.c when T2TREE=1), i.e. after the rvv_* helpers and
 * clmul64 exist. Defines the two recombine hooks of tree_rvv_t16_gen.h and
 * includes it. The tree is the shipped Tier 2 tree (generator defaults
 * reproduce karatsuba_rvv_specialized_gen.h byte for byte); only the leaf
 * calls (LEAF_<n>) and the recombine blocks (KCOMB_S at n <= 29, KCOMB_V
 * above) are hooks.
 *
 *   T2COMB_S = 0  shipped scalar recombine (copy + 2-3 xor3 loops)   [default]
 *              1  refined scalar recombine (one pass, no save)
 *   T2COMB_V = 0  shipped RVV recombine (rvv_copy_u64 + rvv_xor3_u64) [default]
 *              1  refined RVV recombine (one pass, m2, no save)
 *              2  refined scalar recombine at the upper levels too
 */
#ifndef EXP_ZBC_REGLEAF_T2_TREE_HOOKS_H
#define EXP_ZBC_REGLEAF_T2_TREE_HOOKS_H

#ifndef T2COMB_S
#define T2COMB_S 0
#endif
#ifndef T2COMB_V
#define T2COMB_V 0
#endif

/* Shipped scalar recombine: exactly _scalar_recomposition_directwrite. */
static __attribute__((always_inline)) inline
void t2_comb_s_shipped(uint64_t * __restrict__ r, const uint64_t * __restrict__ zmid,
                       uint64_t * __restrict__ ta, size_t n0, size_t n1)
{
    const size_t two_n0 = 2 * n0, two_n1 = 2 * n1, shc = two_n1 - n0;
    for (size_t i = 0; i < n0; i++)
        ta[i] = r[n0 + i];
    {
        uint64_t *dst = r + n0;
        const uint64_t *z0 = r, *z2 = r + two_n0;
        for (size_t i = 0; i < n0; i++)
            dst[i] ^= zmid[i] ^ z0[i] ^ z2[i];
    }
    if (shc > 0) {
        uint64_t *dst = r + two_n0;
        const uint64_t *zm = zmid + n0, *z2 = r + 3 * n0;
        for (size_t i = 0; i < shc; i++)
            dst[i] ^= zm[i] ^ ta[i] ^ z2[i];
    }
    if (two_n0 > two_n1) {
        uint64_t *dst = r + n0 + two_n1;
        const uint64_t *zm = zmid + two_n1, *z0 = ta + (two_n1 - n0);
        for (size_t i = 0; i < two_n0 - two_n1; i++)
            dst[i] ^= zm[i] ^ z0[i];
    }
}

/* Refined scalar recombine (same as combine_refined in gf2x_clmul_regleaf.c). */
static __attribute__((always_inline)) inline
void t2_comb_s_refined(uint64_t * __restrict__ r, const uint64_t * __restrict__ zm,
                       size_t n0, size_t n1)
{
    const size_t m = 2 * n1 - n0;
    uint64_t *r1 = r + n0, *r2 = r + 2 * n0;
    const uint64_t *r3 = r + 3 * n0, *zh = zm + n0;
    for (size_t i = 0; i < m; i++) {
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i] ^ zm[i];
        uint64_t y = t ^ r3[i] ^ zh[i];
        r1[i] = x;
        r2[i] = y;
    }
    for (size_t i = m; i < n0; i++) {
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i] ^ zm[i];
        uint64_t y = t ^ zh[i];
        r1[i] = x;
        r2[i] = y;
    }
}

/* Shipped RVV recombine: exactly _helper_recomposition_directwrite. */
static __attribute__((always_inline)) inline
void t2_comb_v_shipped(uint64_t * __restrict__ r, const uint64_t * __restrict__ zmid,
                       uint64_t * __restrict__ ta, size_t n0, size_t n1)
{
    const size_t two_n0 = 2 * n0, two_n1 = 2 * n1, shc = two_n1 - n0;
    rvv_copy_u64(ta, r + n0, n0);
    rvv_xor3_u64(r + n0, zmid, r, r + two_n0, n0);
    if (shc > 0)
        rvv_xor3_u64(r + two_n0, zmid + n0, ta, r + 3 * n0, shc);
    if (two_n0 > two_n1)
        rvv_xor3_u64(r + n0 + two_n1, zmid + two_n1, ta + (two_n1 - n0),
                     (const uint64_t *)0, two_n0 - two_n1);
}

/* Refined RVV recombine, in place. A chunk [i, i+vl) reads r[i], r[n0+i],
 * r[2n0+i], r[3n0+i] (vl <= n0, so the chunk's own stores to r[n0+i..],
 * r[2n0+i..] never overlap its r[3n0+i..] loads) and no later chunk reads a
 * word an earlier chunk wrote (same argument as the scalar version). m2: six
 * live operand groups = 12 vector registers. */
static inline
void t2_comb_v_refined(uint64_t *r, const uint64_t *zm, size_t n0, size_t n1)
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
    for (; i < n0; i++) {             /* odd-n tail (<= 2 words): z2 high absent */
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i] ^ zm[i];
        uint64_t y = t ^ zh[i];
        r1[i] = x;
        r2[i] = y;
    }
}

#if T2COMB_S == 1
#define KCOMB_S(r, zm, ta, n0, n1) t2_comb_s_refined((r), (zm), (n0), (n1))
#else
#define KCOMB_S(r, zm, ta, n0, n1) t2_comb_s_shipped((r), (zm), (ta), (n0), (n1))
#endif

#if T2COMB_V == 1
#define KCOMB_V(r, zm, ta, n0, n1) t2_comb_v_refined((r), (zm), (n0), (n1))
#elif T2COMB_V == 2
#define KCOMB_V(r, zm, ta, n0, n1) t2_comb_s_refined((r), (zm), (n0), (n1))
#else
#define KCOMB_V(r, zm, ta, n0, n1) t2_comb_v_shipped((r), (zm), (ta), (n0), (n1))
#endif

#include "tree_rvv_t16_gen.h"

#endif
