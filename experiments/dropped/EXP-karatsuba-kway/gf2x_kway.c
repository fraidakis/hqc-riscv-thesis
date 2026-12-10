/* experiments/dropped/EXP-karatsuba-kway/gf2x_kway.c — shipped scalar_zb polymul with
 * the recursion tree of plan KW_PLAN (kway_plans_gen.h, gen_kway.py).
 *
 * Everything except the tree is the shipped file, #included unchanged: Comba
 * leaves 8/9/14/15, scalar_xor_u64, scalar_combine_refined, reduce, vect_mul
 * and the TU-wide GCC pragma. The shipped tree header is skipped by defining
 * its include guard; vect_mul's kmul_277/561/901 are declared here and
 * defined by the plan header after the shipped code.
 *
 * KW_SHIPPED_SRC: path of the shipped file (run_sim.sh points it at a renamed
 * copy in the scratch tree). */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("no-schedule-insns")   /* same as the shipped file; must precede all code */
#endif

#ifndef KW_PLAN
#error "KW_PLAN not set (cfg.sh)"
#endif
#ifndef KW_SHIPPED_SRC
#define KW_SHIPPED_SRC "../../../src/mult/karatsuba_zbc/gf2x_clmul.c"
#endif

#include <stdint.h>

#define HQC_KARATSUBA_SPECIALIZED_GEN_H 1   /* skip the shipped tree */
static void kmul_277(uint64_t * __restrict__ r, const uint64_t * __restrict__ a,
                     const uint64_t * __restrict__ b, uint64_t * __restrict__ tmp);
static void kmul_561(uint64_t * __restrict__ r, const uint64_t * __restrict__ a,
                     const uint64_t * __restrict__ b, uint64_t * __restrict__ tmp);
static void kmul_901(uint64_t * __restrict__ r, const uint64_t * __restrict__ a,
                     const uint64_t * __restrict__ b, uint64_t * __restrict__ tmp);

#include KW_SHIPPED_SRC

#include "kway_plans_gen.h"
