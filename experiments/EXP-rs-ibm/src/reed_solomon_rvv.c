/* src/decode/reed_solomon_rvv.c
 *
 * RVV Reed-Solomon decoder for HQC (vector_rvv track).
 *
 *   compute_syndromes_rvv: vectorised, constant-time (Horner over all
 *            syndromes at once, bit-sliced GF(2^8) multiply; see below).
 *            Pure RVV (no Zvbc/Zvbb dependency). Compiled with rv64gcv_zbc
 *            (scalar Zbc for gf_mul in the scalar parts).
 *   compute_elp (Berlekamp-Massey), compute_z_poly: scalar, from the vendor
 *            reference.
 *   compute_msg_evals / correct_msg_errors: message-only correction
 *            (EXP-rs-msg-only): sigma, its odd part and z(x) are evaluated at
 *            the PARAM_K message positions only, one position per lane with
 *            the same bit-sliced multiply as the syndromes, and the error
 *            values come from one batch inversion. This replaces the vendor
 *            additive FFT root finding over all field elements and the
 *            Forney step over all PARAM_N1 positions. Pre-change copy:
 *            experiments/dropped/snapshots/reed_solomon_pre_msgonly/.
 *
 * History: the syndromes originally used gf_log/gf_exp gathers (vluxei16)
 * indexed by codeword symbols, i.e. secret-dependent memory addresses during
 * decapsulation.  Replaced by the table-free formulation below.
 *
 * Interface (unchanged from the scalar reference):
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
 * compute_elp by the inversion-free update sigma <- d_p * sigma + d * X_sigma_p
 * (Reed-Shiozaki-Gross iBM; d_p stays the discrepancy saved with X_sigma_p, the
 * discrepancy now includes the sigma[0] term). The result is the BM sigma times
 * the product of the saved d_p (all nonzero), so one gf_inverse(sigma[0]) at the
 * end normalizes it: sigma and the degree equal the shipped compute_elp's for
 * every input. RS_IBM=0: the shipped code. RS_IBM=2: as 1, with Zbc clmul
 * and lazy reduction in both loops (compute_elp_zbc, rs_elp_zbc.h).
 * RS_IBM=3: the shipped BM (with the inversion), lazy reduction in the
 * discrepancy only (control for 2). RS_ELP names the BM the decoder calls. */
#ifndef RS_IBM
#define RS_IBM 1
#endif
#if RS_IBM >= 2
#include "rs_elp_zbc.h"   /* compute_elp_zbc, rs_clmul, rs_reduce */
#endif
#if RS_IBM == 2
#define RS_ELP compute_elp_zbc
#else
#define RS_ELP compute_elp
#endif

/* ── Axis A: Vectorised syndrome computation (constant-time, base RVV) ──────
 *
 * syndromes[i] = cdw(alpha^{i+1}) = XOR_{j=0}^{N1-1} cdw[j] * alpha^{(i+1)j},
 * i = 0 .. 2*PARAM_DELTA-1, which matches the vendor compute_syndromes().
 *
 *   - One syndrome per vector lane (SEW=8, LMUL=2).  All lanes are evaluated
 *     together with Horner's rule over j = N1-1 .. 0:
 *         acc = acc * x  XOR  cdw[j],      x[i] = alpha^{i+1}  (public).
 *   - acc * x is bit-sliced over the 8 bits of the SECRET operand acc, against
 *     eight PUBLIC per-lane constants X_k = x * alpha^k:
 *         acc * x = XOR_k  mask_k(acc) & X_k,
 *         mask_k(acc) = (acc << (7-k)) >>arith 7     (0x00 or 0xFF per lane).
 *
 * Secret data only flows through vsll/vsra (immediate shift amounts), vand,
 * vxor, vxor.vx and vzext, all listed in Zvkt (data-independent latency).
 * No table look-ups, no reductions, no secret-dependent addresses, branches
 * or loop bounds.  Strip-mined over the syndrome index, so it is correct for
 * any VLEN (one strip at VLEN >= 256: VLMAX(e8,m2) = 64 >= 2*PARAM_DELTA).
 *
 * @param[out] syndromes  Array of 2*PARAM_DELTA uint16_t syndrome values
 * @param[in]  cdw        Array of PARAM_N1 uint8_t codeword bytes
 */
#define RS_MASK_AND(acc, k, X, vl)                                            \
    __riscv_vand_vv_u8m2(                                                     \
        __riscv_vreinterpret_v_i8m2_u8m2(__riscv_vsra_vx_i8m2(                \
            __riscv_vreinterpret_v_u8m2_i8m2(                                 \
                __riscv_vsll_vx_u8m2((acc), 7 - (k), (vl))), 7, (vl))),       \
        (X), (vl))

/* xtime on PUBLIC data: X * alpha mod 0x11D */
#define RS_XTIME(X, vl)                                                       \
    __riscv_vxor_vv_u8m2(__riscv_vsll_vx_u8m2((X), 1, (vl)),                  \
        __riscv_vmul_vx_u8m2(__riscv_vsrl_vx_u8m2((X), 7, (vl)),              \
                             (uint8_t)(PARAM_GF_POLY & 0xFFu), (vl)), (vl))

static void compute_syndromes_rvv(uint16_t *syndromes, const uint8_t *cdw)
{
    const size_t nsyn = 2u * PARAM_DELTA;

    for (size_t i0 = 0; i0 < nsyn;) {
        size_t vl = __riscv_vsetvl_e8m2(nsyn - i0);

        /* X0[i] = alpha^{i0+i+1} = gf_exp[i0+i+1] (< 256, public). */
        vuint16m4_t e16 = __riscv_vle16_v_u16m4(gf_exp + i0 + 1u, vl);
        vuint8m2_t  X0  = __riscv_vnsrl_wx_u8m2(e16, 0, vl);
        vuint8m2_t  X1  = RS_XTIME(X0, vl);
        vuint8m2_t  X2  = RS_XTIME(X1, vl);
        vuint8m2_t  X3  = RS_XTIME(X2, vl);
        vuint8m2_t  X4  = RS_XTIME(X3, vl);
        vuint8m2_t  X5  = RS_XTIME(X4, vl);
        vuint8m2_t  X6  = RS_XTIME(X5, vl);
        vuint8m2_t  X7  = RS_XTIME(X6, vl);

        /* Horner: start from the leading coefficient cdw[N1-1]. */
        vuint8m2_t acc = __riscv_vmv_v_x_u8m2(cdw[PARAM_N1 - 1u], vl);
        for (size_t j = PARAM_N1 - 1u; j-- > 0;) {
            vuint8m2_t r = RS_MASK_AND(acc, 7, X7, vl);
            r = __riscv_vxor_vv_u8m2(r, RS_MASK_AND(acc, 6, X6, vl), vl);
            r = __riscv_vxor_vv_u8m2(r, RS_MASK_AND(acc, 5, X5, vl), vl);
            r = __riscv_vxor_vv_u8m2(r, RS_MASK_AND(acc, 4, X4, vl), vl);
            r = __riscv_vxor_vv_u8m2(r, RS_MASK_AND(acc, 3, X3, vl), vl);
            r = __riscv_vxor_vv_u8m2(r, RS_MASK_AND(acc, 2, X2, vl), vl);
            r = __riscv_vxor_vv_u8m2(r, RS_MASK_AND(acc, 1, X1, vl), vl);
            r = __riscv_vxor_vv_u8m2(r, RS_MASK_AND(acc, 0, X0, vl), vl);
            acc = __riscv_vxor_vx_u8m2(r, cdw[j], vl);
        }

        __riscv_vse16_v_u16m4(syndromes + i0, __riscv_vzext_vf2_u16m4(acc, vl), vl);
        i0 += vl;
    }
}

#undef RS_MASK_AND
#undef RS_XTIME

/* ── Scalar sub-functions ───────────────────────────────────────────────────
 *
 * Copied verbatim from vendor/hqc-ref/src/ref/reed_solomon.c.
 */

#if RS_IBM != 2
static uint16_t compute_elp(uint16_t *sigma, const uint16_t *syndromes)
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
    uint16_t deg_X, deg_X_sigma_p, dd, mu, i;

    sigma[0] = 1;
    for (mu = 0; mu < 2u * PARAM_DELTA; ++mu) {
        memcpy(sigma_copy, sigma, 2u * PARAM_DELTA);
        deg_sigma_copy = deg_sigma;

#if RS_IBM == 1
        (void)dd;
        for (i = 0; i <= mu + 1u && i <= PARAM_DELTA; ++i)
            sigma[i] = gf_mul(d_p, sigma[i]) ^ gf_mul(d, X_sigma_p[i]);
#else
        dd = gf_mul(d, gf_inverse(d_p));

        for (i = 1; i <= mu + 1u && i <= PARAM_DELTA; ++i)
            sigma[i] ^= gf_mul(dd, X_sigma_p[i]);
#endif

        deg_X        = mu - pp;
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
        for (i = PARAM_DELTA; i; --i)
            X_sigma_p[i] = (mask12 & sigma_copy[i - 1]) ^ (~mask12 & X_sigma_p[i - 1]);

        deg_sigma_p ^= mask12 & (deg_sigma_copy ^ deg_sigma_p);
#if RS_IBM == 3
        {
            uint64_t acc = syndromes[mu + 1];
            for (i = 1; i <= mu + 1u && i <= PARAM_DELTA; ++i)
                acc ^= rs_clmul(sigma[i], syndromes[mu + 1u - i]);
            d = rs_reduce(acc);
        }
#else
#if RS_IBM == 1
        d = gf_mul(sigma[0], syndromes[mu + 1]);
#else
        d = syndromes[mu + 1];
#endif
        for (i = 1; i <= mu + 1u && i <= PARAM_DELTA; ++i)
            d ^= gf_mul(sigma[i], syndromes[mu + 1u - i]);
#endif
    }
#if RS_IBM == 1
    {
        const uint16_t inv0 = gf_inverse(sigma[0]);
        for (i = 0; i <= PARAM_DELTA; ++i)
            sigma[i] = gf_mul(sigma[i], inv0);
    }
#endif
    return deg_sigma;
}
#endif /* RS_IBM != 2 */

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
