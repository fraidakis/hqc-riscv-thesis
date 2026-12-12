# EXP-rs-lazy, session screen (K3 X100, 2026-12-12)

Copy on cloudv: `~/hqc-rslazy` (HEAD 2b158043 + this experiment; `src/decode`, `src/common/gf.c`, `Makefile.hw` md5-identical to the local tree).

## Stage split, Tier 1 with -flto (run_rs_stages.sh, core 7, 3 rounds, 11:41:39-11:41:46 Athens)

`VARS="ship=src/decode lazy=experiments/EXP-rs-lazy/src" TRACKS=scalar EXTRA=-flto`. The lazy rows' high spread is the unchanged BM, slower in the lazy binary at L256 in every round at equal instret (21.1k vs 17.7k; layout), so the lazy full-RS change is conservative.

### build-rs-stages-lto/split.csv

Cycles per call (instret, IPC, share of the stage sum); spread = max round-to-round range.

| L | track | syn | elp | zpoly | eval | corr | sum | full RS | spread |
|---|---|---|---|---|---|---|---|---|---|
| 128 | scalar@lazy | 499 (1,507, 3.02, 7%) | 4,686 (14,709, 3.14, 67%) | 352 (1,020, 2.90, 5%) | 331 (1,061, 3.21, 5%) | 1,152 (2,641, 2.29, 16%) | 7,019 | 7,011 (3.00) | 16.3% |
| 128 | scalar@ship | 12,203 (39,414, 3.23, 46%) | 4,686 (14,709, 3.14, 18%) | 1,116 (3,505, 3.14, 4%) | 7,364 (12,719, 1.73, 28%) | 1,142 (2,641, 2.31, 4%) | 26,510 | 26,476 (2.76) | 1.0% |
| 192 | scalar@lazy | 591 (1,799, 3.04, 7%) | 5,185 (16,540, 3.19, 59%) | 379 (1,127, 2.98, 4%) | 912 (2,194, 2.41, 10%) | 1,703 (3,817, 2.24, 19%) | 8,770 | 8,661 (2.95) | 2.6% |
| 192 | scalar@ship | 15,903 (51,320, 3.23, 45%) | 5,143 (16,540, 3.22, 15%) | 1,264 (3,979, 3.15, 4%) | 11,044 (20,303, 1.84, 32%) | 1,695 (3,817, 2.25, 5%) | 35,049 | 35,143 (2.73) | 4.8% |
| 256 | scalar@lazy | 3,101 (8,338, 2.69, 11%) | 21,073 (55,784, 2.65, 74%) | 1,215 (3,805, 3.13, 4%) | 958 (2,710, 2.83, 3%) | 2,195 (4,993, 2.27, 8%) | 28,542 | 28,681 (2.64) | 24.6% |
| 256 | scalar@ship | 46,630 (150,193, 3.22, 45%) | 17,745 (55,784, 3.14, 17%) | 4,043 (12,834, 3.17, 4%) | 33,923 (49,379, 1.46, 32%) | 2,157 (4,993, 2.31, 2%) | 104,498 | 104,705 (2.61) | 0.4% |

### build-rs-stages-lto/split.csv: variants against ship

BM cycles (instret, IPC) and full-RS cycles (change against the base).

| L | track | variant | BM | BM change | RS | RS change |
|---|---|---|---|---|---|---|
| 128 | scalar | ship | 4,686 (14,709, 3.14) | +0.0% | 26,476 | +0 (+0.0%) |
| 128 | scalar | lazy | 4,686 (14,709, 3.14) | -0.0% | 7,011 | -19,465 (-73.5%) |
| 192 | scalar | ship | 5,143 (16,540, 3.22) | +0.0% | 35,143 | +0 (+0.0%) |
| 192 | scalar | lazy | 5,185 (16,540, 3.19) | +0.8% | 8,661 | -26,482 (-75.4%) |
| 256 | scalar | ship | 17,745 (55,784, 3.14) | +0.0% | 104,705 | +0 (+0.0%) |
| 256 | scalar | lazy | 21,073 (55,784, 2.65) | +18.8% | 28,681 | -76,025 (-72.6%) |


## k3_screen.sh, decode bench with -flto on both tags (cores 3/7, 4 rounds, 11:42:16-11:42:31 Athens)

## decode: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T1_SHIPPED | rounds |
|---|---|---|---|---|---|
| 128 | T1_LZ7 | 88,658 [85,690-89,286] | 228,655 | 0.816 | 4 (2 cores) |
| 128 | T1_SHIPPED | 108,233 [105,774-109,398] | 280,618 | 1.000 | 4 (2 cores) |
| 192 | T1_LZ7 | 114,036 [113,119-114,090] | 301,766 | 0.796 | 4 (2 cores) |
| 192 | T1_SHIPPED | 143,028 [140,460-145,159] | 372,757 | 1.000 | 4 (2 cores) |
| 256 | T1_LZ7 | 191,624 [190,093-194,149] | 516,223 | 0.700 | 4 (2 cores) |
| 256 | T1_SHIPPED | 273,384 [272,464-276,821] | 713,753 | 1.000 | 4 (2 cores) |

### decode: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T1_LZ7 | T1_SHIPPED | -18.38% | faster | c3 -17.81%, c7 -18.94% |
| 192 | T1_LZ7 | T1_SHIPPED | -20.36% | faster | c3 -20.26%, c7 -20.46% |
| 256 | T1_LZ7 | T1_SHIPPED | -29.98% | faster | c3 -29.57%, c7 -30.38% |
