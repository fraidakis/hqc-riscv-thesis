# EXP-ref-official: an unmodified Reference baseline

**Question.** `scalar_ref` was not the vendor code everywhere: it linked our `src/vector.c` (8-word
support write), `src/common/gf.c` (`clmul`) and `src/hqc.c`, at `rv64gc_zbc_zbb_zbs`. What changes with
the vendor files and plain `rv64gc`?

**Outcome (2026-12-22).** Switched. `scalar_ref` = vendor sources only, `-march=rv64gc`,
`-falign-loops=32`, in `CMakeLists.txt`, `Makefile.hw` and `gem5_tiers_build.sh`. The optimized variants
are unchanged (KEM binaries of `scalar_zb` and `vector_zvk` byte-identical on the K3; Spike ELFs of all
three identical).

## Preliminary comparison

K3 X100, GCC 15.2, sources of 874a94cb, 15:38-15:42 Athens, cores 3+7, N_ITER=30.

- `data/k3/summary-r1.md`: 4 rounds, three levels. KEM vs old `scalar_ref`: vendor files (REF_SRC)
  +1.8 / +1.8 / -3.3% cycles; vendor files at rv64gc (REF_OFFICIAL) +4.3 / -1.5 / +1.9% cycles,
  +3.2 / +2.6 / +2.0% instructions. mul: REF_OFFICIAL -9.8 / -9.9 / -6.5% cycles, +0.7 / +0.7 / +0.5%
  instructions.
- `data/k3/summary-align.md` (`k3_align.sh`): the cycle differences are code placement. Both marches give
  5.48M or 4.95M cycles per HQC-128 multiplication depending on the alignment flags. `-falign-loops=32`
  gives the fast placement, also at 192 and 256 (fastest or within 0.1%).

## Final measurement

K3: `k3_final.sh` (15:52-16:15 Athens): 5 interleaved rounds of all four variants plus the N=10000
Reference runs. gem5: `gem5_tiers_build.sh REF L`, `gem5_run.sh` on kronos.

- `results/hardware/k3/benchmarks/{kem,components/poly_mul}/hw_*_scalar-ref_latest.csv`
- `results/hardware/k3/attribution/ref-official.md` (components of the KEM)
- `results/gem5/o3_4w/ref-official_summary.csv`
- `results/hardware/k3/attribution/keccak-steps-kem.md` (`k3_keccak.sh`): Keccak steps as stage times
  inside the KEM. `bench_hw_keccak` also times the fixed-weight samplers, so its step ratios
  (1.41x / 1.30x at HQC-128) understate the gain (1.94x / 1.41x; Zbb alone 1.69x, the permutation's
  `no-schedule-insns` 1.15x).

KEM cycles of the Reference: 31,485,825 / 94,209,855 / 231,632,610 (before: 31,331,209 / 101,157,871 /
235,752,103). mul: 4,976,661 / 15,075,653 / 37,403,120 (before: 5,481,065 / 16,662,745 / 40,676,418).

## Thesis numbers

- Decode micro-benchmark: `ref` was not the official code either (Spike: our `src/decode/*_scalar.c` and
  `src/common/gf.c` with RVV auto-vectorization; K3: vendor RM/RS/FFT with our `gf.c` at `rv64gc_zbb_zbs`).
  It now builds the vendor RM, RS, FFT and `gf.c` at `rv64gc` in `CMakeLists.txt`, `lib_bench.sh` and
  `Makefile.hw`. Spike instructions: 1,166,216 / 1,578,525 / 3,361,509 (before 330,324 / 416,810 / 891,888).
  K3 cycles: 424,997 / 590,077 / 1,212,638 (before 444,652 / 537,471 / 1,125,234), median of 5 rounds of
  N=10000 on core 7; the `scalar_zb` and `rvv` decoders ran in the same rounds and stayed within 3% of their
  published values.
- Spike: KEM totals 119,076,594 / 357,913,801 / 871,830,437, polymul 18,933,423 / 57,589,171 / 141,288,802.
  The Keccak micro-benchmark (`--keccak ref`) is unchanged, and no longer used in the thesis: it also times our
  sampler. Keccak inside the KEM on Spike (`spike_keccak.sh`, `spike_split.c`, same boundaries as `kem_split` on
  the K3): 1,237,310 / 2,365,409 / 3,711,363 -> 569,541 / 1,078,604 / 1,684,428 instructions = 2.17 / 2.19 / 2.20x
  (`results/simulation/benchmarks/components/keccak/sim_keccak-in-kem_latest.csv`).
- HQC-128 function profile: `results/simulation/profiling/hotspots/scalar_ref/` (from `spike -g`).
- Zbs on the official code: -0.01% KEM instructions at every level.

## Checks

- KATs: Spike 128/192/256 PASS; K3 native, all four variants, 100/100 at every level
  (`results/hardware/k3/kat/kat_ref_official.txt`).
- The K3 Reference binary has no Zbb/Zbc/Zbs instruction in HQC code (only in libc).
- Not run: CT trace and dudect (the optimized code did not change).

## Data

- Tracked: `data/k3/summary-r1.md`, `data/k3/summary-align.md`, and the result files above.
- Archived: `~/Thesis/archive/ref-official-raw-2026-12-22.tar.gz` (the whole `data/` tree, 404 files:
  `raw-r1`, `raw-align`, `raw-campaign`, `raw-keccak`, `raw-publish`). Restore with
  `tar xzf ~/Thesis/archive/ref-official-raw-2026-12-22.tar.gz -C experiments`. Then
  `python3 experiments/EXP-t3t2-attrib/analyze_k3.py experiments/EXP-ref-official/data/k3/raw-campaign --tags REF,T1,T2,T3 --md`
  regenerates `ref-official.md`.
