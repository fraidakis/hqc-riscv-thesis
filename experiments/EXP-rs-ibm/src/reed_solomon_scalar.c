/* src/decode/reed_solomon_scalar.c
 *
 * Vendor RS decoder (vendor/hqc-ref src/ref/reed_solomon.c, commit f46e542)
 * with message-only error correction (EXP-rs-msg-only): roots and error
 * values are computed at the PARAM_K message positions only, which replaces
 * the additive FFT over all 2^PARAM_M field elements (compute_roots, vendor
 * fft.c) and the Forney step over all PARAM_N1 positions
 * (compute_error_values, correct_errors). Secret masks go through
 * ct_mask_nonzero_u32 (value barriers), since GCC otherwise turns masked
 * selects on secrets into branches (scripts/test/run_ct_trace.sh). Used by
 * the scalar_zb track; scalar_ref keeps the vendor file as the unmodified
 * baseline. Pre-change copy:
 * experiments/dropped/snapshots/reed_solomon_pre_msgonly/.
 */
/**
 * @file reed_solomon.c
 * @brief Constant time implementation of Reed-Solomon codes
 */

#include "reed_solomon.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto_memset.h"
#include "gf.h"
#include "parameters.h"
#include "ct_barrier.h"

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
#ifdef VERBOSE
#include <stdbool.h>
#include <stdio.h>
#endif

static uint16_t mod(uint16_t i, uint16_t modulus);
static void compute_syndromes(uint16_t *syndromes, uint8_t *cdw);
#if RS_IBM != 2
static uint16_t compute_elp(uint16_t *sigma, const uint16_t *syndromes);
#endif
static void compute_z_poly(uint16_t *z, const uint16_t *sigma, const uint16_t degree, const uint16_t *syndromes);
static void compute_msg_evals(uint8_t *s_all, uint8_t *s_odd, uint8_t *z_val, const uint16_t *sigma, const uint16_t *z);
static void correct_msg_errors(uint8_t *out, const uint8_t *cdw_bytes, const uint8_t *s_all, const uint8_t *s_odd, const uint8_t *z_val);

/**
 * Returns i modulo the given modulus.
 * i must be less than 2*modulus.
 * Therefore, the return value is either i or i-modulus.
 * @returns i mod (modulus)
 * @param[in] i The integer whose modulo is taken
 * @param[in] modulus The modulus
 */
static uint16_t mod(uint16_t i, uint16_t modulus) {
    uint16_t tmp = i - modulus;

    // mask = 0xffff if(i < PARAM_GF_MUL_ORDER)
    int16_t mask = -(tmp >> 15);

    return tmp + (mask & modulus);
}

/**
 * @brief Computes the generator polynomial of the primitive Reed-Solomon code with given parameters.
 *
 * Code length is 2^m-1. <br>
 * PARAM_DELTA is the targeted correction capacity of the code
 * and receives the real correction capacity (which is at least equal to the target). <br>
 * gf_exp and gf_log are arrays giving antilog and log of GF(2^m) elements.
 *
 * @param[out] poly Array of size (2*PARAM_DELTA + 1) receiving the coefficients of the generator polynomial
 */
void compute_generator_poly(uint16_t *poly) {
    poly[0] = 1;
    int tmp_degree = 0;

    for (uint16_t i = 1; i < (2 * PARAM_DELTA + 1); ++i) {
        for (size_t j = tmp_degree; j; --j) {
            poly[j] = gf_exp[mod(gf_log[poly[j]] + i, PARAM_GF_MUL_ORDER)] ^ poly[j - 1];
        }

        poly[0] = gf_exp[mod(gf_log[poly[0]] + i, PARAM_GF_MUL_ORDER)];
        poly[++tmp_degree] = 1;
    }

    printf("\n");
    for (int i = 0; i < (PARAM_G); ++i) {
        printf("%d, ", poly[i]);
    }
    printf("\n");
}

/**
 * @brief Encodes a message message of PARAM_K bits to a Reed-Solomon codeword codeword of PARAM_N1 bytes
 *
 * Following @cite lin1983error (Chapter 4 - Cyclic Codes),
 * We perform a systematic encoding using a linear (PARAM_N1 - PARAM_K)-stage shift register
 * with feedback connections based on the generator polynomial PARAM_RS_POLY of the Reed-Solomon code.
 *
 * @param[out] cdw Array of size VEC_N1_SIZE_64 receiving the encoded message
 * @param[in] msg Array of size VEC_K_SIZE_64 storing the message
 */
void reed_solomon_encode(uint64_t *cdw, const uint64_t *msg) {
    size_t i, j, k;
    uint8_t gate_value = 0;

    uint16_t tmp[PARAM_G] = {0};
    uint16_t PARAM_RS_POLY[] = {RS_POLY_COEFS};

    uint8_t msg_bytes[PARAM_K] = {0};
    uint8_t cdw_bytes[PARAM_N1] = {0};

    memcpy(msg_bytes, msg, PARAM_K);

    for (i = 0; i < PARAM_K; ++i) {
        gate_value = msg_bytes[PARAM_K - 1 - i] ^ cdw_bytes[PARAM_N1 - PARAM_K - 1];

        for (j = 0; j < PARAM_G; ++j) {
            tmp[j] = gf_mul(gate_value, PARAM_RS_POLY[j]);
        }

        for (k = PARAM_N1 - PARAM_K - 1; k; --k) {
            cdw_bytes[k] = cdw_bytes[k - 1] ^ tmp[k];
        }

        cdw_bytes[0] = tmp[0];
    }

    memcpy(cdw_bytes + PARAM_N1 - PARAM_K, msg_bytes, PARAM_K);
    memcpy(cdw, cdw_bytes, PARAM_N1);
}

/**
 * @brief Computes 2 * PARAM_DELTA syndromes
 *
 * @param[out] syndromes Array of size 2 * PARAM_DELTA receiving the computed syndromes
 * @param[in] cdw Array of size PARAM_N1 storing the received vector
 */
void compute_syndromes(uint16_t *syndromes, uint8_t *cdw) {
    for (size_t i = 0; i < 2 * PARAM_DELTA; ++i) {
        for (size_t j = 1; j < PARAM_N1; ++j) {
            syndromes[i] ^= gf_mul(cdw[j], alpha_ij_pow[i][j - 1]);
        }
        syndromes[i] ^= cdw[0];
    }
}

/**
 * @brief Computes the error locator polynomial (ELP) sigma
 *
 * This is a constant time implementation of Berlekamp's algorithm (see @cite lin1983error (Chapter 6 - BCH
 * Codes). <br> We use the letter p for rho which is initialized at -1. <br> The array X_sigma_p represents the
 * polynomial X^(mu-rho)*sigma_p(X). <br> Instead of maintaining a list of sigmas, we update in place both sigma and
 * X_sigma_p. <br> sigma_copy serves as a temporary save of sigma in case X_sigma_p needs to be updated. <br> We can
 * properly correct only if the degree of sigma does not exceed PARAM_DELTA. This means only the first PARAM_DELTA + 1
 * coefficients of sigma are of value and we only need to save its first PARAM_DELTA - 1 coefficients.
 *
 * @returns the degree of the ELP sigma
 * @param[out] sigma Array of size (at least) PARAM_DELTA receiving the ELP
 * @param[in] syndromes Array of size (at least) 2*PARAM_DELTA storing the syndromes
 */
#if RS_IBM != 2
static uint16_t compute_elp(uint16_t *sigma, const uint16_t *syndromes) {
    uint16_t deg_sigma = 0;
    uint16_t deg_sigma_p = 0;
    uint16_t deg_sigma_copy = 0;
    uint16_t sigma_copy[PARAM_DELTA + 1] = {0};
    uint16_t X_sigma_p[PARAM_DELTA + 1] = {0, 1};
    uint16_t pp = (uint16_t)-1;  // 2*rho
    uint16_t d_p = 1;
    uint16_t d = syndromes[0];

    uint16_t mask1, mask2, mask12;
    uint16_t deg_X, deg_X_sigma_p;
    uint16_t dd;
    uint16_t mu;

    uint16_t i;

    sigma[0] = 1;
    for (mu = 0; (mu < (2 * PARAM_DELTA)); ++mu) {
        // Save sigma in case we need it to update X_sigma_p
        memcpy(sigma_copy, sigma, 2 * (PARAM_DELTA));
        deg_sigma_copy = deg_sigma;

#if RS_IBM == 1
        (void)dd;
        for (i = 0; (i <= mu + 1) && (i <= PARAM_DELTA); ++i) {
            sigma[i] = gf_mul(d_p, sigma[i]) ^ gf_mul(d, X_sigma_p[i]);
        }
#else
        dd = gf_mul(d, gf_inverse(d_p));

        for (i = 1; (i <= mu + 1) && (i <= PARAM_DELTA); ++i) {
            sigma[i] ^= gf_mul(dd, X_sigma_p[i]);
        }
#endif

        deg_X = mu - pp;
        deg_X_sigma_p = deg_X + deg_sigma_p;

        // mask1 = 0xffff if(d != 0) and 0 otherwise
        mask1 = -((uint16_t)-d >> 15);

        // mask2 = 0xffff if(deg_X_sigma_p > deg_sigma) and 0 otherwise
        mask2 = -((uint16_t)(deg_sigma - deg_X_sigma_p) >> 15);

        // mask12 = 0xffff if the deg_sigma increased and 0 otherwise
        volatile uint16_t mask12__ = mask1 & mask2;
        mask12 = mask12__;
        deg_sigma ^= mask12 & (deg_X_sigma_p ^ deg_sigma);

        if (mu == (2 * PARAM_DELTA - 1)) {
            break;
        }

        pp ^= mask12 & (mu ^ pp);
        d_p ^= mask12 & (d ^ d_p);
        for (i = PARAM_DELTA; i; --i) {
            X_sigma_p[i] = (mask12 & sigma_copy[i - 1]) ^ (~mask12 & X_sigma_p[i - 1]);
        }

        deg_sigma_p ^= mask12 & (deg_sigma_copy ^ deg_sigma_p);
#if RS_IBM == 3
        {
            uint64_t acc = syndromes[mu + 1];
            for (i = 1; (i <= mu + 1) && (i <= PARAM_DELTA); ++i) {
                acc ^= rs_clmul(sigma[i], syndromes[mu + 1 - i]);
            }
            d = rs_reduce(acc);
        }
#else
#if RS_IBM == 1
        d = gf_mul(sigma[0], syndromes[mu + 1]);
#else
        d = syndromes[mu + 1];
#endif

        for (i = 1; (i <= mu + 1) && (i <= PARAM_DELTA); ++i) {
            d ^= gf_mul(sigma[i], syndromes[mu + 1 - i]);
        }
#endif
    }
#if RS_IBM == 1

    const uint16_t inv0 = gf_inverse(sigma[0]);
    for (i = 0; i <= PARAM_DELTA; ++i) {
        sigma[i] = gf_mul(sigma[i], inv0);
    }
#endif

    return deg_sigma;
}
#endif /* RS_IBM != 2 */

/**
 * @brief Computes the polynomial z(x)
 *
 * See @cite lin1983error (Chapter 6 - BCH Codes) for more details.
 *
 * @param[out] z Array of PARAM_DELTA + 1 elements receiving the polynomial z(x)
 * @param[in] sigma Array of 2^PARAM_FFT elements storing the error locator polynomial
 * @param[in] degree Integer that is the degree of polynomial sigma
 * @param[in] syndromes Array of 2 * PARAM_DELTA storing the syndromes
 */
static void compute_z_poly(uint16_t *z, const uint16_t *sigma, const uint16_t degree, const uint16_t *syndromes) {
    size_t i, j;
    uint16_t mask;

    z[0] = 1;

    for (i = 1; i < PARAM_DELTA + 1; ++i) {
        mask = -((uint16_t)(i - degree - 1) >> 15);
        z[i] = mask & sigma[i];
    }

    z[1] ^= syndromes[0];

    for (i = 2; i <= PARAM_DELTA; ++i) {
        mask = -((uint16_t)(i - degree - 1) >> 15);
        z[i] ^= mask & syndromes[i - 1];

        for (j = 1; j < i; ++j) {
            z[i] ^= mask & gf_mul(sigma[j], syndromes[i - j - 1]);
        }
    }
}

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

/**
 * @brief Evaluates sigma and z(x) at the message positions
 *
 * For i < PARAM_K and x = alpha^{-(RS_MSG_P0 + i)}: s_all[i] = sigma(x),
 * s_odd[i] = sigma_odd(x) (the odd-degree terms) and z_val[i] = z(x), by
 * Horner in y = x^2 for the even and odd parts. The points are public; the
 * coefficients are secret and only go through gf_mul and XOR.
 *
 * @param[out] s_all Array of PARAM_K elements receiving sigma(x)
 * @param[out] s_odd Array of PARAM_K elements receiving sigma_odd(x)
 * @param[out] z_val Array of PARAM_K elements receiving z(x)
 * @param[in] sigma Array of 2^PARAM_FFT elements storing the error locator polynomial
 * @param[in] z Array of PARAM_DELTA + 1 elements storing the polynomial z(x)
 */
static void compute_msg_evals(uint8_t *s_all, uint8_t *s_odd, uint8_t *z_val,
                              const uint16_t *sigma, const uint16_t *z) {
    for (size_t i = 0; i < PARAM_K; ++i) {
        const uint16_t x = gf_exp[PARAM_GF_MUL_ORDER - (RS_MSG_P0 + i)];
        const uint16_t y = gf_mul(x, x);
        uint16_t e = sigma[RS_EVEN_TOP];
        for (int j = RS_EVEN_TOP - 2; j >= 0; j -= 2)
            e = gf_mul(e, y) ^ sigma[j];
        uint16_t o = sigma[RS_ODD_TOP];
        for (int j = RS_ODD_TOP - 2; j >= 1; j -= 2)
            o = gf_mul(o, y) ^ sigma[j];
        o = gf_mul(o, x);
        uint16_t zz = z[PARAM_DELTA];
        for (int j = PARAM_DELTA - 1; j >= 0; --j)
            zz = gf_mul(zz, x) ^ z[j];
        s_all[i] = (uint8_t)(e ^ o);
        s_odd[i] = (uint8_t)o;
        z_val[i] = (uint8_t)zz;
    }
}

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
    compute_syndromes(syndromes, cdw_bytes);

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

#ifdef VERBOSE
    printf("\n\nThe syndromes: ");
    for (size_t i = 0; i < 2 * PARAM_DELTA; ++i) {
        printf("%u ", syndromes[i]);
    }
    printf("\n\nThe error locator polynomial: sigma(x) = ");
    bool first_coeff = true;
    if (sigma[0]) {
        printf("%u", sigma[0]);
        first_coeff = false;
    }
    for (size_t i = 1; i < (1 << PARAM_FFT); ++i) {
        if (sigma[i] == 0)
            continue;
        if (!first_coeff)
            printf(" + ");
        first_coeff = false;
        if (sigma[i] != 1)
            printf("%u ", sigma[i]);
        if (i == 1)
            printf("x");
        else
            printf("x^%zu", i);
    }
    if (first_coeff)
        printf("0");

    printf("\n\nThe polynomial: z(x) = ");
    bool first_coeff_1 = true;
    if (z[0]) {
        printf("%u", z[0]);
        first_coeff_1 = false;
    }
    for (size_t i = 1; i < (PARAM_DELTA + 1); ++i) {
        if (z[i] == 0)
            continue;
        if (!first_coeff_1)
            printf(" + ");
        first_coeff_1 = false;
        if (z[i] != 1)
            printf("%u ", z[i]);
        if (i == 1)
            printf("x");
        else
            printf("x^%zu", i);
    }
    if (first_coeff_1)
        printf("0");

    printf("\n\nThe pairs of (message error positions, error values): ");
    for (size_t i = 0; i < PARAM_K; ++i) {
        if (out[i] != cdw_bytes[RS_MSG_P0 + i]) {
            printf("(%zu, %d) ", RS_MSG_P0 + i, out[i] ^ cdw_bytes[RS_MSG_P0 + i]);
        }
    }
    printf("\n");
#endif

    // Zeroize sensitive data
    memset_zero(cdw_bytes, sizeof cdw_bytes);
    memset_zero(out, sizeof out);
}
