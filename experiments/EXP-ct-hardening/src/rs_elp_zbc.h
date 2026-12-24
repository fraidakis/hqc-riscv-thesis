/* src/decode/rs_elp_zbc.h — inversion-free Berlekamp-Massey with Zbc clmul
 * and lazy reduction (EXP-rs-ibm), shared by the scalar, rvv and zvbc RS
 * decoders. Include after parameters.h, gf.h and <string.h>. Pre-change
 * decoders (vendor BM with a per-iteration inversion; the zvbc one with
 * Zvbc inner loops): experiments/dropped/snapshots/reed_solomon_pre_ibm/.
 *
 * Same algorithm, masks and degree bookkeeping as the vendor compute_elp
 * (constant-time Berlekamp, rho = -1 start, X_sigma_p = X^(mu-rho) sigma_rho),
 * with two changes:
 *   - No per-iteration inversion (Reed-Shih-Truong iBM): the update is
 *     sigma <- d_p * sigma + d * X_sigma_p over every coefficient, d_p being
 *     the discrepancy saved with X_sigma_p, and the discrepancy includes the
 *     sigma[0] * S[mu+1] term. Then sigma = c * sigma_BM with c the product of
 *     the saved d_p, all nonzero (d_p starts at 1 and only takes nonzero d), so
 *     one gf_inverse(sigma[0]) at the end returns the vendor sigma exactly, for
 *     every input.
 *   - Products by Zbc clmul, reduced once per sum: each sigma coefficient takes
 *     one reduction for its two products, the discrepancy one for the XOR of
 *     all its products. A product of two field elements, and any XOR of them,
 *     has degree <= 14; rs_reduce (single-pass Barrett with mu = PARAM_GF_POLY,
 *     as the Zvbc decoder's vector reduction) is exact for every 15-bit
 *     input. All operands are reduced field elements (< 256).
 * Constant time: loop bounds depend on mu only (public); secrets go through
 * clmul, shifts, XOR, AND and the vendor's masks (mask12 through a volatile).
 * clmul is in Zkt. */
#ifndef RS_ELP_ZBC_H
#define RS_ELP_ZBC_H

#ifdef __riscv_zbc
#include <riscv_bitmanip.h>
static inline uint64_t rs_clmul64(uint64_t a, uint64_t b) {
    return __riscv_clmul_64(a, b);
}
#else
/* Without Zbc (the software-gf_mul decode-bench baseline, run_bench.sh
 * --decode ref, and host builds): carry-less product of two operands below
 * 2^16, with masks only. Not used by any shipped variant. */
static inline uint64_t rs_clmul64(uint64_t a, uint64_t b) {
    uint64_t r = 0;
    for (unsigned i = 0; i < 16; i++) {
        r ^= (a << i) & (0 - ((b >> i) & 1u));
    }
    return r;
}
#endif

static inline uint64_t rs_clmul(uint16_t a, uint16_t b) {
    return rs_clmul64((uint64_t)a, (uint64_t)b);
}

static inline uint16_t rs_reduce(uint64_t x) {
    uint64_t q = rs_clmul64(rs_clmul64(x >> 8, PARAM_GF_POLY) >> 8, PARAM_GF_POLY);
    return (uint16_t)((x ^ q) & 0xFFu);
}

/**
 * @brief Computes the error locator polynomial sigma (inversion-free, Zbc)
 *
 * @returns the degree of sigma
 * @param[out] sigma Array of 2^PARAM_FFT zero-initialized elements receiving sigma
 * @param[in] syndromes Array of 2 * PARAM_DELTA syndromes
 */
static uint16_t compute_elp_zbc(uint16_t *sigma, const uint16_t *syndromes) {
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
    uint16_t mu, i;

    sigma[0] = 1;
    for (mu = 0; mu < 2 * PARAM_DELTA; ++mu) {
        memcpy(sigma_copy, sigma, 2 * (PARAM_DELTA));
        deg_sigma_copy = deg_sigma;

        // sigma <- d_p * sigma + d * X_sigma_p (X_sigma_p[0] = 0)
        for (i = 0; (i <= mu + 1) && (i <= PARAM_DELTA); ++i) {
            sigma[i] = rs_reduce(rs_clmul(d_p, sigma[i]) ^ rs_clmul(d, X_sigma_p[i]));
        }

        deg_X = mu - pp;
        deg_X_sigma_p = deg_X + deg_sigma_p;

        // mask1 = 0xffff if(d != 0) and 0 otherwise
        mask1 = HARDEN_MASK16(-((uint16_t)-d >> 15));

        // mask2 = 0xffff if(deg_X_sigma_p > deg_sigma) and 0 otherwise
        mask2 = HARDEN_MASK16(-((uint16_t)(deg_sigma - deg_X_sigma_p) >> 15));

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

        // d = sum_{i=0}^{min(mu+1, delta)} sigma[i] * S[mu+1-i], one reduction
        uint64_t acc = rs_clmul(sigma[0], syndromes[mu + 1]);
        for (i = 1; (i <= mu + 1) && (i <= PARAM_DELTA); ++i) {
            acc ^= rs_clmul(sigma[i], syndromes[mu + 1 - i]);
        }
        d = rs_reduce(acc);
    }

    // sigma <- sigma / sigma[0]
    const uint16_t inv0 = gf_inverse(sigma[0]);
    for (i = 0; i <= PARAM_DELTA; ++i) {
        sigma[i] = rs_reduce(rs_clmul(sigma[i], inv0));
    }

    HARDEN_CLEAR(sigma_copy);
    HARDEN_CLEAR(X_sigma_p);
    return deg_sigma;
}

#endif /* RS_ELP_ZBC_H */
