/* ovl_probe.c — does an RVV XOR job overlap with the scalar Comba leaf after it? (K3)
 * Times: leaf alone, job alone (W words, 4 sources -> 1 dst, m2), job then leaf,
 * leaf then job, and job split into W/16-word pieces each before one leaf. */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "../EXP-t3t2-attrib/ctr.h"
#include "gf2x_rvv_t2opt.c"
static uint64_t A[64], B[64], R[128], BUF[6 * 1024 + 4096];
#ifndef STRIDE
#define STRIDE 1024   /* words between sources/dst; 1024 = 8 KB = 4K-aliased */
#endif
#define S(k) (BUF + (k) * STRIDE)
#define D (BUF + 4 * STRIDE)
static ctr_t cc;
static int cmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static __attribute__((always_inline)) inline void job(size_t off, size_t w)
{
    for (size_t i = off; i < off + w;) {
        size_t vl = __riscv_vsetvl_e64m2(off + w - i);
        vuint64m2_t x = __riscv_vle64_v_u64m2(S(0) + i, vl);
        x = __riscv_vxor_vv_u64m2(x, __riscv_vle64_v_u64m2(S(1) + i, vl), vl);
        x = __riscv_vxor_vv_u64m2(x, __riscv_vle64_v_u64m2(S(2) + i, vl), vl);
        x = __riscv_vxor_vv_u64m2(x, __riscv_vle64_v_u64m2(S(3) + i, vl), vl);
        __riscv_vse64_v_u64m2(D + i, x, vl);
        i += vl;
    }
}
static size_t W, LN;
static void leaf(void) { if (LN == 9) LEAF_9(R, A, B); else if (LN == 12) LEAF_12(R, A, B); else LEAF_14(R, A, B); }
static __attribute__((noinline)) void f_leaf(void) { for (int k = 0; k < 8; k++) leaf(); }
static __attribute__((noinline)) void f_job(void) { for (int k = 0; k < 8; k++) job(0, W); }
static __attribute__((noinline)) void f_job_leaf(void) { for (int k = 0; k < 8; k++) { job(0, W); leaf(); } }
static __attribute__((noinline)) void f_leaf_job(void) { for (int k = 0; k < 8; k++) { leaf(); job(0, W); } }
static double t(void (*f)(void))
{
    double c[31];
    for (int i = 0; i < 8; i++) f();
    for (int k = 0; k < 31; k++) { uint64_t a = ctr_read(&cc); f(); f(); f(); f(); c[k] = (double)(ctr_read(&cc) - a) / 32.0; }
    qsort(c, 31, sizeof c[0], cmp); return c[15];
}
int main(void)
{
    for (int i = 0; i < 64; i++) { A[i] = 0x9e3779b97f4a7c15ULL * (i + 1); B[i] = A[i] ^ (A[i] >> 7); }
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES)) return 1;
    printf("stride=%d\nleafn,W,", STRIDE); printf("leaf,job,job+leaf,leaf+job,sum,hidden\n");
    size_t ns[] = {9, 12, 14}, ws[] = {8, 16, 32, 64, 128};
    for (int a = 0; a < 3; a++) for (int b = 0; b < 5; b++) {
        LN = ns[a]; W = ws[b];
        double l = t(f_leaf), j = t(f_job), jl = t(f_job_leaf), lj = t(f_leaf_job);
        printf("%zu,%zu,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f\n", LN, W, l, j, jl, lj, l + j, l + j - jl);
    }
    return 0;
}
