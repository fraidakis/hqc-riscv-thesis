/*
 * x100_probe2.c — second-round microbenchmarks for the Tier 3 vs Tier 2
 * cycle-gap investigation (extends EXP-zvbc-leaf-regacc/vclmul_probe.c).
 *
 *   A  cost vs vl at fixed LMUL (throughput, independent dests) for
 *      vclmul.vx, vxor.vv, vle64, vse64; dependent-chain latency of vclmul.vx
 *   B  store->load forwarding across domains (address-dependency chains):
 *      sd->ld, vse->ld, sd->vle, vse->vle, plus no-store references
 *   B3 bulk leaf/combine boundary: 2 vector stores of 9 words then 18 scalar
 *      loads (as in kmul_17/18), vs scalar stores, vs vector loads
 *   C  scalar clmul throughput, vclmul throughput, and both in one loop
 *   D  vsetvli cost: same vtype, alternating AVL, alternating LMUL
 *
 * Standalone:
 *   gcc -O2 -march=rv64gcv_zbc_zvbc x100_probe2.c -o x100_probe2
 *   taskset -c 7 ./x100_probe2 > probe2.csv
 * Output: CSV  section,kernel,lmul,vl,ops_per_iter,cyc_per_op,cyc_per_iter,ins_per_iter
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ctr.h"

#define N_ITER 20000UL
#define N_REP 9

#define VCLOB                                                                  \
    "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v8", "v9", "v10", "v11",  \
    "v12", "v13", "v14", "v15", "v16", "v17", "v18", "v19", "v20", "v21",      \
    "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31"
#define XCLOB "t0", "t1", "t2", "t3", "t4", "t5", "t6", "a2", "a3", "a4", "a5", "a6", "a7"

#define R2(x) x x
#define R4(x) R2(x) R2(x)
#define R8(x) R4(x) R4(x)
#define R16(x) R8(x) R8(x)

/* Kernel signature: n iterations, buffer p, AVL. */
typedef void (*kfn)(uint64_t n, uint64_t *p, uint64_t avl);

#define PROLOG(vtype)                                                          \
    "vsetvli t0, %2, " vtype "\n\t"                                            \
    "li t2, 0x5851f42d4c957f2d\n\t"                                            \
    "li t3, 0x14057b7ef767814f\n\t"                                            \
    "addi a2, %1, 512\n\t"                                                     \
    "addi a3, %1, 1024\n\t"                                                    \
    "addi a4, %1, 1536\n\t"                                                    \

#define DEFK(fn, vtype, body)                                                  \
    static void fn(uint64_t n, uint64_t *p, uint64_t avl)                      \
    {                                                                          \
        __asm__ volatile(PROLOG(vtype) "1:\n\t" body "addi %0, %0, -1\n\t"     \
                         "bnez %0, 1b\n"                                       \
                         : "+r"(n)                                             \
                         : "r"(p), "r"(avl)                                    \
                         : XCLOB, "memory", VCLOB);                            \
    }

/* ── A: throughput, 12 independent ops per iteration ───────────────────── */
/* dest groups per LMUL (src group v0 (m8: v0), second src v4/v2/v1) */
#define D1(o) o("v8") o("v9") o("v10") o("v11") o("v12") o("v13") o("v14") o("v15") o("v16") o("v17") o("v18") o("v19")
#define D2(o) o("v8") o("v10") o("v12") o("v14") o("v16") o("v18") o("v20") o("v22") o("v24") o("v26") o("v28") o("v30")
#define D4(o) R2(o("v8") o("v12") o("v16") o("v20") o("v24") o("v28"))
#define D8(o) R4(o("v8") o("v16") o("v24"))

#define O_CLX(d) "vclmul.vx " d ", v0, t2\n\t"
#define O_XOR(d) "vxor.vv " d ", v0, v0\n\t"
#define O_LD(d) "vle64.v " d ", (%1)\n\t"
#define ST3 "vse64.v v8, (%1)\n\tvse64.v v16, (a2)\n\tvse64.v v24, (a3)\n\t"

#define DEF_A(L, D)                                                            \
    DEFK(a_clx_m##L, "e64, m" #L ", ta, ma", D(O_CLX))                          \
    DEFK(a_xor_m##L, "e64, m" #L ", ta, ma", D(O_XOR))                          \
    DEFK(a_ld_m##L, "e64, m" #L ", ta, ma", D(O_LD))                            \
    DEFK(a_st_m##L, "e64, m" #L ", ta, ma", R4(ST3))                            \
    DEFK(a_clxlat_m##L, "e64, m" #L ", ta, ma", R16("vclmul.vx v8, v8, t2\n\t"))
DEF_A(1, D1)
DEF_A(2, D2)
DEF_A(4, D4)
DEF_A(8, D8)

/* ── B: forwarding chains via address dependency (8 links per iteration) ── */
/* a6 is the chained pointer; "andi t4, x, 0; add a6, %1, t4" makes the next
 * access address depend on the loaded value without changing it. */
#define LINK_SS "sd t3, 64(a6)\n\tld t3, 64(a6)\n\tandi t4, t3, 0\n\tadd a6, %1, t4\n\t"
#define LINK_LS "ld t3, 64(a6)\n\tandi t4, t3, 0\n\tadd a6, %1, t4\n\t" /* no store */
#define LINK_VS "vse64.v v8, (a6)\n\tld t3, 64(a6)\n\tandi t4, t3, 0\n\tadd a6, %1, t4\n\t"
#define LINK_SV "sd t3, 64(a6)\n\tvle64.v v16, (a6)\n\tvmv.x.s t5, v16\n\tandi t4, t5, 0\n\tadd a6, %1, t4\n\t"
#define LINK_VV "vse64.v v8, (a6)\n\tvle64.v v16, (a6)\n\tvmv.x.s t5, v16\n\tandi t4, t5, 0\n\tadd a6, %1, t4\n\t"
#define LINK_LV "vle64.v v16, (a6)\n\tvmv.x.s t5, v16\n\tandi t4, t5, 0\n\tadd a6, %1, t4\n\t" /* no store */
/* vse covering element 8 then scalar ld of element 0 (first word) */
#define LINK_VS0 "vse64.v v8, (a6)\n\tld t3, 0(a6)\n\tandi t4, t3, 0\n\tadd a6, %1, t4\n\t"

#define DEF_B(L)                                                               \
    DEFK(b_ss_m##L, "e64, m" #L ", ta, ma", "mv a6, %1\n\t" R8(LINK_SS))        \
    DEFK(b_ls_m##L, "e64, m" #L ", ta, ma", "mv a6, %1\n\t" R8(LINK_LS))        \
    DEFK(b_vs_m##L, "e64, m" #L ", ta, ma", "mv a6, %1\n\t" R8(LINK_VS))        \
    DEFK(b_vs0_m##L, "e64, m" #L ", ta, ma", "mv a6, %1\n\t" R8(LINK_VS0))      \
    DEFK(b_sv_m##L, "e64, m" #L ", ta, ma", "mv a6, %1\n\t" R8(LINK_SV))        \
    DEFK(b_vv_m##L, "e64, m" #L ", ta, ma", "mv a6, %1\n\t" R8(LINK_VV))        \
    DEFK(b_lv_m##L, "e64, m" #L ", ta, ma", "mv a6, %1\n\t" R8(LINK_LV))
DEF_B(4)

/* ── B3: bulk leaf -> scalar combine boundary (one "node" per iteration) ──
 * producer: 18 words written to (%1) as 2 vse64 (vl=9 each, AVL ignored) or
 * 18 sd; consumer: 18 ld + xor chain + 1 sd into a2 (another line). */
#define CONS18                                                                 \
    "ld t4, 0(%1)\n\tld t5, 8(%1)\n\tld t6, 16(%1)\n\tld a7, 24(%1)\n\t"       \
    "xor t4, t4, t5\n\txor t6, t6, a7\n\t"                                     \
    "ld t5, 32(%1)\n\tld a7, 40(%1)\n\txor t4, t4, t5\n\txor t6, t6, a7\n\t"   \
    "ld t5, 48(%1)\n\tld a7, 56(%1)\n\txor t4, t4, t5\n\txor t6, t6, a7\n\t"   \
    "ld t5, 64(%1)\n\tld a7, 72(%1)\n\txor t4, t4, t5\n\txor t6, t6, a7\n\t"   \
    "ld t5, 80(%1)\n\tld a7, 88(%1)\n\txor t4, t4, t5\n\txor t6, t6, a7\n\t"   \
    "ld t5, 96(%1)\n\tld a7, 104(%1)\n\txor t4, t4, t5\n\txor t6, t6, a7\n\t"  \
    "ld t5, 112(%1)\n\tld a7, 120(%1)\n\txor t4, t4, t5\n\txor t6, t6, a7\n\t" \
    "ld t5, 128(%1)\n\tld a7, 136(%1)\n\txor t4, t4, t5\n\txor t6, t6, a7\n\t" \
    "xor t4, t4, t6\n\tsd t4, 0(a2)\n\t"
#define PROD_V "vse64.v v8, (%1)\n\taddi t1, %1, 72\n\tvse64.v v12, (t1)\n\t"
#define PROD_S                                                                 \
    "sd t2, 0(%1)\n\tsd t2, 8(%1)\n\tsd t2, 16(%1)\n\tsd t2, 24(%1)\n\t"       \
    "sd t2, 32(%1)\n\tsd t2, 40(%1)\n\tsd t2, 48(%1)\n\tsd t2, 56(%1)\n\t"     \
    "sd t2, 64(%1)\n\tsd t2, 72(%1)\n\tsd t2, 80(%1)\n\tsd t2, 88(%1)\n\t"     \
    "sd t2, 96(%1)\n\tsd t2, 104(%1)\n\tsd t2, 112(%1)\n\tsd t2, 120(%1)\n\t"  \
    "sd t2, 128(%1)\n\tsd t2, 136(%1)\n\t"
#define CONS_V "vle64.v v16, (%1)\n\taddi t1, %1, 72\n\tvle64.v v20, (t1)\n\tvxor.vv v16, v16, v20\n\tvse64.v v16, (a2)\n\t"
DEFK(b3_vs, "e64, m4, ta, ma", PROD_V CONS18)      /* vector store -> scalar loads */
DEFK(b3_ss, "e64, m4, ta, ma", PROD_S CONS18)      /* scalar store -> scalar loads */
DEFK(b3_vv, "e64, m4, ta, ma", PROD_V CONS_V)      /* vector store -> vector loads */
DEFK(b3_sv, "e64, m4, ta, ma", PROD_S CONS_V)      /* scalar store -> vector loads */
DEFK(b3_v_only, "e64, m4, ta, ma", PROD_V)         /* producer alone */
DEFK(b3_s_only, "e64, m4, ta, ma", PROD_S)
DEFK(b3_c_only, "e64, m4, ta, ma", CONS18)         /* consumer alone (no recent store) */

/* ── C: scalar clmul, vclmul, both ───────────────────────────────────────── */
#define S8 "clmul t4, t2, t3\n\tclmul t5, t2, t3\n\tclmul t6, t2, t3\n\tclmul a7, t2, t3\n\t" \
           "clmulh t4, t2, t3\n\tclmulh t5, t2, t3\n\tclmulh t6, t2, t3\n\tclmulh a7, t2, t3\n\t"
#define V2 "vclmul.vx v8, v0, t2\n\tvclmulh.vx v12, v0, t2\n\t"
#define V2B "vclmul.vx v16, v0, t3\n\tvclmulh.vx v20, v0, t3\n\t"
DEFK(c_s16, "e64, m4, ta, ma", R2(S8))
DEFK(c_s32, "e64, m4, ta, ma", R4(S8))
DEFK(c_v2, "e64, m4, ta, ma", V2)
DEFK(c_v4, "e64, m4, ta, ma", V2 V2B)
DEFK(c_v2s16, "e64, m4, ta, ma", V2 R2(S8))
DEFK(c_v2s32, "e64, m4, ta, ma", V2 R4(S8))
DEFK(c_v4s16, "e64, m4, ta, ma", V2 S8 V2B S8)
DEFK(c_v4s32, "e64, m4, ta, ma", V2 R2(S8) V2B R2(S8))
/* T2-leaf-like scalar row: ld b, clmul/clmulh, 2 x (ld r, xor, sd r) */
#define T2ROW "ld t5, 0(a3)\n\tclmul t4, t2, t5\n\tclmulh t6, t2, t5\n\t"       \
              "ld a7, 8(a4)\n\txor a7, a7, t4\n\tsd a7, 8(a4)\n\t"              \
              "ld a7, 16(a4)\n\txor a7, a7, t6\n\tsd a7, 16(a4)\n\t"
DEFK(c_t2row, "e64, m4, ta, ma", R8(T2ROW))

/* ── D: vsetvli ──────────────────────────────────────────────────────────── */
#define XCH "vxor.vv v8, v8, v4\n\t"
DEFK(d_xor, "e64, m4, ta, ma", R8(XCH))
DEFK(d_same, "e64, m4, ta, ma", R8("vsetvli t1, %2, e64, m4, ta, ma\n\t" XCH))
DEFK(d_avl, "e64, m4, ta, ma",
     R4("vsetvli t1, %2, e64, m4, ta, ma\n\t" XCH "li t1, 16\n\tvsetvli t1, t1, e64, m4, ta, ma\n\t" XCH))
DEFK(d_lmul, "e64, m4, ta, ma",
     R4("vsetvli t1, %2, e64, m4, ta, ma\n\t" XCH "vsetvli t1, %2, e64, m2, ta, ma\n\t" XCH))

/* ── measurement ─────────────────────────────────────────────────────────── */
static uint64_t buf[4096] __attribute__((aligned(64)));
static ctr_t cc, ci;

static void vinit(void)
{
    uint64_t a = 0x9e3779b97f4a7c15ULL, b = 0xbf58476d1ce4e5b9ULL;
    __asm__ volatile("vsetvli t0, zero, e64, m8, ta, ma\n\t"
                     "vid.v v0\n\tvmul.vx v0, v0, %0\n\tvxor.vx v0, v0, %1\n\t"
                     "vmv.v.v v8, v0\n\tvadd.vx v8, v8, %0\n\t"
                     "vmv.v.v v16, v8\n\tvxor.vx v16, v16, %1\n\t"
                     "vmv.v.v v24, v16\n\tvadd.vx v24, v24, %1\n" ::"r"(a), "r"(b)
                     : "t0", VCLOB);
}

static void run(const char *sec, const char *name, int lmul, uint64_t avl, kfn f,
                unsigned ops)
{
    double best_c = 1e30, best_i = 0;
    vinit();
    f(N_ITER / 10, buf, avl);
    for (int r = 0; r < N_REP; r++) {
        uint64_t c0 = ctr_read(&cc), i0 = ctr_read(&ci);
        f(N_ITER, buf, avl);
        uint64_t c1 = ctr_read(&cc), i1 = ctr_read(&ci);
        double c = (double)(c1 - c0) / N_ITER;
        if (c < best_c) {
            best_c = c;
            best_i = (double)(i1 - i0) / N_ITER;
        }
    }
    printf("%s,%s,%d,%lu,%u,%.3f,%.2f,%.1f\n", sec, name, lmul, (unsigned long)avl, ops,
           best_c / ops, best_c, best_i);
    fflush(stdout);
}

int main(void)
{
    uint64_t vlenb;
    __asm__ volatile("csrr %0, vlenb" : "=r"(vlenb));
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ci, PERF_COUNT_HW_INSTRUCTIONS))
        return 1;
    for (size_t i = 0; i < sizeof(buf) / sizeof(buf[0]); i++)
        buf[i] = 0x9e3779b97f4a7c15ULL * (i + 1);

    printf("# x100_probe2 VLEN=%lu fast_ctr=%d,%d N_ITER=%lu best_of=%d\n",
           (unsigned long)(vlenb * 8), cc.fast, ci.fast, N_ITER, N_REP);
    printf("section,kernel,lmul,vl,ops_per_iter,cyc_per_op,cyc_per_iter,ins_per_iter\n");

    static const struct { int l; uint64_t vl[7]; } A[] = {
        {1, {1, 2, 4, 0}},
        {2, {2, 4, 8, 0}},
        {4, {1, 4, 8, 9, 14, 15, 16}},
        {8, {9, 16, 17, 18, 28, 29, 32}},
    };
    for (unsigned k = 0; k < 4; k++) {
        for (unsigned j = 0; j < 7 && A[k].vl[j]; j++) {
            uint64_t vl = A[k].vl[j];
            int l = A[k].l;
            kfn clx = l == 1 ? a_clx_m1 : l == 2 ? a_clx_m2 : l == 4 ? a_clx_m4 : a_clx_m8;
            kfn xr = l == 1 ? a_xor_m1 : l == 2 ? a_xor_m2 : l == 4 ? a_xor_m4 : a_xor_m8;
            kfn ld = l == 1 ? a_ld_m1 : l == 2 ? a_ld_m2 : l == 4 ? a_ld_m4 : a_ld_m8;
            kfn st = l == 1 ? a_st_m1 : l == 2 ? a_st_m2 : l == 4 ? a_st_m4 : a_st_m8;
            kfn lat = l == 1 ? a_clxlat_m1 : l == 2 ? a_clxlat_m2 : l == 4 ? a_clxlat_m4 : a_clxlat_m8;
            run("A", "vclmul.vx_tput", l, vl, clx, 12);
            run("A", "vclmul.vx_lat", l, vl, lat, 16);
            run("A", "vxor.vv_tput", l, vl, xr, 12);
            run("A", "vle64_tput", l, vl, ld, 12);
            run("A", "vse64_tput", l, vl, st, 12);
        }
    }

    static const uint64_t BVL[] = {9, 16};
    for (unsigned j = 0; j < 2; j++) {
        uint64_t vl = BVL[j];
        run("B", "sd->ld", 4, vl, b_ss_m4, 8);
        run("B", "ld_only", 4, vl, b_ls_m4, 8);
        run("B", "vse->ld(elem8)", 4, vl, b_vs_m4, 8);
        run("B", "vse->ld(elem0)", 4, vl, b_vs0_m4, 8);
        run("B", "sd->vle+vmv.x.s", 4, vl, b_sv_m4, 8);
        run("B", "vse->vle+vmv.x.s", 4, vl, b_vv_m4, 8);
        run("B", "vle+vmv.x.s_only", 4, vl, b_lv_m4, 8);
    }

    run("B3", "vse->18ld", 4, 9, b3_vs, 1);
    run("B3", "18sd->18ld", 4, 9, b3_ss, 1);
    run("B3", "vse->vle", 4, 9, b3_vv, 1);
    run("B3", "18sd->vle", 4, 9, b3_sv, 1);
    run("B3", "vse_only", 4, 9, b3_v_only, 1);
    run("B3", "18sd_only", 4, 9, b3_s_only, 1);
    run("B3", "18ld_only", 4, 9, b3_c_only, 1);

    static const uint64_t CVL[] = {8, 9, 16};
    run("C", "clmul16", 4, 9, c_s16, 16);
    run("C", "clmul32", 4, 9, c_s32, 32);
    run("C", "t2row(clmul pair+2 RMW)", 4, 9, c_t2row, 8);
    for (unsigned j = 0; j < 3; j++) {
        uint64_t vl = CVL[j];
        run("C", "v2", 4, vl, c_v2, 1);
        run("C", "v4", 4, vl, c_v4, 1);
        run("C", "v2+s16", 4, vl, c_v2s16, 1);
        run("C", "v2+s32", 4, vl, c_v2s32, 1);
        run("C", "v4+s16", 4, vl, c_v4s16, 1);
        run("C", "v4+s32", 4, vl, c_v4s32, 1);
    }

    run("D", "vxor_chain", 4, 9, d_xor, 8);
    run("D", "vsetvli(same)+vxor", 4, 9, d_same, 8);
    run("D", "vsetvli(avl 9/16)+vxor", 4, 9, d_avl, 8);
    run("D", "vsetvli(m4/m2)+vxor", 4, 9, d_lmul, 8);
    return 0;
}
