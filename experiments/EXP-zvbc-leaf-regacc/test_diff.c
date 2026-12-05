/* experiments/EXP-zvbc-leaf-regacc/test_diff.c
 *
 * Differential test: experiment vect_mul vs vendor reference vect_mul
 * (vendor/hqc-ref/src/ref/gf2x.c) on random and edge-case inputs.
 * Build/run: see run_diff.sh in this directory (needs native Zvbc, VLEN>=256
 * to exercise the register path; smaller VLEN exercises the fallback).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "parameters.h"

void vect_mul_ref(uint64_t *o, const uint64_t *a, const uint64_t *b);
void vect_mul_exp(uint64_t *o, const uint64_t *a, const uint64_t *b);

#define W VEC_N_SIZE_64
#define N_RANDOM 2000

static uint64_t s = 0x243f6a8885a308d3ULL;
static uint64_t rnd(void)
{
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return s;
}

static void mask(uint64_t *v) { v[W - 1] &= BITMASK(PARAM_N, 64); }

static int check(const uint64_t *a, const uint64_t *b, const char *what, int idx)
{
    uint64_t o1[W], o2[W];
    vect_mul_ref(o1, a, b);
    vect_mul_exp(o2, a, b);
    if (memcmp(o1, o2, sizeof(o1)) != 0) {
        for (size_t i = 0; i < W; i++)
            if (o1[i] != o2[i]) {
                printf("FAIL %s #%d: word %zu ref=%016llx exp=%016llx\n", what,
                       idx, i, (unsigned long long)o1[i],
                       (unsigned long long)o2[i]);
                break;
            }
        return 1;
    }
    return 0;
}

int main(void)
{
    static uint64_t a[W], b[W];
    int fails = 0, tests = 0;

    for (int t = 0; t < N_RANDOM; t++) {
        for (size_t i = 0; i < W; i++) {
            a[i] = rnd();
            b[i] = rnd();
        }
        mask(a);
        mask(b);
        fails += check(a, b, "random", t);
        tests++;
    }

    /* all-ones x all-ones */
    memset(a, 0xff, sizeof(a));
    memset(b, 0xff, sizeof(b));
    mask(a);
    mask(b);
    fails += check(a, b, "ones", 0);
    tests++;

    /* single bits: x^p * random, p over a spread of positions */
    for (size_t p = 0; p < PARAM_N; p += 97) {
        memset(a, 0, sizeof(a));
        a[p / 64] = 1ULL << (p % 64);
        for (size_t i = 0; i < W; i++)
            b[i] = rnd();
        mask(b);
        fails += check(a, b, "monomial", (int)p);
        fails += check(b, a, "monomial_swap", (int)p);
        tests += 2;
    }

    /* top word only (exercises high-end leaves and the reduction carry) */
    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    a[W - 1] = BITMASK(PARAM_N, 64);
    b[W - 1] = BITMASK(PARAM_N, 64);
    fails += check(a, b, "topword", 0);
    tests++;

    printf("HQC-%d (W=%u): %d/%d match%s\n", SECURITY_LEVEL, (unsigned)W,
           tests - fails, tests, fails ? "  <-- FAIL" : "");
    return fails != 0;
}
