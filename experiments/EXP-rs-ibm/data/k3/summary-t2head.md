# EXP-rs-ibm: Tier 2 KEM on the HEAD tree (K3 X100, 2026-12-11)

`~/hqc-rsibm-promoted` on cloudv = HEAD d528a486 + the promoted src/decode. T2_SHIPPED = plain Makefile.hw with KEM_DECODE_SOURCES pointing at experiments/dropped/snapshots/reed_solomon_pre_ibm/reed_solomon_rvv.c; T2_IBM2 = plain Makefile.hw (promoted). 5 rounds, cores 3 and 7, 21:09:15-21:10:17 Athens.


## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T2_SHIPPED | rounds |
|---|---|---|---|---|---|
| 128 | T2_IBM2 | 780,273 [779,033-780,714] | 1,533,577 | 0.984 | 5 (2 cores) |
| 128 | T2_SHIPPED | 792,370 [791,927-792,709] | 1,557,438 | 1.000 | 5 (2 cores) |
| 192 | T2_IBM2 | 1,830,254 [1,829,564-1,830,941] | 3,731,368 | 0.994 | 5 (2 cores) |
| 192 | T2_SHIPPED | 1,840,103 [1,839,108-1,841,928] | 3,759,916 | 1.000 | 5 (2 cores) |
| 256 | T2_IBM2 | 3,372,451 [3,372,130-3,373,798] | 7,402,069 | 0.989 | 5 (2 cores) |
| 256 | T2_SHIPPED | 3,408,706 [3,408,406-3,410,126] | 7,476,253 | 1.000 | 5 (2 cores) |
