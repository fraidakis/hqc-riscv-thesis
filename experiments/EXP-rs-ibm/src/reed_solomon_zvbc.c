/* src/decode/reed_solomon_zvbc.c
 *
 * Zvbc Reed-Solomon decoder for HQC (vector_zvk track).
 *
 *   Axis A — compute_syndromes:  constant-time Horner with vclmul.vv
 *   Axis B — compute_elp:        three inner loops vectorised via Zvbc
 *   compute_msg_evals / correct_msg_errors: message-only correction
 *            (EXP-rs-msg-only): sigma, its odd part and z(x) are evaluated at
 *            the PARAM_K message positions only (RVV, one position per lane,
 *            bit-sliced multiply as in reed_solomon_rvv.c) and the error
 *            values come from one batch inversion. This replaces Axis C (the
 *            iterative Zvbc additive FFT, fft_zvbc.c) and Axis D (vectorised
 *            Forney over all PARAM_N1 positions). Pre-change copies:
 *            experiments/dropped/snapshots/reed_solomon_pre_msgonly/.
 *
 * Vectorisation strategy (common to all axes):
 *
 *   GF(2^8) multiply via Zvbc vclmul.vv (SEW=64):
 *     - One GF element (8 bits) in bits [7:0] of a 64-bit lane, upper 56 bits zero.
 *     - vclmul.vv gives the 14-bit carry-less product in bits [14:0].
 *     - Two-pass inline Barrett reduction (vsrl/vand/vxor) folds back modulo
 *       PARAM_GF_POLY = 0x11D (x^8+x^4+x^3+x^2+1).
 *
 *   LMUL=4, SEW=64: vl=16 at VLEN=256; VLA — correct at any VLEN≥64.
 *     DELTA=15 (HQC-128): 1 pass per inner loop.
 *     DELTA=16 (HQC-192): 1 pass per inner loop.
 *     DELTA=29 (HQC-256): 2 passes per inner loop.
 *
 * Axis B — compute_elp inner loops:
 *   1. Sigma SAXPY:      sigma[1..n] ^= dd * X_sigma_p[1..n]
 *   2. X_sigma_p blend:  X_sigma_p[1..D] = mask12 ? sigma_copy[0..D-1]
 *                                                  : X_sigma_p[0..D-1]
 *      (u16m4 integer SIMD, no GF multiply)
 *   3. Discrepancy dot:  d ^= sum_i gf_mul(sigma[i], syndromes[mu+1-i])
 *      (vlse16 negative-stride load + vclmul + constant-time slide-XOR tree)
 *
 * compute_z_poly and the encoder are copied verbatim from
 * vendor/hqc-ref/src/ref/reed_solomon.c.
 *
 * Interface (unchanged):
 *   void reed_solomon_decode(uint64_t *msg, uint64_t *cdw);
 *   void reed_solomon_encode(uint64_t *cdw, const uint64_t *msg);
 */

#include <stdint.h>
#include <string.h>
#include <riscv_vector.h>

#include "reed_solomon.h"   /* alpha_ij_pow (level-specific) */
#include "gf.h"             /* gf_mul, gf_inverse, gf_exp, gf_log */
#include "parameters.h"     /* PARAM_DELTA, PARAM_N1, PARAM_M, PARAM_FFT, PARAM_K, PARAM_G */
#include "crypto_memset.h"  /* memset_zero */
#include "ct_barrier.h"     /* ct_mask_nonzero_u32 */

/* EXP-rs-ibm: RS_IBM=1 (default) replaces the per-iteration field inversion of
 * compute_elp_zvbc by the inversion-free update sigma <- d_p * sigma + d * X_sigma_p
 * (Reed-Shiozaki-Gross iBM; d_p stays the discrepancy saved with X_sigma_p, the
 * discrepancy now includes the sigma[0] term). The result is the BM sigma times
 * the product of the saved d_p (all nonzero), so one gf_inverse(sigma[0]) at the
 * end normalizes it: sigma and the degree equal the shipped compute_elp_zvbc's
 * for every input. RS_IBM=0: the shipped code. RS_IBM=2: the scalar
 * inversion-free BM with Zbc clmul and lazy reduction (compute_elp_zbc,
 * rs_elp_zbc.h) instead of the Zvbc one. RS_ELP names the BM the decoder calls. */
#ifndef RS_IBM
#define RS_IBM 1
#endif
#if RS_IBM == 2
#include "rs_elp_zbc.h"   /* compute_elp_zbc */
#define RS_ELP compute_elp_zbc
#else
#define RS_ELP compute_elp_zvbc
#endif

/* ── GF(2^8) inline Barrett reduction ───────────────────────────────────────
 *
 * Reduces a vector of 14-bit carry-less products (each in bits [13:0] of a
 * 64-bit lane) modulo PARAM_GF_POLY = 0x11D (x^8+x^4+x^3+x^2+1).
 * Single-pass Barrett via vclmul.vx: 5 vector instructions.
 * Constant-time: no data-dependent branches.
 */
static inline vuint64m4_t gf_reduce_vec_u64m4(vuint64m4_t v, size_t vl)
{
    /*
     * Single-pass Barrett reduction in GF(2)[x] mod 0x11D.
     *
     * Given v with 14-bit carry-less products (degree ≤ 13), reduce mod
     * p(x) = x^8 + x^4 + x^3 + x^2 + 1 (0x11D) using Barrett's method:
     *
     *   high = v >> 8                    (overflow bits [13:8], degree ≤ 5)
     *   q    = clmul(high, μ) >> 8       (quotient estimate)
     *   corr = clmul(q, poly)            (correction = q × poly)
     *   r    = (v XOR corr) & 0xFF       (remainder in [0, 255])
     *
     * Barrett reciprocal: μ = floor(x^16 / poly) = 0x11C in GF(2)[x].
     * However, using poly (0x11D) as μ also produces correct results for
     * all 14-bit inputs because the +1 difference (bit 0) does not affect
     * the quotient after the >> 8 shift for operands of degree ≤ 5.
     * This allows reusing a single constant vector for both clmul operations.
     *
     * Instruction count: 5 vector instructions (.vx form folds the μ
     * broadcast directly into the clmul, removing the prior vmv_v_x).
     *
     * Constant-time: no data-dependent branches; all operations are
     * fixed-latency regardless of input values.
     */
    const uint64_t BARRETT_POLY = 0x11Du;

    /* Step 1: Extract overflow bits [13:8] */
    vuint64m4_t high = __riscv_vsrl_vx_u64m4(v, 8, vl);

    /* Step 2: Quotient estimate = (high × μ) >> 8 (.vx folds the μ broadcast) */
    vuint64m4_t q = __riscv_vclmul_vx_u64m4(high, BARRETT_POLY, vl);
    q = __riscv_vsrl_vx_u64m4(q, 8, vl);

    /* Step 3: Correction = q × poly */
    vuint64m4_t correction = __riscv_vclmul_vx_u64m4(q, BARRETT_POLY, vl);

    /* Step 4–5: XOR correction and mask to 8 bits */
    v = __riscv_vxor_vv_u64m4(v, correction, vl);
    v = __riscv_vand_vx_u64m4(v, 0xFFu, vl);

    return v;
}

/* ── Constant-time XOR reduction (Zvkt-safe) ────────────────────────────────
 *
 * vredxor and vmv.x.s are NOT in the Zvkt data-independent-latency list, so
 * secret dot products are summed with a log-step tree of vslidedown + vxor
 * (both Zvkt; the slide amount is a public control operand), and lane 0 is
 * read back through a store to a public stack address.
 *
 * Usage: acc = ct_xor_acc_init(); per strip: acc = ct_xor_acc_add(acc, v, vl);
 *        result = ct_xor_acc_finish(acc).
 */
static inline vuint64m4_t ct_xor_acc_init(void)
{
    return __riscv_vmv_v_x_u64m4(0u, __riscv_vsetvlmax_e64m4());
}

static inline vuint64m4_t ct_xor_acc_add(vuint64m4_t acc, vuint64m4_t v, size_t vl)
{
    /* tail-undisturbed: lanes >= vl keep their accumulated value */
    return __riscv_vxor_vv_u64m4_tu(acc, acc, v, vl);
}

static inline uint64_t ct_xor_acc_finish(vuint64m4_t acc)
{
    for (size_t s = __riscv_vsetvlmax_e64m4() >> 1; s > 0; s >>= 1) {
        vuint64m4_t hi = __riscv_vslidedown_vx_u64m4(acc, s, s);
        acc = __riscv_vxor_vv_u64m4(acc, hi, s);
    }
    uint64_t out;
    __riscv_vse64_v_u64m4(&out, acc, 1);
    return out;
}

/* ── Axis A: Vectorised syndrome computation (constant-time, Zvbc) ──────────
 *
 * syndromes[i] = cdw(alpha^{i+1}) = XOR_{j=0}^{N1-1} cdw[j] * alpha^{(i+1)j},
 * i = 0 .. 2*PARAM_DELTA-1 (matches the vendor compute_syndromes()).
 *
 * One syndrome per 64-bit lane; all lanes are evaluated together with Horner's
 * rule over j = N1-1 .. 0:   acc = reduce(vclmul(acc, x)) XOR cdw[j],
 * with x[i] = alpha^{i+1} public.  Secret data only flows through vclmul.vv,
 * the Barrett reduction (vsrl.vx, vclmul.vx, vxor, vand) and vxor.vx, all in
 * Zvkt.  No table look-ups (the earlier version gathered gf_log[cdw[j]], a
 * secret-dependent address), no reductions, and only public loop bounds.
 * Strip-mined over the syndrome index, so it is correct for any VLEN.
 */
/* LMUL=8 copy of gf_reduce_vec_u64m4 (same 5-instruction Barrett sequence). */
static inline vuint64m8_t gf_reduce_vec_u64m8(vuint64m8_t v, size_t vl)
{
    const uint64_t BARRETT_POLY = 0x11Du;
    vuint64m8_t q = __riscv_vsrl_vx_u64m8(v, 8, vl);
    q = __riscv_vclmul_vx_u64m8(q, BARRETT_POLY, vl);
    q = __riscv_vsrl_vx_u64m8(q, 8, vl);
    q = __riscv_vclmul_vx_u64m8(q, BARRETT_POLY, vl);
    return __riscv_vand_vx_u64m8(__riscv_vxor_vv_u64m8(v, q, vl), 0xFFu, vl);
}

static void compute_syndromes_rvv(uint16_t *syndromes, const uint8_t *cdw)
{
    const size_t nsyn = 2u * PARAM_DELTA;

    /* LMUL=8: one strip for HQC-128/192 (2*delta = 30/32) at VLEN=256. */
    for (size_t i0 = 0; i0 < nsyn;) {
        size_t vl = __riscv_vsetvl_e64m8(nsyn - i0);

        /* x[i] = alpha^{i0+i+1} = gf_exp[i0+i+1] (public). */
        vuint16m2_t e16 = __riscv_vle16_v_u16m2(gf_exp + i0 + 1u, vl);
        vuint64m8_t x   = __riscv_vzext_vf4_u64m8(e16, vl);

        vuint64m8_t acc = __riscv_vmv_v_x_u64m8((uint64_t)cdw[PARAM_N1 - 1u], vl);
        for (size_t j = PARAM_N1 - 1u; j-- > 0;) {
            acc = __riscv_vclmul_vv_u64m8(acc, x, vl);
            acc = gf_reduce_vec_u64m8(acc, vl);
            acc = __riscv_vxor_vx_u64m8(acc, (uint64_t)cdw[j], vl);
        }

        vuint32m4_t a32 = __riscv_vnsrl_wx_u32m4(acc, 0, vl);
        vuint16m2_t a16 = __riscv_vnsrl_wx_u16m2(a32, 0, vl);
        __riscv_vse16_v_u16m2(syndromes + i0, a16, vl);
        i0 += vl;
    }
}


/* ── Axis B: Vectorised Berlekamp-Massey ELP ─────────────────────────────────
 *
 * Runs the standard BM algorithm but replaces three inner loops with Zvbc
 * vector operations:
 *
 *  Loop 1 — sigma SAXPY:
 *    sigma[1..n] ^= dd * X_sigma_p[1..n]
 *    (vmv_v_x broadcast + vclmul.vv + inline reduce + vnsrl narrow-store)
 *
 *  Loop 2 — X_sigma_p blend:
 *    X_sigma_p[1..D] = mask12 ? sigma_copy[0..D-1] : X_sigma_p[0..D-1]
 *    (u16m4 integer SIMD — no GF multiply needed, avoids scalar loop)
 *
 *  Loop 3 — discrepancy dot-product:
 *    d = s[mu+1] XOR sum_{i=1}^{n} gf_mul(sigma[i], s[mu+1-i])
 *    (vlse16 negative-stride load + vclmul.vv + constant-time slide-XOR tree)
 *
 * All scalar control flow (masks, pp, d_p, degree tracking) is unchanged.
 */
#if RS_IBM != 2
static uint16_t compute_elp_zvbc(uint16_t *sigma, const uint16_t *syndromes)
{
    uint16_t deg_sigma      = 0;
    uint16_t deg_sigma_p    = 0;
    uint16_t deg_sigma_copy = 0;
    uint16_t sigma_copy[PARAM_DELTA + 1]  = {0};
    uint16_t X_sigma_p[PARAM_DELTA + 1]   = {0, 1};
    uint16_t pp   = (uint16_t)-1;
    uint16_t d_p  = 1;
    uint16_t d    = syndromes[0];
    uint16_t mask1, mask2, mask12;
    uint16_t deg_X, deg_X_sigma_p, dd, mu;

    sigma[0] = 1;
    for (mu = 0; mu < 2u * PARAM_DELTA; ++mu) {
        memcpy(sigma_copy, sigma, 2u * PARAM_DELTA);
        deg_sigma_copy = deg_sigma;

#if RS_IBM
        (void)dd;
        sigma[0] = gf_mul(d_p, sigma[0]);   /* X_sigma_p[0] = 0 */
#else
        dd = gf_mul(d, gf_inverse(d_p));
#endif

        /* ── Loop 1: sigma SAXPY ─────────────────────────────────────────── *
         * sigma[1..n] ^= dd * X_sigma_p[1..n]                               *
         * n = min(mu+1, PARAM_DELTA)                                         */
        {
            uint16_t n_elts = (mu + 1u < (uint16_t)PARAM_DELTA)
                              ? (uint16_t)(mu + 1u)
                              : (uint16_t)PARAM_DELTA;
            const uint16_t *pxsp = X_sigma_p + 1;
            uint16_t       *psig = sigma + 1;
            size_t          rem  = (size_t)n_elts;

            while (rem > 0) {
                size_t vl = __riscv_vsetvl_e64m4(rem);

                /* load X_sigma_p[1..n], zero-extend to 64-bit lanes */
                vuint16m1_t xsp16 = __riscv_vle16_v_u16m1(pxsp, vl);
                vuint64m4_t xsp64 = __riscv_vzext_vf4_u64m4(xsp16, vl);

#if RS_IBM
                /* d * X_sigma_p ^ d_p * sigma: two vclmul.vx, one reduction
                 * (the products have degree <= 14 and reduction is linear) */
                vuint16m1_t sig16 = __riscv_vle16_v_u16m1(psig, vl);
                vuint64m4_t sig64 = __riscv_vzext_vf4_u64m4(sig16, vl);
                vuint64m4_t res64 = __riscv_vxor_vv_u64m4(
                    __riscv_vclmul_vx_u64m4(xsp64, (uint64_t)(d & 0xFFu), vl),
                    __riscv_vclmul_vx_u64m4(sig64, (uint64_t)(d_p & 0xFFu), vl), vl);
                res64 = gf_reduce_vec_u64m4(res64, vl);
#else
                /* carry-less multiply (.vx folds the dd broadcast), inline GF(2^8) reduction */
                vuint64m4_t prod  = __riscv_vclmul_vx_u64m4(xsp64, (uint64_t)(dd & 0xFFu), vl);
                prod = gf_reduce_vec_u64m4(prod, vl);

                /* load sigma, XOR with product */
                vuint16m1_t sig16 = __riscv_vle16_v_u16m1(psig, vl);
                vuint64m4_t sig64 = __riscv_vzext_vf4_u64m4(sig16, vl);
                vuint64m4_t res64 = __riscv_vxor_vv_u64m4(sig64, prod, vl);
#endif

                /* narrow u64m4 → u32m2 → u16m1 (values fit in 8 bits) */
                vuint32m2_t res32 = __riscv_vnsrl_wx_u32m2(res64, 0, vl);
                vuint16m1_t res16 = __riscv_vnsrl_wx_u16m1(res32, 0, vl);
                __riscv_vse16_v_u16m1(psig, res16, vl);

                pxsp += vl;  psig += vl;  rem -= vl;
            }
        }

        deg_X         = mu - pp;
        deg_X_sigma_p = deg_X + deg_sigma_p;

        mask1 = -((uint16_t)-d >> 15);
        mask2 = -((uint16_t)(deg_sigma - deg_X_sigma_p) >> 15);

        volatile uint16_t mask12__ = mask1 & mask2;
        mask12 = mask12__;
        deg_sigma ^= mask12 & (deg_X_sigma_p ^ deg_sigma);

        if (mu == 2u * PARAM_DELTA - 1u)
            break;

        pp  ^= mask12 & (mu ^ pp);
        d_p ^= mask12 & (d  ^ d_p);

        /* ── Loop 2: X_sigma_p blend ─────────────────────────────────────── *
         * X_sigma_p[1..DELTA] = mask12 ? sigma_copy[0..DELTA-1]             *
         *                              : X_sigma_p[0..DELTA-1]              *
         * blend = (mask12 & sc) ^ (~mask12 & xsp)  (integer SIMD, u16m4)   */
        {
            uint16_t       *pout = X_sigma_p + 1;
            const uint16_t *psc  = sigma_copy;
            const uint16_t *pxsp = X_sigma_p;
            size_t          rem  = PARAM_DELTA;

            while (rem > 0) {
                size_t vl = __riscv_vsetvl_e16m4(rem);
                vuint16m4_t sc16   = __riscv_vle16_v_u16m4(psc, vl);
                vuint16m4_t xsp16  = __riscv_vle16_v_u16m4(pxsp, vl);
                vuint16m4_t vmask  = __riscv_vmv_v_x_u16m4(mask12, vl);
                vuint16m4_t nvmask = __riscv_vmv_v_x_u16m4((uint16_t)~mask12, vl);
                vuint16m4_t res    = __riscv_vxor_vv_u16m4(
                                         __riscv_vand_vv_u16m4(vmask,  sc16,  vl),
                                         __riscv_vand_vv_u16m4(nvmask, xsp16, vl),
                                         vl);
                __riscv_vse16_v_u16m4(pout, res, vl);
                psc += vl;  pxsp += vl;  pout += vl;  rem -= vl;
            }
        }

        deg_sigma_p ^= mask12 & (deg_sigma_copy ^ deg_sigma_p);

        /* ── Loop 3: discrepancy dot-product ─────────────────────────────── *
         * d = s[mu+1] XOR sum_{i=1}^{n} gf_mul(sigma[i], s[mu+1-i])        *
         * n = min(mu+1, PARAM_DELTA)                                         *
         * Syndromes are accessed in reverse via vlse16 negative-stride load. */
        {
            uint16_t n_elts = (mu + 1u < (uint16_t)PARAM_DELTA)
                              ? (uint16_t)(mu + 1u)
                              : (uint16_t)PARAM_DELTA;
            const uint16_t *psig  = sigma + 1;
            const uint16_t *psyn  = syndromes + mu;   /* start: syndromes[mu] */
#if RS_IBM
            d = gf_mul(sigma[0], syndromes[mu + 1u]);
#else
            d = syndromes[mu + 1u];
#endif
            size_t rem = (size_t)n_elts;
            vuint64m4_t dacc = ct_xor_acc_init();

            while (rem > 0) {
                size_t vl = __riscv_vsetvl_e64m4(rem);

                /* sigma[1..n] */
                vuint16m1_t sig16 = __riscv_vle16_v_u16m1(psig, vl);
                vuint64m4_t sig64 = __riscv_vzext_vf4_u64m4(sig16, vl);

                /* syndromes[mu..mu+1-n] with stride -2 bytes (reverse) */
                vuint16m1_t syn16 = __riscv_vlse16_v_u16m1(
                                        psyn,
                                        -(ptrdiff_t)sizeof(uint16_t),
                                        vl);
                vuint64m4_t syn64 = __riscv_vzext_vf4_u64m4(syn16, vl);

                vuint64m4_t prod  = __riscv_vclmul_vv_u64m4(sig64, syn64, vl);
                prod = gf_reduce_vec_u64m4(prod, vl);

                dacc = ct_xor_acc_add(dacc, prod, vl);

                psig += vl;  psyn -= vl;  rem -= vl;
            }
            d ^= (uint16_t)ct_xor_acc_finish(dacc);
        }
    }
#if RS_IBM
    {   /* sigma[0..PARAM_DELTA] *= sigma[0]^-1 */
        const uint64_t inv0 = gf_inverse(sigma[0]) & 0xFFu;
        uint16_t *psig = sigma;
        for (size_t rem = PARAM_DELTA + 1u, vl; rem > 0; rem -= vl, psig += vl) {
            vl = __riscv_vsetvl_e64m4(rem);
            vuint64m4_t s64 = __riscv_vzext_vf4_u64m4(__riscv_vle16_v_u16m1(psig, vl), vl);
            s64 = gf_reduce_vec_u64m4(__riscv_vclmul_vx_u64m4(s64, inv0, vl), vl);
            __riscv_vse16_v_u16m1(psig, __riscv_vnsrl_wx_u16m1(
                __riscv_vnsrl_wx_u32m2(s64, 0, vl), 0, vl), vl);
        }
    }
#endif
    return deg_sigma;
}
#endif /* RS_IBM != 2 */

/* ── z-polynomial (scalar) ──────────────────────────────────────────────── */
static void compute_z_poly(uint16_t *z, const uint16_t *sigma,
                           const uint16_t degree, const uint16_t *syndromes)
{
    size_t   i, j;
    uint16_t mask;

    z[0] = 1;
    for (i = 1; i < PARAM_DELTA + 1u; ++i) {
        mask = -((uint16_t)(i - degree - 1u) >> 15);
        z[i] = mask & sigma[i];
    }
    z[1] ^= syndromes[0];
    for (i = 2; i <= PARAM_DELTA; ++i) {
        mask = -((uint16_t)(i - degree - 1u) >> 15);
        z[i] ^= mask & syndromes[i - 1];
        for (j = 1; j < i; ++j)
            z[i] ^= mask & gf_mul(sigma[j], syndromes[i - j - 1]);
    }
}

/* ── Encoder (scalar, unchanged from reference) ─────────────────────────────
 *
 * Copied verbatim from vendor/hqc-ref/src/ref/reed_solomon.c.
 * Required by vendor/hqc-ref/src/common/code.c.
 */
void reed_solomon_encode(uint64_t *cdw, const uint64_t *msg)
{
    size_t i, j, k;
    uint8_t gate_value = 0;

    uint16_t tmp[PARAM_G]            = {0};
    uint16_t PARAM_RS_POLY[]         = {RS_POLY_COEFS};
    uint8_t  msg_bytes[PARAM_K]      = {0};
    uint8_t  cdw_bytes[PARAM_N1]     = {0};

    memcpy(msg_bytes, msg, PARAM_K);

    for (i = 0; i < PARAM_K; ++i) {
        gate_value = msg_bytes[PARAM_K - 1 - i] ^ cdw_bytes[PARAM_N1 - PARAM_K - 1];

        for (j = 0; j < PARAM_G; ++j)
            tmp[j] = gf_mul(gate_value, PARAM_RS_POLY[j]);

        for (k = PARAM_N1 - PARAM_K - 1; k; --k)
            cdw_bytes[k] = cdw_bytes[k - 1] ^ tmp[k];

        cdw_bytes[0] = tmp[0];
    }

    memcpy(cdw_bytes + PARAM_N1 - PARAM_K, msg_bytes, PARAM_K);
    memcpy(cdw, cdw_bytes, PARAM_N1);
}

/* ── Message-only correction ──────────────────────────────────────────────── */
/* Message-only correction (EXP-rs-msg-only, after the HQC v5.1 reference).
 * The decoder returns only the PARAM_K message bytes, at codeword positions
 * p = PARAM_N1 - PARAM_K .. PARAM_N1 - 1. At x_p = alpha^{-p} for those
 * positions only, evaluate sigma_even(x), sigma_odd(x) (error at p iff their
 * XOR is 0, i.e. sigma(x_p) = 0) and z(x), and take e_p = z(x_p) / sigma_odd(x_p)
 * with one shared field inversion (batch inversion).
 * With sigma(x) = prod_k (1 + X_k x), sigma_odd(x) = x sigma'(x), so at
 * x = X_j^{-1}: sigma_odd(X_j^{-1}) = prod_{k != j} (1 + X_k X_j^{-1}), the
 * vendor Forney denominator. The output equals the vendor decoder's whenever
 * decoding succeeds (at most PARAM_DELTA errors). */

/* Highest even / odd coefficient index of sigma (degree <= PARAM_DELTA). */
#define RS_EVEN_TOP (PARAM_DELTA & ~1)
#define RS_ODD_TOP  ((PARAM_DELTA - 1) | 1)
/* First message position in the codeword (= PARAM_G - 1). */
#define RS_MSG_P0   (PARAM_N1 - PARAM_K)

/* acc * P per lane, P public: XOR_k bit_k(acc) & (P * alpha^k), with the
 * eight per-lane constants P##0..P##7. Same Zvkt-only instructions as
 * compute_syndromes_rvv (vsll/vsra by immediates, vand, vxor). */
#define RS_MSG_BIT(acc, k, Pk, vl)                                            \
    __riscv_vand_vv_u8m1(                                                     \
        __riscv_vreinterpret_v_i8m1_u8m1(__riscv_vsra_vx_i8m1(                \
            __riscv_vreinterpret_v_u8m1_i8m1(                                 \
                __riscv_vsll_vx_u8m1((acc), 7 - (k), (vl))), 7, (vl))),       \
        (Pk), (vl))
#define RS_MSG_X2(a, b, vl) __riscv_vxor_vv_u8m1((a), (b), (vl))
#define RS_MSG_MUL(acc, P, vl)                                                \
    RS_MSG_X2(RS_MSG_X2(RS_MSG_X2(RS_MSG_BIT(acc, 0, P##0, vl), RS_MSG_BIT(acc, 1, P##1, vl), vl), \
                        RS_MSG_X2(RS_MSG_BIT(acc, 2, P##2, vl), RS_MSG_BIT(acc, 3, P##3, vl), vl), vl), \
              RS_MSG_X2(RS_MSG_X2(RS_MSG_BIT(acc, 4, P##4, vl), RS_MSG_BIT(acc, 5, P##5, vl), vl), \
                        RS_MSG_X2(RS_MSG_BIT(acc, 6, P##6, vl), RS_MSG_BIT(acc, 7, P##7, vl), vl), vl), vl)
/* xtime on PUBLIC data: P * alpha mod PARAM_GF_POLY */
#define RS_MSG_XTIME(P, vl)                                                   \
    __riscv_vxor_vv_u8m1(__riscv_vsll_vx_u8m1((P), 1, (vl)),                  \
        __riscv_vmul_vx_u8m1(__riscv_vsrl_vx_u8m1((P), 7, (vl)),              \
                             (uint8_t)(PARAM_GF_POLY & 0xFFu), (vl)), (vl))
#define RS_MSG_POWERS(P, vl)                                                  \
    vuint8m1_t P##1 = RS_MSG_XTIME(P##0, vl), P##2 = RS_MSG_XTIME(P##1, vl),  \
               P##3 = RS_MSG_XTIME(P##2, vl), P##4 = RS_MSG_XTIME(P##3, vl),  \
               P##5 = RS_MSG_XTIME(P##4, vl), P##6 = RS_MSG_XTIME(P##5, vl),  \
               P##7 = RS_MSG_XTIME(P##6, vl)

/**
 * @brief Evaluates sigma and z(x) at the message positions (RVV)
 *
 * For i < PARAM_K and x = alpha^{-(RS_MSG_P0 + i)}: s_all[i] = sigma(x),
 * s_odd[i] = sigma_odd(x) (the odd-degree terms) and z_val[i] = z(x), by
 * Horner in y = x^2 for the even and odd parts, one message position per
 * lane. Each product by a public per-lane point is bit-sliced against the
 * point's eight multiples x * alpha^k (built with xtime), as in
 * compute_syndromes_rvv. The secret coefficients only enter through
 * vmv.v.x / vxor.vx and the bit-slice masks.
 *
 * @param[out] s_all Array of PARAM_K elements receiving sigma(x)
 * @param[out] s_odd Array of PARAM_K elements receiving sigma_odd(x)
 * @param[out] z_val Array of PARAM_K elements receiving z(x)
 * @param[in] sigma Array of 2^PARAM_FFT elements storing the error locator polynomial
 * @param[in] z Array of PARAM_DELTA + 1 elements storing the polynomial z(x)
 */
static void compute_msg_evals(uint8_t *s_all, uint8_t *s_odd, uint8_t *z_val,
                              const uint16_t *sigma, const uint16_t *z) {
    uint8_t xs[PARAM_K], ys[PARAM_K];
    for (size_t i = 0; i < PARAM_K; ++i) {   /* public evaluation points */
        xs[i] = (uint8_t)gf_exp[PARAM_GF_MUL_ORDER - (RS_MSG_P0 + i)];
        ys[i] = (uint8_t)gf_mul(xs[i], xs[i]);
    }
    for (size_t i = 0, vl; i < PARAM_K; i += vl) {
        vl = __riscv_vsetvl_e8m1(PARAM_K - i);
        vuint8m1_t X0 = __riscv_vle8_v_u8m1(xs + i, vl);
        vuint8m1_t Y0 = __riscv_vle8_v_u8m1(ys + i, vl);
        RS_MSG_POWERS(X, vl);
        RS_MSG_POWERS(Y, vl);
        vuint8m1_t e = __riscv_vmv_v_x_u8m1((uint8_t)sigma[RS_EVEN_TOP], vl);
        for (int j = RS_EVEN_TOP - 2; j >= 0; j -= 2)
            e = __riscv_vxor_vx_u8m1(RS_MSG_MUL(e, Y, vl), (uint8_t)sigma[j], vl);
        vuint8m1_t o = __riscv_vmv_v_x_u8m1((uint8_t)sigma[RS_ODD_TOP], vl);
        for (int j = RS_ODD_TOP - 2; j >= 1; j -= 2)
            o = __riscv_vxor_vx_u8m1(RS_MSG_MUL(o, Y, vl), (uint8_t)sigma[j], vl);
        o = RS_MSG_MUL(o, X, vl);
        vuint8m1_t zz = __riscv_vmv_v_x_u8m1((uint8_t)z[PARAM_DELTA], vl);
        for (int j = PARAM_DELTA - 1; j >= 0; --j)
            zz = __riscv_vxor_vx_u8m1(RS_MSG_MUL(zz, X, vl), (uint8_t)z[j], vl);
        __riscv_vse8_v_u8m1(s_all + i, __riscv_vxor_vv_u8m1(e, o, vl), vl);
        __riscv_vse8_v_u8m1(s_odd + i, o, vl);
        __riscv_vse8_v_u8m1(z_val + i, zz, vl);
    }
}

#undef RS_MSG_BIT
#undef RS_MSG_X2
#undef RS_MSG_MUL
#undef RS_MSG_XTIME
#undef RS_MSG_POWERS

/**
 * @brief Corrects the message bytes
 *
 * out[i] = cdw[RS_MSG_P0 + i] ^ z(x) / sigma_odd(x) where sigma(x) = 0 and
 * sigma_odd(x) != 0, else cdw[RS_MSG_P0 + i]. The PARAM_K denominators are
 * inverted together (prefix/suffix products, one gf_inverse; zeros replaced
 * by 1). Masks only, no secret-dependent branches or addresses.
 *
 * @param[out] out Array of PARAM_K elements receiving the corrected message
 * @param[in] cdw_bytes Array of PARAM_N1 elements storing the received word
 * @param[in] s_all Array of PARAM_K elements storing sigma(x)
 * @param[in] s_odd Array of PARAM_K elements storing sigma_odd(x)
 * @param[in] z_val Array of PARAM_K elements storing z(x)
 */
static void correct_msg_errors(uint8_t *out, const uint8_t *cdw_bytes, const uint8_t *s_all,
                               const uint8_t *s_odd, const uint8_t *z_val) {
    uint8_t prefix[PARAM_K];
    uint16_t acc = 1;
    for (size_t i = 0; i < PARAM_K; ++i) {
        uint16_t nz = (uint16_t)ct_mask_nonzero_u32(s_odd[i]);
        uint16_t safe = (uint16_t)(s_odd[i] | (~nz & 1u));
        prefix[i] = (uint8_t)acc;
        acc = gf_mul(acc, safe);
    }
    const uint16_t inv_all = gf_inverse(acc);
    uint16_t suffix = 1;
    for (size_t i = PARAM_K; i-- > 0;) {
        uint16_t nz = (uint16_t)ct_mask_nonzero_u32(s_odd[i]);
        uint16_t safe = (uint16_t)(s_odd[i] | (~nz & 1u));
        uint16_t inv = gf_mul(gf_mul(prefix[i], suffix), inv_all);
        suffix = gf_mul(suffix, safe);
        uint16_t root = (uint16_t)~ct_mask_nonzero_u32(s_all[i]);
        uint16_t mag = gf_mul(z_val[i], inv);
        out[i] = cdw_bytes[RS_MSG_P0 + i] ^ (uint8_t)(root & nz & mag);
    }
}

/**
 * @brief Decodes the received word
 *
 * This function relies on five steps:
 * -# Compute the 2·PARAM_DELTA syndromes.
 * -# Compute the error-locator polynomial σ(x).
 * -# Compute the error-evaluator polynomial z(x).
 * -# Evaluate σ(x), its odd part σ_odd(x) and z(x) at x = α^{-p} for the PARAM_K message positions p.
 * -# Correct the message bytes: position p is in error iff σ(α^{-p}) = 0, with value z(α^{-p}) / σ_odd(α^{-p}).
 *
 * For a more complete picture on Reed-Solomon decoding, see Shu. Lin and Daniel J. Costello in Error Control Coding:
 * Fundamentals and Applications @cite lin1983error
 *
 * @param[out] msg Array of size VEC_K_SIZE_64 receiving the decoded message
 * @param[in] cdw Array of size VEC_N1_SIZE_64 storing the received word
 */
void reed_solomon_decode(uint64_t *msg, uint64_t *cdw) {
    uint8_t cdw_bytes[PARAM_N1] = {0};
    uint16_t syndromes[2 * PARAM_DELTA] = {0};
    uint16_t sigma[1 << PARAM_FFT] = {0};
    uint16_t z[PARAM_DELTA + 1] = {0};
    uint8_t s_all[PARAM_K], s_odd[PARAM_K], z_val[PARAM_K], out[PARAM_K];
    uint16_t deg;

    // Copy the vector in an array of bytes
    memcpy(cdw_bytes, cdw, PARAM_N1);

    // Calculate the 2*PARAM_DELTA syndromes
    compute_syndromes_rvv(syndromes, cdw_bytes);

    // Compute the error locator polynomial sigma
    // (degree at most PARAM_DELTA; sigma keeps the vendor 2^PARAM_FFT size)
    deg = RS_ELP(sigma, syndromes);

    // Compute the polynomial z(x)
    compute_z_poly(z, sigma, deg, syndromes);

    // Evaluate sigma, sigma_odd and z(x) at the message positions
    compute_msg_evals(s_all, s_odd, z_val, sigma, z);

    // Correct the message bytes
    correct_msg_errors(out, cdw_bytes, s_all, s_odd, z_val);

    // Retrieve the message
    memcpy(msg, out, PARAM_K);


    // Zeroize sensitive data
    memset_zero(cdw_bytes, sizeof cdw_bytes);
    memset_zero(out, sizeof out);
}
