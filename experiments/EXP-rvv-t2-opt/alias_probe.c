/* alias_probe.c — sensitivity of the Karatsuba tree (no Toom) to the mod-4K
 * placement of its buffers (K3). r (unreduced) at a 4K-aligned base, tmp at
 * r + 2n + d words, inputs a/b at fixed non-aliased offsets; sweeps d. */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "../EXP-t3t2-attrib/ctr.h"
#include "gf2x_rvv_t2opt.c"
#define NW VEC_N_SIZE_64
static uint64_t WS[2 * NW + 4096 + 4 * NW + 4096] __attribute__((aligned(4096)));
static uint64_t AB[2 * NW + 4096] __attribute__((aligned(4096)));
static ctr_t cc;
static int cmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static uint64_t *R, *T, *PA, *PB;
static __attribute__((noinline)) void run(void)
{
#if SECURITY_LEVEL == 128
    kmul_277(R, PA, PB, T);
#elif SECURITY_LEVEL == 192
    kmul_561(R, PA, PB, T);
#else
    kmul_901(R, PA, PB, T);
#endif
}
int main(int argc, char **argv)
{
    size_t aoff = argc > 1 ? strtoul(argv[1], 0, 0) : 40;  /* a/b offset (words) mod 512 */
    PA = AB + aoff; PB = AB + NW + aoff + 24;
    for (size_t i = 0; i < 2 * NW + 1024; i++) AB[i] = 0x9e3779b97f4a7c15ULL * (i + 3) ^ (i << 17);
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES)) return 1;
    R = WS;
    printf("level,aoff,d,cycles\n");
    for (size_t d = 0; d < 512; d += 8) {
        T = WS + 2 * NW + d;
        double c[15];
        for (int i = 0; i < 4; i++) run();
        for (int k = 0; k < 15; k++) { uint64_t t0 = ctr_read(&cc); run(); run(); c[k] = (double)(ctr_read(&cc) - t0) / 2; }
        qsort(c, 15, sizeof c[0], cmp);
        printf("%d,%zu,%zu,%.0f\n", SECURITY_LEVEL, aoff, d, c[7]);
    }
    return 0;
}
