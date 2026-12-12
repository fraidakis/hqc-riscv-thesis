# EXP-rs-lazy, campaign c1 (K3 X100, 2026-12-12)

`k3_run.sh 5 "T1_SHIPPED T1_LZ7" "decode kem"`, cores 3/7, 11:50:19-11:51:42 Athens, on `~/hqc-rslazy`. Decode bench with -flto on both tags; KEM as Makefile.hw builds it (LTO). Binaries built 11:49:30-11:50:08 Athens with hw_build_fast.sh, all 12 byte-identical to make -B.


## decode: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T1_SHIPPED | rounds |
|---|---|---|---|---|---|
| 128 | T1_LZ7 | 87,946 [85,687-89,313] | 228,655 | 0.823 | 5 (2 cores) |
| 128 | T1_SHIPPED | 107,210 [105,840-108,002] | 280,618 | 1.000 | 5 (2 cores) |
| 192 | T1_LZ7 | 114,214 [113,789-117,320] | 301,766 | 0.809 | 5 (2 cores) |
| 192 | T1_SHIPPED | 141,408 [140,575-144,437] | 372,757 | 1.000 | 5 (2 cores) |
| 256 | T1_LZ7 | 193,081 [190,215-195,142] | 516,222 | 0.703 | 5 (2 cores) |
| 256 | T1_SHIPPED | 274,129 [269,410-277,326] | 713,753 | 1.000 | 5 (2 cores) |

### decode: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T1_LZ7 | T1_SHIPPED | -17.65% | faster | c3 -17.88%, c7 -17.43% |
| 192 | T1_LZ7 | T1_SHIPPED | -19.06% | faster | c3 -19.51%, c7 -18.62% |
| 256 | T1_LZ7 | T1_SHIPPED | -29.69% | faster | c3 -29.49%, c7 -29.89% |

## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T1_SHIPPED | rounds |
|---|---|---|---|---|---|
| 128 | T1_LZ7 | 927,173 [925,093-928,369] | 3,010,242 | 0.979 | 5 (2 cores) |
| 128 | T1_SHIPPED | 946,570 [946,040-947,658] | 3,063,477 | 1.000 | 5 (2 cores) |
| 192 | T1_LZ7 | 2,346,417 [2,342,415-2,351,956] | 7,296,811 | 0.987 | 5 (2 cores) |
| 192 | T1_SHIPPED | 2,374,578 [2,373,907-2,384,779] | 7,369,208 | 1.000 | 5 (2 cores) |
| 256 | T1_LZ7 | 4,747,950 [4,736,591-4,777,312] | 16,143,889 | 0.981 | 5 (2 cores) |
| 256 | T1_SHIPPED | 4,837,652 [4,823,456-4,858,222] | 16,346,201 | 1.000 | 5 (2 cores) |

### kem: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T1_LZ7 | T1_SHIPPED | -2.09% | faster | c3 -2.13%, c7 -2.05% |
| 192 | T1_LZ7 | T1_SHIPPED | -1.33% | faster | c3 -1.12%, c7 -1.54% |
| 256 | T1_LZ7 | T1_SHIPPED | -1.90% | faster | c3 -1.82%, c7 -1.98% |
