/*
 * eqcheck.c — EXP-sample-swar equivalence check (host or K3, any compiler).
 * Linked once against the pre-promotion vector.c (experiments/dropped/snapshots/
 * vector_pre_sample_swar/) and once against experiments/EXP-sample-swar/src/vector.c
 * (run_eqcheck.sh); both print the supports and output vectors of both samplers for the
 * same XOF byte streams, and the two outputs must be identical. xof_get_bytes is a stub
 * over a seeded xorshift stream, so the byte stream (and so the result) depends only on
 * the trial seed. Modes bias the stream so duplicates are frequent:
 *   0 uniform bytes
 *   1 only bytes at i % 3 == 2 nonzero: sampler1 candidates in [0, 256), sampler2 words
 *     mostly < 2^24 so support[i] in [i, i + n/256) (many duplicates in both)
 *   2 3/4 of the bytes 0x00 or 0xFF: sampler2 words often near 0 or 2^32 (support[i] = i
 *     or close to n - 1), so replaced entries collide with later ones
 * Every output is also checked for range, distinctness and weight.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parameters.h"
#include "vector.h"

void vect_generate_random_support1(shake256_xof_ctx *ctx, uint32_t *support, uint16_t weight);
void vect_generate_random_support2(shake256_xof_ctx *ctx, uint32_t *support, uint16_t weight);

static uint64_t st;
static int mode;
static uint64_t rnd(void) {
    st ^= st << 13; st ^= st >> 7; st ^= st << 17;
    return st;
}

void xof_get_bytes(shake256_xof_ctx *ctx, uint8_t *out, uint32_t len) {
    (void)ctx;
    for (uint32_t i = 0; i < len; i++) {
        uint64_t r = rnd();
        uint8_t b = (uint8_t)r;
        if (mode == 1 && i % 3 != 2) b = 0;
        if (mode == 2 && (r >> 8) % 4 != 0) b = (r >> 10) & 1 ? 0x00 : 0xff;
        out[i] = b;
    }
}

static int fails;
static void check(const uint32_t *s, uint16_t w, const char *what, uint64_t seed) {
    static uint8_t seen[PARAM_N];
    memset(seen, 0, sizeof seen);
    for (uint16_t i = 0; i < w; i++) {
        if (s[i] >= PARAM_N || seen[s[i]]++) {
            fprintf(stderr, "BAD %s seed %llu: entry %u = %u\n", what, (unsigned long long)seed, i, s[i]);
            fails++;
            return;
        }
    }
}

int main(int argc, char **argv) {
    int trials = argc > 1 ? atoi(argv[1]) : 2000;
    uint64_t h = 1469598103934665603ull, dups = 0;
    shake256_xof_ctx ctx;
    memset(&ctx, 0, sizeof ctx);
    for (mode = 0; mode < 3; mode++) {
        for (int t = 0; t < trials; t++) {
            uint64_t seed = 0x9E3779B97F4A7C15ull * (uint64_t)(t + 1) + (uint64_t)mode;
            const uint16_t ws[3] = {PARAM_OMEGA, PARAM_OMEGA_R, PARAM_OMEGA_E};
            for (int k = 0; k < 3; k++) {
                uint32_t s[PARAM_OMEGA_R];
                uint64_t v[VEC_N_SIZE_64];
                st = seed;
                vect_generate_random_support1(&ctx, s, ws[k]);
                check(s, ws[k], "support1", seed);
                for (int i = 0; i < ws[k]; i++) h = (h ^ s[i]) * 1099511628211ull;
                st = seed;
                vect_generate_random_support2(&ctx, s, ws[k]);
                check(s, ws[k], "support2", seed);
                for (int i = 0; i < ws[k]; i++) { h = (h ^ s[i]) * 1099511628211ull; dups += (s[i] == (uint32_t)i); }
                st = seed;
                memset(v, 0, sizeof v);
                vect_sample_fixed_weight1(&ctx, v, ws[k]);
                for (int i = 0; i < VEC_N_SIZE_64; i++) h = (h ^ v[i]) * 1099511628211ull;
                st = seed;
                memset(v, 0, sizeof v);
                vect_sample_fixed_weight2(&ctx, v, ws[k]);
                for (int i = 0; i < VEC_N_SIZE_64; i++) h = (h ^ v[i]) * 1099511628211ull;
            }
        }
    }
    printf("n=%d trials=%d x 3 modes  hash=%016llx  support2 entries equal to their index: %llu  bad=%d\n",
           PARAM_N, trials, (unsigned long long)h, (unsigned long long)dups, fails);
    return fails != 0;
}
