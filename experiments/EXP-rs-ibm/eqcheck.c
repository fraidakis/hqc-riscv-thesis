/* experiments/EXP-rs-ibm/eqcheck.c — iBM decoder (TU "new") against the shipped
 * decoder (TU "ship"), both built from eq_tu.c by run_eqcheck.sh.
 *
 * 1. compute_elp alone, on the same syndromes: the whole sigma array and the
 *    returned degree must be equal (the normalized iBM equals BM for every
 *    input, so this is checked on arbitrary syndromes too):
 *      - all-zero syndromes, each single nonzero syndrome position (value 1 and
 *        a random value), EQ_N runs of leading zero syndromes then random;
 *      - EQ_N uniform random syndrome vectors;
 *      - the syndromes of real received words: random message, RS encoding,
 *        e = 0..PARAM_DELTA+EQ_OVER errors (distinct positions, nonzero
 *        values), EQ_N each.
 * 2. reed_solomon_decode on those received words: outputs equal, and equal to
 *    the message for e <= PARAM_DELTA.
 * Prints "EQ L<level> OK <cases>" or "EQ L<level> FAIL ..."; exit 1 on failure. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "parameters.h"

#ifndef EQ_N
#define EQ_N 2000
#endif
#ifndef EQ_OVER
#define EQ_OVER 6
#endif

uint16_t elp_ship(uint16_t *sigma, const uint16_t *syndromes);
uint16_t elp_new(uint16_t *sigma, const uint16_t *syndromes);
void syn_ship(uint16_t *syndromes, uint8_t *cdw);
void rsd_ship(uint64_t *msg, uint64_t *cdw);
void rsd_new(uint64_t *msg, uint64_t *cdw);
void rse_ship(uint64_t *cdw, const uint64_t *msg);

#define NSYN (2 * PARAM_DELTA)
#define NSIG (1 << PARAM_FFT)

static uint64_t rs_ = 0x9e3779b97f4a7c15u;
static uint64_t rnd(void) { rs_ ^= rs_ << 13; rs_ ^= rs_ >> 7; rs_ ^= rs_ << 17; return rs_; }

static long cases, fails;

static void check_elp(const uint16_t *syn, const char *what) {
    uint16_t a[NSIG] = {0}, b[NSIG] = {0};
    uint16_t da = elp_ship(a, syn), db = elp_new(b, syn);
    cases++;
    if (da != db || memcmp(a, b, sizeof a)) {
        if (fails++ < 5) {
            printf("  elp mismatch (%s): deg %u vs %u; sigma", what, da, db);
            for (int i = 0; i <= PARAM_DELTA; i++) printf(" %u/%u", a[i], b[i]);
            printf("\n");
        }
    }
}

int main(void) {
    uint16_t syn[NSYN];
    long dec_cases = 0, dec_fails = 0, ok_beyond_ship = 0, ok_beyond_new = 0, n_beyond = 0;

    memset(syn, 0, sizeof syn);
    check_elp(syn, "zero");
    for (int p = 0; p < NSYN; p++) {
        memset(syn, 0, sizeof syn); syn[p] = 1; check_elp(syn, "unit");
        syn[p] = (uint16_t)(1 + rnd() % 255); check_elp(syn, "single");
    }
    for (int n = 0; n < EQ_N; n++) {
        int z = (int)(rnd() % NSYN);
        for (int i = 0; i < NSYN; i++) syn[i] = i < z ? 0 : (uint16_t)(rnd() & 0xFF);
        check_elp(syn, "leading-zero");
        for (int i = 0; i < NSYN; i++) syn[i] = (uint16_t)(rnd() & 0xFF);
        check_elp(syn, "random");
    }

    static uint64_t m[CEIL_DIVIDE(PARAM_K, 8)], cdw[VEC_N1_SIZE_64], cdw2[VEC_N1_SIZE_64];
    static uint64_t o1[CEIL_DIVIDE(PARAM_K, 8)], o2[CEIL_DIVIDE(PARAM_K, 8)];
    for (int e = 0; e <= PARAM_DELTA + EQ_OVER; e++) {
        for (int n = 0; n < EQ_N; n++) {
            memset(m, 0, sizeof m);
            uint8_t *mb = (uint8_t *)m, *c = (uint8_t *)cdw;
            for (int i = 0; i < PARAM_K; i++) mb[i] = (uint8_t)rnd();
            memset(cdw, 0, sizeof cdw);
            rse_ship(cdw, m);
            uint8_t pos[PARAM_N1];
            for (int i = 0; i < PARAM_N1; i++) pos[i] = (uint8_t)i;
            for (int i = 0; i < e; i++) {
                int j = i + (int)(rnd() % (uint64_t)(PARAM_N1 - i));
                uint8_t t = pos[i]; pos[i] = pos[j]; pos[j] = t;
                c[pos[i]] ^= (uint8_t)(1 + rnd() % 255);
            }
            uint8_t cb[PARAM_N1];
            memcpy(cb, cdw, PARAM_N1);
            memset(syn, 0, sizeof syn);
            syn_ship(syn, cb);
            check_elp(syn, "codeword");

            memset(o1, 0, sizeof o1); memset(o2, 0, sizeof o2);
            memcpy(cdw2, cdw, sizeof cdw); rsd_ship(o1, cdw2);
            memcpy(cdw2, cdw, sizeof cdw); rsd_new(o2, cdw2);
            dec_cases++;
            int eq = !memcmp(o1, o2, PARAM_K);
            int ok1 = !memcmp(o1, m, PARAM_K), ok2 = !memcmp(o2, m, PARAM_K);
            if (!eq || (e <= PARAM_DELTA && !(ok1 && ok2))) {
                if (dec_fails++ < 5) printf("  decode mismatch e=%d eq=%d ok_ship=%d ok_new=%d\n", e, eq, ok1, ok2);
            }
            if (e > PARAM_DELTA) { n_beyond++; ok_beyond_ship += ok1; ok_beyond_new += ok2; }
        }
    }
    printf("EQ L%d %s elp %ld cases (%ld fail), decode %ld cases (%ld fail); beyond capacity "
           "%ld words, decoded to the message: ship %ld, new %ld\n",
           SECURITY_LEVEL, (fails || dec_fails) ? "FAIL" : "OK", cases, fails, dec_cases, dec_fails,
           n_beyond, ok_beyond_ship, ok_beyond_new);
    return (fails || dec_fails) ? 1 : 0;
}
