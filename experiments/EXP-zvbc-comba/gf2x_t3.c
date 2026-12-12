/* experiments/EXP-zvbc-comba/gf2x_t3.c
 *
 * Tier 3 (vector_zvk) polymul with the Tier 1/2 upgrades (experiment, not linked
 * into the default build). The tree is the shipped Tier 2 tree (gen_t3.py over
 * gen_karatsuba_specialized.py --mode rvv): z0/z2 written straight into the
 * output, the refined one-pass combine (scalar_combine_refined at n <= 29,
 * rvv_combine_refined above, no overlap save), scalar ta/tb prep at n <= 29 and
 * rvv_xor_u64 above, aligned buffers, GCC sched1 off for the TU. Only the leaves
 * differ, chosen by T3_MODE:
 *
 *   1  T3_R   the shipped Zvbc leaf (src/mult/karatsuba_zvbc/gf2x_vclmul.c),
 *             4x-unrolled rows with a vector load/xor/store of r per row strip
 *   2  T3_CR  EXP-zvbc-leaf-regacc mode C: hi(a_i b) and lo(a_(i+1) b) land at
 *             the same offset, so they are XORed in registers: n+1 RMWs of r
 *             instead of 2n (falls back to mode 1 when VLMAX(m4) < n)
 *   3  T3_FC  fused bottom nodes (EXP-zvbc-fused-node with Comba): z2 on Zvbc,
 *             accumulating in registers (no memory RMW chain), interleaved with
 *             z0 and zmid as product-scanning (Comba) columns
 *             (fused_comba_gen.h). The leaf shapes are fixed for FUSED_VLEN
 *             (default 256); vect_mul traps on another VLEN.
 *
 * T3_SCHED (default 1): 1 turns GCC's pre-RA scheduler off for the TU, as the
 * Tier 1/2 polymul files do. Mode 3 needs it: with sched1 on, GCC clusters the
 * vector rows and undoes the interleaving (EXP-zvbc-fused-node). 0 = GCC default.
 * Clang ignores it.
 *
 * Constant time: control flow, addresses, slide amounts and LMUL depend only on
 * the public sizes and VLEN.
 */

#ifndef T3_MODE
#define T3_MODE 3
#endif
#ifndef T3_SCHED
#define T3_SCHED 1
#endif
/* T3_NOREASSOC (default on in mode 3): GCC's tree reassociation turns each Comba
 * column's two XOR chains into one tree that computes all products first; with
 * the fused node's register pressure (18 pinned operands + the node's pointers
 * + the vector rows' scalars) the products then spill (kmul_17: 271 stack
 * loads/stores vs 20 without it, GCC 15.2). */
#ifndef T3_NOREASSOC
#define T3_NOREASSOC (T3_MODE == 3)
#endif
#if T3_SCHED && defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("no-schedule-insns")   /* must precede all code */
#endif
#if T3_NOREASSOC && defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("no-tree-reassoc")     /* keep the Comba column chains linear */
#endif

#include <stdint.h>
#include <stddef.h>
#include <riscv_vector.h>
#include <riscv_bitmanip.h>
#include "parameters.h"
#include "hqc_parameters.h"

#ifndef HQC_POLYMUL_ZVBC
#error "gf2x_t3.c must be compiled with -DHQC_POLYMUL_ZVBC=1"
#endif

/* z0/z2 go straight into r: tmp per level = zmid (2n0) + ta (n0) + tb (n0) +
 * child, below 4n in total (as karatsuba_rvv). */
#define TMP_BUFFER_WORDS (4u * VEC_N_SIZE_64)

#include "../../src/mult/karatsuba_zbc/karatsuba_combine_refined.h"

/* ── RVV helpers, nodes n > 29 (copied from karatsuba_rvv/gf2x_clmul.c) ── */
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

#if T3_MODE == 1 || T3_MODE == 2
/* ── The shipped Zvbc leaf (verbatim from src/mult/karatsuba_zvbc/gf2x_vclmul.c,
 *    renamed; mode 1, and mode 2's fallback for VLMAX(m4) < n) ──────────── */
/* ── Vectorised leaf multiply: r = a × b (unreduced, 2n words) ──────────
 *
 * Iter 1 (Advanced): Outer-loop register blocking (4x unroll).
 * Process 4 outer iterations at a time: load a[i..i+3] into scalar
 * registers, then for each j-block splat all four scalars and issue 4×2
 * vclmul/vclmulh pairs against the same b[j..j+vl-1] vector.  This
 * saturates the dual-issue pipeline and hides memory-access latency by
 * keeping 8 vector multiply results in flight simultaneously.
 *
 * Scalar tail: processes the remaining (n % 4) outer iterations one at
 * a time using the original single-strip loop.
 *
 * Correctness: same as the non-unrolled version — each contribution
 * lo(a[i],b[j]) → r[i+j], hi(a[i],b[j]) → r[i+j+1] is XOR-accumulated
 * independently; the unrolled strips are independent.
 */
static void vclmul_leaf_mem(uint64_t * __restrict__ r,
                            const uint64_t * __restrict__ a,
                            const uint64_t * __restrict__ b,
                            size_t n)
{
    /* ── C-3a: Assign-First-Write ──────────────────────────────────────
     * Lower half r[0..n-1]: initialised by direct assign in the peeled
     *   i=0 lo strip below.  No pre-zeroing needed.
     * Upper half r[n..2n-1]: first-write always arrives from a hi strip
     *   (XOR-accumulate).  Pre-zero with one RVV vse64.v instead of the
     *   full scalar memset byte-loop (saves ~2n scalar instructions).
     */
    {
        size_t rem = n;
        uint64_t *dst = r + n;
        while (rem > 0) {
            size_t vlz = __riscv_vsetvl_e64m4(rem);
            __riscv_vse64_v_u64m4(dst, __riscv_vmv_v_x_u64m4(0, vlz), vlz);
            dst += vlz;
            rem -= vlz;
        }
    }

    /* ── i=0 peeled: lo uses direct store (r[0..n-1] uninitialised) ───
     * Strips run top-down, so when a strip XORs its hi into r[j+vl] that
     * word already holds the next strip's lo (or is the pre-zeroed r[n]).
     * Bottom-up order would let the next strip's lo assign overwrite it
     * whenever the row needs more than one strip (vl < n, e.g. VLEN=128).
     */
    {
        uint64_t a0 = a[0];
        size_t end = n;
        while (end > 0) {
            size_t vl = __riscv_vsetvl_e64m4(end);
            size_t j  = end - vl;
            vuint64m4_t vb   = __riscv_vle64_v_u64m4(b + j, vl);
            /* .vx: scalar a0 multiplied directly, no vmv.v.x broadcast */
            vuint64m4_t vlo0 = __riscv_vclmul_vx_u64m4(vb, a0, vl);
            vuint64m4_t vhi0 = __riscv_vclmulh_vx_u64m4(vb, a0, vl);
            /* lo: ASSIGN — r[j..j+vl-1] have not been written yet */
            __riscv_vse64_v_u64m4(r + j, vlo0, vl);
            /* hi: load-XOR-store — r[j+1..j+vl-1] hold this strip's lo,
             * r[j+vl] holds the next strip's lo or the pre-zeroed r[n] */
            vuint64m4_t vr = __riscv_vle64_v_u64m4(r + j + 1, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vhi0, vl);
            __riscv_vse64_v_u64m4(r + j + 1, vr, vl);
            end = j;
        }
    }

    size_t i = 1;  /* i=0 already handled above */

    /* ── 4x unrolled outer loop ─────────────────────────────────────── */
    for (; i + 3 < n; i += 4) {
        uint64_t a0 = a[i];
        uint64_t a1 = a[i + 1];
        uint64_t a2 = a[i + 2];
        uint64_t a3 = a[i + 3];

        size_t j = 0;
        while (j < n) {
            size_t vl = __riscv_vsetvl_e64m4(n - j);

            vuint64m4_t vb = __riscv_vle64_v_u64m4(b + j, vl);

            /* Strip 0: a[i] — .vx folds the scalar broadcast */
            vuint64m4_t vlo0 = __riscv_vclmul_vx_u64m4(vb, a0, vl);
            vuint64m4_t vhi0 = __riscv_vclmulh_vx_u64m4(vb, a0, vl);

            /* Strip 1: a[i+1] */
            vuint64m4_t vlo1 = __riscv_vclmul_vx_u64m4(vb, a1, vl);
            vuint64m4_t vhi1 = __riscv_vclmulh_vx_u64m4(vb, a1, vl);

            /* Strip 2: a[i+2] */
            vuint64m4_t vlo2 = __riscv_vclmul_vx_u64m4(vb, a2, vl);
            vuint64m4_t vhi2 = __riscv_vclmulh_vx_u64m4(vb, a2, vl);

            /* Strip 3: a[i+3] */
            vuint64m4_t vlo3 = __riscv_vclmul_vx_u64m4(vb, a3, vl);
            vuint64m4_t vhi3 = __riscv_vclmulh_vx_u64m4(vb, a3, vl);

            /* Accumulate strip 0 */
            vuint64m4_t vr;
            vr = __riscv_vle64_v_u64m4(r + (i + 0) + j, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vlo0, vl);
            __riscv_vse64_v_u64m4(r + (i + 0) + j, vr, vl);
            vr = __riscv_vle64_v_u64m4(r + (i + 0) + j + 1, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vhi0, vl);
            __riscv_vse64_v_u64m4(r + (i + 0) + j + 1, vr, vl);

            /* Accumulate strip 1 */
            vr = __riscv_vle64_v_u64m4(r + (i + 1) + j, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vlo1, vl);
            __riscv_vse64_v_u64m4(r + (i + 1) + j, vr, vl);
            vr = __riscv_vle64_v_u64m4(r + (i + 1) + j + 1, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vhi1, vl);
            __riscv_vse64_v_u64m4(r + (i + 1) + j + 1, vr, vl);

            /* Accumulate strip 2 */
            vr = __riscv_vle64_v_u64m4(r + (i + 2) + j, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vlo2, vl);
            __riscv_vse64_v_u64m4(r + (i + 2) + j, vr, vl);
            vr = __riscv_vle64_v_u64m4(r + (i + 2) + j + 1, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vhi2, vl);
            __riscv_vse64_v_u64m4(r + (i + 2) + j + 1, vr, vl);

            /* Accumulate strip 3 */
            vr = __riscv_vle64_v_u64m4(r + (i + 3) + j, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vlo3, vl);
            __riscv_vse64_v_u64m4(r + (i + 3) + j, vr, vl);
            vr = __riscv_vle64_v_u64m4(r + (i + 3) + j + 1, vl);
            vr = __riscv_vxor_vv_u64m4(vr, vhi3, vl);
            __riscv_vse64_v_u64m4(r + (i + 3) + j + 1, vr, vl);

            j += vl;
        }
    }

    /* ── Scalar tail: remaining 0..3 outer iterations ───────────────── */
    for (; i < n; i++) {
        uint64_t ai = a[i];
        size_t j = 0;
        while (j < n) {
            size_t vl = __riscv_vsetvl_e64m4(n - j);

            vuint64m4_t vb  = __riscv_vle64_v_u64m4(b + j, vl);

            vuint64m4_t vlo = __riscv_vclmul_vx_u64m4(vb, ai, vl);
            vuint64m4_t vhi = __riscv_vclmulh_vx_u64m4(vb, ai, vl);

            vuint64m4_t vr0 = __riscv_vle64_v_u64m4(r + i + j, vl);
            vr0 = __riscv_vxor_vv_u64m4(vr0, vlo, vl);
            __riscv_vse64_v_u64m4(r + i + j, vr0, vl);

            vuint64m4_t vr1 = __riscv_vle64_v_u64m4(r + i + j + 1, vl);
            vr1 = __riscv_vxor_vv_u64m4(vr1, vhi, vl);
            __riscv_vse64_v_u64m4(r + i + j + 1, vr1, vl);

            j += vl;
        }
    }
}
#endif /* T3_MODE 1 || 2 */

#if T3_MODE == 1
static inline void t3_leaf(uint64_t * __restrict__ r, const uint64_t * __restrict__ a,
                           const uint64_t * __restrict__ b, size_t n)
{
    vclmul_leaf_mem(r, a, b, n);
}
#elif T3_MODE == 2
/* ── Mode C leaf (EXP-zvbc-leaf-regacc, REGACC_MODE 3) ─────────────────── */
static void t3_leaf(uint64_t * __restrict__ r, const uint64_t * __restrict__ a,
                    const uint64_t * __restrict__ b, size_t n)
{
    if (__riscv_vsetvlmax_e64m4() < n) {   /* public: VLEN vs leaf size */
        vclmul_leaf_mem(r, a, b, n);
        return;
    }
    vuint64m4_t vb = __riscv_vle64_v_u64m4(b, n);
    /* r[n..2n-1] first receive XOR-accumulates: pre-zero. */
    __riscv_vse64_v_u64m4(r + n, __riscv_vmv_v_x_u64m4(0, n), n);
    /* row 0: lo assigned directly (r[0..n-1] uninitialised). */
    __riscv_vse64_v_u64m4(r, __riscv_vclmul_vx_u64m4(vb, a[0], n), n);
    vuint64m4_t hi = __riscv_vclmulh_vx_u64m4(vb, a[0], n);
    for (size_t i = 1; i < n; i++) {
        uint64_t ai    = a[i];
        vuint64m4_t lo = __riscv_vclmul_vx_u64m4(vb, ai, n);
        vuint64m4_t t  = __riscv_vxor_vv_u64m4(lo, hi, n);
        hi             = __riscv_vclmulh_vx_u64m4(vb, ai, n);
        vuint64m4_t vr = __riscv_vle64_v_u64m4(r + i, n);
        __riscv_vse64_v_u64m4(r + i, __riscv_vxor_vv_u64m4(vr, t, n), n);
    }
    vuint64m4_t vr = __riscv_vle64_v_u64m4(r + n, n);
    __riscv_vse64_v_u64m4(r + n, __riscv_vxor_vv_u64m4(vr, hi, n), n);
}
#endif

#if T3_MODE == 1 || T3_MODE == 2
#include "tree_t3_gen.h"

#elif T3_MODE == 3
/* ── Fused bottom nodes: Zvbc z2 + Comba z0/zmid (EXP-zvbc-fused-node) ─── */
#ifndef FUSED_VLEN
#define FUSED_VLEN 256
#endif
/* L8 holds 8 x e64, L16 holds 16 x e64 */
#if FUSED_VLEN == 256
#define L8 m2
#define L16 m4
#elif FUSED_VLEN == 128
#define L8 m4
#define L16 m8
#elif FUSED_VLEN == 512
#define L8 m1
#define L16 m2
#else
#error "FUSED_VLEN must be 128, 256 or 512"
#endif
#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
#define CAT3(a, b, c) CAT(CAT(a, b), c)
#define V8T CAT3(vuint64, L8, _t)
#define V16T CAT3(vuint64, L16, _t)
#define V8(op) CAT(CAT(__riscv_, op), CAT(_u64, L8))
#define V16(op) CAT(CAT(__riscv_, op), CAT(_u64, L16))

/* Comba column primitives, as clmul_leaf_comba_gen.h. The barrier emits no
 * instruction; it keeps each column's products from being hoisted above it. */
#define COMBA_CLMUL(x, y)  __riscv_clmul_64((x), (y))
#define COMBA_CLMULH(x, y) __riscv_clmulh_64((x), (y))
#define COMBA_COLUMN_BARRIER(...) __asm__ volatile("" : __VA_ARGS__)
#define FUSED_ENTRY_BARRIER() __asm__ volatile("" ::: "memory")

/* Zvbc register-accumulating leaf, 8 lanes (n=8; core of n=9). Verbatim from
 * EXP-zvbc-fused-node/gf2x_fused.c. Row i: t = lo(a_i*b) ^ hi(a_(i-1)*b)
 * belongs at words i..i+7: accL (0..7) ^= slideup(t, i),
 * accH (8..15) ^= slidedown(t, 8-i). */
#define VR_INIT(B)                                                                   \
    const size_t vl8 = 8;                                                            \
    V8T vz = V8(vmv_v_x)(0, vl8);                                                    \
    V8T vb = V8(vle64_v)((B), vl8);                                                  \
    V8T accL, accH = vz, vhi;
#define VR_ROW0(A)                                                                   \
    accL = V8(vclmul_vx)(vb, (A)[0], vl8);                                           \
    vhi = V8(vclmulh_vx)(vb, (A)[0], vl8);
#define VR_ROW(A, I)                                                                 \
    do {                                                                             \
        uint64_t ai_ = (A)[I];                                                       \
        V8T t_ = V8(vxor_vv)(V8(vclmul_vx)(vb, ai_, vl8), vhi, vl8);                 \
        vhi = V8(vclmulh_vx)(vb, ai_, vl8);                                          \
        accL = V8(vxor_vv)(accL, V8(vslideup_vx)(vz, t_, (I), vl8), vl8);            \
        accH = V8(vxor_vv)(accH, V8(vslidedown_vx)(t_, 8 - (I), vl8), vl8);          \
    } while (0)
#define VR_FINI8(R)                                                                  \
    do {                                                                             \
        accH = V8(vxor_vv)(accH, vhi, vl8);                                          \
        V8(vse64_v)((R), accL, vl8);                                                 \
        V8(vse64_v)((R) + 8, accH, vl8);                                             \
    } while (0)
/* n=9 tail: X^8 (a8*B + b8*A) + X^16 a8*b8 with A=a[0..7], B=b[0..7] */
#define VR_FINI9(R, A, B)                                                            \
    do {                                                                             \
        uint64_t a8_ = (A)[8], b8_ = (B)[8];                                         \
        V8T va_ = V8(vle64_v)((A), vl8);                                             \
        V8T clo_ = V8(vxor_vv)(V8(vclmul_vx)(vb, a8_, vl8), V8(vclmul_vx)(va_, b8_, vl8), vl8);   \
        V8T chi_ = V8(vxor_vv)(V8(vclmulh_vx)(vb, a8_, vl8), V8(vclmulh_vx)(va_, b8_, vl8), vl8); \
        accH = V8(vxor_vv)(accH, vhi, vl8);                                          \
        accH = V8(vxor_vv)(accH, clo_, vl8);                                         \
        accH = V8(vxor_vv)(accH, V8(vslideup_vx)(vz, chi_, 1, vl8), vl8);            \
        uint64_t w16_ = __riscv_clmulh_64((B)[7], a8_) ^ __riscv_clmulh_64((A)[7], b8_) ^ \
                        __riscv_clmul_64(a8_, b8_);                                  \
        uint64_t w17_ = __riscv_clmulh_64(a8_, b8_);                                 \
        V8(vse64_v)((R), accL, vl8);                                                 \
        V8(vse64_v)((R) + 8, accH, vl8);                                             \
        (R)[16] = w16_;                                                              \
        (R)[17] = w17_;                                                              \
    } while (0)

/* Zvbc register-accumulating leaf, 16 lanes (HQC-256 n=14). b is loaded with
 * vl=N into a zeroed group (tail undisturbed), so lanes >= N of every product
 * are zero and all ops run at vl=16. Verbatim from gf2x_fused.c. */
#define VG_INIT(B, N)                                                                \
    const size_t vl16 = 16;                                                          \
    V16T gz = V16(vmv_v_x)(0, vl16);                                                 \
    V16T gb = CAT(V16(vle64_v), _tu)(gz, (B), (N));                                  \
    V16T gL, gH = gz, ghi;
#define VG_ROW0(A)                                                                   \
    gL = V16(vclmul_vx)(gb, (A)[0], vl16);                                           \
    ghi = V16(vclmulh_vx)(gb, (A)[0], vl16);
#define VG_ROW(A, I)                                                                 \
    do {                                                                             \
        uint64_t ai_ = (A)[I];                                                       \
        V16T t_ = V16(vxor_vv)(V16(vclmul_vx)(gb, ai_, vl16), ghi, vl16);            \
        ghi = V16(vclmulh_vx)(gb, ai_, vl16);                                        \
        gL = V16(vxor_vv)(gL, V16(vslideup_vx)(gz, t_, (I), vl16), vl16);            \
        gH = V16(vxor_vv)(gH, V16(vslidedown_vx)(t_, 16 - (I), vl16), vl16);         \
    } while (0)
#define VG_FINI(R, N)                                                                \
    do {                                                                             \
        gL = V16(vxor_vv)(gL, V16(vslideup_vx)(gz, ghi, (N), vl16), vl16);           \
        gH = V16(vxor_vv)(gH, V16(vslidedown_vx)(ghi, 16 - (N), vl16), vl16);        \
        V16(vse64_v)((R), gL, vl16);                                                 \
        V16(vse64_v)((R) + 16, gH, 2 * (N) - 16);                                    \
    } while (0)

/* rz0 = z0 (n0 x n0, Comba), rz2 = z2 (n1 x n1, Zvbc), rzm = zmid (n0 x n0,
 * Comba). The three output regions are disjoint. */
#define FUSED_ARGS                                                                   \
    uint64_t *__restrict__ rz0, const uint64_t *__restrict__ a0,                     \
        const uint64_t *__restrict__ b0, uint64_t *__restrict__ rz2,                 \
        const uint64_t *__restrict__ a2, const uint64_t *__restrict__ b2,            \
        uint64_t *__restrict__ rzm, const uint64_t *__restrict__ am,                 \
        const uint64_t *__restrict__ bm

#include "fused_comba_gen.h"
#include "tree_t3_fused_gen.h"
#else
#error "T3_MODE must be 1, 2 or 3"
#endif

/* ── Modular reduction mod (x^PARAM_N - 1) (as karatsuba_rvv) ──────────── */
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
    uint64_t unreduced[2 * VEC_N_SIZE_64] __attribute__((aligned(32)));
    uint64_t tmp_buf[TMP_BUFFER_WORDS] __attribute__((aligned(32)));

#if T3_MODE == 3
    /* The fused leaf shapes are fixed at compile time for FUSED_VLEN (public). */
    if (__riscv_vsetvlmax_e64m1() * 64u != FUSED_VLEN)
        __builtin_trap();
#endif
    switch (VEC_N_SIZE_64) {
    case 277u:
        kmul_277(unreduced, a, b, tmp_buf);
        break;
    case 561u:
        kmul_561(unreduced, a, b, tmp_buf);
        break;
    case 901u:
        kmul_901(unreduced, a, b, tmp_buf);
        break;
    default:
        __builtin_trap();
    }
    reduce(o, unreduced);
}
