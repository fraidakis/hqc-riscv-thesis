# EXP-sample-swar — K3 stage-1 screen (session screen)

k3_screen.sh build_spec.sh "T1_SHIPPED T1_SWAR T2_SHIPPED T2_SWAR T3_SHIPPED T3_SWAR" kem; 4 interleaved rounds on cores 3/7, N_ITER=100,
2026-12-12 23:55:57-23:56:55 Athens, load 2.1, no other job on the host. Tree: ~/hqc-sampleswar on cloudv =
git archive of 3de879d8 (+ vendor submodule) + this directory. GCC 15.2 (K3 native).

## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T1_SHIPPED | / T2_SHIPPED | / T3_SHIPPED | rounds |
|---|---|---|---|---|---|---|---|
| 128 | T3_SWAR | 555,464 [554,567-557,489] | 1,455,221 | 0.662 | 0.901 | 0.952 | 4 (2 cores) |
| 128 | T3_SHIPPED | 583,846 [583,274-584,460] | 1,529,349 | 0.696 | 0.947 | 1.000 | 4 (2 cores) |
| 128 | T2_SWAR | 589,210 [588,169-589,808] | 1,640,872 | 0.702 | 0.955 | 1.009 | 4 (2 cores) |
| 128 | T2_SHIPPED | 616,742 [616,012-617,228] | 1,715,003 | 0.735 | 1.000 | 1.056 | 4 (2 cores) |
| 128 | T1_SWAR | 814,120 [813,073-814,838] | 2,508,617 | 0.970 | 1.320 | 1.394 | 4 (2 cores) |
| 128 | T1_SHIPPED | 839,352 [836,673-840,933] | 2,582,182 | 1.000 | 1.361 | 1.437 | 4 (2 cores) |
| 192 | T3_SWAR | 1,374,584 [1,374,384-1,376,164] | 3,471,011 | 0.644 | 0.886 | 0.945 | 4 (2 cores) |
| 192 | T3_SHIPPED | 1,453,930 [1,452,602-1,456,845] | 3,656,057 | 0.681 | 0.938 | 1.000 | 4 (2 cores) |
| 192 | T2_SWAR | 1,474,124 [1,474,017-1,475,220] | 4,041,184 | 0.691 | 0.950 | 1.014 | 4 (2 cores) |
| 192 | T2_SHIPPED | 1,550,212 [1,549,212-1,555,396] | 4,226,224 | 0.727 | 1.000 | 1.067 | 4 (2 cores) |
| 192 | T1_SWAR | 2,075,249 [2,073,323-2,075,842] | 6,362,708 | 0.972 | 1.338 | 1.427 | 4 (2 cores) |
| 192 | T1_SHIPPED | 2,134,588 [2,130,313-2,138,946] | 6,545,133 | 1.000 | 1.376 | 1.468 | 4 (2 cores) |
| 256 | T3_SWAR | 2,663,484 [2,661,017-2,663,975] | 6,879,618 | 0.643 | 0.911 | 0.955 | 4 (2 cores) |
| 256 | T3_SHIPPED | 2,789,354 [2,787,499-2,792,422] | 7,206,851 | 0.673 | 0.955 | 1.000 | 4 (2 cores) |
| 256 | T2_SWAR | 2,806,364 [2,801,131-2,809,430] | 8,032,495 | 0.677 | 0.960 | 1.006 | 4 (2 cores) |
| 256 | T2_SHIPPED | 2,921,426 [2,920,107-2,924,645] | 8,359,721 | 0.705 | 1.000 | 1.047 | 4 (2 cores) |
| 256 | T1_SWAR | 4,025,905 [4,024,539-4,037,671] | 12,874,886 | 0.972 | 1.379 | 1.444 | 4 (2 cores) |
| 256 | T1_SHIPPED | 4,142,070 [4,139,871-4,147,738] | 13,198,642 | 1.000 | 1.418 | 1.485 | 4 (2 cores) |

### kem: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T1_SWAR | T1_SHIPPED | -2.98% | faster | c3 -2.97%, c7 -3.00% |
| 128 | T2_SWAR | T2_SHIPPED | -4.47% | faster | c3 -4.41%, c7 -4.54% |
| 128 | T3_SWAR | T3_SHIPPED | -4.81% | faster | c3 -4.92%, c7 -4.71% |
| 192 | T1_SWAR | T1_SHIPPED | -2.80% | faster | c3 -2.85%, c7 -2.75% |
| 192 | T2_SWAR | T2_SHIPPED | -4.96% | faster | c3 -4.89%, c7 -5.02% |
| 192 | T3_SWAR | T3_SHIPPED | -5.46% | faster | c3 -5.46%, c7 -5.46% |
| 256 | T1_SWAR | T1_SHIPPED | -2.76% | faster | c3 -2.64%, c7 -2.88% |
| 256 | T2_SWAR | T2_SHIPPED | -3.97% | faster | c3 -3.98%, c7 -3.97% |
| 256 | T3_SWAR | T3_SHIPPED | -4.54% | faster | c3 -4.59%, c7 -4.49% |
