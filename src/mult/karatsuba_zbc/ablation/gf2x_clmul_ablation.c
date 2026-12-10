/* src/mult/karatsuba_zbc/ablation/gf2x_clmul_ablation.c
 *
 * Parametric ablation file for the scalar Karatsuba Zbc path.
 *
 * Compile-time flags select which optimizations are active:
 *
 *   ABLATION_WORDLEVEL  (A) : 1 = clmul64 word-level leaves
 *                             0 = bit-serial schoolbook (reference behaviour)
 *
 *   ABLATION_AP2        (C) : 1 = compile-time specialized recursion tree
 *                             0 = generic recursive Karatsuba with n>>1 split
 *
 *   ABLATION_NOINIT     (B) : 1 = assign-on-first-write policy (both tree
 *                                 recomposition AND leaf specializations).
 *                                 Tree level: z0/z2 written directly into r[],
 *                                 then the one-pass refined in-place combine
 *                                 (no overlap save).
 *                                 When C=1, this also enables fixed-size hybrid
 *                                 leaves (clmul_leaf_n8/n9/n14/n15) that apply
 *                                 the same assign-on-first-write discipline at
 *                                 the leaf level with compact inner loops for
 *                                 I-cache efficiency.
 *                             0 = memset(r, 0, ...) + XOR-accumulate everywhere
 *
 *   ABLATION_REGLEAF    (L) : 1 = register-resident (product-scanning, "Comba")
 *                                 leaves clmul_leaf_comba_n8/n9/n14/n15 from
 *                                 ../clmul_leaf_comba_gen.h instead of the
 *                                 row-wise ones, out of line, with GCC's
 *                                 pre-RA scheduler off for this TU (as in
 *                                 ../gf2x_clmul.c). Requires A=C=B=1.
 *                             0 = row-wise leaves, default scheduling
 *
 * Intended variant matrix (orthogonal axes A, C, B):
 *   scalar_zb_A   : A=1, C=0, B=0  (word-level only)
 *   scalar_zb_AC  : A=1, C=1, B=0  (word-level + specialized tree, generic leaves)
 *   scalar_zb_ACB : A=1, C=1, B=1  (word-level + specialized tree + noinit)
 *   scalar_zb_ACBL: A=1, C=1, B=1, L=1  (+ Comba leaf — same code as scalar_zb)
 *
 * Orthogonality guarantee:
 *   - A controls the leaf multiply primitive (clmul vs bit-serial)
 *   - C controls tree structure (specialized compile-time tree with known
 *     fixed leaf sizes vs generic runtime recursion with n>>1 split)
 *   - B controls the assign-on-first-write policy: tree-level recomposition
 *     style (direct-write vs memset+XOR) and, when C=1, also activates
 *     fixed-size leaf specializations (hybrid leaves eliminating memset via
 *     row-0 unrolling + compact inner loops).  The leaf specializations are
 *     a natural prerequisite for the noinit tree recomposition since they
 *     must produce their output via the same direct-write discipline.
 *
 * KAT validated by running all ablation variants against known-answer vectors.
 */

/* L step only: see the pragma comment in ../gf2x_clmul.c. Earlier steps are
 * built with default scheduling. Must precede all code. */
#if defined(ABLATION_REGLEAF) && ABLATION_REGLEAF && defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("no-schedule-insns")
#endif

#include <stdint.h>
#include <string.h>
#include <riscv_bitmanip.h>
#include "parameters.h"
#include "hqc_parameters.h"

/* ── Default flags if not set at compile time ────────────────────────────*/
#ifndef ABLATION_WORDLEVEL
#define ABLATION_WORDLEVEL 1
#endif
#ifndef ABLATION_NOINIT
#define ABLATION_NOINIT 0
#endif
#ifndef ABLATION_AP2
#define ABLATION_AP2 0
#endif
#ifndef ABLATION_SYMMETRIC_TREE
#define ABLATION_SYMMETRIC_TREE 0
#endif
#ifndef ABLATION_REGLEAF
#define ABLATION_REGLEAF 0
#endif

#if ABLATION_REGLEAF && !(ABLATION_WORDLEVEL && ABLATION_AP2 && ABLATION_NOINIT)
#error "ABLATION_REGLEAF=1 requires ABLATION_WORDLEVEL=1, ABLATION_AP2=1 and ABLATION_NOINIT=1"
#endif

/* ── Threshold and buffer sizing ─────────────────────────────────────────*/
#ifndef KARATSUBA_THRESHOLD
#define KARATSUBA_THRESHOLD HQC_KARATSUBA_THRESHOLD_DEFAULT
#endif

#define TMP_BUFFER_WORDS (HQC_POLY_TMP_BUFFER_MULTIPLIER * VEC_N_SIZE_64)

/* ═══════════════════════════════════════════════════════════════════════════
 * LEAF MULTIPLICATION
 * ═══════════════════════════════════════════════════════════════════════════*/

#if ABLATION_WORDLEVEL

/* ── Word-level leaf using Zbc clmul ─────────────────────────────────────*/
static __attribute__((always_inline)) inline
void clmul64(uint64_t a, uint64_t b, uint64_t *lo, uint64_t *hi)
{
    *lo = __riscv_clmul_64(a, b);
    *hi = __riscv_clmulh_64(a, b);
}

#if ABLATION_NOINIT
/* ── Fixed-size leaf specializations (B optimization — leaf level) ────────
 * Hybrid leaves for the hot-path sizes (n=8, n=9, n=14, n=15) that the
 * specialized recursion tree (C) produces.  Row 0 unrolled
 * (assign-on-first-write), remaining rows use compact inner loops for
 * I-cache efficiency.
 * Requires A=1 (word-level clmul) and C=1 (specialized tree for fixed sizes).
 * Activated as part of the B (assign-on-first-write) policy.
 */
#if ABLATION_REGLEAF
/* L: product-scanning leaves, selected in the tree's LEAF_CALL_N* dispatch. */
#define HQC_COMBA_LEAF 1
#include "../clmul_leaf_comba_gen.h"
#else
#include "../clmul_leaf_specialized.h"
#endif
#endif /* ABLATION_NOINIT */

/* ── Generic leaf multiply ───────────────────────────────────────────────
 * When B=0: used for ALL leaf calls via LEAF_CALL_N* macros.
 * When B=1: dead code (all sizes covered by specializations), but kept
 *           for compilation compatibility.
 *
 * Uses memset + XOR-accumulate (the unoptimized baseline for ablation
 * comparison against the assign-on-first-write specialized leaves).
 */
static void clmul_leaf(uint64_t * __restrict__ r,
                       const uint64_t * __restrict__ a,
                       const uint64_t * __restrict__ b,
                       size_t n)
{
    uint64_t lo, hi;
    memset(r, 0, 2 * n * sizeof(uint64_t));
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < n; j++) {
            clmul64(a[i], b[j], &lo, &hi);
            r[i+j]   ^= lo;
            r[i+j+1] ^= hi;
        }
    }
}

#else /* !ABLATION_WORDLEVEL — bit-serial schoolbook from reference */

static void schoolbook_mul(uint64_t *r, const uint64_t *a, const uint64_t *b, size_t n) {
    memset(r, 0, 2 * n * sizeof(uint64_t));
    for (size_t i = 0; i < n; i++) {
        uint64_t ai = a[i];
        for (int bit = 0; bit < 64; bit++) {
            uint64_t mask = -((ai >> bit) & 1ULL);
            size_t base = i;
            int sh = bit;
            int inv = 64 - sh;
            if (sh == 0) {
                for (size_t j = 0; j < n; j++) {
                    r[base + j] ^= b[j] & mask;
                }
            } else {
                for (size_t j = 0; j < n; j++) {
                    r[base + j] ^= (b[j] << sh) & mask;
                    r[base + j + 1] ^= (b[j] >> inv) & mask;
                }
            }
        }
    }
}

#endif /* ABLATION_WORDLEVEL */


/* ═══════════════════════════════════════════════════════════════════════════
 * KARATSUBA RECURSION
 * ═══════════════════════════════════════════════════════════════════════════*/

#if ABLATION_AP2

/* Compile-time specialized recursion tree.
 * B selects both the recomposition style AND leaf dispatch:
 *   B=1 (noinit) → gen header with direct-write recomposition + specialized leaves
 *   B=0 (memset) → gen header with memset + XOR-accumulate recomposition + generic leaves
 */

#if ABLATION_NOINIT
/* Direct-write combine helpers called by karatsuba_specialized_gen.h.
 * Must stay identical to the ones in ../gf2x_clmul.c (production scalar_zb). */
/* scalar_xor_u64: dst[i] = src1[i] ^ src2[i] for n_words elements. */
static __attribute__((always_inline)) inline
void scalar_xor_u64(uint64_t * __restrict__ dst,
                    const uint64_t * __restrict__ src1,
                    const uint64_t * __restrict__ src2,
                    size_t n_words)
{
    for (size_t i = 0; i < n_words; i++)
        dst[i] = src1[i] ^ src2[i];
}

/* scalar_combine_refined: one-pass refined Karatsuba combine, in place.
 * On entry r[0..2n0) = z0, r[2n0..2n0+2n1) = z2, zm[0..2n0) = zmid.
 *   t        = z0[n0+i] ^ z2[i]
 *   r[n0+i]  = t ^ z0[i]     ^ zmid[i]
 *   r[2n0+i] = t ^ z2[n0+i] ^ zmid[n0+i]
 * Reads r[0..4n0), writes r[n0..3n0). Iteration i reads r[i], r[n0+i],
 * r[2n0+i], r[3n0+i] and writes only r[n0+i], r[2n0+i]; no later iteration
 * reads those, so no save is needed. z2 has 2n1 words: r[3n0+i] is part of
 * it only while n0+i < 2n1. */
static __attribute__((always_inline)) inline
void scalar_combine_refined(uint64_t * __restrict__ r,
                            const uint64_t * __restrict__ zm,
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

#include "../karatsuba_specialized_gen.h"
#else
#include "../karatsuba_specialized_memset_gen.h"
#endif

#elif ABLATION_SYMMETRIC_TREE

/* Symmetric (n>>1) specialized recursion tree — compile-time unrolled.
 * Requires ABLATION_NOINIT=1 (assign-on-first-write discipline).
 */

#include "../karatsuba_specialized_symmetric_gen.h"

#else /* !ABLATION_AP2 && !ABLATION_SYMMETRIC_TREE — generic recursion */

static void karatsuba_mul_generic(uint64_t *r, const uint64_t *a, const uint64_t *b,
                                  size_t n, uint64_t *tmp_buffer)
{
#if ABLATION_WORDLEVEL
    if (n <= KARATSUBA_THRESHOLD) {
        clmul_leaf(r, a, b, n);
        return;
    }
#else
    if (n <= KARATSUBA_THRESHOLD) {
        schoolbook_mul(r, a, b, n);
        return;
    }
#endif

    /* Reference split: n>>1 */
    size_t m  = n >> 1;
    size_t n0 = m;
    size_t n1 = n - m;

    uint64_t *z0   = tmp_buffer;
    uint64_t *z2   = z0 + 2 * n;
    uint64_t *zmid = z2 + 2 * n;
    uint64_t *ta   = zmid + 2 * n;
    uint64_t *tb   = ta + n;
    uint64_t *child_buffer = tmp_buffer + 8 * n;

    karatsuba_mul_generic(z0, a, b, n0, child_buffer);
    karatsuba_mul_generic(z2, a + m, b + m, n1, child_buffer);

    for (size_t i = 0; i < n1; i++) {
        uint64_t loa = (i < n0 ? a[i] : 0);
        uint64_t lob = (i < n0 ? b[i] : 0);
        ta[i] = loa ^ a[m + i];
        tb[i] = lob ^ b[m + i];
    }
    karatsuba_mul_generic(zmid, ta, tb, n1, child_buffer);

#if ABLATION_NOINIT
    /* Direct-write recomposition (no memset) — B optimization */
    for (size_t i = 0; i < 2 * n0; i++) r[i] = z0[i];
    for (size_t i = 0; i < 2 * n1; i++) r[2 * m + i] = z2[i];
    for (size_t i = 0; i < 2 * n1; i++) {
        uint64_t z0i = (i < 2 * n0 ? z0[i] : 0);
        uint64_t z2i = (i < 2 * n1 ? z2[i] : 0);
        uint64_t mid = zmid[i] ^ z0i ^ z2i;
        r[m + i] ^= mid;
    }
#else
    /* Memset + XOR-accumulate recomposition (reference style) */
    memset(r, 0, 2 * n * sizeof(uint64_t));
    for (size_t i = 0; i < 2 * n0; i++) r[i] ^= z0[i];
    for (size_t i = 0; i < 2 * n1; i++) r[2 * m + i] ^= z2[i];
    for (size_t i = 0; i < 2 * n1; i++) {
        uint64_t z0i = (i < 2 * n0 ? z0[i] : 0);
        uint64_t z2i = (i < 2 * n1 ? z2[i] : 0);
        uint64_t mid = zmid[i] ^ z0i ^ z2i;
        r[m + i] ^= mid;
    }
#endif
}

#endif /* ABLATION_AP2 */


/* ═══════════════════════════════════════════════════════════════════════════
 * REDUCTION AND PUBLIC ENTRY POINT
 * ═══════════════════════════════════════════════════════════════════════════*/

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
    uint64_t tmp_buf[TMP_BUFFER_WORDS];

#if ABLATION_AP2 || ABLATION_SYMMETRIC_TREE
    /* Compile-time specialized tree */
    switch (VEC_N_SIZE_64) {
    case 277u: kmul_277(unreduced, a, b, tmp_buf); break;
    case 561u: kmul_561(unreduced, a, b, tmp_buf); break;
    case 901u: kmul_901(unreduced, a, b, tmp_buf); break;
    default:   __builtin_trap();
    }
#else
    /* Generic n>>1 recursion */
    karatsuba_mul_generic(unreduced, a, b, VEC_N_SIZE_64, tmp_buf);
#endif

    reduce(o, unreduced);
}
