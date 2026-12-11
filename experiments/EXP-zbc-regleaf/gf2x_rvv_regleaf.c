/* experiments/EXP-zbc-regleaf/gf2x_rvv_regleaf.c
 *
 * Tier 2 (vector_rvv) with the Comba leaf. The shipped Tier 2 tree
 * (src/mult/karatsuba_rvv/karatsuba_rvv_specialized_gen.h, now kept in
 * experiments/dropped/snapshots/karatsuba_rvv_pre_comba/) calls
 * clmul_leaf_n8/9/14/15 directly, so this wrapper:
 *   1. defines the Comba leaves (regleaf_leaves_gen.h),
 *   2. suppresses the shipped row-wise leaf header and renames its four
 *      leaf calls to the Comba leaves,
 *   3. #includes the unmodified Tier 2 source.
 * With REGLEAF=0 it is exactly the shipped Tier 2 (the include is the whole TU).
 *
 *   REGLEAF=1        Comba leaves
 *   T2TREE=1         use tree_rvv_t16_gen.h via t2_tree_hooks.h (shipped
 *                    shape, hooked leaf + recombine); then T2COMB_S / T2COMB_V
 *                    select the recombine (see t2_tree_hooks.h)
 *   LEAF_NOINLINE=1  keep leaves out of line
 *   LEAF_NOSCHED=1   (with LEAF_NOINLINE) GCC sched1 off in the leaves only
 */
#ifndef REGLEAF
#define REGLEAF 0
#endif

#ifndef T2TREE
#define T2TREE 0
#endif

#if REGLEAF || T2TREE
#include <stdint.h>
#include <riscv_bitmanip.h>

#if defined(LEAF_NOINLINE) && LEAF_NOINLINE && defined(LEAF_NOSCHED) && LEAF_NOSCHED
#define LEAF_ATTR __attribute__((noinline, optimize("no-schedule-insns")))
#elif defined(LEAF_NOINLINE) && LEAF_NOINLINE
#define LEAF_ATTR __attribute__((noinline))
#else
#define LEAF_ATTR __attribute__((always_inline)) inline
#endif
#define COLUMN_BARRIER(...) __asm__ volatile("" : __VA_ARGS__)
#define CLMUL(x, y)  __riscv_clmul_64((x), (y))
#define CLMULH(x, y) __riscv_clmulh_64((x), (y))

#include "regleaf_leaves_gen.h"   /* LEAF_<n>: Comba if REGLEAF, else shipped */
#endif

#if T2TREE
/* Resolved relative to the directory of TIER2_SRC (the including file):
 * <snapshot>/karatsuba_rvv/ -> experiments/EXP-zbc-regleaf/. */
#define RVV_ABLATION_HEADER "../../../../EXP-zbc-regleaf/t2_tree_hooks.h"
#endif

#if REGLEAF
#define HQC_CLMUL_LEAF_SPECIALIZED_H 1   /* skip the shipped row-wise leaves */
#define clmul_leaf_n8  clmul_leaf_comba_n8
#define clmul_leaf_n9  clmul_leaf_comba_n9
#define clmul_leaf_n14 clmul_leaf_comba_n14
#define clmul_leaf_n15 clmul_leaf_comba_n15
#endif

/* TIER2_SRC: the Tier 2 source as it was before the T2LRv promotion
 * (2026-12-11), so the T2* tags keep measuring what they measured before.
 * The shipped src/mult/karatsuba_rvv/gf2x_clmul.c is now T2LRv itself. */
#ifndef TIER2_SRC
#define TIER2_SRC "../dropped/snapshots/karatsuba_rvv_pre_comba/karatsuba_rvv/gf2x_clmul.c"
#endif
#include TIER2_SRC
