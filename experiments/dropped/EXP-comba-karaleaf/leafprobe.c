/* leafprobe.c — K3 cycles/instret per call: shipped Comba leaf vs KWP / KWPr, n = 8..16.
 * comba_all_gen.h = the shipped generator's Comba leaves for every n (not just the tree sizes).
 * Build twice: with and without -fno-schedule-insns (see k3_leafprobe.sh). */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../EXP-t3t2-attrib/ctr.h"
#include "comba_all_gen.h"
#include "karaleaf_gen.h"
#ifndef PROBE_TAG
#define PROBE_TAG "unknown"
#endif
static uint64_t A[64] __attribute__((aligned(64))), B[64] __attribute__((aligned(64))), R[128] __attribute__((aligned(64)));
static uint64_t R2[128];
static ctr_t cc, ci;
static int cmp_d(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
typedef void (*leaf_t)(uint64_t *, const uint64_t *, const uint64_t *);
static void timeit(const char *kind, int n, leaf_t f)
{
    enum { REPS = 31, R_ = 64 };
    double cy[REPS], in[REPS];
    for (int i = 0; i < 64; i++) f(R, A, B);
    for (int k = 0; k < REPS; k++) {
        uint64_t c0 = ctr_read(&cc), i0 = ctr_read(&ci);
        for (int i = 0; i < R_; i++) f(R, A, B);
        uint64_t c1 = ctr_read(&cc), i1 = ctr_read(&ci);
        cy[k] = (double)(c1 - c0) / R_; in[k] = (double)(i1 - i0) / R_;
    }
    qsort(cy, REPS, sizeof(double), cmp_d); qsort(in, REPS, sizeof(double), cmp_d);
    printf("%s,%s,%d,%.1f,%.1f,%.1f\n", PROBE_TAG, kind, n, cy[REPS / 2], cy[0], in[REPS / 2]);
}
#define ROW(n) { clmul_leaf_comba_n##n, clmul_leaf_kwp_n##n, clmul_leaf_kwpr_n##n }
int main(void)
{
    leaf_t t[17][3] = { [8] = ROW(8), [9] = ROW(9), [10] = ROW(10), [11] = ROW(11), [12] = ROW(12),
                        [13] = ROW(13), [14] = ROW(14), [15] = ROW(15), [16] = ROW(16) };
    const char *nm[3] = { "comba", "kwp", "kwpr" };
    uint64_t x = 0x9e3779b97f4a7c15ULL;
    for (int i = 0; i < 64; i++) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; A[i] = x; x ^= x << 13; x ^= x >> 7; x ^= x << 17; B[i] = x; }
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ci, PERF_COUNT_HW_INSTRUCTIONS)) return 1;
    for (int n = 8; n <= 16; n++) {            /* on-target equality check first */
        t[n][0](R2, A, B);
        for (int v = 1; v < 3; v++) { memset(R, 0, sizeof R); t[n][v](R, A, B);
            if (memcmp(R, R2, 16 * n)) { printf("MISMATCH %s n=%d\n", nm[v], n); return 2; } }
    }
    printf("tag,leaf,n,median_cyc,min_cyc,median_ins\n");
    for (int n = 8; n <= 16; n++) for (int v = 0; v < 3; v++) timeit(nm[v], n, t[n][v]);
    return 0;
}
