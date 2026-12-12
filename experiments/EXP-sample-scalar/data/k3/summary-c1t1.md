
## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T1_SHIPPED | rounds |
|---|---|---|---|---|---|
| 128 | T1_SCAL | 947,477 [945,562-951,324] | 3,064,953 | 0.997 | 5 (2 cores) |
| 128 | T1_SHIPPED | 948,786 [944,488-960,585] | 3,065,346 | 1.000 | 5 (2 cores) |
| 192 | T1_SCAL | 2,361,314 [2,359,875-2,366,257] | 7,377,058 | 0.999 | 5 (2 cores) |
| 192 | T1_SHIPPED | 2,365,529 [2,361,270-2,366,641] | 7,377,655 | 1.000 | 5 (2 cores) |
| 256 | T1_SHIPPED | 4,761,386 [4,751,905-4,764,456] | 16,348,230 | 1.000 | 5 (2 cores) |
| 256 | T1_SCAL | 4,843,609 [4,822,788-4,845,370] | 16,347,447 | 1.017 | 5 (2 cores) |

### kem: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T1_SCAL | T1_SHIPPED | -0.33% | noise | c3 -0.14%, c7 -0.52% |
| 192 | T1_SCAL | T1_SHIPPED | -0.08% | noise | c3 -0.24%, c7 +0.08% |
| 256 | T1_SCAL | T1_SHIPPED | +1.66% | slower | c3 +1.73%, c7 +1.60% |
