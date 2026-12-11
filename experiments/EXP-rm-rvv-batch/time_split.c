/* experiments/EXP-rm-rvv-batch/time_split.c — K3 cycle split of the Tier 2/3
 * decoder: shipped RVV RM, batched RVV RM, and the RS decoder linked with it
 * (reed_solomon_rvv.c or reed_solomon_zvbc.c), each timed alone.
 * N_ITER runs after N_WARMUP, median perf_event cycles/instret per call
 * (tests/bench/perf_hw.h, as bench_decode). Inputs: encoded random
 * messages with 10% bit flips (decoders are constant-time; data only matters
 * for the equality check printed at the end). */
#include "reed_muller_rvv_batch.c"
#include "reed_solomon.h"
#include <stdio.h>
#include <stdlib.h>
#include "perf_hw.h"

#ifndef N_ITER
#define N_ITER 1000
#endif
#ifndef N_WARMUP
#define N_WARMUP 50
#endif

static perf_hw_ctx ctx;
static int cmpu(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; return x < y ? -1 : x > y;
}
static uint64_t s[N_ITER], si[N_ITER];
static uint64_t cdw[VEC_N1N2_SIZE_64], m1[VEC_N1_SIZE_64], m2[VEC_N1_SIZE_64], msg[VEC_N1_SIZE_64];
static uint64_t rsm[CEIL_DIVIDE(PARAM_K, 8)];

#define TIME(label, stmt)                                                      \
    do {                                                                       \
        for (int k = 0; k < N_WARMUP; k++) { stmt; }                           \
        for (int k = 0; k < N_ITER; k++) {                                     \
            perf_hw_sample ps;                                                 \
            perf_hw_start(&ctx); stmt; perf_hw_stop(&ctx);                     \
            perf_hw_read(&ctx, &ps); s[k] = ps.cycles; si[k] = ps.instret;     \
        }                                                                      \
        qsort(s, N_ITER, sizeof s[0], cmpu);                                   \
        qsort(si, N_ITER, sizeof si[0], cmpu);                                 \
        printf("%d,%s,%llu,%llu,%llu\n", SECURITY_LEVEL, label,                \
               (unsigned long long)s[N_ITER / 2], (unsigned long long)s[0],    \
               (unsigned long long)si[N_ITER / 2]);                            \
    } while (0)

int main(void) {
    if (perf_hw_init(&ctx) != 0) return 2;
    uint64_t r = 0x9e3779b97f4a7c15u;
    for (size_t i = 0; i < VEC_N1_SIZE_64; i++) { r ^= r << 13; r ^= r >> 7; r ^= r << 17; msg[i] = r; }
    reed_muller_encode(cdw, msg);
    for (size_t i = 0; i < PARAM_N1N2; i++) {
        r ^= r << 13; r ^= r >> 7; r ^= r << 17;
        if ((uint32_t)r < 0x1999999au) cdw[i / 64] ^= UINT64_C(1) << (i % 64);
    }
    TIME("rm_shipped", reed_muller_decode_shipped(m1, cdw));
    TIME("rm_batch", reed_muller_decode(m2, cdw));
    TIME("rs", { memcpy(m2, m1, sizeof m1); reed_solomon_decode(rsm, m2); });
    TIME("rs_copy_only", { memcpy(m2, m1, sizeof m1); __asm__ volatile("" ::: "memory"); });
    reed_muller_decode_shipped(m1, cdw);
    reed_muller_decode(m2, cdw);
    printf("# equal=%d\n", !memcmp(m1, m2, VEC_N1_SIZE_BYTES));
    return 0;
}
