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

**The REF column above is the old `scalar_ref`** (our support write, `clmul` field multiplication and
`hqc.c`, at `rv64gc_zbc_zbb_zbs`). See the next section for the current one.

gem5 times `vclmul` with a generic vector latency. Treat the T3 numbers as the potential of a fast `vclmul`, not as evidence. Polymul instruction counts are identical to the previous run (3de879d8, `EXP-t3t2-attrib/data/gem5/tiers-3de879d8-gcc15_summary.csv`). The KEM is 0–8% faster than in that run, because of the packed duplicate check in the samplers (EXP-sample-swar).

## Official Reference (REF, 2026-12-22)

`ref-official_summary.csv`: `scalar_ref` built from the vendor sources only, `-march=rv64gc`,
`-falign-loops=32` (`gem5_tiers_build.sh REF L`, uncommitted tree on 652d0961; K3 GCC 15.2, same
config). It replaces the REF rows of `final-1a7f95f8_summary.csv`; T1/T2/T3 are unchanged. A rerun of the
old `T2_L128_plain` binary in the same session reproduced its cycles exactly. Seven runs, all exit 0. Raw stats:
`~/Thesis/archive/ref-official-gem5-raw-2026-12-22.tar.gz`.

| L | REF KEM cycles | REF/T1 | REF/T3 | polymul share | polymul REF/T1 | polymul REF/T3 |
|---|---|---|---|---|---|---|
| 128 | 39,847,602 | 52.2 | 83.6 | 95.9% | 144.8 | 205.6 |
| 192 | 119,831,640 | 62.4 | 102.3 | 97.1% | 139.8 | 199.7 |
| 256 | 294,412,195 | 74.5 | 126.6 | 97.3% | 154.9 | 219.7 |

## Row-wise Zvbc leaf (T3RW, 2026-12-18)

`final-1a7f95f8-rowwise_summary.csv`: the first Zvbc design (row-wise `vclmul` leaf,
`experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/`, RVV RM + scalar RS,
`rv64gcv_zbc_zba_zvbc`), built like the other tiers with the K3 GCC 15.2 (tag `T3RW` of
`gem5_tiers_build.sh`, checkout 2ad16574 = 1a7f95f8 sources) and run with the same config. It
replaces the GCC 16.1 runs of EXP-zvbc-comba (summary-g1), whose rocket tuning bloated the
RVV-step code at L256. Raw stats: `~/Thesis/archive/final-1a7f95f8-rowwise-raw-2026-12-18.tar.gz`.

| L | T3RW KEM cycles | T3RW/T2 KEM cycles | T3RW/T2 polymul cycles | T3RW/T2 KEM instr | T3RW/T2 polymul instr |
|---|---|---|---|---|---|
| 128 | 608,048 | 1.169 | 1.384 | 0.802 | 0.569 |
| 192 | 1,547,751 | 1.239 | 1.451 | 0.756 | 0.561 |
| 256 | 2,698,548 | 1.066 | 1.104 | 0.626 | 0.395 |

## VLEN sweep (128 / 256 / 512, 2026-12-20)

`final-1a7f95f8-vlen_summary.csv`: T2 and T3 at VLEN 128, 256 and 512, same config otherwise
(`VLEN=<bits> gem5_run.sh`). Built from bf17d730 (sources identical to 1a7f95f8) with the K3
GCC 15.2 as above. T2 is VLA, so one binary per level runs at all three VLENs. T3 fixes its fused
leaf shapes at compile time (`ZVBC_VLEN=<bits> gem5_tiers_build.sh T3 L` → `T3v<bits>_*`). The
VLEN 256 runs reproduce the cycles in the first table exactly. Run directories carry a
`_vlen<bits>` suffix (none at 256). Raw stats:
`~/Thesis/archive/final-1a7f95f8-vlen-raw-2026-12-20.tar.gz` (326 files).

KEM cycles (`*_plain`), relative to VLEN 256:

| L | T2 @128 | T2 @256 | T2 @512 | T3 @128 | T3 @256 | T3 @512 |
|---|---|---|---|---|---|---|
| 128 | 1.123 | 519,926 | 0.950 | 1.173 | 476,609 | 0.928 |
| 192 | 1.157 | 1,249,669 | 0.923 | 1.211 | 1,171,483 | 0.896 |
| 256 | 1.134 | 2,530,549 | 0.928 | 1.900 | 2,324,930 | 0.887 |

Components (`*_split`), cycles relative to VLEN 256:
- Keccak, encode and RS: flat (scalar).
- Sampling (RVV support write, cost ∝ weight × n / VL): 1.54–1.68 at 128, 0.63–0.81 at 512.
- Polymul T2: 1.06–1.09 at 128, 0.96–0.97 at 512. Polymul T3: 1.19 at 128 (L128/L192), 0.90–0.91 at 512.
- T3 L256 at VLEN 128: polymul 2.41× (instructions only 1.18×). With 16-word rows at LMUL m8,
  `kmul_28`/`kmul_29` run out of register groups, and GCC 15.2 emits 153 whole-group spills
  (`vs8r.v`/`vl8re64.v`). The VLEN 256/512 builds have none.
