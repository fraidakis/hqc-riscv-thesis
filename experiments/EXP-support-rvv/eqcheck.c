/* experiments/EXP-support-rvv/eqcheck.c
 *
 * Native check (K3) of vect_write_support_to_vector as linked from the tag's KEM chain
 * (bench_kem.c swapped for this file by build_spec.sh's spec_post) against the plain
 * definition v[s >> 6] |= 1 << (s & 63). The vector is pre-filled with random words
 * (the function ORs bits in) and guarded on both sides. Supports: random positions,
 * duplicates, and edge positions (0, PARAM_N - 1, word and strip boundaries for every
 * power-of-two strip length up to 64 words), at the KEM weights and others.
 *
 * Output: one line "eq OK <cases>" or "eq MISMATCH ..." (exit 1).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parameters.h"
#include "vector.h"

#ifndef EQ_N
#define EQ_N 2000
#endif
#define GUARD 64
#define WMAX 512

static uint64_t buf[GUARD + VEC_N_SIZE_64 + GUARD], ref[GUARD + VEC_N_SIZE_64 + GUARD];
static uint32_t sup[WMAX];

static uint64_t rng = 0x243f6a8885a308d3ULL;
static uint64_t rnd64(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return rng;
}

static uint32_t edge(void)
{
    /* word / strip boundaries: multiples of 64 * 2^k words, +-1 bit */
    uint32_t span = 64u << (rnd64() % 7); /* 64 .. 4096 bits = 1 .. 64 words */
    uint32_t m = (uint32_t)(rnd64() % (PARAM_N / span + 1)) * span;
    int64_t s = (int64_t)m + (int64_t)(rnd64() % 3) - 1;
    if (s < 0)
        s = 0;
    if (s >= PARAM_N)
        s = PARAM_N - 1;
    return (uint32_t)s;
}

static int run(uint16_t w, int kind)
{
    for (uint16_t j = 0; j < w; j++) {
        uint32_t s;
        switch (kind) {
        case 0: s = (uint32_t)(rnd64() % PARAM_N); break;
        case 1: s = edge(); break;
        case 2: s = (j & 1) ? edge() : (uint32_t)(rnd64() % PARAM_N); break;
        default: s = j ? sup[rnd64() % j] : 0; break; /* duplicates */
        }
        if (rnd64() % 50 == 0)
            s = (rnd64() & 1) ? 0 : PARAM_N - 1;
        sup[j] = s;
    }
    for (size_t i = 0; i < sizeof buf / sizeof buf[0]; i++)
        buf[i] = ref[i] = (kind & 1) ? rnd64() & rnd64() & rnd64() : 0;
    for (uint16_t j = 0; j < w; j++)
        ref[GUARD + (sup[j] >> 6)] |= UINT64_C(1) << (sup[j] & 63);
    vect_write_support_to_vector(buf + GUARD, sup, w);
    if (memcmp(buf, ref, sizeof buf)) {
        for (size_t i = 0; i < sizeof buf / sizeof buf[0]; i++)
            if (buf[i] != ref[i]) {
                printf("eq MISMATCH level=%d w=%u kind=%d word=%ld got=%016llx want=%016llx\n",
                       SECURITY_LEVEL, w, kind, (long)i - GUARD, (unsigned long long)buf[i],
                       (unsigned long long)ref[i]);
                break;
            }
        return 1;
    }
    return 0;
}

int main(void)
{
    const uint16_t ws[] = {0, 1, 2, 3, PARAM_OMEGA, PARAM_OMEGA_R, PARAM_OMEGA_E, 255, WMAX};
    long cases = 0;
    for (int it = 0; it < EQ_N; it++)
        for (size_t k = 0; k < sizeof ws / sizeof ws[0]; k++)
            for (int kind = 0; kind < 4; kind++) {
                if (run(ws[k], kind))
                    return 1;
                cases++;
            }
    printf("eq OK %ld\n", cases);
    return 0;
}
