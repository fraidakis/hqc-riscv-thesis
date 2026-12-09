/*
 * node_probe.c — per-node timing of the specialized Karatsuba trees.
 *
 * #includes a polymul translation unit (POLY_SRC) so its static kmul_<N> and
 * leaf functions can be called directly. For every tree node size of the
 * current SECURITY_LEVEL it reports the INCLUSIVE cycles / instret per call;
 * node_summarize.py derives self = incl(N) - incl(n0) - incl(n1) - incl(n0)
 * (z0, z2, zmid children), i.e. a per-level leaf vs combine split.
 *
 * Build (see build_node_probe.sh):
 *   -DPOLY_SRC='"../../src/mult/karatsuba_zvbc/gf2x_vclmul.c"'
 *   -DHAS_VCLMUL_LEAF=1   (T3 variants: vclmul_leaf(r,a,b,n))
 *   -DHAS_SCALAR_LEAF=1   (T2 / dual: clmul_leaf_n8/n9/n14/n15)
 *   -DNODE_GEM5=1         (m5 dump around every timed loop instead of perf)
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NODE_GEM5
#define T3T2_NO_PERF
#endif
#include "ctr.h"

#include POLY_SRC

#ifndef NODE_TAG
#define NODE_TAG "unknown"
#endif

#define MAXW 1024
static uint64_t A[MAXW] __attribute__((aligned(64)));
static uint64_t B[MAXW] __attribute__((aligned(64)));
static uint64_t Rb[2 * MAXW + 64] __attribute__((aligned(64)));
static uint64_t Tb[4 * MAXW + 256] __attribute__((aligned(64)));
static uint64_t O[MAXW] __attribute__((aligned(64)));

typedef void (*node_fn)(void);
static size_t g_n;

#define NODE(N)                                                                \
    static __attribute__((noinline)) void call_kmul_##N(void)                  \
    {                                                                          \
        kmul_##N(Rb, A, B, Tb);                                                \
    }
#define SLEAF(N)                                                               \
    static __attribute__((noinline)) void call_sleaf_##N(void)                 \
    {                                                                          \
        clmul_leaf_n##N(Rb, A, B);                                             \
    }

#if SECURITY_LEVEL == 128
NODE(17) NODE(18) NODE(34) NODE(35) NODE(69) NODE(70) NODE(138) NODE(139) NODE(277)
#define LEAF_A 8
#define LEAF_B 9
#elif SECURITY_LEVEL == 192
NODE(17) NODE(18) NODE(35) NODE(36) NODE(70) NODE(71) NODE(140) NODE(141) NODE(280) NODE(281) NODE(561)
#define LEAF_A 8
#define LEAF_B 9
#else
NODE(28) NODE(29) NODE(56) NODE(57) NODE(112) NODE(113) NODE(225) NODE(226) NODE(450) NODE(451) NODE(901)
#define LEAF_A 14
#define LEAF_B 15
#endif

#ifdef HAS_SCALAR_LEAF
#if LEAF_A == 8
SLEAF(8) SLEAF(9)
#define SLEAF_A call_sleaf_8
#define SLEAF_B call_sleaf_9
#else
SLEAF(14) SLEAF(15)
#define SLEAF_A call_sleaf_14
#define SLEAF_B call_sleaf_15
#endif
#endif

#ifdef HAS_VCLMUL_LEAF
static __attribute__((noinline)) void call_vleaf(void) { vclmul_leaf(Rb, A, B, g_n); }
#ifndef HAS_SCALAR_LEAF
/* Concurrency test: bring in the scalar Zbc leaves next to the vector leaf. */
#include <riscv_bitmanip.h>
static __attribute__((always_inline)) inline void clmul64(uint64_t a, uint64_t b, uint64_t *lo, uint64_t *hi)
{
    *lo = __riscv_clmul_64(a, b);
    *hi = __riscv_clmulh_64(a, b);
}
#include "../../src/mult/karatsuba_zbc/clmul_leaf_specialized.h"
#endif
#define COMBO 1
#endif
#ifdef COMBO
/* independent outputs: vector leaf -> Rb[0..], scalar leaves -> Rb[64..], Rb[96..] */
#if LEAF_B == 9
#define SL_B(r, a, b) clmul_leaf_n9(r, a, b)
#else
#define SL_B(r, a, b) clmul_leaf_n15(r, a, b)
#endif
static __attribute__((noinline)) void call_sl1(void) { SL_B(Rb + 64, A + 32, B + 32); }
static __attribute__((noinline)) void call_sl2(void)
{
    SL_B(Rb + 64, A + 32, B + 32);
    SL_B(Rb + 96, A + 64, B + 64);
}
static __attribute__((noinline)) void call_v_sl1(void)
{
    vclmul_leaf(Rb, A, B, LEAF_B);
    SL_B(Rb + 64, A + 32, B + 32);
}
static __attribute__((noinline)) void call_v_sl2(void)
{
    vclmul_leaf(Rb, A, B, LEAF_B);
    SL_B(Rb + 64, A + 32, B + 32);
    SL_B(Rb + 96, A + 64, B + 64);
}
#endif
static __attribute__((noinline)) void call_vect_mul(void) { vect_mul(O, A, B); }

#ifdef NODE_GEM5
#define MAXREG 64
static const char *lab[MAXREG];
static int labn[MAXREG], labr[MAXREG], nlab;
#else
static ctr_t cc, ci;
static int cmp_d(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}
#endif

static void timeit(const char *name, int n, node_fn f)
{
    int R = n <= 40 ? 64 : n <= 160 ? 16 : 4;
#ifdef NODE_GEM5
    R = n <= 40 ? 8 : n <= 160 ? 2 : 1;
    f(); /* warm */
    m5_dump_reset_stats(); /* closes the previous (unlabelled) gap */
    for (int i = 0; i < R; i++)
        f();
    m5_dump_reset_stats();
    if (nlab < MAXREG) {
        lab[nlab] = name;
        labn[nlab] = n;
        labr[nlab] = R;
        nlab++;
    }
#else
    enum { REPS = 15 };
    double cy[REPS], in[REPS];
    for (int i = 0; i < 16; i++)
        f();
    for (int k = 0; k < REPS; k++) {
        uint64_t c0 = ctr_read(&cc), i0 = ctr_read(&ci);
        for (int i = 0; i < R; i++)
            f();
        uint64_t c1 = ctr_read(&cc), i1 = ctr_read(&ci);
        cy[k] = (double)(c1 - c0) / R;
        in[k] = (double)(i1 - i0) / R;
    }
    qsort(cy, REPS, sizeof(double), cmp_d);
    qsort(in, REPS, sizeof(double), cmp_d);
    printf("%s,%d,%s,%d,%.1f,%.1f,%.1f\n", NODE_TAG, SECURITY_LEVEL, name, n, cy[REPS / 2], cy[0],
           in[REPS / 2]);
    fflush(stdout);
#endif
}

int main(void)
{
    uint64_t x = 0x9e3779b97f4a7c15ULL;
    for (int i = 0; i < MAXW; i++) {
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        A[i] = x;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        B[i] = x;
    }
#ifndef NODE_GEM5
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ci, PERF_COUNT_HW_INSTRUCTIONS))
        return 1;
    printf("# node_probe tag=%s level=%d fast_ctr=%d,%d\n", NODE_TAG, SECURITY_LEVEL, cc.fast, ci.fast);
    printf("tag,level,func,n,median_cyc,min_cyc,median_ins\n");
#else
    m5_reset_stats();
#endif

#ifdef HAS_VCLMUL_LEAF
    g_n = LEAF_A;
    timeit("vleaf", LEAF_A, call_vleaf);
    g_n = LEAF_B;
    timeit("vleaf", LEAF_B, call_vleaf);
#endif
#ifdef COMBO
    timeit("combo_s1", LEAF_B, call_sl1);
    timeit("combo_s2", LEAF_B, call_sl2);
    timeit("combo_v_s1", LEAF_B, call_v_sl1);
    timeit("combo_v_s2", LEAF_B, call_v_sl2);
#endif
#ifdef HAS_SCALAR_LEAF
    timeit("sleaf", LEAF_A, SLEAF_A);
    timeit("sleaf", LEAF_B, SLEAF_B);
#endif

#define T(N) timeit("kmul", N, call_kmul_##N);
#if SECURITY_LEVEL == 128
    T(17) T(18) T(34) T(35) T(69) T(70) T(138) T(139) T(277)
    timeit("vect_mul", 277, call_vect_mul);
#elif SECURITY_LEVEL == 192
    T(17) T(18) T(35) T(36) T(70) T(71) T(140) T(141) T(280) T(281) T(561)
    timeit("vect_mul", 561, call_vect_mul);
#else
    T(28) T(29) T(56) T(57) T(112) T(113) T(225) T(226) T(450) T(451) T(901)
    timeit("vect_mul", 901, call_vect_mul);
#endif

#ifdef NODE_GEM5
    printf("NODE_REGIONS");
    for (int i = 0; i < nlab; i++)
        printf(" %s:%d:%d", lab[i], labn[i], labr[i]);
    printf("\n");
#endif
    return 0;
}
