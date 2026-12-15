# gem5 O3 4-wide results

`final-1a7f95f8_summary.csv`: HQC-128/192/256 on gem5 v26.0.0.0 (kronos), SE mode, `hqc_se.py --core o3_4w --vlen 256`. The core is O3 4-wide at 1.5 GHz, VLEN 256, ROB 128 / IQ 48 / LQ 24 / SQ 24, with 32K/32K L1, 512K L2 and DDR4-2400. The full configuration is in `~/Thesis/notes/setup/gem5-config.md`.

- **Commit:** 1a7f95f8 (2026-12-15), the same tree as the K3 CSVs in `results/hardware/k3/`.
- **Compiler:** the K3's native GCC 15.2 on cloudv (default `-mtune=spacemit-x100`), with `--sysroot` pointing to a copy of the kronos cross sysroot. gem5 therefore runs the same HQC machine code as the K3. Static glibc, `-O3 -fno-tree-vectorize`. gem5 has no Zvbb, so none is used. Scalar `str*` functions are linked in because of gem5 issue #3847.
- **Builder:** `experiments/EXP-t3t2-attrib/gem5_tiers_build.sh {REF,T1,T2,T3} L`, run with `gem5_run.sh`. Summary from `gem5_summarize.py g5 <bins>`.
- **Tags:**

  | Tag | Variant | Notes |
  |---|---|---|
  | REF | `scalar_ref` | vendor reference |
  | T1 | `scalar_zb` | |
  | T2 | `vector_rvv` | |
  | T3 | `vector_zvk` | minus Zvbb |

- **Binaries:**
  - `*_plain`: the unwrapped KEM, with one m5 stats dump per operation.
  - `*_split`: KEM entry points wrapped with `-Wl,--wrap`, giving the exclusive time of polymul, RM/RS decode, FFT (REF only), Keccak, sampling and encode.
- **Run:** 24 runs, all exit 0. Raw `stats.txt`/`config.ini` are archived in `~/Thesis/archive/final-1a7f95f8-raw-2026-12-15.tar.gz`.

KEM cycles = the sum of the `TOTAL` rows (keypair + encaps + decaps) of `*_plain`:

| L | REF | T1 | T2 | T3 | T1/T2 | T2/T3 |
|---|---|---|---|---|---|---|
| 128 | 39,384,941 | 762,750 | 519,926 | 476,609 | 1.467 | 1.091 |
| 192 | 116,400,151 | 1,919,984 | 1,249,669 | 1,171,483 | 1.536 | 1.067 |
| 256 | 292,364,145 | 3,953,083 | 2,530,549 | 2,324,930 | 1.562 | 1.088 |

gem5 times `vclmul` with a generic vector latency. Treat the T3 numbers as the potential of a fast `vclmul`, not as evidence. Polymul instruction counts are identical to the previous run (3de879d8, `EXP-t3t2-attrib/data/gem5/tiers-3de879d8-gcc15_summary.csv`). The KEM is 0–8% faster than in that run, because of the packed duplicate check in the samplers (EXP-sample-swar).
