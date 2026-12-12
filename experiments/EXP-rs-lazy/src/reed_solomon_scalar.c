/* experiments/EXP-rs-lazy/src/reed_solomon_scalar.c — copy of src/decode/reed_solomon_scalar.c
 * with lazy-reduction clmul in the syndromes, z(x) and the message evaluations
 * (EXP-rs-lazy). RS_LAZY is a bit mask (default 7):
 *   1  compute_syndromes: four syndromes per clmul (packed powers, RS_SYN_PK), one
 *      packed reduction per four syndromes at the end
 *   2  compute_msg_evals: sigma_even, sigma_odd and z evaluated as sums
 *      sum_j c_j x^j with packed public powers (RS_EV_PK), four positions per clmul,
 *      one packed reduction per sum (no Horner chains)
 *   4  compute_z_poly: each z_i is one unreduced clmul sum, reduced once
 * Cleared bits keep the code shipped before EXP-rs-lazy. Tables:
 * src/decode/rs_lazy_tables.h (scripts/gen/gen_rs_lazy_tables.py). Promoted
 * 2026-12-12 with RS_LAZY=7: src/decode/reed_solomon_scalar.c.
 *
 * Shipped file header:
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
 *
 * The error locator polynomial comes from compute_elp_zbc (rs_elp_zbc.h,
 * EXP-rs-ibm): Berlekamp-Massey without per-iteration inversions, with Zbc
 * clmul and one reduction per sum, sigma bit-exact with the vendor's. Copy
 * before that change: experiments/dropped/snapshots/reed_solomon_pre_ibm/.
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
#include "../../../src/decode/rs_elp_zbc.h"   /* compute_elp_zbc, rs_clmul64, rs_reduce */
#include "../../../src/decode/rs_lazy_tables.h"

#ifndef RS_LAZY
#define RS_LAZY 7
#endif

/* Packed reduction: four 15-bit carry-less products (or XORs of them) in 16-bit
 * lanes -> four field elements in the low bytes of the lanes. rs_reduce per lane:
 * x >> 8 < 2^7 and a 7-bit by 9-bit product stays inside its lane. */
#define RS_M8 0x00FF00FF00FF00FFull
static inline uint64_t rs_reduce4(uint64_t x) {
    uint64_t q = rs_clmul64((x >> 8) & RS_M8, PARAM_GF_POLY);
    q = rs_clmul64((q >> 8) & RS_M8, PARAM_GF_POLY);
    return (x ^ q) & RS_M8;
}
#ifdef VERBOSE
#include <stdbool.h>
#include <stdio.h>
#endif

static uint16_t mod(uint16_t i, uint16_t modulus);
static void compute_syndromes(uint16_t *syndromes, uint8_t *cdw);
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
#if RS_LAZY & 1
    /* acc[g] lane l = sum_j cdw[j] * alpha^((4g+l+1) j), unreduced */
    uint64_t acc[RS_SYN_G] = {0};
    for (size_t j = 1; j < PARAM_N1; ++j) {
        const uint64_t c = cdw[j];
#pragma GCC unroll 16
        for (size_t g = 0; g < RS_SYN_G; ++g) {
            acc[g] ^= rs_clmul64(RS_SYN_PK[j - 1][g], c);
        }
    }
    for (size_t g = 0; g < RS_SYN_G; ++g) {
        const uint64_t r = rs_reduce4(acc[g]);
        for (size_t l = 0; l < 4 && 4 * g + l < 2 * PARAM_DELTA; ++l) {
            syndromes[4 * g + l] = (uint16_t)((r >> (16 * l)) & 0xFF) ^ cdw[0];
        }
    }
#else
    for (size_t i = 0; i < 2 * PARAM_DELTA; ++i) {
        for (size_t j = 1; j < PARAM_N1; ++j) {
            syndromes[i] ^= gf_mul(cdw[j], alpha_ij_pow[i][j - 1]);
        }
        syndromes[i] ^= cdw[0];
    }
#endif
}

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

#if RS_LAZY & 4
        uint64_t acc = 0;
        for (j = 1; j < i; ++j) {
            acc ^= rs_clmul64(sigma[j], syndromes[i - j - 1]);
        }
        z[i] ^= mask & rs_reduce(acc);
#else
        for (j = 1; j < i; ++j) {
            z[i] ^= mask & gf_mul(sigma[j], syndromes[i - j - 1]);
        }
#endif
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
#if RS_LAZY & 2
    /* lane l of group g: position i = 4g+l; sums over j of c_j * x_i^j, unreduced */
    uint64_t ae[RS_EV_G] = {0}, ao[RS_EV_G] = {0}, az[RS_EV_G] = {0};
    for (size_t j = 0; j <= PARAM_DELTA; j += 2) {
        const uint64_t c = sigma[j];
#pragma GCC unroll 8
        for (size_t g = 0; g < RS_EV_G; ++g) ae[g] ^= rs_clmul64(RS_EV_PK[j][g], c);
    }
    for (size_t j = 1; j <= PARAM_DELTA; j += 2) {
        const uint64_t c = sigma[j];
#pragma GCC unroll 8
        for (size_t g = 0; g < RS_EV_G; ++g) ao[g] ^= rs_clmul64(RS_EV_PK[j][g], c);
    }
    for (size_t j = 0; j <= PARAM_DELTA; ++j) {
        const uint64_t c = z[j];
#pragma GCC unroll 8
        for (size_t g = 0; g < RS_EV_G; ++g) az[g] ^= rs_clmul64(RS_EV_PK[j][g], c);
    }
    for (size_t g = 0; g < RS_EV_G; ++g) {
        const uint64_t ro = rs_reduce4(ao[g]);
        const uint64_t ra = rs_reduce4(ae[g]) ^ ro;
        const uint64_t rz = rs_reduce4(az[g]);
        for (size_t l = 0; l < 4; ++l) {
            s_all[4 * g + l] = (uint8_t)(ra >> (16 * l));
            s_odd[4 * g + l] = (uint8_t)(ro >> (16 * l));
            z_val[4 * g + l] = (uint8_t)(rz >> (16 * l));
        }
    }
#else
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
#endif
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
    deg = compute_elp_zbc(sigma, syndromes);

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
