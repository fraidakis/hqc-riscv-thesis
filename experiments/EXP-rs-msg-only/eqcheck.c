/* experiments/EXP-rs-msg-only/eqcheck.c — reed_solomon_decode (cfg macros)
 * vs reed_solomon_decode_shipped, both from the reed_solomon_msgonly.c TU.
 *
 * Native (x86, scalar track): run_eqcheck.sh. On Spike (all tracks):
 * run_sim.sh with EQ=1 overlays tests/bench/bench_decode.c with a stub that
 * defines EQ_BAREMETAL and #includes this file, so the decode bench target
 * links it against the track's decoder sources.
 *
 * Cases per level (random message, systematic RS encoding, then errors at
 * distinct uniform positions with uniform nonzero values):
 *   e = 0..PARAM_DELTA errors, EQ_N each: both decoders must return the
 *     message. Any difference is a FAIL.
 *   e = PARAM_DELTA+1..PARAM_DELTA+EQ_OVER, EQ_N each, and EQ_N uniform
 *     random words: beyond capacity the outputs may differ (the decoders use
 *     the same roots on the message positions but different error-value
 *     formulas once sigma does not split into the found roots). Reported,
 *     not failed: counts of equal outputs and of cases where exactly one
 *     decoder returns the message.
 * Prints "EQ L<level> OK ..." or "EQ L<level> FAIL ...".
 */
#include <stdint.h>
#include <string.h>
#include "parameters.h"
#include "reed_solomon.h"

void reed_solomon_decode_shipped(uint64_t *msg, uint64_t *cdw);

#ifndef EQ_N
#define EQ_N 40
#endif
#ifndef EQ_OVER
#define EQ_OVER 6
#endif
#ifndef EQ_SEED
#define EQ_SEED 0x9e3779b97f4a7c15u
#endif

#ifdef EQ_BAREMETAL
#include "bench.h"
static void ps(const char *s) { hqc_htif_puts(s); }
static void pu(uint64_t v) { hqc_htif_putu64(v); }
#else
#include <stdio.h>
static void ps(const char *s) { fputs(s, stdout); }
static void pu(uint64_t v) { printf("%llu", (unsigned long long)v); }
#endif

static uint64_t rs = EQ_SEED;
static uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

static uint64_t m[CEIL_DIVIDE(PARAM_K, 8)], cdw[VEC_N1_SIZE_64], cdw2[VEC_N1_SIZE_64];
static uint64_t out_ref[CEIL_DIVIDE(PARAM_K, 8)], out_new[CEIL_DIVIDE(PARAM_K, 8)];

static void random_msg(void) {
    memset(m, 0, sizeof m);
    uint8_t *b = (uint8_t *)m;
    for (int i = 0; i < PARAM_K; i++) b[i] = (uint8_t)rnd();
}

static void add_errors(int e) {
    uint8_t pos[PARAM_N1];
    uint8_t *c = (uint8_t *)cdw;
    for (int i = 0; i < PARAM_N1; i++) pos[i] = (uint8_t)i;
    for (int i = 0; i < e; i++) {
        int j = i + (int)(rnd() % (uint64_t)(PARAM_N1 - i));
        uint8_t t = pos[i]; pos[i] = pos[j]; pos[j] = t;
        c[pos[i]] ^= (uint8_t)(1 + rnd() % 255);
    }
}

/* returns 1 if outputs equal; sets *ok_ref / *ok_new (output == message) */
static int run_both(int *ok_ref, int *ok_new) {
    memset(out_ref, 0, sizeof out_ref);
    memset(out_new, 0, sizeof out_new);
    memcpy(cdw2, cdw, sizeof cdw);
    reed_solomon_decode_shipped(out_ref, cdw2);
    memcpy(cdw2, cdw, sizeof cdw);
    reed_solomon_decode(out_new, cdw2);
    *ok_ref = !memcmp(out_ref, m, PARAM_K);
    *ok_new = !memcmp(out_new, m, PARAM_K);
    return !memcmp(out_ref, out_new, PARAM_K);
}

int main(void) {
    int fail = 0, n_in = 0, ok_ref, ok_new;
    for (int e = 0; e <= PARAM_DELTA && !fail; e++) {
        for (int t = 0; t < EQ_N; t++) {
            random_msg();
            memset(cdw, 0, sizeof cdw);
            reed_solomon_encode(cdw, m);
            add_errors(e);
            int eq = run_both(&ok_ref, &ok_new);
            n_in++;
            if (!eq || !ok_ref || !ok_new) {
                ps("EQ L"); pu(SECURITY_LEVEL); ps(" FAIL errors="); pu((uint64_t)e);
                ps(" case="); pu((uint64_t)t); ps(" eq="); pu((uint64_t)eq);
                ps(" shipped_ok="); pu((uint64_t)ok_ref); ps(" new_ok="); pu((uint64_t)ok_new); ps("\n");
                fail = 1;
                break;
            }
        }
    }
    if (fail) return 1;

    int n_over = 0, over_eq = 0, over_ref_ok = 0, over_new_ok = 0, over_one = 0;
    for (int e = PARAM_DELTA + 1; e <= PARAM_DELTA + EQ_OVER && e <= PARAM_N1; e++) {
        for (int t = 0; t < EQ_N; t++) {
            random_msg();
            memset(cdw, 0, sizeof cdw);
            reed_solomon_encode(cdw, m);
            add_errors(e);
            over_eq += run_both(&ok_ref, &ok_new);
            over_ref_ok += ok_ref;
            over_new_ok += ok_new;
            over_one += ok_ref ^ ok_new;
            n_over++;
        }
    }
    int n_rand = 0, rand_eq = 0;
    for (int t = 0; t < EQ_N; t++) {
        random_msg();
        memset(cdw, 0, sizeof cdw);
        uint8_t *c = (uint8_t *)cdw;
        for (int i = 0; i < PARAM_N1; i++) c[i] = (uint8_t)rnd();
        rand_eq += run_both(&ok_ref, &ok_new);
        n_rand++;
    }

    ps("EQ L"); pu(SECURITY_LEVEL); ps(" OK within-capacity "); pu((uint64_t)n_in);
    ps("/"); pu((uint64_t)n_in);
    ps(" | beyond: equal "); pu((uint64_t)over_eq); ps("/"); pu((uint64_t)n_over);
    ps(", shipped_ok "); pu((uint64_t)over_ref_ok); ps(", new_ok "); pu((uint64_t)over_new_ok);
    ps(", exactly_one_ok "); pu((uint64_t)over_one);
    ps(" | random words: equal "); pu((uint64_t)rand_eq); ps("/"); pu((uint64_t)n_rand); ps("\n");
    return 0;
}
