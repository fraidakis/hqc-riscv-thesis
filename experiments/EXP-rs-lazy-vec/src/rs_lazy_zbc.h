/* experiments/EXP-rs-lazy-vec/src/rs_lazy_zbc.h — the Tier 1 lazy-reduction RS stages
 * (EXP-rs-lazy, src/decode/reed_solomon_scalar.c at 57e8bbee) as static functions for
 * the Tier 2/3 decoders. Same code, renamed (rs_lazy_*), the syndrome input made const.
 * Needs parameters.h first. Constant time as in Tier 1: secrets only go through clmul,
 * XOR, AND and shifts; table indices and loop bounds are public. */
#ifndef RS_LAZY_ZBC_H
#define RS_LAZY_ZBC_H

#include <stddef.h>
#include <stdint.h>
#include "../../../src/decode/rs_elp_zbc.h"     /* rs_clmul64, rs_reduce */
#include "../../../src/decode/rs_lazy_tables.h" /* RS_SYN_PK, RS_EV_PK */

/* Packed reduction: four 15-bit carry-less products (or XORs of them) in 16-bit
 * lanes -> four field elements in the low bytes of the lanes. rs_reduce per lane:
 * x >> 8 < 2^7 and a 7-bit by 9-bit product stays inside its lane. */
#define RS_M8 0x00FF00FF00FF00FFull
static inline uint64_t rs_reduce4(uint64_t x) {
    uint64_t q = rs_clmul64((x >> 8) & RS_M8, PARAM_GF_POLY);
    q = rs_clmul64((q >> 8) & RS_M8, PARAM_GF_POLY);
    return (x ^ q) & RS_M8;
}

/* 2 * PARAM_DELTA syndromes; acc[g] lane l = sum_j cdw[j] * alpha^((4g+l+1) j), unreduced */
static __attribute__((unused)) void rs_lazy_syndromes(uint16_t *syndromes, const uint8_t *cdw) {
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
}

/* z(x), one reduction per coefficient */
static __attribute__((unused)) void rs_lazy_z_poly(uint16_t *z, const uint16_t *sigma, const uint16_t degree,
                           const uint16_t *syndromes) {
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

        uint64_t acc = 0;
        for (j = 1; j < i; ++j) {
            acc ^= rs_clmul64(sigma[j], syndromes[i - j - 1]);
        }
        z[i] ^= mask & rs_reduce(acc);
    }
}

/* sigma(x), sigma_odd(x), z(x) at the PARAM_K message positions, four per word
 * (RS_EV_PK), products summed unreduced and reduced once per sum */
static __attribute__((unused)) void rs_lazy_msg_evals(uint8_t *s_all, uint8_t *s_odd, uint8_t *z_val,
                              const uint16_t *sigma, const uint16_t *z) {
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
}

#endif /* RS_LAZY_ZBC_H */
