/*
 * vclmul_probe.c — latency / throughput probe for Zvbc vclmul[h] (Linux, native)
 *
 * Measures, at SEW=64 and LMUL ∈ {1,2,4,8}:
 *   lat  — cycles per instruction in a dependent chain  (vd = op(vd, vs))
 *   tput — cycles per instruction with independent dests (vd_i = op(va, vb))
 * for vclmul.vv / vclmulh.vv, plus reference ops vxor.vv (simple ALU) and
 * vmul.vv (integer multiplier), and scalar Zbc clmul.
 * Also vector load/store throughput, store->load forwarding latency, and the
 * read-modify-write pattern of the vclmul_leaf schoolbook loop.
 *
 * Standalone (not part of CMake / Makefile.hw):
 *   gcc -O2 -march=rv64gcv_zbc_zvbc experiments/EXP-zvbc-leaf-regacc/vclmul_probe.c -o vclmul_probe
 *   taskset -c 7 ./vclmul_probe
 *
 * Cycles come from perf_event_open (user-only), since rdcycle is normally
 * trapped in user mode on recent kernels. Wall-clock ns are reported too, so
 * the effective frequency (cycles/ns) can be sanity-checked.
 */
#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define N_ITER 200000UL
#define N_REP 7

/* ── asm text helpers ─────────────────────────────────────────────────────── */
#define I(op, d, a, b) op " " d ", " a ", " b "\n\t"
#define R2(x) x x
#define R4(x) R2(x) R2(x)
#define R8(x) R4(x) R4(x)
#define R16(x) R8(x) R8(x)

/* Dependent chain: 16 ops on one destination group. */
#define LAT(op, d, s) R16(I(op, d, d, s))

/* Independent dests; sources are never written (no RAW between ops). */
#define TP_M1(op)                                                             \
    I(op, "v1", "v0", "v31") I(op, "v2", "v0", "v31") I(op, "v3", "v0", "v31") \
    I(op, "v4", "v0", "v31") I(op, "v5", "v0", "v31") I(op, "v6", "v0", "v31") \
    I(op, "v7", "v0", "v31") I(op, "v8", "v0", "v31")                         /* 8 */
#define TP_M2(op)                                                             \
    I(op, "v4", "v0", "v2") I(op, "v6", "v0", "v2") I(op, "v8", "v0", "v2")    \
    I(op, "v10", "v0", "v2") I(op, "v12", "v0", "v2") I(op, "v14", "v0", "v2") \
    I(op, "v16", "v0", "v2") I(op, "v18", "v0", "v2")                         /* 8 */
#define TP_M4(op)                                                             \
    I(op, "v8", "v0", "v4") I(op, "v12", "v0", "v4") I(op, "v16", "v0", "v4")  \
    I(op, "v20", "v0", "v4") I(op, "v24", "v0", "v4") I(op, "v28", "v0", "v4") /* 6 */
#define TP_M8(op) I(op, "v16", "v0", "v8") I(op, "v24", "v0", "v8")           /* 2 */

#define VCLOB                                                                  \
    "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v8", "v9", "v10", "v11",  \
    "v12", "v13", "v14", "v15", "v16", "v17", "v18", "v19", "v20", "v21",      \
    "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31"

#define DEFN(fn, vtype, body)                                                  \
    static void fn(uint64_t n)                                                 \
    {                                                                          \
        __asm__ volatile("vsetvli t0, zero, " vtype "\n\t"                     \
                         "1:\n\t" body "addi %0, %0, -1\n\t"                   \
                         "bnez %0, 1b\n"                                       \
                         : "+r"(n)                                             \
                         :                                                     \
                         : "t0", "memory", VCLOB);                             \
    }

/* For each op: lat/tput at m1, m2, m4, m8. Ops per loop body in the table. */
#define DEF_OP(tag, op)                                                        \
    DEFN(lat_##tag##_m1, "e64, m1, ta, ma", LAT(op, "v1", "v0"))               \
    DEFN(lat_##tag##_m2, "e64, m2, ta, ma", LAT(op, "v2", "v0"))               \
    DEFN(lat_##tag##_m4, "e64, m4, ta, ma", LAT(op, "v4", "v0"))               \
    DEFN(lat_##tag##_m8, "e64, m8, ta, ma", LAT(op, "v8", "v0"))               \
    DEFN(tp_##tag##_m1, "e64, m1, ta, ma", R2(TP_M1(op)))                      \
    DEFN(tp_##tag##_m2, "e64, m2, ta, ma", R2(TP_M2(op)))                      \
    DEFN(tp_##tag##_m4, "e64, m4, ta, ma", R2(TP_M4(op)))                      \
    DEFN(tp_##tag##_m8, "e64, m8, ta, ma", R8(TP_M8(op)))

DEF_OP(vxor, "vxor.vv")
DEF_OP(vmul, "vmul.vv")
DEF_OP(vclmul, "vclmul.vv")
DEF_OP(vclmulh, "vclmulh.vv")

/* Slides: vd must not overlap vs2, so chains ping-pong between v8 and v16
 * (valid groups at any LMUL). tput uses dests disjoint from source v8.
 * Scalar operand is t1 (= 0 for vslide1up, = 3 for vslideup offset). */
#define SL(op, d, s) op " " d ", " s ", t1\n\t"
#define SL_LAT(op) R8(SL(op, "v16", "v8") SL(op, "v8", "v16"))          /* 16 */
#define SL_TP_SMALL(op)                                                       \
    SL(op, "v16", "v8") SL(op, "v24", "v8") SL(op, "v4", "v8")                \
    SL(op, "v20", "v8") SL(op, "v28", "v8") SL(op, "v0", "v8")       /* 6 */
#define SL_TP_M8(op) SL(op, "v16", "v8") SL(op, "v24", "v8") SL(op, "v0", "v8") /* 3 */

#define DEFS(fn, vtype, t1val, body)                                           \
    static void fn(uint64_t n)                                                 \
    {                                                                          \
        __asm__ volatile("vsetvli t0, zero, " vtype "\n\t"                     \
                         "li t1, " t1val "\n\t"                                \
                         "1:\n\t" body "addi %0, %0, -1\n\t"                   \
                         "bnez %0, 1b\n"                                       \
                         : "+r"(n)                                             \
                         :                                                     \
                         : "t0", "t1", "memory", VCLOB);                       \
    }

#define DEF_SL(tag, op, t1val)                                                 \
    DEFS(lat_##tag##_m1, "e64, m1, ta, ma", t1val, SL_LAT(op))                 \
    DEFS(lat_##tag##_m2, "e64, m2, ta, ma", t1val, SL_LAT(op))                 \
    DEFS(lat_##tag##_m4, "e64, m4, ta, ma", t1val, SL_LAT(op))                 \
    DEFS(lat_##tag##_m8, "e64, m8, ta, ma", t1val, SL_LAT(op))                 \
    DEFS(tp_##tag##_m1, "e64, m1, ta, ma", t1val, R2(SL_TP_SMALL(op)))         \
    DEFS(tp_##tag##_m2, "e64, m2, ta, ma", t1val, R2(SL_TP_SMALL(op)))         \
    DEFS(tp_##tag##_m4, "e64, m4, ta, ma", t1val, R2(SL_TP_SMALL(op)))         \
    DEFS(tp_##tag##_m8, "e64, m8, ta, ma", t1val, R4(SL_TP_M8(op)))

DEF_SL(vslide1up, "vslide1up.vx", "0")
DEF_SL(vslideup, "vslideup.vx", "3")

/* Scalar Zbc clmul reference. */
static void lat_clmul(uint64_t n)
{
    __asm__ volatile("li t1, 0x5851f42d4c957f2d\n\t"
                     "li t2, 0x14057b7ef767814f\n\t"
                     "1:\n\t" R16("clmul t1, t1, t2\n\t")
                     "addi %0, %0, -1\n\tbnez %0, 1b\n"
                     : "+r"(n)
                     :
                     : "t1", "t2", "memory");
}
static void tp_clmul(uint64_t n)
{
    __asm__ volatile("li t1, 0x5851f42d4c957f2d\n\t"
                     "li t2, 0x14057b7ef767814f\n\t"
                     "1:\n\t" R2("clmul t3, t1, t2\n\tclmul t4, t1, t2\n\t"
                                 "clmul t5, t1, t2\n\tclmul t6, t1, t2\n\t"
                                 "clmul a2, t1, t2\n\tclmul a3, t1, t2\n\t"
                                 "clmul a4, t1, t2\n\tclmul a5, t1, t2\n\t")
                     "addi %0, %0, -1\n\tbnez %0, 1b\n"
                     : "+r"(n)
                     :
                     : "t1", "t2", "t3", "t4", "t5", "t6", "a2", "a3", "a4",
                       "a5", "memory");
}

/* ── vector memory kernels ───────────────────────────────────────────────────
 * All take a 64-byte-aligned, L1-resident buffer pointer p (operand %1).
 * Data registers v8/v16/v24 and XOR operand v0 are valid groups at any LMUL.
 *
 *   ld      — independent vle64 (WAW only), 12/iter
 *   ldm8    — same, from p+8 (element- but not line-aligned, like r+j+1)
 *   st      — vse64 to 3 disjoint addresses, 12/iter
 *   fwd0    — vse64 → vle64 same address, loop-carried chain, 8 pairs/iter
 *   fwd8    — vse64 to p → vle64 from p+8 (partial overlap), 8 pairs/iter
 *   rmw_ovl — leaf pattern: 8× {vle; vxor; vse} at offsets 0,8,8,16,16,24,24,32
 *             (each load overlaps the previous store) — one serial chain
 *   rmw_dis — same 8 RMWs on 8 disjoint addresses (512 B apart) — 8 chains
 */
#define SPACE "512"
#define MEM_SETUP                                                              \
    "addi t1, %1, 8\n\t"                                                       \
    "addi t2, %1, 16\n\t"                                                      \
    "addi t3, %1, 24\n\t"                                                      \
    "addi t4, %1, 32\n\t"                                                      \
    "addi a2, %1, " SPACE "\n\t"                                               \
    "addi a3, a2, " SPACE "\n\t"                                               \
    "addi a4, a3, " SPACE "\n\t"                                               \
    "addi a5, a4, " SPACE "\n\t"                                               \
    "addi a6, a5, " SPACE "\n\t"                                               \
    "addi a7, a6, " SPACE "\n\t"                                               \
    "addi t5, a7, " SPACE "\n\t"

#define LD3(a) "vle64.v v8, (" a ")\n\tvle64.v v16, (" a ")\n\tvle64.v v24, (" a ")\n\t"
#define ST3 "vse64.v v8, (%1)\n\tvse64.v v16, (a2)\n\tvse64.v v24, (a3)\n\t"
#define FWD(a) "vse64.v v8, (%1)\n\tvle64.v v8, (" a ")\n\t"
#define RMW(a) "vle64.v v8, (" a ")\n\tvxor.vv v8, v8, v0\n\tvse64.v v8, (" a ")\n\t"
#define RMW_OVL RMW("%1") RMW("t1") RMW("t1") RMW("t2") RMW("t2") RMW("t3") RMW("t3") RMW("t4")
#define RMW_DIS RMW("%1") RMW("a2") RMW("a3") RMW("a4") RMW("a5") RMW("a6") RMW("a7") RMW("t5")

#define DEFM(fn, vtype, body)                                                  \
    static void fn(uint64_t n, uint64_t *p)                                    \
    {                                                                          \
        __asm__ volatile("vsetvli t0, zero, " vtype "\n\t" MEM_SETUP           \
                         "1:\n\t" body "addi %0, %0, -1\n\t"                   \
                         "bnez %0, 1b\n"                                       \
                         : "+r"(n)                                             \
                         : "r"(p)                                              \
                         : "t0", "t1", "t2", "t3", "t4", "t5", "a2", "a3",     \
                           "a4", "a5", "a6", "a7", "memory", VCLOB);           \
    }

#define DEF_MEM(lm)                                                            \
    DEFM(mem_ld_m##lm, "e64, m" #lm ", ta, ma", R4(LD3("%1")))                 \
    DEFM(mem_ldm8_m##lm, "e64, m" #lm ", ta, ma", R4(LD3("t1")))               \
    DEFM(mem_st_m##lm, "e64, m" #lm ", ta, ma", R4(ST3))                       \
    DEFM(mem_fwd0_m##lm, "e64, m" #lm ", ta, ma", R8(FWD("%1")))               \
    DEFM(mem_fwd8_m##lm, "e64, m" #lm ", ta, ma", R8(FWD("t1")))               \
    DEFM(mem_rmwo_m##lm, "e64, m" #lm ", ta, ma", RMW_OVL)                     \
    DEFM(mem_rmwd_m##lm, "e64, m" #lm ", ta, ma", RMW_DIS)

DEF_MEM(1)
DEF_MEM(2)
DEF_MEM(4)
DEF_MEM(8)

/* 16 KiB, L1-resident; disjoint addresses span 7*512 + 8*128 B < 4.6 KiB. */
static uint64_t membuf[2048] __attribute__((aligned(64)));

/* Fill all vector registers with non-trivial data (timing should be
 * data-independent under Zvkt, but avoid all-zero operands anyway). */
static void vinit(void)
{
    uint64_t a = 0x9e3779b97f4a7c15ULL, b = 0xbf58476d1ce4e5b9ULL;
    __asm__ volatile("vsetvli t0, zero, e64, m8, ta, ma\n\t"
                     "vid.v v0\n\t"
                     "vmul.vx v0, v0, %0\n\t"
                     "vxor.vx v0, v0, %1\n\t"
                     "vmv.v.v v8, v0\n\t"
                     "vadd.vx v8, v8, %0\n\t"
                     "vmv.v.v v16, v8\n\t"
                     "vxor.vx v16, v16, %1\n\t"
                     "vmv.v.v v24, v16\n\t"
                     "vadd.vx v24, v24, %1\n"
                     :
                     : "r"(a), "r"(b)
                     : "t0", VCLOB);
}

/* ── measurement ──────────────────────────────────────────────────────────── */
static int perf_fd = -1;

static void perf_open(void)
{
    struct perf_event_attr pe;
    memset(&pe, 0, sizeof(pe));
    pe.type = PERF_TYPE_HARDWARE;
    pe.size = sizeof(pe);
    pe.config = PERF_COUNT_HW_CPU_CYCLES;
    pe.disabled = 0;
    pe.exclude_kernel = 1;
    pe.exclude_hv = 1;
    perf_fd = (int)syscall(SYS_perf_event_open, &pe, 0, -1, -1, 0);
    if (perf_fd < 0)
        perror("perf_event_open (cycles unavailable, reporting ns only)");
}

static uint64_t cycles_now(void)
{
    uint64_t v = 0;
    if (perf_fd >= 0 && read(perf_fd, &v, sizeof(v)) != (ssize_t)sizeof(v))
        v = 0;
    return v;
}

static uint64_t ns_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

typedef void (*kern_fn)(uint64_t);

/* Returns best-of-N_REP cycles and ns per instruction. */
static void measure(kern_fn fn, unsigned ops_per_iter, double *cpi, double *npi)
{
    double best_c = 1e30, best_n = 1e30;
    fn(N_ITER / 10); /* warm-up */
    for (int r = 0; r < N_REP; r++) {
        uint64_t c0 = cycles_now(), t0 = ns_now();
        fn(N_ITER);
        uint64_t c1 = cycles_now(), t1 = ns_now();
        double ops = (double)N_ITER * ops_per_iter;
        double c = (double)(c1 - c0) / ops, n = (double)(t1 - t0) / ops;
        if (c < best_c) best_c = c;
        if (n < best_n) best_n = n;
    }
    *cpi = best_c;
    *npi = best_n;
}

typedef void (*mem_fn)(uint64_t, uint64_t *);

static void measure_mem(mem_fn fn, unsigned ops_per_iter, double *cpi,
                        double *npi)
{
    double best_c = 1e30, best_n = 1e30;
    fn(N_ITER / 10, membuf);
    for (int r = 0; r < N_REP; r++) {
        uint64_t c0 = cycles_now(), t0 = ns_now();
        fn(N_ITER, membuf);
        uint64_t c1 = cycles_now(), t1 = ns_now();
        double ops = (double)N_ITER * ops_per_iter;
        double c = (double)(c1 - c0) / ops, n = (double)(t1 - t0) / ops;
        if (c < best_c) best_c = c;
        if (n < best_n) best_n = n;
    }
    *cpi = best_c;
    *npi = best_n;
}

struct mrow {
    const char *name;
    unsigned lmul;
    mem_fn fn;
    unsigned ops;
};

#define MROWS(lm)                                                              \
    {"vle64", lm, mem_ld_m##lm, 12},                                           \
    {"vle64(+8B)", lm, mem_ldm8_m##lm, 12},                                    \
    {"vse64", lm, mem_st_m##lm, 12},                                           \
    {"fwd_same", lm, mem_fwd0_m##lm, 8},                                       \
    {"fwd_+8B", lm, mem_fwd8_m##lm, 8},                                        \
    {"rmw_overlap(leaf)", lm, mem_rmwo_m##lm, 8},                              \
    {"rmw_disjoint", lm, mem_rmwd_m##lm, 8}

struct row {
    const char *op;
    unsigned lmul;
    kern_fn lat;
    unsigned lat_ops;
    kern_fn tp;
    unsigned tp_ops;
};

#define ROWS(tag, name)                                                        \
    {name, 1, lat_##tag##_m1, 16, tp_##tag##_m1, 16},                          \
    {name, 2, lat_##tag##_m2, 16, tp_##tag##_m2, 16},                          \
    {name, 4, lat_##tag##_m4, 16, tp_##tag##_m4, 12},                          \
    {name, 8, lat_##tag##_m8, 16, tp_##tag##_m8, 16}

#define SLROWS(tag, name)                                                      \
    {name, 1, lat_##tag##_m1, 16, tp_##tag##_m1, 12},                          \
    {name, 2, lat_##tag##_m2, 16, tp_##tag##_m2, 12},                          \
    {name, 4, lat_##tag##_m4, 16, tp_##tag##_m4, 12},                          \
    {name, 8, lat_##tag##_m8, 16, tp_##tag##_m8, 12}

int main(void)
{
    uint64_t vlenb;
    __asm__ volatile("csrr %0, vlenb" : "=r"(vlenb));
    unsigned vlen = (unsigned)(vlenb * 8);

    perf_open();
    vinit();

    static const struct row rows[] = {
        ROWS(vxor, "vxor.vv"),
        ROWS(vmul, "vmul.vv"),
        ROWS(vclmul, "vclmul.vv"),
        ROWS(vclmulh, "vclmulh.vv"),
        SLROWS(vslide1up, "vslide1up.vx"),
        SLROWS(vslideup, "vslideup.vx(3)"),
    };

    printf("# vclmul_probe: VLEN=%u, SEW=64, N_ITER=%lu, best of %d\n", vlen,
           N_ITER, N_REP);
    printf("op,lmul,elems,lat_cyc,tput_cyc,elems_per_cyc,lat_ns,tput_ns,"
           "ghz\n");

    double cpi, npi, lcpi, lnpi;
    measure(lat_clmul, 16, &lcpi, &lnpi);
    measure(tp_clmul, 16, &cpi, &npi);
    printf("clmul(scalar),-,1,%.2f,%.2f,%.2f,%.3f,%.3f,%.2f\n", lcpi, cpi,
           1.0 / cpi, lnpi, npi, cpi / npi);

    for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        const struct row *r = &rows[i];
        unsigned elems = vlen * r->lmul / 64;
        vinit();
        measure(r->lat, r->lat_ops, &lcpi, &lnpi);
        measure(r->tp, r->tp_ops, &cpi, &npi);
        printf("%s,%u,%u,%.2f,%.2f,%.2f,%.3f,%.3f,%.2f\n", r->op, r->lmul,
               elems, lcpi, cpi, elems / cpi, lnpi, npi, cpi / npi);
    }

    /* ── vector memory ─────────────────────────────────────────────────── */
    static const struct mrow mrows[] = {
        MROWS(1), MROWS(2), MROWS(4), MROWS(8),
    };
    for (size_t i = 0; i < sizeof(membuf) / sizeof(membuf[0]); i++)
        membuf[i] = 0x9e3779b97f4a7c15ULL * (i + 1);

    printf("\n# vector memory (cycles per op; fwd* = per store+load pair, "
           "rmw* = per vle+vxor+vse)\n");
    printf("kernel,lmul,bytes,cyc_per_op,bytes_per_cyc,ns_per_op\n");
    for (size_t i = 0; i < sizeof(mrows) / sizeof(mrows[0]); i++) {
        const struct mrow *m = &mrows[i];
        unsigned bytes = vlen * m->lmul / 8;
        vinit();
        measure_mem(m->fn, m->ops, &cpi, &npi);
        printf("%s,%u,%u,%.2f,%.2f,%.3f\n", m->name, m->lmul, bytes, cpi,
               bytes / cpi, npi);
    }
    return 0;
}
