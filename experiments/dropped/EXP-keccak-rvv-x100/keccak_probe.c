/*
 * experiments/dropped/EXP-keccak-rvv-x100/keccak_probe.c
 *
 * Go/no-go probe: can a base-RVV (Tier 2 march, no Zvbb) Keccak-f[1600] process
 * two independent states faster than two calls of the shipped scalar permutation
 * (src/common/fips202_zbb.c) on the SpacemiT X100?
 *
 * Kernels (cycles per call, best of N_REP, after a bit-exact check):
 *   S1, S2     shipped scalar permutation, 1 state / 2 states back to back
 *   SG1        the generated scalar round (same IR as the vector and hybrid code)
 *   V<vl>      base-RVV SoA permutation, LMUL=1, vl = 1, 2, 4 states
 *   Vn<vl>     same, compiled without pre-RA scheduling
 *   H<vl>      hybrid: 1 state on the scalar ALUs + vl states in the vector unit,
 *              statements interleaved one to one in one function
 *   Hs<vl>     same, with pre-RA scheduling on
 *   P:*        pipe micro-benchmarks, 12 independent ops per iteration at LMUL=1
 *              vl=2 (shift/logic pipe count, scalar || vector overlap, latency)
 *
 * Build (K3, GCC 15.2), see k3_probe.sh:
 *   python3 gen_rounds.py > keccak_rounds_gen.h
 *   gcc -O3 -march=rv64gcv_zbc_zba -I<repo>/src/common -I<repo>/vendor/hqc-ref/lib/fips202 \
 *       -I<repo>/experiments/EXP-t3t2-attrib keccak_probe.c -o keccak_probe
 *   taskset -c 7 ./keccak_probe <round>      (round rotates the kernel order)
 * Tier 3 build: -DT3 -march=rv64gcv_zbc_zba_zvbc_zvbb (vror for rotates, vandn
 * for and-not, plus Zvbb pipe micro-benchmarks).
 * Correctness only (no perf counters, e.g. qemu-riscv64): add -DNO_PERF.
 *
 * Output: CSV  section,kernel,vl,states,cyc_per_call,cyc_per_state,ins_per_call
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <riscv_vector.h>

/* The shipped permutation, with its own attributes (Zbb, no-schedule-insns). */
#include "fips202_zbb.c"

#ifndef NO_PERF
#include "ctr.h"
#endif

#include "keccak_rounds_gen.h"

#define ROLS(a, n) (((a) << (n)) ^ ((a) >> (64 - (n))))

#ifdef T3
/* Tier 3 (-DT3, march with Zvbb): rotate = vror.vi, and-not = vandn.vv. */
static inline vuint64m1_t vrol_(vuint64m1_t a, unsigned n, size_t vl)
{
    return __riscv_vror_vx_u64m1(a, 64 - n, vl);
}
/* VANDNOT(b, c) = ~b & c = vandn(c, b) (vandn.vv vd, vs2, vs1 = vs2 & ~vs1) */
#define VANDNOT(b, c) __riscv_vandn_vv_u64m1((c), (b), vl)
#else
static inline vuint64m1_t vrol_(vuint64m1_t a, unsigned n, size_t vl)
{
    return __riscv_vor_vv_u64m1(__riscv_vsll_vx_u64m1(a, n, vl),
                                __riscv_vsrl_vx_u64m1(a, 64 - n, vl), vl);
}
#define VANDNOT(b, c) __riscv_vand_vv_u64m1(__riscv_vnot_v_u64m1((b), vl), (c), vl)
#endif
#define VXOR(a, b) __riscv_vxor_vv_u64m1((a), (b), vl)
#define VXORX(a, x) __riscv_vxor_vx_u64m1((a), (x), vl)
#define VROL(a, n) vrol_((a), (n), vl)

#define L25(M, p)                                                                      \
    M(p, 0) M(p, 1) M(p, 2) M(p, 3) M(p, 4) M(p, 5) M(p, 6) M(p, 7) M(p, 8) M(p, 9)     \
    M(p, 10) M(p, 11) M(p, 12) M(p, 13) M(p, 14) M(p, 15) M(p, 16) M(p, 17) M(p, 18)   \
    M(p, 19) M(p, 20) M(p, 21) M(p, 22) M(p, 23) M(p, 24)
#define L5(M, p) M(p, 0) M(p, 1) M(p, 2) M(p, 3) M(p, 4)

#define DECL_S(p, i) uint64_t p##i;
#define DECL_V(p, i) vuint64m1_t p##i;
#define LD_S(p, i) p##i = st[i];
#define ST_S(p, i) st[i] = p##i;
#define LD_V(p, i) p##i = __riscv_vle64_v_u64m1(vs + 4 * (i), vl);
#define ST_V(p, i) __riscv_vse64_v_u64m1(vs + 4 * (i), p##i, vl);

#define DECLS_S L25(DECL_S, sA) L25(DECL_S, sE) L5(DECL_S, sC) L5(DECL_S, sD) L5(DECL_S, sB)
#define DECLS_V L25(DECL_V, vA) L25(DECL_V, vE) L5(DECL_V, vC) L5(DECL_V, vD) L5(DECL_V, vB)

#define ATTR_ZBB_NS __attribute__((noinline, target("arch=+zbb"), optimize("no-schedule-insns")))
#define ATTR_ZBB __attribute__((noinline, target("arch=+zbb")))
#define ATTR_NS __attribute__((noinline, optimize("no-schedule-insns")))
#define ATTR_DEF __attribute__((noinline))

/* ── generated scalar permutation (same IR as V and H) ─────────────────── */
static ATTR_ZBB_NS void perm_s_gen(uint64_t *st)
{
    DECLS_S
    L25(LD_S, sA)
    for (int i = 0; i < NROUNDS; i += 2) {
        KR_S_AE(KeccakF_RoundConstants[i]);
        KR_S_EA(KeccakF_RoundConstants[i + 1]);
    }
    L25(ST_S, sA)
}

/* ── base-RVV SoA permutation: vs[25][4], lane i of state j at vs[4*i + j] ── */
#define PERM_V_BODY                                                                    \
    const size_t vl = __riscv_vsetvl_e64m1(avl);                                      \
    DECLS_V                                                                            \
    L25(LD_V, vA)                                                                      \
    for (int i = 0; i < NROUNDS; i += 2) {                                             \
        KR_V_AE(KeccakF_RoundConstants[i]);                                            \
        KR_V_EA(KeccakF_RoundConstants[i + 1]);                                        \
    }                                                                                  \
    L25(ST_V, vA)

static ATTR_DEF void perm_v(uint64_t *vs, size_t avl) { PERM_V_BODY }
static ATTR_NS void perm_v_ns(uint64_t *vs, size_t avl) { PERM_V_BODY }

/* ── hybrid: st (1 state, scalar) + vs (vl states, vector) ──────────────── */
#define PERM_H_BODY                                                                    \
    const size_t vl = __riscv_vsetvl_e64m1(avl);                                      \
    DECLS_S                                                                            \
    DECLS_V                                                                            \
    L25(LD_S, sA)                                                                      \
    L25(LD_V, vA)                                                                      \
    for (int i = 0; i < NROUNDS; i += 2) {                                             \
        KR_H_AE(KeccakF_RoundConstants[i]);                                            \
        KR_H_EA(KeccakF_RoundConstants[i + 1]);                                        \
    }                                                                                  \
    L25(ST_S, sA)                                                                      \
    L25(ST_V, vA)

static ATTR_ZBB_NS void perm_h(uint64_t *st, uint64_t *vs, size_t avl) { PERM_H_BODY }
static ATTR_ZBB void perm_h_s(uint64_t *st, uint64_t *vs, size_t avl) { PERM_H_BODY }

/* ── state buffers ──────────────────────────────────────────────────────── */
static uint64_t st0[25] __attribute__((aligned(64)));
static uint64_t st1[25] __attribute__((aligned(64)));
static uint64_t vbuf[25 * 4] __attribute__((aligned(64)));

static uint64_t rng_state = 0x243f6a8885a308d3ULL;
static uint64_t rnd(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

/* ── correctness ────────────────────────────────────────────────────────── */
static int check(void)
{
    uint64_t in[5][25], ref[5][25], s[25], v[100];
    int bad = 0;
    for (int t = 0; t < 1000; t++) {
        for (int j = 0; j < 5; j++)
            for (int i = 0; i < 25; i++)
                in[j][i] = ref[j][i] = rnd();
        for (int j = 0; j < 5; j++)
            KeccakF1600_StatePermute(ref[j]);

        memcpy(s, in[0], sizeof s);
        perm_s_gen(s);
        bad += memcmp(s, ref[0], sizeof s) != 0;

        for (size_t vl = 1; vl <= 4; vl *= 2) {
            for (int k = 0; k < 2; k++) {
                for (size_t j = 0; j < vl; j++)
                    for (int i = 0; i < 25; i++)
                        v[4 * i + j] = in[j][i];
                if (k == 0)
                    perm_v(v, vl);
                else
                    perm_v_ns(v, vl);
                for (size_t j = 0; j < vl; j++)
                    for (int i = 0; i < 25; i++)
                        bad += v[4 * i + j] != ref[j][i];
            }
            for (int k = 0; k < 2; k++) {
                memcpy(s, in[0], sizeof s);
                for (size_t j = 0; j < vl; j++)
                    for (int i = 0; i < 25; i++)
                        v[4 * i + j] = in[1 + j][i];
                if (k == 0)
                    perm_h(s, v, vl);
                else
                    perm_h_s(s, v, vl);
                bad += memcmp(s, ref[0], sizeof s) != 0;
                for (size_t j = 0; j < vl; j++)
                    for (int i = 0; i < 25; i++)
                        bad += v[4 * i + j] != ref[1 + j][i];
            }
        }
    }
    return bad;
}

#ifndef NO_PERF
/* ── permutation kernels: n back-to-back calls (dependent, as in a squeeze) ─ */
typedef void (*kfn)(uint64_t n);
static void k_s1(uint64_t n) { while (n--) KeccakF1600_StatePermute(st0); }
static void k_s2(uint64_t n) { while (n--) { KeccakF1600_StatePermute(st0); KeccakF1600_StatePermute(st1); } }
static void k_sg1(uint64_t n) { while (n--) perm_s_gen(st0); }
static void k_v1(uint64_t n) { while (n--) perm_v(vbuf, 1); }
static void k_v2(uint64_t n) { while (n--) perm_v(vbuf, 2); }
static void k_v4(uint64_t n) { while (n--) perm_v(vbuf, 4); }
static void k_vn1(uint64_t n) { while (n--) perm_v_ns(vbuf, 1); }
static void k_vn2(uint64_t n) { while (n--) perm_v_ns(vbuf, 2); }
static void k_vn4(uint64_t n) { while (n--) perm_v_ns(vbuf, 4); }
static void k_h1(uint64_t n) { while (n--) perm_h(st0, vbuf, 1); }
static void k_h2(uint64_t n) { while (n--) perm_h(st0, vbuf, 2); }
static void k_hs1(uint64_t n) { while (n--) perm_h_s(st0, vbuf, 1); }
static void k_hs2(uint64_t n) { while (n--) perm_h_s(st0, vbuf, 2); }

/* ── pipe micro-benchmarks (LMUL=1, vl=2, 12 ops per iteration) ──────────── */
#define VCLOB                                                                  \
    "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v8", "v9", "v10", "v11",  \
    "v12", "v13", "v14", "v15", "v16", "v17", "v18", "v19", "v20", "v21",      \
    "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31"
#define XCLOB "t0", "t1", "t2", "t3", "t4", "t5", "t6", "a2", "a3", "a4", "a5", "a6", "a7"

#define V6A(op, s) op " v1," s "\n\t" op " v2," s "\n\t" op " v3," s "\n\t" \
                   op " v4," s "\n\t" op " v5," s "\n\t" op " v6," s "\n\t"
#define V6B(op, s) op " v7," s "\n\t" op " v8," s "\n\t" op " v9," s "\n\t" \
                   op " v10," s "\n\t" op " v11," s "\n\t" op " v12," s "\n\t"
#define V12(op, s) V6A(op, s) V6B(op, s)
#define V4A(op, s) op " v1," s "\n\t" op " v2," s "\n\t" op " v3," s "\n\t" op " v4," s "\n\t"
#define V4B(op, s) op " v5," s "\n\t" op " v6," s "\n\t" op " v7," s "\n\t" op " v8," s "\n\t"
#define V4C(op, s) op " v9," s "\n\t" op " v10," s "\n\t" op " v11," s "\n\t" op " v12," s "\n\t"
#define CH12(op, d, s) op " " d "," d "," s "\n\t" op " " d "," d "," s "\n\t" op " " d "," d "," s "\n\t" \
                       op " " d "," d "," s "\n\t" op " " d "," d "," s "\n\t" op " " d "," d "," s "\n\t" \
                       op " " d "," d "," s "\n\t" op " " d "," d "," s "\n\t" op " " d "," d "," s "\n\t" \
                       op " " d "," d "," s "\n\t" op " " d "," d "," s "\n\t" op " " d "," d "," s "\n\t"
#define S6(op, s) op " t4," s "\n\t" op " t5," s "\n\t" op " t6," s "\n\t" \
                  op " a5," s "\n\t" op " a6," s "\n\t" op " a7," s "\n\t"
#define S24(op, s) S6(op, s) S6(op, s) S6(op, s) S6(op, s)
/* 12 vxor, each followed by 2 scalar xors */
#define VS1(vd, sd1, sd2) "vxor.vv " vd ", v20, v21\n\txor " sd1 ", t2, t3\n\txor " sd2 ", t3, t2\n\t"
#define VS36 VS1("v1", "t4", "t5") VS1("v2", "t6", "a5") VS1("v3", "a6", "a7") \
             VS1("v4", "t4", "t5") VS1("v5", "t6", "a5") VS1("v6", "a6", "a7") \
             VS1("v7", "t4", "t5") VS1("v8", "t6", "a5") VS1("v9", "a6", "a7") \
             VS1("v10", "t4", "t5") VS1("v11", "t6", "a5") VS1("v12", "a6", "a7")

#define DEFP(fn, body)                                                                     \
    static void fn(uint64_t n)                                                             \
    {                                                                                      \
        __asm__ volatile(".option push\n\t.option arch, +zbb\n\t"                          \
                         "vsetivli t0, 2, e64, m1, ta, ma\n\t"                             \
                         "li t2, 0x5851f42d4c957f2d\n\tli t3, 0x14057b7ef767814f\n\t"      \
                         "vmv.v.x v20, t2\n\tvmv.v.x v21, t3\n\t"                          \
                         "1:\n\t" body "addi %0, %0, -1\n\tbnez %0, 1b\n\t.option pop\n"   \
                         : "+r"(n)                                                         \
                         :                                                                 \
                         : XCLOB, "memory", VCLOB);                                        \
    }

DEFP(p_vxor, V12("vxor.vv", " v20, v21"))
DEFP(p_vand, V12("vand.vv", " v20, v21"))
DEFP(p_vnot, V12("vnot.v", " v20"))
DEFP(p_vsll, V12("vsll.vi", " v20, 7"))
DEFP(p_vsllx, V12("vsll.vx", " v20, t2"))
DEFP(p_vsll_vxor, V6A("vsll.vi", " v20, 7") V6B("vxor.vv", " v20, v21"))
DEFP(p_vsll_vsrl, V6A("vsll.vi", " v20, 7") V6B("vsrl.vi", " v20, 7"))
DEFP(p_vand_vxor, V6A("vand.vv", " v20, v21") V6B("vxor.vv", " v20, v21"))
DEFP(p_vnot_vand, V6A("vnot.v", " v20") V6B("vand.vv", " v20, v21"))
DEFP(p_rot3, V4A("vsll.vi", " v20, 7") V4B("vsrl.vi", " v20, 7") V4C("vor.vv", " v20, v21"))
DEFP(p_lat_vxor, CH12("vxor.vv", "v1", "v20"))
DEFP(p_lat_vsll, CH12("vsll.vi", "v1", "1"))
DEFP(p_s24xor, S24("xor", " t2, t3"))
DEFP(p_s24rori, S24("rori", " t2, 7"))
DEFP(p_vs_mix, VS36)
#ifdef T3
DEFP(p_vror, V12("vror.vi", " v20, 7"))
DEFP(p_vandn, V12("vandn.vv", " v20, v21"))
DEFP(p_vror_vxor, V6A("vror.vi", " v20, 7") V6B("vxor.vv", " v20, v21"))
DEFP(p_vandn_vxor, V6A("vandn.vv", " v20, v21") V6B("vxor.vv", " v20, v21"))
DEFP(p_vror_vsll, V6A("vror.vi", " v20, 7") V6B("vsll.vi", " v20, 7"))
DEFP(p_lat_vror, CH12("vror.vi", "v1", "1"))
#endif

static ctr_t cc, ci;

#define N_REP 9

static void run(const char *sec, const char *name, int vl, int states, unsigned ops, uint64_t n, kfn f)
{
    double best_c = 1e30, best_i = 0;
    f(n / 10 + 1);
    for (int r = 0; r < N_REP; r++) {
        uint64_t c0 = ctr_read(&cc), i0 = ctr_read(&ci);
        f(n);
        uint64_t c1 = ctr_read(&cc), i1 = ctr_read(&ci);
        double c = (double)(c1 - c0) / (double)n;
        if (c < best_c) {
            best_c = c;
            best_i = (double)(i1 - i0) / (double)n;
        }
    }
    /* for P rows: cyc_per_state column = cycles per op */
    printf("%s,%s,%d,%d,%.2f,%.3f,%.1f\n", sec, name, vl, states, best_c,
           best_c / (double)(states ? states : ops), best_i);
    fflush(stdout);
}

struct kern {
    const char *sec, *name;
    int vl, states;
    unsigned ops;
    uint64_t n;
    kfn f;
};

#define NP 4000UL     /* permutation calls per sample */
#define NM 20000UL    /* micro-benchmark iterations per sample */

static const struct kern K[] = {
    {"K", "S1", 0, 1, 0, NP, k_s1},       {"K", "S2", 0, 2, 0, NP, k_s2},
    {"K", "SG1", 0, 1, 0, NP, k_sg1},     {"K", "V1", 1, 1, 0, NP, k_v1},
    {"K", "V2", 2, 2, 0, NP, k_v2},       {"K", "V4", 4, 4, 0, NP, k_v4},
    {"K", "Vn1", 1, 1, 0, NP, k_vn1},     {"K", "Vn2", 2, 2, 0, NP, k_vn2},
    {"K", "Vn4", 4, 4, 0, NP, k_vn4},     {"K", "H1", 1, 2, 0, NP, k_h1},
    {"K", "H2", 2, 3, 0, NP, k_h2},       {"K", "Hs1", 1, 2, 0, NP, k_hs1},
    {"K", "Hs2", 2, 3, 0, NP, k_hs2},
    {"P", "12 vxor", 2, 0, 12, NM, p_vxor},
    {"P", "12 vand", 2, 0, 12, NM, p_vand},
    {"P", "12 vnot", 2, 0, 12, NM, p_vnot},
    {"P", "12 vsll.vi", 2, 0, 12, NM, p_vsll},
    {"P", "12 vsll.vx", 2, 0, 12, NM, p_vsllx},
    {"P", "6 vsll+6 vxor", 2, 0, 12, NM, p_vsll_vxor},
    {"P", "6 vsll+6 vsrl", 2, 0, 12, NM, p_vsll_vsrl},
    {"P", "6 vand+6 vxor", 2, 0, 12, NM, p_vand_vxor},
    {"P", "6 vnot+6 vand", 2, 0, 12, NM, p_vnot_vand},
    {"P", "4 vsll+4 vsrl+4 vor", 2, 0, 12, NM, p_rot3},
    {"P", "vxor chain (latency)", 2, 0, 12, NM, p_lat_vxor},
    {"P", "vsll chain (latency)", 2, 0, 12, NM, p_lat_vsll},
    {"P", "24 xor (scalar)", 0, 0, 24, NM, p_s24xor},
    {"P", "24 rori (scalar)", 0, 0, 24, NM, p_s24rori},
    {"P", "12 vxor+24 xor", 2, 0, 12, NM, p_vs_mix},
#ifdef T3
    {"P", "12 vror.vi", 2, 0, 12, NM, p_vror},
    {"P", "12 vandn", 2, 0, 12, NM, p_vandn},
    {"P", "6 vror+6 vxor", 2, 0, 12, NM, p_vror_vxor},
    {"P", "6 vandn+6 vxor", 2, 0, 12, NM, p_vandn_vxor},
    {"P", "6 vror+6 vsll", 2, 0, 12, NM, p_vror_vsll},
    {"P", "vror chain (latency)", 2, 0, 12, NM, p_lat_vror},
#endif
};
#endif /* NO_PERF */

int main(int argc, char **argv)
{
    int bad = check();
    printf("# keccak_probe check: %s (%d mismatches)\n", bad ? "FAIL" : "PASS", bad);
    if (bad)
        return 1;
#ifdef NO_PERF
    (void)argc;
    (void)argv;
    return 0;
#else
    int round = argc > 1 ? atoi(argv[1]) : 0;
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ci, PERF_COUNT_HW_INSTRUCTIONS))
        return 1;
    for (int i = 0; i < 25; i++)
        st0[i] = rnd(), st1[i] = rnd();
    for (int i = 0; i < 100; i++)
        vbuf[i] = rnd();
    const int nk = (int)(sizeof K / sizeof K[0]);
#ifdef T3
    printf("# tier=3 (Zvbb vror/vandn)\n");
#else
    printf("# tier=2 (base RVV)\n");
#endif
    printf("# keccak_probe round=%d fast_ctr=%d,%d NP=%lu NM=%lu best_of=%d\n", round, cc.fast, ci.fast,
           NP, NM, N_REP);
    printf("section,kernel,vl,states,cyc_per_call,cyc_per_state,ins_per_call\n");
    for (int k = 0; k < nk; k++) {
        const struct kern *p = &K[(k + 7 * round) % nk];
        run(p->sec, p->name, p->vl, p->states, p->ops, p->n, p->f);
    }
    return 0;
#endif
}
