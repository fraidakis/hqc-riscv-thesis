/* experiments/EXP-zbc-regleaf/gf2x_clmul_regleaf.c
 *
 * Tier 1 (scalar_zb) polymul with switchable leaf / combine / tree / Toom-3.
 * With all switches at their defaults it is the shipped scalar_zb
 * (src/mult/karatsuba_zbc/gf2x_clmul.c): same tree, same leaves, same
 * combine sequence.
 *
 *   REGLEAF=1      product-scanning (Comba) leaves: every output word is
 *                  accumulated in registers and stored once (gen_regleaf.py).
 *   REFINED=1      one-pass refined Karatsuba combine (no overlap save):
 *                    t        = z0[n0+i] ^ z2[i]
 *                    r[n0+i]  = t ^ z0[i]     ^ zmid[i]
 *                    r[2n0+i] = t ^ z2[n0+i] ^ zmid[n0+i]
 *   KT=8|16        Karatsuba threshold (tree header), default 16.
 *   TC3=1          one Toom-3 (Bodrato) level on top (EXP-toom3-bodrato).
 *   LEAF_NOINLINE=1  keep leaves out of line (register-pressure probe).
 *   NOSCHED1=1     GCC sched1 off for this TU (see pragma below).
 *   LEAF_NOSCHED=1 with LEAF_NOINLINE=1: sched1 off for the leaf functions only.
 */

/* NOSCHED1=1: GCC pre-RA scheduling off for this TU only (it hoists the
 * independent clmuls of later columns and spills; cf. EXP-zvbc-fused-node). */
#if defined(NOSCHED1) && NOSCHED1
#pragma GCC optimize("no-schedule-insns")
#endif

#include <stdint.h>
#include <stddef.h>
#include <riscv_bitmanip.h>
#include "parameters.h"
#include "hqc_parameters.h"

#ifndef REGLEAF
#define REGLEAF 0
#endif
#ifndef REFINED
#define REFINED 0
#endif
#ifndef KT
#define KT 16
#endif
#ifndef TC3
#define TC3 0
#endif

#if defined(LEAF_NOINLINE) && LEAF_NOINLINE && defined(LEAF_NOSCHED) && LEAF_NOSCHED
#define LEAF_ATTR __attribute__((noinline, optimize("no-schedule-insns")))
#elif defined(LEAF_NOINLINE) && LEAF_NOINLINE
#define LEAF_ATTR __attribute__((noinline))
#else
#define LEAF_ATTR __attribute__((always_inline)) inline
#endif

/* Zero-instruction ordering barrier between Comba columns (see gen_regleaf.py).
 * COLUMN_BARRIER_OFF=1 drops it, to measure what it buys. */
#if defined(COLUMN_BARRIER_OFF) && COLUMN_BARRIER_OFF
#define COLUMN_BARRIER(...) ((void)0)
#else
#define COLUMN_BARRIER(...) __asm__ volatile("" : __VA_ARGS__)
#endif

#define CLMUL(x, y)  __riscv_clmul_64((x), (y))
#define CLMULH(x, y) __riscv_clmulh_64((x), (y))

static __attribute__((always_inline)) inline
void clmul64(uint64_t a, uint64_t b, uint64_t *lo, uint64_t *hi)
{
    *lo = __riscv_clmul_64(a, b);
    *hi = __riscv_clmulh_64(a, b);
}

#define TMP_BUFFER_WORDS (4u * VEC_N_SIZE_64)

/* Shipped row-wise leaves (n = 8, 9, 14, 15). */
#include "../../src/mult/karatsuba_zbc/clmul_leaf_specialized.h"

/* Row-wise leaf for other sizes: the shipped n=9 structure with n as a
 * compile-time constant (same as EXP-toom3-bodrato's clmul_leaf). */
static __attribute__((always_inline)) inline
void clmul_leaf_rw(uint64_t * __restrict__ r,
                   const uint64_t * __restrict__ a,
                   const uint64_t * __restrict__ b,
                   size_t n)
{
    uint64_t lo, hi;
    clmul64(a[0], b[0], &lo, &hi);
    r[0] = lo;
    r[1] = hi;
    for (size_t j = 1; j < n; j++) {
        clmul64(a[0], b[j], &lo, &hi);
        r[j]     ^= lo;
        r[j + 1]  = hi;
    }
    for (size_t i = 1; i < n; i++) {
        for (size_t j = 0; j + 1 < n; j++) {
            clmul64(a[i], b[j], &lo, &hi);
            r[i + j]     ^= lo;
            r[i + j + 1] ^= hi;
        }
        clmul64(a[i], b[n - 1], &lo, &hi);
        r[i + n - 1] ^= lo;
        r[i + n]      = hi;
    }
}

#include "regleaf_leaves_gen.h"

/* ── Combine: shipped sequence ─────────────────────────────────────────── */
static __attribute__((always_inline)) inline
void scalar_copy_u64(uint64_t * __restrict__ dst, const uint64_t * __restrict__ src, size_t n)
{
    for (size_t i = 0; i < n; i++)
        dst[i] = src[i];
}

static __attribute__((always_inline)) inline
void scalar_xor_u64(uint64_t * __restrict__ dst, const uint64_t * __restrict__ s1,
                    const uint64_t * __restrict__ s2, size_t n)
{
    for (size_t i = 0; i < n; i++)
        dst[i] = s1[i] ^ s2[i];
}

static __attribute__((always_inline)) inline
void scalar_xor3_u64(uint64_t * __restrict__ dst, const uint64_t * __restrict__ zm,
                     const uint64_t * __restrict__ z0, const uint64_t * __restrict__ z2,
                     size_t n)
{
    if (z0 && z2) {
        for (size_t i = 0; i < n; i++) dst[i] ^= zm[i] ^ z0[i] ^ z2[i];
    } else if (z0) {
        for (size_t i = 0; i < n; i++) dst[i] ^= zm[i] ^ z0[i];
    } else {
        for (size_t i = 0; i < n; i++) dst[i] ^= zm[i];
    }
}

/* Exactly what gen_karatsuba_specialized.py emits for --mode zbc noinit. */
static __attribute__((always_inline)) inline
void combine_shipped(uint64_t * __restrict__ r, const uint64_t * __restrict__ zm,
                     uint64_t * __restrict__ ta, size_t n0, size_t n1)
{
    const size_t two_n0 = 2 * n0, two_n1 = 2 * n1, shc = two_n1 - n0;
    scalar_copy_u64(ta, r + n0, n0);
    scalar_xor3_u64(r + n0, zm, r, r + two_n0, n0);
    if (shc > 0)
        scalar_xor3_u64(r + two_n0, zm + n0, ta, r + 3 * n0, shc);
    if (two_n0 > two_n1)
        scalar_xor3_u64(r + n0 + two_n1, zm + two_n1, ta + (two_n1 - n0),
                        (const uint64_t *)0, two_n0 - two_n1);
}

/* Refined combine, in place. Reads r[0..4n0), writes r[n0..3n0).
 * Iteration i reads r[i], r[n0+i], r[2n0+i], r[3n0+i] and writes only
 * r[n0+i], r[2n0+i]; no later iteration reads those, so no save is needed.
 * z2 has 2n1 words: r[3n0+i] is part of it only while n0+i < 2n1. */
static __attribute__((always_inline)) inline
void combine_refined(uint64_t * __restrict__ r, const uint64_t * __restrict__ zm,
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

#if REFINED
#define KCOMBINE(r, zm, ta, n0, n1) combine_refined((r), (zm), (n0), (n1))
#else
#define KCOMBINE(r, zm, ta, n0, n1) combine_shipped((r), (zm), (ta), (n0), (n1))
#endif

/* ── Tree ──────────────────────────────────────────────────────────────── */
#if TC3 && KT == 8
#include "tree_tc3_t8_gen.h"
#elif TC3
#include "tree_tc3_t16_gen.h"
#elif KT == 8
#include "tree_main_t8_gen.h"
#else
#include "tree_main_t16_gen.h"
#endif

#if TC3
#if SECURITY_LEVEL == 128
#define TC3_K 93u
#define TC3_L 91u
#define TC3_M 94u
#define TC3_KMUL_K(r, a, b, t) kmul_93((r), (a), (b), (t))
#define TC3_KMUL_L(r, a, b, t) kmul_91((r), (a), (b), (t))
#define TC3_KMUL_M(r, a, b, t) kmul_94((r), (a), (b), (t))
#elif SECURITY_LEVEL == 192
#define TC3_K 187u
#define TC3_L 187u
#define TC3_M 189u
#define TC3_KMUL_K(r, a, b, t) kmul_187((r), (a), (b), (t))
#define TC3_KMUL_L(r, a, b, t) kmul_187((r), (a), (b), (t))
#define TC3_KMUL_M(r, a, b, t) kmul_189((r), (a), (b), (t))
#elif SECURITY_LEVEL == 256
#define TC3_K 301u
#define TC3_L 299u
#define TC3_M 302u
#define TC3_KMUL_K(r, a, b, t) kmul_301((r), (a), (b), (t))
#define TC3_KMUL_L(r, a, b, t) kmul_299((r), (a), (b), (t))
#define TC3_KMUL_M(r, a, b, t) kmul_302((r), (a), (b), (t))
#else
#error "SECURITY_LEVEL must be 128, 192 or 256"
#endif
#include "../EXP-toom3-bodrato/tc3_bodrato.h"
#endif

static void reduce(uint64_t * __restrict__ o, const uint64_t * __restrict__ a)
{
    int shift = (int)HQC_PARAM_N_MOD_64;
    int inv   = 64 - shift;

    for (size_t i = 0; i < VEC_N_SIZE_64; i++) {
        uint64_t r  = a[i + VEC_N_SIZE_64 - 1] >> shift;
        uint64_t carry = (shift == 0) ? 0 : (a[i + VEC_N_SIZE_64] << inv);
        o[i] = a[i] ^ r ^ carry;
    }
    o[VEC_N_SIZE_64 - 1] &= HQC_PARAM_LAST_WORD_MASK_64;
}

void vect_mul(uint64_t *o, const uint64_t *a, const uint64_t *b)
{
    uint64_t unreduced[2 * VEC_N_SIZE_64];
#if TC3
    _Static_assert(TC3_N == VEC_N_SIZE_64, "TC3 split does not match VEC_N_SIZE_64");
    tc3_mul(unreduced, a, b);
#else
    uint64_t tmp_buf[TMP_BUFFER_WORDS];
#if SECURITY_LEVEL == 128
    kmul_277(unreduced, a, b, tmp_buf);
#elif SECURITY_LEVEL == 192
    kmul_561(unreduced, a, b, tmp_buf);
#else
    kmul_901(unreduced, a, b, tmp_buf);
#endif
#endif
    reduce(o, unreduced);
}
