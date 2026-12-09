/* experiments/EXP-rvv-t2-opt/gf2x_rvv_t2opt.c
 *
 * Tier 2 (vector_rvv: base V + scalar Zbc) polymul, standalone TU with every
 * step switchable by -D. With the defaults it is T2LRv of EXP-zbc-regleaf:
 * Comba leaves, refined scalar recombine at nodes n <= 29, refined RVV (m2)
 * recombine above, scalar ta/tb prep at n <= 29 and rvv_xor_u64 (m4) above,
 * scalar reduce.
 *
 *   KT=16|8           Karatsuba threshold (leaf size <= KT)
 *   TC3=0|1|2         Toom-3 (Bodrato) top level: 0 off, 1 scalar passes
 *                     (EXP-toom3-bodrato/tc3_bodrato.h), 2 RVV passes
 *                     (tc3_bodrato_rvv.h)
 *   T2HYB=29          nodes with N <= T2HYB use scalar prep / combine, above RVV
 *   T2CLM=m2          LMUL of the RVV refined combine (and z-pass)
 *   T2PLM=m4          LMUL of the RVV ta/tb prep
 *   T2PREPF=0|1       1: ta and tb in one fused RVV loop
 *   T2RED=0|1         reduce mod X^n - 1: 0 scalar, 1 RVV
 *   T2TLM=m2          LMUL of the Toom-3 RVV passes (TC3=2)
 *   T2VPIPE=0|1       1: software-pipelined RVV combine / Toom passes (next
 *                     chunk's loads issued before this chunk's stores)
 *   TC3=3             RVV Toom-3, branch-free fused passes (tc3_bodrato_rvv.h)
 *   TC3=4             RVV Toom-3, one vector pass + one scalar loop, smaller footprint
 *   LEAF_MIX=1        leaves out of line, sched1 off only for n <= 9
 *   LEAVES_MP=17|21|24|26  Comba leaves generated with MAX_PINNED=<n> (row-block
 *                     sweep; default header is MAX_PINNED=19)
 *   ACCMID=0|1        bottom nodes: z-only refined pass, then the zmid leaf
 *                     accumulates straight into r (no zmid buffer)
 *   LEAF_NOINLINE=1   leaves out of line;  LEAF_NOSCHED=1 sched1 off in them
 *
 *   T2BEST=1          the per-level winner of the K3 sessions (sets the above):
 *                     L128/192  Toom-3 (TC3=4) on Karatsuba T=16 subtrees
 *                     L256      Karatsuba T=16, RVV combine/prep at every node
 *                     all       LEAF_MIX, T2VPIPE, T2RED
 *
 * Control flow and addresses depend only on public sizes.
 */
#include <stddef.h>
#include <stdint.h>
#include <riscv_vector.h>
#include <riscv_bitmanip.h>
#include "parameters.h"
#include "hqc_parameters.h"

#if defined(T2BEST) && T2BEST
#define LEAF_MIX 1
#define T2VPIPE 1
#define T2RED 1
#if SECURITY_LEVEL == 256
#define TC3 0
#define T2HYB 0
#else
#define TC3 4
#endif
#endif

#ifndef KT
#define KT 16
#endif
#ifndef TC3
#define TC3 0
#endif
#ifndef T2HYB
#define T2HYB 29
#endif
#ifndef T2CLM
#define T2CLM m2
#endif
#ifndef T2PLM
#define T2PLM m4
#endif
#ifndef T2PREPF
#define T2PREPF 0
#endif
#ifndef T2RED
#define T2RED 0
#endif
#ifndef T2TLM
#define T2TLM m2
#endif
#ifndef ACCMID
#define ACCMID 0
#endif
#ifndef T2VPIPE
#define T2VPIPE 0
#endif

/* ── RVV intrinsic name builders (LMUL as a token) ───────────────────────── */
#define T2_CAT_(a, b) a##b
#define T2_CAT(a, b) T2_CAT_(a, b)
#define VSETVL(m)  T2_CAT(__riscv_vsetvl_e64, m)
#define VTYPE(m)   T2_CAT(T2_CAT(vuint64, m), _t)
#define VLE(m)     T2_CAT(__riscv_vle64_v_u64, m)
#define VSE(m)     T2_CAT(__riscv_vse64_v_u64, m)
#define VXOR(m)    T2_CAT(__riscv_vxor_vv_u64, m)
#define VSRL(m)    T2_CAT(__riscv_vsrl_vx_u64, m)
#define VSLL(m)    T2_CAT(__riscv_vsll_vx_u64, m)

/* ── Leaves ─────────────────────────────────────────────────────────────── */
#if defined(LEAF_NOINLINE) && LEAF_NOINLINE && defined(LEAF_NOSCHED) && LEAF_NOSCHED
#define LEAF_ATTR __attribute__((noinline, optimize("no-schedule-insns")))
#elif defined(LEAF_NOINLINE) && LEAF_NOINLINE
#define LEAF_ATTR __attribute__((noinline))
#else
#define LEAF_ATTR __attribute__((always_inline)) inline
#endif
#define COLUMN_BARRIER(...) __asm__ volatile("" : __VA_ARGS__)
#define CLMUL(x, y)  __riscv_clmul_64((x), (y))
#define CLMULH(x, y) __riscv_clmulh_64((x), (y))

#undef REGLEAF
#define REGLEAF 1
#if defined(LEAF_MIX) && LEAF_MIX
/* Per-size leaf attributes (t2probe, K3): GCC sched1 off helps n <= 9
 * (99 vs 106 cycles at n=8) but hurts n >= 10 (313 vs 184 at n=11). */
#define LEAF_ATTR_SMALL __attribute__((noinline, optimize("no-schedule-insns")))
#define LEAF_ATTR_BIG   __attribute__((noinline))
#include "t2opt_leaves_mix_gen.h"
#elif defined(LEAVES_MP) && LEAVES_MP == 17
#include "leaves_mp17.h"
#elif defined(LEAVES_MP) && LEAVES_MP == 21
#include "leaves_mp21.h"
#elif defined(LEAVES_MP) && LEAVES_MP == 24
#include "leaves_mp24.h"
#elif defined(LEAVES_MP) && LEAVES_MP == 26
#include "leaves_mp26.h"
#else
#include "../EXP-zbc-regleaf/regleaf_leaves_gen.h"
#endif
#if ACCMID
#include "t2opt_acc_leaves_gen.h"
#endif

/* ── ta/tb preparation ──────────────────────────────────────────────────── */
static __attribute__((always_inline)) inline
void prep_s(uint64_t * __restrict__ ta, uint64_t * __restrict__ tb,
            const uint64_t * __restrict__ a, const uint64_t * __restrict__ b,
            size_t n0, size_t n1)
{
    for (size_t i = 0; i < n1; i++) {
        ta[i] = a[i] ^ a[n0 + i];
        tb[i] = b[i] ^ b[n0 + i];
    }
    if (n0 > n1) {
        ta[n1] = a[n1];
        tb[n1] = b[n1];
    }
}

static __attribute__((always_inline)) inline
void rvv_xor_u64(uint64_t * __restrict__ dst, const uint64_t * __restrict__ s1,
                 const uint64_t * __restrict__ s2, size_t n)
{
    for (size_t i = 0; i < n;) {
        size_t vl = VSETVL(T2PLM)(n - i);
        VSE(T2PLM)(dst + i, VXOR(T2PLM)(VLE(T2PLM)(s1 + i, vl), VLE(T2PLM)(s2 + i, vl), vl), vl);
        i += vl;
    }
}

static __attribute__((always_inline)) inline
void prep_v(uint64_t * __restrict__ ta, uint64_t * __restrict__ tb,
            const uint64_t * __restrict__ a, const uint64_t * __restrict__ b,
            size_t n0, size_t n1)
{
#if T2PREPF
    for (size_t i = 0; i < n1;) {
        size_t vl = VSETVL(T2PLM)(n1 - i);
        VTYPE(T2PLM) al = VLE(T2PLM)(a + i, vl), ah = VLE(T2PLM)(a + n0 + i, vl);
        VTYPE(T2PLM) bl = VLE(T2PLM)(b + i, vl), bh = VLE(T2PLM)(b + n0 + i, vl);
        VSE(T2PLM)(ta + i, VXOR(T2PLM)(al, ah, vl), vl);
        VSE(T2PLM)(tb + i, VXOR(T2PLM)(bl, bh, vl), vl);
        i += vl;
    }
#else
    rvv_xor_u64(ta, a, a + n0, n1);
    rvv_xor_u64(tb, b, b + n0, n1);
#endif
    if (n0 > n1) {
        ta[n1] = a[n1];
        tb[n1] = b[n1];
    }
}

/* ── Refined recombine (one pass, in place, no overlap save) ─────────────
 *   t = r[n0+i] ^ r[2n0+i];  r[n0+i] = t ^ r[i] ^ zm[i];
 *   r[2n0+i] = t ^ r[3n0+i] ^ zm[n0+i]   (r[3n0+i] only while i < 2n1-n0)
 * zm == NULL: z-only pass (ACCMID; zmid is accumulated by the leaf after). */
static __attribute__((always_inline)) inline
void comb_s(uint64_t * __restrict__ r, const uint64_t * __restrict__ zm,
            size_t n0, size_t n1)
{
    const size_t m = 2 * n1 - n0;
    uint64_t *r1 = r + n0, *r2 = r + 2 * n0;
    const uint64_t *r3 = r + 3 * n0;
    for (size_t i = 0; i < m; i++) {
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i], y = t ^ r3[i];
        if (zm) { x ^= zm[i]; y ^= zm[n0 + i]; }
        r1[i] = x;
        r2[i] = y;
    }
    for (size_t i = m; i < n0; i++) {
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i], y = t;
        if (zm) { x ^= zm[i]; y ^= zm[n0 + i]; }
        r1[i] = x;
        r2[i] = y;
    }
}

static __attribute__((always_inline)) inline
void comb_v(uint64_t *r, const uint64_t *zm, size_t n0, size_t n1)
{
    const size_t m = 2 * n1 - n0;
    uint64_t *r1 = r + n0, *r2 = r + 2 * n0;
    const uint64_t *r3 = r + 3 * n0;
#define COMB_V_LOAD(i, vl, X, Y)                                                \
    do {                                                                        \
        VTYPE(T2CLM) t_ = VXOR(T2CLM)(VLE(T2CLM)(r1 + (i), vl),                 \
                                      VLE(T2CLM)(r2 + (i), vl), vl);            \
        X = VXOR(T2CLM)(t_, VLE(T2CLM)(r + (i), vl), vl);                       \
        Y = VXOR(T2CLM)(t_, VLE(T2CLM)(r3 + (i), vl), vl);                      \
        if (zm) {                                                               \
            X = VXOR(T2CLM)(X, VLE(T2CLM)(zm + (i), vl), vl);                   \
            Y = VXOR(T2CLM)(Y, VLE(T2CLM)(zm + n0 + (i), vl), vl);              \
        }                                                                       \
    } while (0)
    size_t i = 0;
#if T2VPIPE
    /* Chunk j+1's loads precede chunk j's stores. Safe: no chunk reads a word
     * another chunk writes (r1/r2 chunks are disjoint; r3 starts past r2). */
    if (m) {
        size_t vl = VSETVL(T2CLM)(m);
        VTYPE(T2CLM) x, y;
        COMB_V_LOAD(0, vl, x, y);
        for (;;) {
            size_t ni = i + vl;
            if (ni >= m) {
                VSE(T2CLM)(r1 + i, x, vl);
                VSE(T2CLM)(r2 + i, y, vl);
                break;
            }
            size_t nvl = VSETVL(T2CLM)(m - ni);
            VTYPE(T2CLM) x2, y2;
            COMB_V_LOAD(ni, nvl, x2, y2);
            VSE(T2CLM)(r1 + i, x, vl);
            VSE(T2CLM)(r2 + i, y, vl);
            x = x2; y = y2; i = ni; vl = nvl;
        }
        i = m;
    }
#else
    while (i < m) {
        size_t vl = VSETVL(T2CLM)(m - i);
        VTYPE(T2CLM) x, y;
        COMB_V_LOAD(i, vl, x, y);
        VSE(T2CLM)(r1 + i, x, vl);
        VSE(T2CLM)(r2 + i, y, vl);
        i += vl;
    }
#endif
#undef COMB_V_LOAD
    for (; i < n0; i++) {          /* odd tail (<= 2 words): z2 high absent */
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i], y = t;
        if (zm) { x ^= zm[i]; y ^= zm[n0 + i]; }
        r1[i] = x;
        r2[i] = y;
    }
}

#define KPREP(N, ta, tb, a, b, n0, n1) \
    do { if ((N) <= T2HYB) prep_s((ta), (tb), (a), (b), (n0), (n1)); \
         else              prep_v((ta), (tb), (a), (b), (n0), (n1)); } while (0)
#define KCOMB(N, r, zm, n0, n1) \
    do { if ((N) <= T2HYB) comb_s((r), (zm), (n0), (n1)); \
         else              comb_v((r), (zm), (n0), (n1)); } while (0)
#define KZPASS(N, r, n0, n1) \
    do { if ((N) <= T2HYB) comb_s((r), (const uint64_t *)0, (n0), (n1)); \
         else              comb_v((r), (const uint64_t *)0, (n0), (n1)); } while (0)

/* ── Tree ──────────────────────────────────────────────────────────────── */
#if TC3 && KT == 8
#include "t2tree_tc3_t8_gen.h"
#elif TC3
#include "t2tree_tc3_t16_gen.h"
#elif KT == 8
#include "t2tree_t8_gen.h"
#else
#include "t2tree_t16_gen.h"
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
#if TC3 >= 2
#include "tc3_bodrato_rvv.h"
#else
#include "../EXP-toom3-bodrato/tc3_bodrato.h"
#endif
#endif

/* ── Reduction mod X^n - 1 ────────────────────────────────────────────── */
static void reduce(uint64_t * __restrict__ o, const uint64_t * __restrict__ a)
{
    const unsigned shift = (unsigned)HQC_PARAM_N_MOD_64;
    _Static_assert(HQC_PARAM_N_MOD_64 != 0, "reduce assumes n mod 64 != 0");
#if T2RED
    const size_t n = VEC_N_SIZE_64;
    for (size_t i = 0; i < n;) {
        size_t vl = VSETVL(m4)(n - i);
        VTYPE(m4) x = VLE(m4)(a + i, vl);
        VTYPE(m4) y = VLE(m4)(a + i + n - 1, vl);
        VTYPE(m4) z = VLE(m4)(a + i + n, vl);
        x = VXOR(m4)(x, VSRL(m4)(y, shift, vl), vl);
        x = VXOR(m4)(x, VSLL(m4)(z, 64 - shift, vl), vl);
        VSE(m4)(o + i, x, vl);
        i += vl;
    }
#else
    for (size_t i = 0; i < VEC_N_SIZE_64; i++) {
        uint64_t r = a[i + VEC_N_SIZE_64 - 1] >> shift;
        uint64_t carry = a[i + VEC_N_SIZE_64] << (64 - shift);
        o[i] = a[i] ^ r ^ carry;
    }
#endif
    o[VEC_N_SIZE_64 - 1] &= HQC_PARAM_LAST_WORD_MASK_64;
}

#define TMP_BUFFER_WORDS (4u * VEC_N_SIZE_64)

void vect_mul(uint64_t *o, const uint64_t *a, const uint64_t *b)
{
#if TC3
    /* +8: TC3=3 zero-pads Pinf up to r[4k + 2m) (2m - 2l <= 6 words) */
    uint64_t unreduced[2 * VEC_N_SIZE_64 + 8] __attribute__((aligned(32)));
    _Static_assert(4u * TC3_K + 2u * TC3_M <= 2u * VEC_N_SIZE_64 + 8u, "TC3 pad");
#else
    uint64_t unreduced[2 * VEC_N_SIZE_64] __attribute__((aligned(32)));
#endif
#if TC3
    _Static_assert(TC3_N == VEC_N_SIZE_64, "TC3 split does not match VEC_N_SIZE_64");
    tc3_mul(unreduced, a, b);
#else
    uint64_t tmp_buf[TMP_BUFFER_WORDS] __attribute__((aligned(32)));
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
