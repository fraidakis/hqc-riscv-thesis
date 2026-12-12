# EXP-zvbc-comba K3 confirm c1 (2026-12-12 22:26-22:28 Athens)

Tree: 28122fb3 + EXP-zvbc-comba (cloudv ~/hqc-zvbccomba). GCC 15.2, Makefile.hw via hw_build_fast.sh, N_ITER=1000 / N_WARMUP=50, k3_run.sh 5 rounds on cores 3/7. kem = keypair+encaps+decaps medians summed per run. T3_FC eqcheck OK 1000/1000 at every level.


## mul: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T3_SHIPPED | / T2_SHIPPED | rounds |
|---|---|---|---|---|---|---|
| 128 | T3_FC | 37,754 [37,519-37,855] | 92,748 | 0.328 | 0.872 | 5 (2 cores) |
| 128 | T2_SHIPPED | 43,278 [43,154-43,411] | 123,688 | 0.377 | 1.000 | 5 (2 cores) |
| 128 | T3_SHIPPED | 114,696 [114,486-115,796] | 70,338 | 1.000 | 2.655 | 5 (2 cores) |
| 192 | T3_FC | 113,062 [112,881-113,273] | 276,788 | 0.323 | 0.870 | 5 (2 cores) |
| 192 | T2_SHIPPED | 130,051 [129,747-130,069] | 371,816 | 0.371 | 1.000 | 5 (2 cores) |
| 192 | T3_SHIPPED | 350,091 [348,668-350,925] | 208,515 | 1.000 | 2.695 | 5 (2 cores) |
| 256 | T3_FC | 238,527 [237,997-239,208] | 631,658 | 0.428 | 0.901 | 5 (2 cores) |
| 256 | T2_SHIPPED | 264,688 [264,332-265,057] | 823,801 | 0.475 | 1.000 | 5 (2 cores) |
| 256 | T3_SHIPPED | 557,376 [557,078-557,831] | 325,162 | 1.000 | 2.106 | 5 (2 cores) |

### mul: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T3_FC | T3_SHIPPED | -67.17% | faster | c3 -67.14%, c7 -67.20% |
| 192 | T3_FC | T3_SHIPPED | -67.70% | faster | c3 -67.74%, c7 -67.66% |
| 256 | T3_FC | T3_SHIPPED | -57.20% | faster | c3 -57.30%, c7 -57.11% |

## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T3_SHIPPED | / T2_SHIPPED | rounds |
|---|---|---|---|---|---|---|
| 128 | T3_FC | 583,217 [581,746-583,976] | 1,527,607 | 0.554 | 0.947 | 5 (2 cores) |
| 128 | T2_SHIPPED | 616,387 [615,043-616,950] | 1,713,259 | 0.585 | 1.000 | 5 (2 cores) |
| 128 | T3_SHIPPED | 1,054,204 [1,050,581-1,056,316] | 1,393,145 | 1.000 | 1.708 | 5 (2 cores) |
| 192 | T3_FC | 1,439,955 [1,439,439-1,441,737] | 3,648,066 | 0.503 | 0.934 | 5 (2 cores) |
| 192 | T2_SHIPPED | 1,542,116 [1,541,791-1,543,078] | 4,218,233 | 0.539 | 1.000 | 5 (2 cores) |
| 192 | T3_SHIPPED | 2,863,397 [2,858,988-2,867,483] | 3,238,430 | 1.000 | 1.856 | 5 (2 cores) |
| 256 | T3_FC | 2,783,413 [2,776,812-2,905,010] | 7,204,942 | 0.597 | 0.954 | 5 (2 cores) |
| 256 | T2_SHIPPED | 2,930,507 [2,929,818-2,931,104] | 8,357,815 | 0.626 | 1.000 | 5 (2 cores) |
| 256 | T3_SHIPPED | 4,681,349 [4,674,792-4,683,368] | 5,365,961 | 1.000 | 1.598 | 5 (2 cores) |

### kem: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T3_FC | T3_SHIPPED | -44.60% | faster | c3 -44.58%, c7 -44.61% |
| 192 | T3_FC | T3_SHIPPED | -49.69% | faster | c3 -49.72%, c7 -49.65% |
| 256 | T3_FC | T3_SHIPPED | -40.28% | faster | c3 -40.54%, c7 -40.01% |
