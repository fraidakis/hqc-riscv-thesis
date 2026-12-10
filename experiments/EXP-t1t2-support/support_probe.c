/* experiments/EXP-t1t2-support/support_probe.c
 *
 * Times vect_write_support_to_vector (src/vector.c) on its own, linked with
 * the exact compile/link line of the tag's KEM bench (bench_kem.c swapped for
 * this file, so the scalar build keeps LTO and may inline the call, as it
 * does inside vect_sample_fixed_weight1/2).
 *
 * For each weight the KEM uses (omega = PARAM_OMEGA, omega_r = PARAM_OMEGA_R
 * = PARAM_OMEGA_E), N_ITER calls on a zeroed vector with a fresh random
 * support (outside the timed region). Cycles and instret come from the
 * user-mode counters of EXP-t3t2-attrib/ctr.h.
 *
 * One KEM (keypair + encaps + decaps) calls it 3x at omega (x, y in keypair;
 * y again in decaps, hqc_dk_pke_from_string) and 6x at omega_r (r1, r2, e in
 * encaps and in the decaps re-encryption): per_kem = 3 c(omega) + 6 c(omega_r).
 *
 * Output: CSV  tag,level,weight,calls_per_kem,median_cycles,mean_cycles,median_instret
 *         plus a  per_kem  row.
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parameters.h"
#include "vector.h"

#include "../EXP-t3t2-attrib/ctr.h"

#ifndef N_ITER
#define N_ITER 100
#endif
#ifndef N_WARMUP
#define N_WARMUP 10
#endif
#ifndef SPLIT_TAG
#define SPLIT_TAG "unknown"
#endif

#define NS (N_ITER * 4)

static uint64_t v[VEC_N_SIZE_64];
static uint32_t sup[PARAM_OMEGA_R];
static uint64_t s_cyc[NS], s_ins[NS];
static volatile uint64_t sink;

static uint64_t rng = 0x9e3779b97f4a7c15ULL;
static uint32_t rnd(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return (uint32_t)(rng >> 32);
}

static int cmp_u64(const void *a, const void *b)
{
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}
static uint64_t median(uint64_t *x, int n)
{
    qsort(x, (size_t)n, sizeof(*x), cmp_u64);
    return (n & 1) ? x[n / 2] : (x[n / 2 - 1] + x[n / 2]) / 2;
}
static double mean(const uint64_t *x, int n)
{
    double s = 0;
    for (int i = 0; i < n; i++)
        s += (double)x[i];
    return s / n;
}

static ctr_t ctr_cyc, ctr_ins;

static void measure(uint16_t w, uint64_t *mc, double *ac, uint64_t *mi)
{
    int n = 0;
    for (int it = -N_WARMUP; it < NS; it++) {
        for (uint16_t j = 0; j < w; j++)
            sup[j] = rnd() % PARAM_N;
        memset(v, 0, sizeof v);
        __asm__ volatile("" ::: "memory");
        uint64_t c0 = ctr_read(&ctr_cyc), i0 = ctr_read(&ctr_ins);
        vect_write_support_to_vector(v, sup, w);
        __asm__ volatile("" ::: "memory");
        uint64_t c1 = ctr_read(&ctr_cyc), i1 = ctr_read(&ctr_ins);
        sink ^= v[sup[0] >> 6];
        if (it >= 0) {
            s_cyc[n] = c1 - c0;
            s_ins[n] = i1 - i0;
            n++;
        }
    }
    *ac = mean(s_cyc, n);
    *mc = median(s_cyc, n);
    *mi = median(s_ins, n);
}

int main(void)
{
    if (ctr_open(&ctr_cyc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ctr_ins, PERF_COUNT_HW_INSTRUCTIONS))
        return 1;
    ioctl(ctr_cyc.fd, PERF_EVENT_IOC_ENABLE, 0);
    ioctl(ctr_ins.fd, PERF_EVENT_IOC_ENABLE, 0);

    /* empty timed region, subtracted from nothing; reported for reference */
    uint64_t cal_c[64], cal_i[64];
    for (int k = 0; k < 64; k++) {
        uint64_t c0 = ctr_read(&ctr_cyc), i0 = ctr_read(&ctr_ins);
        __asm__ volatile("" ::: "memory");
        uint64_t c1 = ctr_read(&ctr_cyc), i1 = ctr_read(&ctr_ins);
        cal_c[k] = c1 - c0;
        cal_i[k] = i1 - i0;
    }

    const uint16_t wt[2] = {PARAM_OMEGA, PARAM_OMEGA_R};
    const int calls[2] = {3, 6};
    uint64_t mc[2], mi[2];
    double ac[2];
    for (int k = 0; k < 2; k++)
        measure(wt[k], &mc[k], &ac[k], &mi[k]);

    printf("# support_probe tag=%s level=%d n=%d n_warmup=%d fast_ctr=%d,%d words=%d "
           "empty_region_cyc=%lu empty_region_ins=%lu\n",
           SPLIT_TAG, SECURITY_LEVEL, NS, N_WARMUP, ctr_cyc.fast, ctr_ins.fast, VEC_N_SIZE_64,
           (unsigned long)median(cal_c, 64), (unsigned long)median(cal_i, 64));
    printf("tag,level,weight,calls_per_kem,median_cycles,mean_cycles,median_instret\n");
    uint64_t kc = 0, ki = 0;
    double ka = 0;
    for (int k = 0; k < 2; k++) {
        printf("%s,%d,%u,%d,%lu,%.0f,%lu\n", SPLIT_TAG, SECURITY_LEVEL, wt[k], calls[k],
               (unsigned long)mc[k], ac[k], (unsigned long)mi[k]);
        kc += calls[k] * mc[k];
        ka += calls[k] * ac[k];
        ki += calls[k] * mi[k];
    }
    printf("%s,%d,per_kem,9,%lu,%.0f,%lu\n", SPLIT_TAG, SECURITY_LEVEL, (unsigned long)kc, ka,
           (unsigned long)ki);
    return 0;
}
