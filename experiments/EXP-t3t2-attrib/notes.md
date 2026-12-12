# EXP-t3t2-attrib — why Tier 3 (`vector_zvk`) needs more cycles than Tier 2 (`vector_rvv`)

Measurement tooling and raw data for `results/reports/ablation/tier3_vs_tier2_cycles.md`.
Nothing here is linked into the default build. No tracked file was edited: every
build uses `Makefile.hw` command-line overrides (`make -B`, explicit `DECODE`,
per-config `OUTDIR`).

## Platforms

| Platform | Setup |
|---|---|
| K3 (cloudv) | SpacemiT X100, VLEN 256, GCC 15.2, `taskset -c 7`, user-space counters (mmap'd `perf_event_open` + `rdcycle`/`rdinstret`, `perf_event_paranoid=2`) |
| gem5 (kronos) | `/opt/gem5/build/RISCV/gem5.opt`, `hqc_se.py --core o3_4w --vlen 256` (O3 4-wide, SE, 1.5 GHz), static riscv64-linux-gnu-gcc 16.1, `-O3 -fno-tree-vectorize`, no Zvbb (every binary checked with objdump) |
| Spike | `run_kat.sh` / `run_bench.sh --platform sim` in a scratch copy of the tree, clang 21, `zvl256b` |

Remote work dirs are rsync snapshots of this working tree (`cloudv:~/hqc-t3t2`,
`kronos:~/hqc-gem5-test/t3t2`); the user's own checkouts were not touched.

## Configurations (`cfg.sh`, `xcfg.txt`, `gem5_build.sh`)

| Tag | What |
|---|---|
| `T2` | `POLYMUL=vector_rvv DECODE=rvv` as shipped |
| `T2av` | T2 with GCC auto-vectorization on (`EXTRA_CFLAGS=`) |
| `T2ns` | T2 polymul TU compiled with GCC sched1 off (`EXP-zvbc-fused-node/t2_nosched.c`) |
| `Hdec` | T2 polymul + Zvbc decoder (`DECODE=zvbc`, `-march …_zvbc`) |
| `Hdecns` | T2ns polymul + Zvbc decoder |
| `T3` | `POLYMUL=vector_zvk DECODE=zvbc` as shipped (auto-vec on, `_zvbb`) |
| `T3par` | T3 with Tier 2 flags (`-fno-tree-vectorize`, no `_zvbb`) |
| `T3C` | T3par + `EXP-zvbc-leaf-regacc` mode C leaf |
| `P1*` | `EXP-zvbc-dual-unit` (vector leaf + scalar leaves per bottom node, leaf after leaf) |
| `P2`, `P2ns1` | `EXP-zvbc-fused-node` (row-interleaved dual-unit bottom node), sched1 on / off |

All Tier 3-style configs (T3par, T3C, P1, P2) use the Zvbc decoder and Tier 2 flags.

## gem5 caveat: fault-only-first loads (issue #3847)

gem5 v26.0.0.0 can make a `vle*ff` load return vl = 0 forever after one element-0
fault (stale state on the StaticInst; [gem5#3847](https://github.com/gem5/gem5/issues/3847)).
In our static binaries only glibc's vector `str*`/`memchr` use `vle*ff`. The first
T2ns L256 runs spun in `printf` → `__strlen_vector` for 41 h after the last measured
region. `gem5_build.sh` therefore links `gem5_scalar_str.c` and fails if a glibc vector
string function is still linked; `gem5_run.sh` caps runs with `GEM5_TIMEOUT` (default
7200 s). Apply the same to any other gem5 SE binary until upstream fixes the bug.

Candidate fix [gem5#3898](https://github.com/gem5/gem5/pull/3898) (open, not merged), tested
2026-12-10: v26.0.0.0 with the PR cherry-picked runs the original hanging T2ns L256
`_split`/`_plain` binaries to completion in ~30 s. The measured regions are unchanged
(`_split`: all 107 regions identical; `_plain`: same instructions, +0.02% cycles).

## Tools

| File | Purpose |
|---|---|
| `ctr.h` | user-space cycle/instret counters (K3), m5 ops (gem5) |
| `kem_split.c` | in-situ component attribution: `-Wl,--wrap` on vect_mul, RM/RS decode, FFT, encode, Keccak entry points, sampling; exclusive time on a stack; K3 medians or gem5 per-region dumps |
| `node_probe.c` | `#include`s a polymul TU and times each Karatsuba node size, the leaves, and leaf combinations |
| `x100_probe2.c` | X100 micro-benchmarks: cost vs vl/LMUL (vclmul, vxor, vle, vse), store→load forwarding chains, scalar clmul, scalar‖vector concurrency, vsetvli |
| `x100_probe3.c` | pipe sharing (F), vector RMW chain (G), slides / vmv.x.s (H), vector block then scalar block overlap (E) |
| `leaf_probe.c` | register-accumulating Zvbc leaf (vR8/vR9), mode C, scalar leaves, three-leaf node orders and the row-interleaved fused node |
| `build_cfg.sh`, `run_cfg.sh`, `k3_campaign.sh` | K3 build/run (interleaved rounds, perf stat) |
| `gem5_build.sh`, `gem5_run.sh`, `gem5_summarize.py`, `gem5_scalar_str.c` | gem5 build/run/summary (per-region O3 stats) |
| `spike_exp.sh` | Spike KAT + instret for an experimental Tier 3 polymul in a scratch tree |
| `analyze_k3.py` | K3 campaign tables |

## gem5 rerun on the current tree (2026-12-12, HEAD 9588b23)

The gem5 numbers above predate the Comba leaf in Tier 2, the Zkt-safe marches, the
KWS Keccak and the message-only RS. `gem5_build_head.sh` rebuilds T2 (shipped
`vector_rvv`), T3 (shipped `vector_zvk` minus `_zvbb`, which gem5 lacks) and T3C (T3 +
mode C leaf) with the current sources; `_split` and `_plain` only, no node probes.
Snapshot `kronos:~/hqc-gem5-test/t3t2-head-9588b234` (`git archive`), O3 4-wide via
`gem5_run.sh`; all 18 runs `ss OK`, 30 s wall in parallel.
Summary: `data/gem5/head-9588b23_summary.csv`.

KEM cycles (plain, keypair + encaps + decaps), and / T2:

| L | T2 | T3 | T3C | T3 / T2 | T3C / T2 | (Dec 7: T3par / T2, T3C / T2) |
|---|---|---|---|---|---|---|
| 128 | 512,468 | 601,894 | 527,365 | 1.175 | 1.029 | 1.016, 0.904 |
| 192 | 1,264,314 | 1,482,319 | 1,258,770 | 1.172 | 0.996 | 0.985, 0.843 |
| 256 | 2,866,076 | 2,552,407 | 2,180,886 | 0.891 | 0.761 | 0.863, 0.750 |

Polymul per KEM (split): T2 216k / 690k / 1,880k (Dec 7: 280k / 895k / 1,997k, so
the Comba leaf gives −23 / −23 / −6% on gem5); T3 305k / 915k / 1,566k and T3C 230k /
683k / 1,190k, unchanged from Dec 7 (same polymul code). Every other component differs
across the three tags by at most ~4k cycles (≤0.2% of the KEM; rs_zvbc ≈ rs_rvv on gem5). On gem5 Tier 3 now
loses to Tier 2 at HQC-128/192 and still wins at HQC-256; T3C ties T2 at 128/192.
K3 for comparison (same day, `results/hardware/k3/`): T3 / T2 = 1.566 / 1.725 / 1.519.

## Data

Tracked here:
- `data/gem5/head-9588b23_summary.csv` (gem5 rerun on the current tree, above)
- `data/k3/probe2_run1.csv`, `probe3_run1.csv`, `probe3_run2.csv`, `leaf_probe_run1.csv`
- `data/k3/final/analysis.md`: tables for session `final` (all levels, all configs,
  3 rounds, N_ITER=100, core 7, one session), produced by `analyze_k3.py`
- `data/k3/tiers/analysis.md`: tables for session `tiers` (ref, Tier 1, T2, T3, P2ns1;
  report §4.4)
- `data/k3/dudect/*.txt` (quick-mode dudect logs)
- `data/gem5/*.csv` (per-region summaries), `data/spike/spike_instret.csv`

Not tracked: the raw per-round CSVs and `campaign.log`s of `final` and `tiers`, plus the
earlier HQC-128 sessions `s1` (T2 T2av Hdec T3 T3par T3C), `s2` (P1 variants) and `s3`
(P2), which `final` supersedes. They are archived outside the repo, with the full
`data/` tree as of 2026-12-07 (1,074 files), in
`~/Thesis/archive/t3t2-attrib-raw-2026-12-07.tar.gz`. To regenerate an `analysis.md`,
extract the archive here (`tar xzf <archive> -C experiments/EXP-t3t2-attrib`).

## Reproduce (K3)

```bash
bash experiments/EXP-t3t2-attrib/k3_campaign.sh final "128 192 256" \
  "T2 T2ns T2av T3 T3par T3C Hdec Hdecns P1 P2 P2ns1" 3
python3 experiments/EXP-t3t2-attrib/analyze_k3.py data/final
```

`analyze_k3.py` needs the raw CSVs (from a fresh campaign or the archive above).
