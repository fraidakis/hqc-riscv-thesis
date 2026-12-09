/*
 * leaf_probe.c — register-accumulating Zvbc leaf (no store->load chain) and
 * its overlap with scalar Zbc leaves on the X100 (VLEN 256).
 *
 * x100_probe3 showed: (G) a vector load/xor/store RMW link costs ~14-17 cycles
 * at any LMUL, and (E) scalar work issued after such a chain overlaps only
 * ~16 cycles, while after a pure vclmul chain it overlaps ~48 cycles (window
 * limited). Mode C (EXP-zvbc-leaf-regacc) still does n+1 RMWs of r.
 *
 * vR8: n=8 at m2 (8 lanes): per row  lo=vclmul, t=lo^hi_prev, hi=vclmulh,
 *      accL ^= slideup(t,i), accH ^= slidedown(t,8-i); two stores at the end.
 * vR9: n=9 = 8x8 vR8 core + X^8 (a8*B + b8*A) on the vector unit (4 vclmul)
 *      + 4 scalar clmul for words 16/17. 20 vclmul at m2 instead of 18 at m4.
 *
 * Measured (cycles per call, min/median over reps): scalar leaves, mode C,
 * vR8/vR9, and three-leaf node work: 3 scalar (T2), vR9 then 2 scalar
 * (sequential, as P1), and a row-interleaved fusion of vR9 with 2 scalar
 * leaves (fused). Correctness of vR8/vR9/fused vs clmul_leaf_n8/n9 is checked.
 *
 *   gcc -O3 -march=rv64gcv_zbc_zbb_zba_zbs_zvbc -fno-tree-vectorize \
 *       -I../../src/mult/karatsuba_zbc leaf_probe.c -o leaf_probe
 */
#define _GNU_SOURCE
#include <riscv_bitmanip.h>
#include <riscv_vector.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ctr.h"

static __attribute__((always_inline)) inline void clmul64(uint64_t a, uint64_t b, uint64_t *lo,
                                                          uint64_t *hi)
{
    *lo = __riscv_clmul_64(a, b);
    *hi = __riscv_clmulh_64(a, b);
}
#include "clmul_leaf_specialized.h"

/* ── register-accumulating vector leaf, pieces as macros so they interleave ── */
#define VR_INIT(B)                                                                   \
    const size_t vl8 = 8;                                                            \
    vuint64m2_t vz = __riscv_vmv_v_x_u64m2(0, vl8);                                  \
    vuint64m2_t vb = __riscv_vle64_v_u64m2((B), vl8);                                \
    vuint64m2_t accL, accH = vz, vhi;
#define VR_ROW0(A)                                                                   \
    accL = __riscv_vclmul_vx_u64m2(vb, (A)[0], vl8);                                 \
    vhi = __riscv_vclmulh_vx_u64m2(vb, (A)[0], vl8);
#define VR_ROW(A, I)                                                                 \
    {                                                                                \
        uint64_t ai_ = (A)[I];                                                       \
        vuint64m2_t t_ = __riscv_vxor_vv_u64m2(__riscv_vclmul_vx_u64m2(vb, ai_, vl8), vhi, vl8); \
        vhi = __riscv_vclmulh_vx_u64m2(vb, ai_, vl8);                                \
        accL = __riscv_vxor_vv_u64m2(accL, __riscv_vslideup_vx_u64m2(vz, t_, (I), vl8), vl8); \
        accH = __riscv_vxor_vv_u64m2(accH, __riscv_vslidedown_vx_u64m2(t_, 8 - (I), vl8), vl8); \
    }
#define VR_FINI8(R)                                                                  \
    accH = __riscv_vxor_vv_u64m2(accH, vhi, vl8);                                    \
    __riscv_vse64_v_u64m2((R), accL, vl8);                                           \
    __riscv_vse64_v_u64m2((R) + 8, accH, vl8);
/* n=9 tail: X^8 (a8*B + b8*A) + X^16 a8*b8, B=b[0..7], A=a[0..7] */
#define VR_FINI9(R, A, B)                                                            \
    {                                                                                \
        uint64_t a8_ = (A)[8], b8_ = (B)[8];                                         \
        vuint64m2_t va_ = __riscv_vle64_v_u64m2((A), vl8);                           \
        vuint64m2_t clo_ = __riscv_vxor_vv_u64m2(__riscv_vclmul_vx_u64m2(vb, a8_, vl8), \
                                                 __riscv_vclmul_vx_u64m2(va_, b8_, vl8), vl8); \
        vuint64m2_t chi_ = __riscv_vxor_vv_u64m2(__riscv_vclmulh_vx_u64m2(vb, a8_, vl8), \
                                                 __riscv_vclmulh_vx_u64m2(va_, b8_, vl8), vl8); \
        accH = __riscv_vxor_vv_u64m2(accH, vhi, vl8);                                \
        accH = __riscv_vxor_vv_u64m2(accH, clo_, vl8);                               \
        accH = __riscv_vxor_vv_u64m2(accH, __riscv_vslideup_vx_u64m2(vz, chi_, 1, vl8), vl8); \
        uint64_t w16_ = __riscv_clmulh_64((B)[7], a8_) ^ __riscv_clmulh_64((A)[7], b8_) ^ \
                        __riscv_clmul_64(a8_, b8_);                                  \
        uint64_t w17_ = __riscv_clmulh_64(a8_, b8_);                                 \
        __riscv_vse64_v_u64m2((R), accL, vl8);                                       \
        __riscv_vse64_v_u64m2((R) + 8, accH, vl8);                                   \
        (R)[16] = w16_;                                                              \
        (R)[17] = w17_;                                                              \
    }
#define VR_CORE_ROWS(A)                                                              \
    VR_ROW0(A) VR_ROW(A, 1) VR_ROW(A, 2) VR_ROW(A, 3) VR_ROW(A, 4) VR_ROW(A, 5)      \
        VR_ROW(A, 6) VR_ROW(A, 7)

static __attribute__((noinline)) void vR8(uint64_t *__restrict__ r, const uint64_t *__restrict__ a,
                                          const uint64_t *__restrict__ b)
{
    VR_INIT(b) VR_CORE_ROWS(a) VR_FINI8(r)
}
static __attribute__((noinline)) void vR9(uint64_t *__restrict__ r, const uint64_t *__restrict__ a,
                                          const uint64_t *__restrict__ b)
{
    VR_INIT(b) VR_CORE_ROWS(a) VR_FINI9(r, a, b)
}

/* ── mode C (EXP-zvbc-leaf-regacc), reference ─────────────────────────────── */
#define VLEAF_BODY(LM, n)                                                            \
    {                                                                                \
        vuint64##LM##_t vb_ = __riscv_vle64_v_u64##LM(b, n);                         \
        __riscv_vse64_v_u64##LM(r + n, __riscv_vmv_v_x_u64##LM(0, n), n);            \
        __riscv_vse64_v_u64##LM(r, __riscv_vclmul_vx_u64##LM(vb_, a[0], n), n);      \
        vuint64##LM##_t hi_ = __riscv_vclmulh_vx_u64##LM(vb_, a[0], n);              \
        for (size_t i = 1; i < n; i++) {                                             \
            uint64_t ai = a[i];                                                      \
            vuint64##LM##_t lo_ = __riscv_vclmul_vx_u64##LM(vb_, ai, n);             \
            vuint64##LM##_t t_ = __riscv_vxor_vv_u64##LM(lo_, hi_, n);               \
            hi_ = __riscv_vclmulh_vx_u64##LM(vb_, ai, n);                            \
            vuint64##LM##_t vr_ = __riscv_vle64_v_u64##LM(r + i, n);                 \
            __riscv_vse64_v_u64##LM(r + i, __riscv_vxor_vv_u64##LM(vr_, t_, n), n);  \
        }                                                                            \
        vuint64##LM##_t vr_ = __riscv_vle64_v_u64##LM(r + n, n);                     \
        __riscv_vse64_v_u64##LM(r + n, __riscv_vxor_vv_u64##LM(vr_, hi_, n), n);     \
    }
static __attribute__((noinline)) void vC8(uint64_t *__restrict__ r, const uint64_t *__restrict__ a,
                                          const uint64_t *__restrict__ b)
{
    VLEAF_BODY(m2, 8)
}
static __attribute__((noinline)) void vC9(uint64_t *__restrict__ r, const uint64_t *__restrict__ a,
                                          const uint64_t *__restrict__ b)
{
    VLEAF_BODY(m4, 9)
}

static __attribute__((noinline)) void s8(uint64_t *__restrict__ r, const uint64_t *__restrict__ a,
                                         const uint64_t *__restrict__ b)
{
    clmul_leaf_n8(r, a, b);
}
static __attribute__((noinline)) void s9(uint64_t *__restrict__ r, const uint64_t *__restrict__ a,
                                         const uint64_t *__restrict__ b)
{
    clmul_leaf_n9(r, a, b);
}

/* ── three-leaf node work (z0, z2, zmid of a kmul_18 bottom node) ─────────── */
typedef struct {
    uint64_t r[3][24];
    uint64_t a[3][16], b[3][16];
} node_t;

static __attribute__((noinline)) void node_sss(node_t *x)
{
    clmul_leaf_n9(x->r[0], x->a[0], x->b[0]);
    clmul_leaf_n9(x->r[1], x->a[1], x->b[1]);
    clmul_leaf_n9(x->r[2], x->a[2], x->b[2]);
}
static __attribute__((noinline)) void node_vss(node_t *x) /* P1 order, vR9 leaf */
{
    {
        VR_INIT(x->b[1]) VR_CORE_ROWS(x->a[1]) VR_FINI9(x->r[1], x->a[1], x->b[1])
    }
    clmul_leaf_n9(x->r[0], x->a[0], x->b[0]);
    clmul_leaf_n9(x->r[2], x->a[2], x->b[2]);
}
static __attribute__((noinline)) void node_ssv(node_t *x)
{
    clmul_leaf_n9(x->r[0], x->a[0], x->b[0]);
    clmul_leaf_n9(x->r[2], x->a[2], x->b[2]);
    {
        VR_INIT(x->b[1]) VR_CORE_ROWS(x->a[1]) VR_FINI9(x->r[1], x->a[1], x->b[1])
    }
}
static __attribute__((noinline)) void node_svs(node_t *x)
{
    clmul_leaf_n9(x->r[0], x->a[0], x->b[0]);
    {
        VR_INIT(x->b[1]) VR_CORE_ROWS(x->a[1]) VR_FINI9(x->r[1], x->a[1], x->b[1])
    }
    clmul_leaf_n9(x->r[2], x->a[2], x->b[2]);
}

/* scalar schoolbook row i of an n=9 leaf (assign on first write, as the
 * specialized leaf: row 0 assigns r[0..9], row i assigns r[i+9]) */
#define SROW9(R, A, B, I)                                                            \
    {                                                                                \
        uint64_t lo_, hi_, ai_ = (A)[I];                                             \
        if ((I) == 0) {                                                              \
            clmul64(ai_, (B)[0], &lo_, &hi_);                                        \
            (R)[0] = lo_;                                                            \
            (R)[1] = hi_;                                                            \
            for (int j_ = 1; j_ < 9; j_++) {                                         \
                clmul64(ai_, (B)[j_], &lo_, &hi_);                                   \
                (R)[j_] ^= lo_;                                                      \
                (R)[j_ + 1] = hi_;                                                   \
            }                                                                        \
        } else {                                                                     \
            for (int j_ = 0; j_ < 8; j_++) {                                         \
                clmul64(ai_, (B)[j_], &lo_, &hi_);                                   \
                (R)[(I) + j_] ^= lo_;                                                \
                (R)[(I) + j_ + 1] ^= hi_;                                            \
            }                                                                        \
            clmul64(ai_, (B)[8], &lo_, &hi_);                                        \
            (R)[(I) + 8] ^= lo_;                                                     \
            (R)[(I) + 9] = hi_;                                                      \
        }                                                                            \
    }
/* fused: vector row i, then scalar row i of the two scalar leaves */
#define FUSE_ROW(I) VR_ROW(x->a[1], I) SROW9(x->r[0], x->a[0], x->b[0], I) SROW9(x->r[2], x->a[2], x->b[2], I)
static __attribute__((noinline)) void node_fused(node_t *x)
{
    uint64_t *__restrict__ r0 = x->r[0], *__restrict__ r1 = x->r[1], *__restrict__ r2 = x->r[2];
    (void)r0;
    (void)r2;
    VR_INIT(x->b[1])
    VR_ROW0(x->a[1])
    SROW9(r0, x->a[0], x->b[0], 0) SROW9(r2, x->a[2], x->b[2], 0)
    _Pragma("GCC unroll 8") for (int i = 1; i < 8; i++) { FUSE_ROW(i) }
    SROW9(r0, x->a[0], x->b[0], 8) SROW9(r2, x->a[2], x->b[2], 8)
    VR_FINI9(r1, x->a[1], x->b[1])
}
/* scalar-only reference with the same SROW9 code (fusion overhead check) */
static __attribute__((noinline)) void node_sss_rows(node_t *x)
{
    uint64_t *__restrict__ r0 = x->r[0], *__restrict__ r1 = x->r[1], *__restrict__ r2 = x->r[2];
    _Pragma("GCC unroll 9") for (int i = 0; i < 9; i++)
    {
        SROW9(r0, x->a[0], x->b[0], i) SROW9(r1, x->a[1], x->b[1], i) SROW9(r2, x->a[2], x->b[2], i)
    }
}

/* ── harness ──────────────────────────────────────────────────────────────── */
static ctr_t cc, ci;
static uint64_t rng_s = 0x243f6a8885a308d3ULL;
static uint64_t rnd(void)
{
    rng_s ^= rng_s << 13;
    rng_s ^= rng_s >> 7;
    rng_s ^= rng_s << 17;
    return rng_s;
}
static int cmpd(const void *p, const void *q)
{
    double a = *(const double *)p, b = *(const double *)q;
    return (a > b) - (a < b);
}

typedef void (*leaf_fn)(uint64_t *, const uint64_t *, const uint64_t *);
typedef void (*node_fn)(node_t *);
#define R_CALLS 2000
#define N_REP 15
static uint64_t lr[32], la[16], lb[16];
static node_t nd;

static void time_leaf(const char *name, int n, leaf_fn f)
{
    double c[N_REP], ins = 0;
    for (int w = 0; w < 200; w++)
        f(lr, la, lb);
    for (int k = 0; k < N_REP; k++) {
        uint64_t c0 = ctr_read(&cc), i0 = ctr_read(&ci);
        for (int j = 0; j < R_CALLS; j++) {
            f(lr, la, lb);
            __asm__ volatile("" ::: "memory");
        }
        uint64_t c1 = ctr_read(&cc), i1 = ctr_read(&ci);
        c[k] = (double)(c1 - c0) / R_CALLS;
        ins = (double)(i1 - i0) / R_CALLS;
    }
    qsort(c, N_REP, sizeof c[0], cmpd);
    printf("leaf,%s,%d,%.1f,%.1f,%.0f\n", name, n, c[0], c[N_REP / 2], ins);
}
static void time_node(const char *name, node_fn f)
{
    double c[N_REP], ins = 0;
    for (int w = 0; w < 200; w++)
        f(&nd);
    for (int k = 0; k < N_REP; k++) {
        uint64_t c0 = ctr_read(&cc), i0 = ctr_read(&ci);
        for (int j = 0; j < R_CALLS; j++) {
            f(&nd);
            __asm__ volatile("" ::: "memory");
        }
        uint64_t c1 = ctr_read(&cc), i1 = ctr_read(&ci);
        c[k] = (double)(c1 - c0) / R_CALLS;
        ins = (double)(i1 - i0) / R_CALLS;
    }
    qsort(c, N_REP, sizeof c[0], cmpd);
    printf("node,%s,9,%.1f,%.1f,%.0f\n", name, c[0], c[N_REP / 2], ins);
}

static int check(void)
{
    int bad = 0;
    for (int t = 0; t < 2000; t++) {
        uint64_t a[16], b[16], r1[24], r2[24];
        for (int i = 0; i < 16; i++) {
            a[i] = rnd();
            b[i] = rnd();
        }
        memset(r1, 0, sizeof r1);
        memset(r2, 0xAA, sizeof r2);
        clmul_leaf_n8(r1, a, b);
        vR8(r2, a, b);
        bad |= memcmp(r1, r2, 16 * 8) != 0;
        clmul_leaf_n9(r1, a, b);
        vR9(r2, a, b);
        bad |= memcmp(r1, r2, 18 * 8) != 0;
        vC9(r2, a, b);
        bad |= memcmp(r1, r2, 18 * 8) != 0;
        node_t x, y;
        for (int l = 0; l < 3; l++)
            for (int i = 0; i < 16; i++) {
                x.a[l][i] = y.a[l][i] = rnd();
                x.b[l][i] = y.b[l][i] = rnd();
            }
        memset(x.r, 0x55, sizeof x.r);
        memset(y.r, 0x33, sizeof y.r);
        node_sss(&x);
        node_fused(&y);
        for (int l = 0; l < 3; l++)
            bad |= (memcmp(x.r[l], y.r[l], 18 * 8) != 0) << (l + 1);
        node_vss(&y);
        for (int l = 0; l < 3; l++)
            bad |= (memcmp(x.r[l], y.r[l], 18 * 8) != 0) << (l + 4);
        node_sss_rows(&y);
        for (int l = 0; l < 3; l++)
            bad |= (memcmp(x.r[l], y.r[l], 18 * 8) != 0) << (l + 7);
        if (bad) {
            printf("# CHECK FAIL t=%d mask=0x%x\n", t, bad);
            return 1;
        }
    }
    printf("# check OK (vR8, vR9, vC9, node_fused, node_vss, node_sss_rows vs clmul_leaf_n8/n9, 2000 inputs)\n");
    return 0;
}

int main(void)
{
    if (__riscv_vsetvlmax_e64m2() != 8) {
        printf("# needs VLEN=256 (m2 = 8 x e64); got VLMAX(e64,m2)=%zu\n", __riscv_vsetvlmax_e64m2());
        return 2;
    }
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ci, PERF_COUNT_HW_INSTRUCTIONS))
        return 1;
    printf("# leaf_probe fast_ctr=%d,%d R=%d reps=%d\n", cc.fast, ci.fast, R_CALLS, N_REP);
    if (check())
        return 1;
    for (int i = 0; i < 16; i++) {
        la[i] = rnd();
        lb[i] = rnd();
    }
    for (int l = 0; l < 3; l++)
        for (int i = 0; i < 16; i++) {
            nd.a[l][i] = rnd();
            nd.b[l][i] = rnd();
        }
    printf("kind,func,n,min_cyc,median_cyc,instret\n");
    time_leaf("s8", 8, s8);
    time_leaf("s9", 9, s9);
    time_leaf("vC8_m2", 8, vC8);
    time_leaf("vC9_m4", 9, vC9);
    time_leaf("vR8_m2", 8, vR8);
    time_leaf("vR9_m2", 9, vR9);
    time_node("sss", node_sss);
    time_node("sss_rows", node_sss_rows);
    time_node("vss", node_vss);
    time_node("svs", node_svs);
    time_node("ssv", node_ssv);
    time_node("fused", node_fused);
    return 0;
}
