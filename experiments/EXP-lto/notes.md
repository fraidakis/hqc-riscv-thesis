# EXP-lto — does -flto pay on the K3?

Date: 2026-12-14. Platform: SpacemiT K3 X100 (cloudv), GCC 15.2, Makefile.hw `-O3`, tree = HEAD
12865318 (sources = 61a1117d) copied to `~/hqc-lto`.

## Question

Makefile.hw turns `-flto` on for scalar variants (Tier 1, `scalar_zb`) and off for vector ones;
the CMake/Spike toolchains force `-fno-lto`. Its comment claims 1-3% from cross-TU inlining and a
GCC 14 ICE on RVV code. Earlier side probes disagreed: EXP-keccak-scalar-opt (12-10) found Tier 1
slower with LTO in 16/18 KEM pairs, EXP-t1t2-support s2 (12-11) +0.8 / −0.3 / +1.1%, and
EXP-rs-ibm a real RS win from inlining `gf_mul` (before EXP-rs-lazy cut the RS to ~7k cycles).
All of it predates the RS IBM/lazy, support-write and sampler promotions.

## Setup

`build_spec.sh` (tags flip only the LTO switch; same sources): T1_SHIPPED (LTO=1) vs T1_NOLTO,
T2_SHIPPED (LTO=0) vs T2_LTO, T3_SHIPPED (LTO=0) vs T3_LTO. `k3_run.sh` as usual.
`k3_screen.sh experiments/EXP-lto/build_spec.sh "<6 tags>" kem`: 4 rounds on cores 3/7,
19:13:32-19:14:56 Athens, load 2.4, no other job on the host. T2_LTO and T3_LTO build without
errors on GCC 15.2 (the ICE in the Makefile.hw comment was GCC 14).

## Result: stage 1 screen (`data/k3/summary-screen.md`)

KEM cycles, change vs the tier's shipped build (per-core deltas agree in sign everywhere):

| L | T1 LTO → no LTO | T2 no LTO → LTO | T3 no LTO → LTO |
|---|---|---|---|
| 128 | 815,042 → 811,536 (−0.39%) | 589,154 → 591,232 (+0.27%) | 555,708 → 555,761 (+0.07%) |
| 192 | 2,066,847 → 2,055,729 (−0.48%) | 1,473,997 → 1,462,971 (−0.74%) | 1,374,490 → 1,363,576 (−0.80%) |
| 256 | 4,030,098 → 4,027,832 (−0.07%) | 2,800,883 → 2,794,335 (−0.25%) | 2,662,301 → 2,656,616 (−0.20%) |

All nine within the 1% screen threshold. Instret moves by < 0.6% (LTO adds ~0.4% on Tier 1 and
removes ~0.5% on Tiers 2/3). LTO does not pay on any tier at the current tree; on Tier 1 the
build without it is marginally faster at every level.

## Decision (2026-12-14): LTO and PGO removed from the build

No tier gains from LTO, so it is gone everywhere, along with PGO (no shipped build used it):
Makefile.hw (the `LTO` switch, `-flto`/`-fuse-ld=lld`, the `pgo_kem`/`pgo_mul`/`pgo_clean`
targets, `-flto` on the profile binaries), CMake (`HQC_REF_PGO`, `hqc_apply_ref_pgo`, and
`-fno-lto` in both toolchain files: GCC and clang default to no LTO, and the Spike ELFs keep
the same `.text`/`.rodata`/`.data`, 33/33), `run_bench.sh --pgo`, `run_hw_lto_pgo_compare.sh`
and its `run_full_analysis.sh` section, and the LTO pick of `hw_build_fast.sh VERIFY=auto`.
The shipped Tier 1 K3 binaries are now the T1_NOLTO build. Since the switch no longer exists,
`build_spec.sh`'s `LTO=` overrides do nothing; it records how the screen was run (at
12865318), like the `LTO=0/1` tags of EXP-keccak-scalar-opt.

## Data

Tracked: `data/k3/summary-screen.md`.
Archived: `~/Thesis/archive/lto-raw-2026-12-14.tar.gz` (78 files: the whole `data/` tree incl.
`raw-screen/`). Regenerate the table with
`tar xzf ~/Thesis/archive/lto-raw-2026-12-14.tar.gz -C experiments && python3 scripts/experiments/summarize_k3.py experiments/EXP-lto/data/k3/raw-screen/data-lto-screen --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED --verdict 1`.
