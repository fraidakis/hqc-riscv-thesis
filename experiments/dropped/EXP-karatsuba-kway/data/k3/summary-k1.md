# EXP-karatsuba-kway, K3 X100 session k1 (2026-12-10)

SpacemiT X100 (cloudv), core 7, GCC 15.2, Makefile.hw -O3, N_ITER=1000, N_WARMUP=50, 2 interleaved
rounds of `mul` (screen), each distinct binary timed once (K3M = SHIPPED at L128/192, K5 = SHIPPED
at L256, K3LM = K3L at L128/192: same binaries per hw_build_fast). Raw: `raw-k1/` (archived, see `notes.md`).


## mul: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / SHIPPED | rounds |
|---|---|---|---|---|---|
| 128 | SHIPPED | 45,550 [45,464-45,636] | 146,034 | 1.000 | 2 |
| 128 | K3L | 51,210 [51,116-51,305] | 164,661 | 1.124 | 2 |
| 128 | K5 | 53,168 [53,008-53,329] | 169,486 | 1.167 | 2 |
| 192 | SHIPPED | 138,854 [138,776-138,931] | 450,817 | 1.000 | 2 |
| 192 | K3L | 157,258 [156,960-157,556] | 506,483 | 1.133 | 2 |
| 192 | K5 | 161,407 [161,277-161,537] | 521,407 | 1.162 | 2 |
| 256 | SHIPPED | 297,052 [296,804-297,301] | 1,021,480 | 1.000 | 2 |
| 256 | K3M | 352,582 [351,394-353,770] | 1,136,886 | 1.187 | 2 |
| 256 | K3L | 371,968 [371,901-372,035] | 1,179,480 | 1.252 | 2 |
| 256 | K3LM | 423,450 [423,169-423,730] | 1,279,463 | 1.426 | 2 |
