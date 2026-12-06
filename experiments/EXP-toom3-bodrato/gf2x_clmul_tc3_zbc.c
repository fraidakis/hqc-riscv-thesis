/* experiments/EXP-toom3-bodrato/gf2x_clmul_tc3_zbc.c
 *
 * EXP-toom3-bodrato: copy of the scalar_zb champion (src/mult/karatsuba_zbc/gf2x_clmul.c) with
 * vect_mul replaced by one Toom-3 level (tc3_bodrato.h, vendor AVX2 scheme)
 * over Karatsuba trees generated for the Toom sub-product sizes:
 *   python3 scripts/gen/gen_karatsuba_specialized.py --mode zbc \
 *       --roots 91,93,94,187,189,299,301,302 [--threshold 8] --output ...
 * Everything else (leaf, helpers, reduce) is unchanged from the champion.
 */
/* src/mult/karatsuba_zbc/gf2x_clmul.c
 *
 * Official karatsuba_zbc implementation — the "scalar_zb" champion.
 *
 * Optimisations (applied in order A → C → B):
 *   - A: Word-level carry-less multiply (Zbc clmul/clmulh)
 *   - C: Compile-time specialized recursion tree (gen_karatsuba_specialized.py)
 *   - B: Assign-on-first-write policy — both tree recomposition (direct-write
 *        discipline: z0/z2 written directly to output r[], overlap-save combine,
 *        eliminating two copy loops per recursion node) and fixed-size hybrid
 *        leaf specializations (clmul_leaf_n8, clmul_leaf_n9, clmul_leaf_n14,
 *        clmul_leaf_n15) eliminating memset via assign-on-first-write; compact
 *        inner loops for I-cache efficiency on in-order cores
 *
 * The recursion tree for HQC-128 (n=277, T=16) produces only n=9 and n=8
 * leaves; HQC-192 also produces n=8/n=9; HQC-256 (n=901, T=16) produces
 * n=14 and n=15 leaves.  All sizes have dedicated specializations.
 *
 * KAT validated: 300/300 vectors across HQC-{128,192,256}.
 */

#include <stdint.h>
#include <stddef.h>
#include <riscv_bitmanip.h>
#include "parameters.h"
#include "hqc_parameters.h"

/* ── RISC-V Zbc carry-less multiply base case ─────────────────────────────
 * Computes the full 128-bit carry-less product of two 64-bit words.
 * Uses compiler intrinsics instead of inline asm — allows the compiler to
 * freely schedule, allocate registers, and optimise across call sites.
 */
static __attribute__((always_inline)) inline
void clmul64(uint64_t a, uint64_t b, uint64_t *lo, uint64_t *hi)
{
    *lo = __riscv_clmul_64(a, b);
    *hi = __riscv_clmulh_64(a, b);
}

/* ── Karatsuba threshold ──────────────────────────────────────────────────
 * Default: HQC_KARATSUBA_THRESHOLD_DEFAULT (=16), which is the V2-A1 sweep
 * winner.  Override via -DKARATSUBA_THRESHOLD=4|8|16 at compile time for
 * experimental builds (karatsuba_zbc_exp via -DHQC_KARATSUBA_THRESHOLD=N).
 */
#ifndef KARATSUBA_THRESHOLD
#define KARATSUBA_THRESHOLD HQC_KARATSUBA_THRESHOLD_DEFAULT
#endif

/* ── Temporary buffer sizing ─────────────────────────────────────────────
 * With direct-write discipline, z0 and z2 are written directly to the
 * output buffer r (not into tmp).  The tmp layout per recursion level is:
 *   zmid (2*n0 words) + ta (n0 words) + tb (n0 words) + child_buf
 * Per-level cost: ~4*n0. Summing geometric series: < 4*n total.
 */
#define TMP_BUFFER_WORDS (4u * VEC_N_SIZE_64)

/* ── Fixed-size leaf specializations (B optimization — leaf level) ────────
 * Hybrid n=8, n=9, n=14, n=15 leaves: row-0 unrolled (assign-on-first-write)
 * + compact inner loops for remaining rows (I-cache friendly).
 * Covers ALL leaf sizes produced by the T=16 recursion tree for HQC-{128,192,256}.
 * Part of the assign-on-first-write (B) policy applied at the leaf level.
 */
#include "clmul_leaf_specialized.h"

/* ── Scalar helpers: direct-write Karatsuba combine ──────────────────────
 *
 * Called by the generated karatsuba_specialized_gen.h for tree-level
 * copy/XOR operations.  Plain scalar loops — no vector instructions.
 */

/* scalar_copy_u64: dst[i] = src[i] for n_words elements. */
static __attribute__((always_inline)) inline
void scalar_copy_u64(uint64_t * __restrict__ dst,
                     const uint64_t * __restrict__ src,
                     size_t n_words)
{
    for (size_t i = 0; i < n_words; i++)
        dst[i] = src[i];
}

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

/* scalar_xor3_u64: dst[i] ^= zmid[i] ^ (z0 ? z0[i] : 0) ^ (z2 ? z2[i] : 0).
 * NULL z0 or z2 means that component is absent (treated as 0).
 */
static __attribute__((always_inline)) inline
void scalar_xor3_u64(uint64_t       * __restrict__ dst,
                     const uint64_t * __restrict__ src_zmid,
                     const uint64_t * __restrict__ src_z0,
                     const uint64_t * __restrict__ src_z2,
                     size_t n_words)
{
    if (src_z0 && src_z2) {
        for (size_t i = 0; i < n_words; i++)
            dst[i] ^= src_zmid[i] ^ src_z0[i] ^ src_z2[i];
    } else if (src_z0) {
        for (size_t i = 0; i < n_words; i++)
            dst[i] ^= src_zmid[i] ^ src_z0[i];
    } else {
        for (size_t i = 0; i < n_words; i++)
            dst[i] ^= src_zmid[i];
    }
}

/* ── Generic fixed-size leaf for sizes without a dedicated specialization ─
 * Same assign-on-first-write discipline and compact loops as clmul_leaf_n9;
 * always_inline so n is a compile-time constant at every call site.
 * Toom-3 sub-products (91..302 words) end in n = 10, 11, 12 leaves at T=16.
 */
static __attribute__((always_inline)) inline
void clmul_leaf(uint64_t * __restrict__ r,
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
        r[i + n]      = hi;   /* first write to r[i+n] */
    }
}

/* TC3_THRESHOLD=8 selects the T=8 trees (one more Karatsuba level).
 * TC3_CONTROL=1 is the control: no Toom level, the champion's 277/561/901
 * trees regenerated at T=8 with the same generic leaf. It separates the
 * Toom-3 gain from the leaf-size gain. */
#if defined(TC3_CONTROL) && TC3_CONTROL
#include "karatsuba_ctl_zbc_t8_gen.h"
#elif defined(TC3_THRESHOLD) && TC3_THRESHOLD == 8
#include "karatsuba_tc3_zbc_t8_gen.h"
#else
#include "karatsuba_tc3_zbc_gen.h"
#endif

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
#if !(defined(TC3_CONTROL) && TC3_CONTROL)
#include "tc3_bodrato.h"
#endif

/* ── Modular reduction mod (x^PARAM_N - 1) ──────────────────────────────*/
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

/* ── Public entry point: one Toom-3 level, then Karatsuba trees ─────────*/
void vect_mul(uint64_t *o, const uint64_t *a, const uint64_t *b)
{
    uint64_t unreduced[2 * VEC_N_SIZE_64];

#if defined(TC3_CONTROL) && TC3_CONTROL
    uint64_t tmp_buf[TMP_BUFFER_WORDS];
#if SECURITY_LEVEL == 128
    kmul_277(unreduced, a, b, tmp_buf);
#elif SECURITY_LEVEL == 192
    kmul_561(unreduced, a, b, tmp_buf);
#else
    kmul_901(unreduced, a, b, tmp_buf);
#endif
#else
    _Static_assert(TC3_N == VEC_N_SIZE_64, "TC3 split does not match VEC_N_SIZE_64");
    tc3_mul(unreduced, a, b);
#endif
    reduce(o, unreduced);
}
