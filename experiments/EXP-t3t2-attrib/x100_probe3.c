/*
 * x100_probe3.c — why does a Zvbc leaf not overlap with a scalar Zbc leaf on
 * the X100 (node_probe combo_v_s2 ~= vleaf + 2 sleaf), when vclmul and clmul
 * overlap perfectly in a tight ALU-only loop (x100_probe2 section C)?
 *
 *   F  pipe sharing: vclmul+vxor, vclmul+vle, vclmul+vse, vle+vse (m4, vl=9)
 *   G  RMW overlap chain (leaf pattern) at m1/m2/m4, vl = VLMAX and vl = 9/8/4
 *   E  long-latency vector block followed by a scalar block, per iteration:
 *        VC  = 16 dependent vclmul.vx m4 (no memory, ~128 cycles)
 *        VM  = vector memory block: 8x {vle; vxor; vse} overlapping RMW chain
 *        SC  = 192 scalar clmul/xor, no memory (~64-70 cycles at ~3 IPC)
 *        SM  = 64 scalar {ld; xor; sd} RMW on a disjoint buffer (+2 KiB)
 *      each alone and VC+SC, VC+SM, VM+SC, VM+SM: overlap = alone_sum - pair
 *
 *   gcc -O2 -march=rv64gcv_zbc_zvbc x100_probe3.c -o x100_probe3
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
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
#define R32(x) R16(x) R16(x)
#define R64(x) R32(x) R32(x)

typedef void (*kfn)(uint64_t n, uint64_t *p, uint64_t avl);
#define PROLOG(vtype)                                                          \
    "vsetvli t0, %2, " vtype "\n\t"                                            \
    "li t2, 0x5851f42d4c957f2d\n\t"                                            \
    "li t3, 0x14057b7ef767814f\n\t"                                            \
    "addi a2, %1, 8\n\taddi a3, %1, 16\n\taddi a4, %1, 24\n\taddi a5, %1, 32\n\t" \
    "addi a7, %1, 2047\n\taddi a7, a7, 1\n\t" /* a7 = p + 2048: scalar buffer */
#define DEFK(fn, vtype, body)                                                  \
    static void fn(uint64_t n, uint64_t *p, uint64_t avl)                      \
    {                                                                          \
        __asm__ volatile(PROLOG(vtype) "1:\n\t" body "addi %0, %0, -1\n\t"     \
                         "bnez %0, 1b\n"                                       \
                         : "+r"(n)                                             \
                         : "r"(p), "r"(avl)                                    \
                         : XCLOB, "memory", VCLOB);                            \
    }

/* ── F: pipe sharing (6 + 6 independent ops) ────────────────────────────── */
#define CL6 "vclmul.vx v8, v0, t2\n\tvclmul.vx v12, v0, t2\n\tvclmul.vx v16, v0, t2\n\t" \
            "vclmul.vx v20, v0, t2\n\tvclmul.vx v24, v0, t2\n\tvclmul.vx v28, v0, t2\n\t"
#define XO6 "vxor.vv v8, v4, v4\n\tvxor.vv v12, v4, v4\n\tvxor.vv v16, v4, v4\n\t" \
            "vxor.vv v20, v4, v4\n\tvxor.vv v24, v4, v4\n\tvxor.vv v28, v4, v4\n\t"
#define CLX6 "vclmul.vx v8, v0, t2\n\tvxor.vv v12, v4, v4\n\tvclmul.vx v16, v0, t2\n\t" \
             "vxor.vv v20, v4, v4\n\tvclmul.vx v24, v0, t2\n\tvxor.vv v28, v4, v4\n\t"
#define LD6 "vle64.v v8, (%1)\n\tvle64.v v12, (%1)\n\tvle64.v v16, (%1)\n\t" \
            "vle64.v v20, (%1)\n\tvle64.v v24, (%1)\n\tvle64.v v28, (%1)\n\t"
#define ST6 "vse64.v v4, (a7)\n\tvse64.v v4, (a7)\n\tvse64.v v4, (a7)\n\t" \
            "vse64.v v4, (a7)\n\tvse64.v v4, (a7)\n\tvse64.v v4, (a7)\n\t"
#define CLLD "vclmul.vx v8, v0, t2\n\tvle64.v v12, (%1)\n\tvclmul.vx v16, v0, t2\n\t" \
             "vle64.v v20, (%1)\n\tvclmul.vx v24, v0, t2\n\tvle64.v v28, (%1)\n\t"
#define CLST "vclmul.vx v8, v0, t2\n\tvse64.v v4, (a7)\n\tvclmul.vx v16, v0, t2\n\t" \
             "vse64.v v4, (a7)\n\tvclmul.vx v24, v0, t2\n\tvse64.v v4, (a7)\n\t"
#define LDST "vle64.v v8, (%1)\n\tvse64.v v4, (a7)\n\tvle64.v v16, (%1)\n\t" \
             "vse64.v v4, (a7)\n\tvle64.v v24, (%1)\n\tvse64.v v4, (a7)\n\t"
DEFK(f_cl, "e64, m4, ta, ma", R2(CL6))   /* 12 vclmul */
DEFK(f_xo, "e64, m4, ta, ma", R2(XO6))   /* 12 vxor */
DEFK(f_clx, "e64, m4, ta, ma", R2(CLX6)) /* 6 vclmul + 6 vxor */
DEFK(f_ld, "e64, m4, ta, ma", R2(LD6))   /* 12 vle */
DEFK(f_st, "e64, m4, ta, ma", R2(ST6))   /* 12 vse */
DEFK(f_clld, "e64, m4, ta, ma", R2(CLLD))/* 6 vclmul + 6 vle */
DEFK(f_clst, "e64, m4, ta, ma", R2(CLST))/* 6 vclmul + 6 vse */
DEFK(f_ldst, "e64, m4, ta, ma", R2(LDST))/* 6 vle + 6 vse */

/* ── G: RMW overlap chain, 8 RMWs at offsets 0,8,8,16,16,24,24,32 ───────── */
#define RMW(a) "vle64.v v8, (" a ")\n\tvxor.vv v8, v8, v0\n\tvse64.v v8, (" a ")\n\t"
#define RMWO RMW("%1") RMW("a2") RMW("a2") RMW("a3") RMW("a3") RMW("a4") RMW("a4") RMW("a5")
DEFK(g_m1, "e64, m1, ta, ma", RMWO)
DEFK(g_m2, "e64, m2, ta, ma", RMWO)
DEFK(g_m4, "e64, m4, ta, ma", RMWO)

/* ── H: slides and vmv.x.s (pipe of vslideup/vslidedown vs vclmul/vxor) ─── */
#define SU6(LMS) "vslideup.vi v8, v0, 3\n\tvslideup.vi v12, v0, 3\n\tvslideup.vi v16, v0, 3\n\t" \
                 "vslideup.vi v20, v0, 3\n\tvslideup.vi v24, v0, 3\n\tvslideup.vi v28, v0, 3\n\t"
#define SD6 "vslidedown.vi v8, v0, 3\n\tvslidedown.vi v12, v0, 3\n\tvslidedown.vi v16, v0, 3\n\t" \
            "vslidedown.vi v20, v0, 3\n\tvslidedown.vi v24, v0, 3\n\tvslidedown.vi v28, v0, 3\n\t"
#define SUCL "vslideup.vi v8, v0, 3\n\tvclmul.vx v12, v0, t2\n\tvslideup.vi v16, v0, 3\n\t" \
             "vclmul.vx v20, v0, t2\n\tvslideup.vi v24, v0, 3\n\tvclmul.vx v28, v0, t2\n\t"
#define SUXO "vslideup.vi v8, v0, 3\n\tvxor.vv v12, v4, v4\n\tvslideup.vi v16, v0, 3\n\t" \
             "vxor.vv v20, v4, v4\n\tvslideup.vi v24, v0, 3\n\tvxor.vv v28, v4, v4\n\t"
#define MVXS "vmv.x.s t4, v8\n\tadd t5, t5, t4\n\tvmv.s.x v8, t5\n\t"
DEFK(h_su2, "e64, m2, ta, ma", R2(SU6(m2)))
DEFK(h_su4, "e64, m4, ta, ma", R2(SU6(m4)))
DEFK(h_sd2, "e64, m2, ta, ma", R2(SD6))
DEFK(h_sucl2, "e64, m2, ta, ma", R2(SUCL))
DEFK(h_suxo2, "e64, m2, ta, ma", R2(SUXO))
DEFK(h_mvxs, "e64, m1, ta, ma", R4(MVXS))

/* ── E: vector block then scalar block ──────────────────────────────────── */
#define VC R16("vclmul.vx v8, v8, t2\n\t")
#define VM RMWO
#define SC1 "clmul t4, t2, t3\n\tclmulh t5, t2, t3\n\txor t6, t4, t5\n\t"
#define SC R64(SC1) /* 192 instructions, no memory */
#define SM1(o) "ld t4, " #o "(a7)\n\txor t4, t4, t2\n\tsd t4, " #o "(a7)\n\t"
#define SM8 SM1(0) SM1(8) SM1(16) SM1(24) SM1(32) SM1(40) SM1(48) SM1(56)
#define SM R8(SM8) /* 64 RMW = 192 instructions, chains per word */
DEFK(e_vc, "e64, m4, ta, ma", VC)
DEFK(e_vm, "e64, m4, ta, ma", VM)
DEFK(e_sc, "e64, m4, ta, ma", SC)
DEFK(e_sm, "e64, m4, ta, ma", SM)
DEFK(e_vc_sc, "e64, m4, ta, ma", VC SC)
DEFK(e_vc_sm, "e64, m4, ta, ma", VC SM)
DEFK(e_vm_sc, "e64, m4, ta, ma", VM SC)
DEFK(e_vm_sm, "e64, m4, ta, ma", VM SM)
DEFK(e_sc_vc, "e64, m4, ta, ma", SC VC)
DEFK(e_sm_vm, "e64, m4, ta, ma", SM VM)
DEFK(e_vc_2sc, "e64, m4, ta, ma", VC SC SC)
DEFK(e_vc_2sm, "e64, m4, ta, ma", VC SM SM)

static uint64_t buf[1024] __attribute__((aligned(64)));
static ctr_t cc, ci;

static void run(const char *sec, const char *name, int lmul, uint64_t avl, kfn f, unsigned ops)
{
    double best_c = 1e30, best_i = 0;
    __asm__ volatile("vsetvli t0, zero, e64, m8, ta, ma\n\tvid.v v0\n\tvid.v v8\n\tvid.v v16\n\tvid.v v24\n" ::
                         : "t0", VCLOB);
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
    printf("%s,%s,%d,%lu,%u,%.3f,%.2f,%.1f\n", sec, name, lmul, (unsigned long)avl, ops, best_c / ops,
           best_c, best_i);
    fflush(stdout);
}

int main(void)
{
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ci, PERF_COUNT_HW_INSTRUCTIONS))
        return 1;
    for (int i = 0; i < 1024; i++)
        buf[i] = 0x9e3779b97f4a7c15ULL * (i + 1);
    printf("# x100_probe3 fast_ctr=%d,%d\n", cc.fast, ci.fast);
    printf("section,kernel,lmul,vl,ops_per_iter,cyc_per_op,cyc_per_iter,ins_per_iter\n");
    run("F", "12 vclmul", 4, 9, f_cl, 12);
    run("F", "12 vxor", 4, 9, f_xo, 12);
    run("F", "6 vclmul+6 vxor", 4, 9, f_clx, 12);
    run("F", "12 vle", 4, 9, f_ld, 12);
    run("F", "12 vse", 4, 9, f_st, 12);
    run("F", "6 vclmul+6 vle", 4, 9, f_clld, 12);
    run("F", "6 vclmul+6 vse", 4, 9, f_clst, 12);
    run("F", "6 vle+6 vse", 4, 9, f_ldst, 12);
    run("G", "rmw_chain", 1, 4, g_m1, 8);
    run("G", "rmw_chain", 2, 8, g_m2, 8);
    run("G", "rmw_chain", 4, 9, g_m4, 8);
    run("G", "rmw_chain", 4, 16, g_m4, 8);
    run("H", "12 vslideup.vi", 2, 8, h_su2, 12);
    run("H", "12 vslideup.vi", 4, 16, h_su4, 12);
    run("H", "12 vslidedown.vi", 2, 8, h_sd2, 12);
    run("H", "6 vslideup+6 vclmul", 2, 8, h_sucl2, 12);
    run("H", "6 vslideup+6 vxor", 2, 8, h_suxo2, 12);
    run("H", "vmv.x.s->add->vmv.s.x chain", 1, 4, h_mvxs, 4);
    run("E", "VC", 4, 9, e_vc, 1);
    run("E", "VM", 4, 9, e_vm, 1);
    run("E", "SC", 4, 9, e_sc, 1);
    run("E", "SM", 4, 9, e_sm, 1);
    run("E", "VC+SC", 4, 9, e_vc_sc, 1);
    run("E", "VC+SM", 4, 9, e_vc_sm, 1);
    run("E", "VM+SC", 4, 9, e_vm_sc, 1);
    run("E", "VM+SM", 4, 9, e_vm_sm, 1);
    run("E", "SC+VC", 4, 9, e_sc_vc, 1);
    run("E", "SM+VM", 4, 9, e_sm_vm, 1);
    run("E", "VC+2SC", 4, 9, e_vc_2sc, 1);
    run("E", "VC+2SM", 4, 9, e_vc_2sm, 1);
    return 0;
}
