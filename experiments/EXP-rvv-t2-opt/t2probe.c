/* t2probe.c — per-node cycle attribution for gf2x_rvv_t2opt.c (K3, perf counters).
 * #includes the polymul TU so its static kmul_<N> / leaves can be timed one by
 * one. Prints inclusive median cycles per call for: every leaf size 2..18,
 * every tree node (T2OPT_NODES), and vect_mul. t2probe_summarize.py turns
 * this into leaves / bottom combine / upper combine / top (reduce, Toom). */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../EXP-t3t2-attrib/ctr.h"
#include "gf2x_rvv_t2opt.c"

#ifndef PROBE_TAG
#define PROBE_TAG "unknown"
#endif
#define MAXW 1024
static uint64_t A[MAXW] __attribute__((aligned(64)));
static uint64_t B[MAXW] __attribute__((aligned(64)));
static uint64_t Rb[2 * MAXW + 64] __attribute__((aligned(64)));
static uint64_t Tb[16 * MAXW] __attribute__((aligned(64)));
static uint64_t O[MAXW] __attribute__((aligned(64)));
typedef void (*fn_t)(void);
static ctr_t cc, ci;
static int cmp_d(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}
static void timeit(const char *kind, int n, fn_t f)
{
    int R = n <= 40 ? 64 : n <= 160 ? 16 : 4;
    enum { REPS = 21 };
    double cy[REPS], in[REPS];
    for (int i = 0; i < 16; i++) f();
    for (int k = 0; k < REPS; k++) {
        uint64_t c0 = ctr_read(&cc), i0 = ctr_read(&ci);
        for (int i = 0; i < R; i++) f();
        uint64_t c1 = ctr_read(&cc), i1 = ctr_read(&ci);
        cy[k] = (double)(c1 - c0) / R;
        in[k] = (double)(i1 - i0) / R;
    }
    qsort(cy, REPS, sizeof(double), cmp_d);
    qsort(in, REPS, sizeof(double), cmp_d);
    printf("%s,%d,%s,%d,%.1f,%.1f,%.1f\n", PROBE_TAG, SECURITY_LEVEL, kind, n, cy[REPS / 2], cy[0], in[REPS / 2]);
}
#define LEAFF(N) static __attribute__((noinline)) void call_leaf_##N(void) { LEAF_##N(Rb, A, B); }
LEAFF(2) LEAFF(3) LEAFF(4) LEAFF(5) LEAFF(6) LEAFF(7) LEAFF(8) LEAFF(9) LEAFF(10)
LEAFF(11) LEAFF(12) LEAFF(13) LEAFF(14) LEAFF(15) LEAFF(16) LEAFF(17) LEAFF(18)
#define NODEF(N) static __attribute__((noinline)) void call_node_##N(void) { kmul_##N(Rb, A, B, Tb); }
T2OPT_NODES(NODEF)
static __attribute__((noinline)) void call_vm(void) { vect_mul(O, A, B); }
int main(void)
{
    uint64_t x = 0x9e3779b97f4a7c15ULL;
    for (int i = 0; i < MAXW; i++) {
        x ^= x << 13; x ^= x >> 7; x ^= x << 17; A[i] = x;
        x ^= x << 13; x ^= x >> 7; x ^= x << 17; B[i] = x;
    }
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ci, PERF_COUNT_HW_INSTRUCTIONS)) return 1;
    printf("tag,level,kind,n,median_cyc,min_cyc,median_ins\n");
#define TL(N) timeit("leaf", N, call_leaf_##N);
    TL(2) TL(3) TL(4) TL(5) TL(6) TL(7) TL(8) TL(9) TL(10) TL(11) TL(12) TL(13) TL(14) TL(15) TL(16) TL(17) TL(18)
#define TN(N) timeit("node", N, call_node_##N);
    T2OPT_NODES(TN)
    timeit("vect_mul", VEC_N_SIZE_64, call_vm);
    return 0;
}
