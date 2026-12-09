/* experiments/EXP-zvbc-fused-node/t2_nosched.c
 * Parity control for P2ns1 (gf2x_fused.c -DFUSED_NOSCHED=1): the Tier 2
 * polymul (src/mult/karatsuba_rvv/gf2x_clmul.c, unchanged) compiled with GCC's
 * pre-RA scheduler disabled for this translation unit only. */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("no-schedule-insns")
#endif
#include "../../src/mult/karatsuba_rvv/gf2x_clmul.c"
