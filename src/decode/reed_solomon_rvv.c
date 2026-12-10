/* src/decode/reed_solomon_rvv.c
 *
 * Phase 3b — RVV-accelerated Reed-Solomon decoder for HQC.
 *
 * Status:
 *   Axis A — compute_syndromes: vectorised, constant-time (Horner over all
 *            syndromes at once, bit-sliced GF(2^8) multiply; see below).
 *            Pure RVV (no Zvbc/Zvbb dependency). Compiled with rv64gcv_zbc
 *            (scalar Zbc for gf_mul in fallback axes).
 *   Axis B — compute_elp (Berlekamp-Massey): scalar fallback (sequential by design).
 *   Axis C — compute_roots / fft_rec: scalar fallback.
 *   Axis D — compute_error_values (Forney): scalar fallback.
 *
 * History: Axis A originally used gf_log/gf_exp gathers (vluxei16) indexed by
 * codeword symbols, i.e. secret-dependent memory addresses during
 * decapsulation.  Replaced by the table-free formulation below.
 *
 * All remaining sub-functions (ELP, roots, z-poly, error values, correction)
 * are copied verbatim from vendor/hqc-ref/src/ref/reed_solomon.c.  Once Axis B
 * and Axis C are implemented they will replace these copies.
 *
 * Interface (unchanged from the scalar reference):
 *   void reed_solomon_decode(uint64_t *msg, uint64_t *cdw);
 */

#include <stdint.h>
#include <string.h>
#include <riscv_vector.h>

#include "reed_solomon.h"   /* alpha_ij_pow (level-specific) */
#include "gf.h"             /* gf_mul, gf_inverse, gf_exp, gf_log */
#include "fft.h"            /* fft, fft_retrieve_error_poly */
#include "parameters.h"     /* PARAM_DELTA, PARAM_N1, PARAM_M, PARAM_FFT, PARAM_K, PARAM_G */
#include "crypto_memset.h"  /* memset_zero */
#include "ct_barrier.h"     /* ct_mask_nonzero_u32 */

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

/* ── Scalar fallback sub-functions ──────────────────────────────────────────
 *
 * Copied verbatim from vendor/hqc-ref/src/ref/reed_solomon.c.
 * These will be replaced incrementally as Axes B, C, D are implemented.
 */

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

        dd = gf_mul(d, gf_inverse(d_p));

        for (i = 1; i <= mu + 1u && i <= PARAM_DELTA; ++i)
            sigma[i] ^= gf_mul(dd, X_sigma_p[i]);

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
        d = syndromes[mu + 1];
        for (i = 1; i <= mu + 1u && i <= PARAM_DELTA; ++i)
            d ^= gf_mul(sigma[i], syndromes[mu + 1u - i]);
    }
    return deg_sigma;
}

static void compute_roots(uint8_t *error, uint16_t *sigma)
{
    uint16_t w[1 << PARAM_M] = {0};
    fft(w, sigma, PARAM_DELTA + 1);
    fft_retrieve_error_poly(error, w);
}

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

static void compute_error_values(uint16_t *error_values,
                                 const uint16_t *z, const uint8_t *error)
{
    uint16_t beta_j[PARAM_DELTA]     = {0};
    uint16_t e_j[PARAM_DELTA]        = {0};
    uint16_t delta_counter, delta_real_value, found;
    uint16_t mask1, mask2, tmp1, tmp2, inverse, inverse_power_j;

    delta_counter = 0;
    for (size_t i = 0; i < PARAM_N1; i++) {
        found = 0;
        mask1 = (uint16_t)ct_mask_nonzero_u32(error[i]);
        for (size_t j = 0; j < PARAM_DELTA; j++) {
            mask2 = (uint16_t)~ct_mask_nonzero_u32((uint32_t)j ^ delta_counter);
            beta_j[j] += mask1 & mask2 & gf_exp[i];
            found      += mask1 & mask2 & 1u;
        }
        delta_counter += found;
    }
    delta_real_value = delta_counter;

    for (size_t i = 0; i < PARAM_DELTA; ++i) {
        tmp1 = 1; tmp2 = 1;
        inverse        = gf_inverse(beta_j[i]);
        inverse_power_j = 1;
        for (size_t j = 1; j <= PARAM_DELTA; ++j) {
            inverse_power_j = gf_mul(inverse_power_j, inverse);
            tmp1 ^= gf_mul(inverse_power_j, z[j]);
        }
        for (size_t k = 1; k < PARAM_DELTA; ++k) {
            // (i + k) % PARAM_DELTA without a division (div/rem is not on the
            // Zkt list): i, k < PARAM_DELTA, so one subtraction suffices.
            size_t ik = i + k;
            ik -= (ik >= PARAM_DELTA) ? PARAM_DELTA : 0;
            tmp2 = gf_mul(tmp2, 1u ^ gf_mul(inverse, beta_j[ik]));
        }
        mask1  = (uint16_t)(((int16_t)i - delta_real_value) >> 15);
        e_j[i] = mask1 & gf_mul(tmp1, gf_inverse(tmp2));
    }

    delta_counter = 0;
    for (size_t i = 0; i < PARAM_N1; ++i) {
        found = 0;
        mask1 = (uint16_t)ct_mask_nonzero_u32(error[i]);
        for (size_t j = 0; j < PARAM_DELTA; j++) {
            mask2 = (uint16_t)~ct_mask_nonzero_u32((uint32_t)j ^ delta_counter);
            error_values[i] += mask1 & mask2 & e_j[j];
            found            += mask1 & mask2 & 1u;
        }
        delta_counter += found;
    }
}

static void correct_errors(uint8_t *cdw, const uint16_t *error_values)
{
    for (size_t i = 0; i < PARAM_N1; ++i)
        cdw[i] ^= (uint8_t)error_values[i];
}

/* ── Public entry point ──────────────────────────────────────────────────────
 *
 * Drop-in replacement for reed_solomon_decode() in reed_solomon.c.
 * Axis A (syndromes) is vectorised; all other axes remain scalar for now.
 */
void reed_solomon_decode(uint64_t *msg, uint64_t *cdw)
{
    uint8_t  cdw_bytes[PARAM_N1]         = {0};
    uint16_t syndromes[2 * PARAM_DELTA]  = {0};
    uint16_t sigma[1 << PARAM_FFT]       = {0};
    uint8_t  error[1 << PARAM_M]         = {0};
    uint16_t z[PARAM_N1]                 = {0};
    uint16_t error_values[PARAM_N1]      = {0};
    uint16_t deg;

    memcpy(cdw_bytes, cdw, PARAM_N1);

    /* Axis A — vectorised syndrome computation */
    compute_syndromes_rvv(syndromes, cdw_bytes);

    /* Axis B (scalar fallback) — error locator polynomial via Berlekamp-Massey */
    deg = compute_elp(sigma, syndromes);

    /* Axis C (scalar fallback) — root finding via additive FFT */
    compute_roots(error, sigma);

    /* Axis D (scalar fallback) — Forney formula */
    compute_z_poly(z, sigma, deg, syndromes);
    compute_error_values(error_values, z, error);
    correct_errors(cdw_bytes, error_values);

    memcpy(msg, cdw_bytes + (PARAM_G - 1), PARAM_K);
    memset_zero(cdw_bytes, sizeof cdw_bytes);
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
