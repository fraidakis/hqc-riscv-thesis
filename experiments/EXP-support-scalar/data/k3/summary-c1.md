# EXP-support-scalar stage 2 confirm, campaign c1 (K3 X100, 2026-12-12)

Same tree and binaries as the screen (`~/hqc-supportscalar`, 2687688c + this directory, GCC 15.2
Bianbu). `k3_run.sh 5 "T1_SHIPPED T1_P16s T1_P20s" "probe kem"`, 5 interleaved rounds on cores
3/7, 20:27:0x–20:27:26 Athens, no other job on the host (load 2.4).


## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T1_SHIPPED | rounds |
|---|---|---|---|---|---|
| 128 | T1_P20s | 837,013 [836,409-840,919] | 2,582,182 | 0.905 | 5 (2 cores) |
| 128 | T1_P16s | 840,759 [837,636-842,825] | 2,593,857 | 0.908 | 5 (2 cores) |
| 128 | T1_SHIPPED | 926,942 [922,466-927,113] | 3,012,109 | 1.000 | 5 (2 cores) |
| 192 | T1_P20s | 2,130,812 [2,128,095-2,136,434] | 6,545,133 | 0.913 | 5 (2 cores) |
| 192 | T1_P16s | 2,133,363 [2,127,647-2,136,744] | 6,577,587 | 0.914 | 5 (2 cores) |
| 192 | T1_SHIPPED | 2,333,023 [2,331,014-2,339,467] | 7,305,266 | 1.000 | 5 (2 cores) |
| 256 | T1_P20s | 4,146,297 [4,139,450-4,155,153] | 13,198,628 | 0.886 | 5 (2 cores) |
| 256 | T1_P16s | 4,155,157 [4,152,560-4,173,046] | 13,268,102 | 0.890 | 5 (2 cores) |
| 256 | T1_SHIPPED | 4,674,470 [4,671,790-4,685,243] | 16,145,918 | 1.000 | 5 (2 cores) |

### kem: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T1_P16s | T1_SHIPPED | -9.22% | faster | c3 -9.31%, c7 -9.14% |
| 128 | T1_P20s | T1_SHIPPED | -9.52% | faster | c3 -9.49%, c7 -9.54% |
| 192 | T1_P16s | T1_SHIPPED | -8.64% | faster | c3 -8.56%, c7 -8.72% |
| 192 | T1_P20s | T1_SHIPPED | -8.69% | faster | c3 -8.67%, c7 -8.72% |
| 256 | T1_P16s | T1_SHIPPED | -11.03% | faster | c3 -11.33%, c7 -10.72% |
| 256 | T1_P20s | T1_SHIPPED | -11.39% | faster | c3 -11.49%, c7 -11.30% |

## probe: the support write alone (no LTO)
| L | tag | cycles/call (omega, omega_r) | per KEM cycles | per KEM instret | / T1_SHIPPED | IPC | rounds |
|---|---|---|---:|---:|---:|---:|---:|
| 128 | T1_SHIPPED | 27,510, 31,128 | 269,298 | 853,686 | 1.000 | 3.17 | 5 |
| 128 | T1_P16s | 20,459, 23,185 | 200,487 | 610,920 | 0.744 | 3.05 | 5 |
| 128 | T1_P20s | 20,596, 23,322 | 201,723 | 599,373 | 0.749 | 2.97 | 5 |
| 192 | T1_SHIPPED | 84,476, 95,023 | 823,566 | 2,588,496 | 1.000 | 3.14 | 5 |
| 192 | T1_P16s | 62,439, 70,585 | 610,827 | 1,859,748 | 0.742 | 3.04 | 5 |
| 192 | T1_P20s | 62,007, 70,434 | 608,625 | 1,827,555 | 0.739 | 3.00 | 5 |
| 256 | T1_SHIPPED | 174,138, 199,477 | 1,719,261 | 5,432,625 | 1.000 | 3.16 | 5 |
| 256 | T1_P16s | 129,902, 148,058 | 1,278,054 | 3,889,134 | 0.743 | 3.04 | 5 |
| 256 | T1_P20s | 129,139, 146,587 | 1,266,939 | 3,820,095 | 0.737 | 3.02 | 5 |

P20s and P16s overlap at every level (P20s ahead by 0.1–0.4% with fewer instructions); the
SHIPPED ranges are disjoint from both. Promotion candidate: P20s.
