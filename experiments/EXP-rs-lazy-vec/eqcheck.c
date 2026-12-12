/* experiments/EXP-rs-lazy-vec/eqcheck.c (copy of EXP-rs-lazy's) — lazy-reduction stages (TU "new") against the
 * shipped Tier 2/3 decoder (TU "ship"), both built from eq_tu.c by run_eqcheck.sh.
 * Each stage is an identity of polynomial arithmetic, so it is checked on arbitrary
 * inputs, not only on decodable words:
 *   syndromes  all-zero word, each single nonzero byte (1 and random), EQ_N uniform
 *              random words: all 2*delta syndromes equal
 *   z poly     EQ_N random sigma (degree 0..delta, random coefficients above the degree
 *              too), each degree 0..delta+1, random syndromes: z equal
 *   msg evals  zero inputs, unit coefficients at each position, EQ_N random sigma/z:
 *              s_all, s_odd, z_val equal
 *   decode     random message, RS encoding, e = 0..delta+EQ_OVER errors, EQ_N each:
 *              outputs equal, and equal to the message for e <= delta
 * Prints "EQ L<level> OK ..." or "EQ L<level> FAIL ..."; exit 1 on failure. */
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

#define NSYN (2 * PARAM_DELTA)
#define NSIG (1 << PARAM_FFT)
#define NZ (PARAM_DELTA + 1)

void syn_ship(uint16_t *, uint8_t *);
void syn_new(uint16_t *, uint8_t *);
void zpoly_ship(uint16_t *, const uint16_t *, uint16_t, const uint16_t *);
void zpoly_new(uint16_t *, const uint16_t *, uint16_t, const uint16_t *);
void evals_ship(uint8_t *, uint8_t *, uint8_t *, const uint16_t *, const uint16_t *);
void evals_new(uint8_t *, uint8_t *, uint8_t *, const uint16_t *, const uint16_t *);
void rsd_ship(uint64_t *msg, uint64_t *cdw);
void rsd_new(uint64_t *msg, uint64_t *cdw);
void rse_ship(uint64_t *cdw, const uint64_t *msg);

static uint64_t rs_ = 0x9e3779b97f4a7c15u;
static uint64_t rnd(void) { rs_ ^= rs_ << 13; rs_ ^= rs_ >> 7; rs_ ^= rs_ << 17; return rs_; }

static long n_syn, f_syn, n_z, f_z, n_ev, f_ev;

static void check_syn(const uint8_t *w, const char *what) {
    uint8_t a[PARAM_N1], b[PARAM_N1];
    uint16_t sa[NSYN] = {0}, sb[NSYN] = {0};
    memcpy(a, w, PARAM_N1); memcpy(b, w, PARAM_N1);
    syn_ship(sa, a); syn_new(sb, b);
    n_syn++;
    if (memcmp(sa, sb, sizeof sa) && f_syn++ < 5) printf("  syndrome mismatch (%s)\n", what);
}

static void check_z(const uint16_t *sig, uint16_t deg, const uint16_t *syn) {
    uint16_t za[NZ] = {0}, zb[NZ] = {0};
    zpoly_ship(za, sig, deg, syn); zpoly_new(zb, sig, deg, syn);
    n_z++;
    if (memcmp(za, zb, sizeof za) && f_z++ < 5) printf("  z mismatch (deg %u)\n", deg);
}

static void check_ev(const uint16_t *sig, const uint16_t *z, const char *what) {
    uint8_t a1[PARAM_K], a2[PARAM_K], a3[PARAM_K], b1[PARAM_K], b2[PARAM_K], b3[PARAM_K];
    evals_ship(a1, a2, a3, sig, z); evals_new(b1, b2, b3, sig, z);
    n_ev++;
    if ((memcmp(a1, b1, PARAM_K) || memcmp(a2, b2, PARAM_K) || memcmp(a3, b3, PARAM_K)) && f_ev++ < 5)
        printf("  evals mismatch (%s)\n", what);
}

int main(void) {
    uint8_t w[PARAM_N1];
    uint16_t sig[NSIG], z[NZ], syn[NSYN];

    memset(w, 0, sizeof w); check_syn(w, "zero");
    for (int p = 0; p < PARAM_N1; p++) {
        memset(w, 0, sizeof w); w[p] = 1; check_syn(w, "unit");
        w[p] = (uint8_t)(1 + rnd() % 255); check_syn(w, "single");
    }
    for (int n = 0; n < EQ_N; n++) {
        for (int i = 0; i < PARAM_N1; i++) w[i] = (uint8_t)rnd();
        check_syn(w, "random");
    }

    for (int n = 0; n < EQ_N; n++) {
        for (int i = 0; i < NSIG; i++) sig[i] = (uint16_t)(rnd() & 0xFF);
        for (int i = 0; i < NSYN; i++) syn[i] = (uint16_t)(rnd() & 0xFF);
        for (uint16_t d = 0; d <= PARAM_DELTA + 1; d++) check_z(sig, d, syn);
    }

    memset(sig, 0, sizeof sig); memset(z, 0, sizeof z); check_ev(sig, z, "zero");
    for (int p = 0; p <= PARAM_DELTA; p++) {
        memset(sig, 0, sizeof sig); memset(z, 0, sizeof z);
        sig[p] = 1; check_ev(sig, z, "unit sigma");
        sig[p] = 0; z[p] = 1; check_ev(sig, z, "unit z");
    }
    for (int n = 0; n < EQ_N; n++) {
        memset(sig, 0, sizeof sig);
        for (int i = 0; i <= PARAM_DELTA; i++) { sig[i] = (uint16_t)(rnd() & 0xFF); z[i] = (uint16_t)(rnd() & 0xFF); }
        check_ev(sig, z, "random");
    }

    static uint64_t m[CEIL_DIVIDE(PARAM_K, 8)], cdw[VEC_N1_SIZE_64], cdw2[VEC_N1_SIZE_64];
    static uint64_t o1[CEIL_DIVIDE(PARAM_K, 8)], o2[CEIL_DIVIDE(PARAM_K, 8)];
    long dec_cases = 0, dec_fails = 0;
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
            check_syn(c, "codeword");
            memset(o1, 0, sizeof o1); memset(o2, 0, sizeof o2);
            memcpy(cdw2, cdw, sizeof cdw); rsd_ship(o1, cdw2);
            memcpy(cdw2, cdw, sizeof cdw); rsd_new(o2, cdw2);
            dec_cases++;
            int eq = !memcmp(o1, o2, PARAM_K), ok = !memcmp(o2, m, PARAM_K);
            if ((!eq || (e <= PARAM_DELTA && !ok)) && dec_fails++ < 5)
                printf("  decode mismatch e=%d eq=%d ok_new=%d\n", e, eq, ok);
        }
    }
    int bad = f_syn || f_z || f_ev || dec_fails;
    printf("EQ L%d %s syn %ld (%ld fail), z %ld (%ld fail), evals %ld (%ld fail), decode %ld (%ld fail)\n",
           SECURITY_LEVEL, bad ? "FAIL" : "OK", n_syn, f_syn, n_z, f_z, n_ev, f_ev, dec_cases, dec_fails);
    return bad ? 1 : 0;
}
