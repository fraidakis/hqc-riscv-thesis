# EXP-zbc-regleaf: promotion check of the refined combine (session promo, 2026-12-09)

K3 X100 core 7, userspace governor 2.0 GHz, 5 interleaved shuffled rounds x N_ITER=1000, mul only, load 4.1-4.4.
Built with hw_build_fast.sh after T1R was promoted to src/ (scalar_zb, scalar_zb_ACB).
Tags: SHIPPED = src/ scalar_zb after promotion (GCC binary identical to T1R at all levels, so T1R
was not timed separately); T1 = pre-promotion shipped code (saved-copy combine); AC = src/ ablation
scalar_zb_AC (word-level leaf + specialized tree, memset recomposition). eqcheck 1000/1000 for T1
and T1R vs the new src/ at every level. "/ shipped T1" below = ratio to SHIPPED (new).

Paper Tier 1 step 3 (AC -> assign-on-first-write with refined recomposition) = AC / SHIPPED:
1.363 / 1.361 / 1.270x cycles, 1.296 / 1.290 / 1.193x instret.


## mul: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / shipped T1 | / T2 | rounds |
|---|---|---|---|---|---|---|
| 128 | SHIPPED | 63,717 [63,425-64,065] | 193,941 | 1.000 | - | 5 |
| 128 | T1 | 67,139 [66,618-67,236] | 206,300 | 1.054 | - | 5 |
| 128 | AC | 86,819 [86,618-86,873] | 251,298 | 1.363 | - | 5 |
| 192 | SHIPPED | 200,589 [199,699-203,848] | 605,363 | 1.000 | - | 5 |
| 192 | T1 | 219,440 [218,786-220,119] | 648,999 | 1.094 | - | 5 |
| 192 | AC | 273,059 [272,594-273,485] | 780,928 | 1.361 | - | 5 |
| 256 | SHIPPED | 514,217 [513,980-515,031] | 1,560,166 | 1.000 | - | 5 |
| 256 | T1 | 538,210 [537,936-539,322] | 1,639,209 | 1.047 | - | 5 |
| 256 | AC | 653,001 [648,720-656,987] | 1,861,875 | 1.270 | - | 5 |
