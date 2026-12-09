/* experiments/EXP-zvbc-dual-unit/gf2x_dual.c
 *
 * Dual-unit Karatsuba polymul for Zbc + Zvbc cores (experiment, not linked
 * into the default build). Same tree as karatsuba_rvv / karatsuba_zvbc (T=16,
 * direct-write, RVV helpers above n=29, scalar recomposition below); in every
 * bottom node some sub-products run on the vector unit (Zvbc vclmul_leaf,
 * EXP-zvbc-leaf-regacc mode C, LMUL picked from n) and the others on the
 * scalar Zbc leaves (clmul_leaf_n8/n9/n14/n15), so both multipliers work at
 * the same time. The split is fixed at generation time (gen_dual.py).
 *
 * Why: on the SpacemiT X100 vclmul costs 2 cycles per vector register at any
 * vl (8 cycles at m4 even for vl=9) while scalar clmul sustains ~2.8/cycle,
 * and the two run concurrently (x100_probe2.c sections A and C).
 *
 * Knobs:
 *   DUAL_VARIANT=1|2|3  which generated tree (see below; default 1)
 *   DUAL_FORCE_M4=1   always m4 in the vector leaf (ablation of the m2 path)
 *
 * Constant time: no secret-dependent branches or addresses. All sizes and
 * the LMUL choice depend only on public n (and VLEN).
 */

#include <stdint.h>
#include <stddef.h>
#include <riscv_vector.h>
#include <riscv_bitmanip.h>
#include "parameters.h"

#ifndef HQC_POLYMUL_ZVBC
#error "gf2x_dual.c must be compiled with -DHQC_POLYMUL_ZVBC=1"
#endif

#define TMP_BUFFER_WORDS (4 * VEC_N_SIZE_64)

/* ── RVV helpers (identical to karatsuba_zvbc / karatsuba_rvv) ─────────── */
static inline void rvv_copy_u64(uint64_t *__restrict__ dst, const uint64_t *__restrict__ src,
                                size_t n_words)
{
    size_t n = n_words;
    while (n > 0) {
        size_t vl = __riscv_vsetvl_e64m4(n);
        __riscv_vse64_v_u64m4(dst, __riscv_vle64_v_u64m4(src, vl), vl);
        src += vl;
        dst += vl;
        n -= vl;
    }
}

static inline void rvv_xor_u64(uint64_t *__restrict__ dst, const uint64_t *__restrict__ src1,
                               const uint64_t *__restrict__ src2, size_t n_words)
{
    size_t n = n_words;
    while (n > 0) {
        size_t vl = __riscv_vsetvl_e64m4(n);
        vuint64m4_t v1 = __riscv_vle64_v_u64m4(src1, vl);
        vuint64m4_t v2 = __riscv_vle64_v_u64m4(src2, vl);
        __riscv_vse64_v_u64m4(dst, __riscv_vxor_vv_u64m4(v1, v2, vl), vl);
        src1 += vl;
        src2 += vl;
        dst += vl;
        n -= vl;
    }
}

static inline void rvv_xor3_u64(uint64_t *__restrict__ dst, const uint64_t *__restrict__ src_zmid,
                                const uint64_t *__restrict__ src_z0,
                                const uint64_t *__restrict__ src_z2, size_t n_words)
{
    size_t n = n_words;
    while (n > 0) {
        size_t vl = __riscv_vsetvl_e64m4(n);
        vuint64m4_t vdst = __riscv_vle64_v_u64m4(dst, vl);
        vuint64m4_t acc = __riscv_vle64_v_u64m4(src_zmid, vl);
        if (src_z0 != (const uint64_t *)0)
            acc = __riscv_vxor_vv_u64m4(acc, __riscv_vle64_v_u64m4(src_z0, vl), vl);
        if (src_z2 != (const uint64_t *)0)
            acc = __riscv_vxor_vv_u64m4(acc, __riscv_vle64_v_u64m4(src_z2, vl), vl);
        __riscv_vse64_v_u64m4(dst, __riscv_vxor_vv_u64m4(vdst, acc, vl), vl);
        dst += vl;
        src_zmid += vl;
        if (src_z0 != (const uint64_t *)0)
            src_z0 += vl;
        if (src_z2 != (const uint64_t *)0)
            src_z2 += vl;
        n -= vl;
    }
}

/* ── Scalar Zbc leaves (shared with scalar_zb / vector_rvv) ───────────── */
static __attribute__((always_inline)) inline void clmul64(uint64_t a, uint64_t b, uint64_t *lo,
                                                          uint64_t *hi)
{
    *lo = __riscv_clmul_64(a, b);
    *hi = __riscv_clmulh_64(a, b);
}
#include "../../src/mult/karatsuba_zbc/clmul_leaf_specialized.h"

/* Generic scalar fallback for VLEN < 256 (vector leaf does not fit). */
static void clmul_leaf_generic(uint64_t *__restrict__ r, const uint64_t *__restrict__ a,
                               const uint64_t *__restrict__ b, size_t n)
{
    for (size_t k = 0; k < 2 * n; k++)
        r[k] = 0;
    for (size_t i = 0; i < n; i++)
        for (size_t j = 0; j < n; j++) {
            uint64_t lo, hi;
            clmul64(a[i], b[j], &lo, &hi);
            r[i + j] ^= lo;
            r[i + j + 1] ^= hi;
        }
}

/* ── Zvbc leaf, mode C (EXP-zvbc-leaf-regacc), LMUL as a macro ──────────
 * hi(a[i]*b) and lo(a[i+1]*b) land at the same offset i+1: XOR them in
 * registers, one load/xor/store of r per row (n+1 instead of 2n), no slides.
 */
#define VLEAF_BODY(LM)                                                              \
    {                                                                               \
        vuint64##LM##_t vb = __riscv_vle64_v_u64##LM(b, n);                         \
        __riscv_vse64_v_u64##LM(r + n, __riscv_vmv_v_x_u64##LM(0, n), n);           \
        __riscv_vse64_v_u64##LM(r, __riscv_vclmul_vx_u64##LM(vb, a[0], n), n);      \
        vuint64##LM##_t hi = __riscv_vclmulh_vx_u64##LM(vb, a[0], n);               \
        for (size_t i = 1; i < n; i++) {                                            \
            uint64_t ai = a[i];                                                     \
            vuint64##LM##_t lo = __riscv_vclmul_vx_u64##LM(vb, ai, n);              \
            vuint64##LM##_t t = __riscv_vxor_vv_u64##LM(lo, hi, n);                 \
            hi = __riscv_vclmulh_vx_u64##LM(vb, ai, n);                             \
            vuint64##LM##_t vr = __riscv_vle64_v_u64##LM(r + i, n);                 \
            __riscv_vse64_v_u64##LM(r + i, __riscv_vxor_vv_u64##LM(vr, t, n), n);   \
        }                                                                           \
        vuint64##LM##_t vr = __riscv_vle64_v_u64##LM(r + n, n);                     \
        __riscv_vse64_v_u64##LM(r + n, __riscv_vxor_vv_u64##LM(vr, hi, n), n);      \
    }

static void vclmul_leaf(uint64_t *__restrict__ r, const uint64_t *__restrict__ a,
                        const uint64_t *__restrict__ b, size_t n)
{
#if !defined(DUAL_FORCE_M4) || !DUAL_FORCE_M4
    /* X100: vector cost scales with LMUL, not vl -> smallest LMUL that fits. */
    if (n <= __riscv_vsetvlmax_e64m2()) {
        VLEAF_BODY(m2)
        return;
    }
#endif
    if (n <= __riscv_vsetvlmax_e64m4()) {
        VLEAF_BODY(m4)
        return;
    }
    clmul_leaf_generic(r, a, b, n);
}

/* DUAL_VARIANT: 1 = z2 on the vector unit (z0+z2 for n >= 10, default)
 *               2 = z2 on the vector unit at every level
 *               3 = zmid on the vector unit */
#if defined(DUAL_VARIANT) && DUAL_VARIANT == 2
#include "karatsuba_dual_z2_gen.h"
#elif defined(DUAL_VARIANT) && DUAL_VARIANT == 3
#include "karatsuba_dual_zmid_gen.h"
#else
#include "karatsuba_dual_gen.h"
#endif

/* ── Modular reduction mod (x^PARAM_N - 1) (as karatsuba_zvbc) ─────────── */
static void reduce(uint64_t *__restrict__ o, const uint64_t *__restrict__ a)
{
    int shift = PARAM_N & 0x3F;
    int inv = 64 - shift;
    for (size_t i = 0; i < VEC_N_SIZE_64; i++) {
        uint64_t r = a[i + VEC_N_SIZE_64 - 1] >> shift;
        uint64_t carry = (shift == 0) ? 0 : (a[i + VEC_N_SIZE_64] << inv);
        o[i] = a[i] ^ r ^ carry;
    }
    o[VEC_N_SIZE_64 - 1] &= BITMASK(PARAM_N, 64);
}

void vect_mul(uint64_t *o, const uint64_t *a, const uint64_t *b)
{
    uint64_t unreduced[2 * VEC_N_SIZE_64] __attribute__((aligned(32)));
    uint64_t tmp_buf[TMP_BUFFER_WORDS] __attribute__((aligned(32)));

    switch (VEC_N_SIZE_64) {
    case 277u: kmul_277(unreduced, a, b, tmp_buf); break;
    case 561u: kmul_561(unreduced, a, b, tmp_buf); break;
    case 901u: kmul_901(unreduced, a, b, tmp_buf); break;
    default: __builtin_trap();
    }
    reduce(o, unreduced);
}
