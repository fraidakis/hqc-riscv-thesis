# EXP-t1t2-support — what the constant-time support write costs each tier on the K3

## Question

Since d7d06c64, `vect_write_support_to_vector` (src/vector.c) is a constant-time
scan over all `VEC_N_SIZE_64` words for every support entry, O(n·w). On Spike it
is ~21% of Tier 1 KEM instructions and ~43% of the Tier 1 – Tier 2 instruction gap,
because Tier 2 runs the word dimension in RVV lanes (m8: 32 words per op at
VLEN 256). The paper (§4, `4-implementation.tex`) says Tier 2's KEM advantage
"comes from the decoder". How large is the support write's share in K3 cycles?

## Method

Tags (cfg.sh; T1/T2/T3 are EXP-t3t2-attrib's definitions): T1 = shipped Tier 1
(scalar_zb, LTO), T1nl = T1 with LTO=0, T2 = shipped Tier 2, T3 = shipped Tier 3.

- `kem`: bench_kem totals (uninstrumented).
- `split`: EXP-t3t2-attrib `kem_split.c` with `-DSPLIT_SUPPORT`: the sampler
  wrappers call `vect_generate_random_support*` and `vect_write_support_to_vector`
  themselves, so the write is its own component. Not for T1: under LTO the
  `--wrap`s do not fire (everything lands in "other"), hence T1nl.
- `probe` (`support_probe.c`): the function alone, with each tag's exact KEM line.
  Its T1 (LTO) rows are not the shipped code: GCC specializes the probe's copy
  into a worse loop at 192/256 (8.9 / 7.4 instret per word·entry vs 4.7).
- `perf_attr.sh`: shipped T1 inlines the write into
  `vect_sample_fixed_weight{1,2}.constprop`. A profile driver (bench_profile_kem.c,
  each op once per iteration) with the tag's exact flags plus `-g`; perf samples
  of cycles:u, resolved with `addr2line -i`; a sample is "support" if
  `vect_write_support_to_vector` is in its inline chain. Share × bench KEM total
  matches the split within 3% for T1nl, T2, T3 at every level (summary §4a).
  (Profiling the bench_kem binary instead overstates the HQC-128 share by
  ~15-25%: its extended-counter passes do not weight the three ops equally.)

## Result (session s1, `data/k3/summary-s1.md`)

T1 − T2 KEM gap by component, cycles (T1 write/gen from perf, rest from the T1nl split):

| L | KEM gap | support write | support gen | decoder | polymul | keccak |
|---|---|---|---|---|---|---|
| 128 | +131k | +169k (129%) | −97k | +89k (68%) | −73k | +30k |
| 192 | +382k | +470k (123%) | −113k | +127k (33%) | −178k | +62k |
| 256 | +1,026k | +1,115k (109%) | −105k | +273k (27%) | −357k | +88k |

- The support write alone is larger than the whole T1 – T2 KEM gap at every level.
  It is 23.9 / 29.5 / 33.7% of shipped Tier 1 KEM cycles, and 10.9 / 14.5 / 16.3%
  of Tier 2's: RVV does the scan in 0.24 instret per word·entry, but at
  ~0.4 IPC, so the cycle ratio (2.4-2.5x) is far smaller than the instret
  ratio (~20x).
- Support generation runs the other way: Tier 2's `support_contains_value` ends
  every call with a 6-step m8 vslidedown/vor fold and a vector store (403ab31a,
  which removed vcpop.m for Zvkt), ~75-150 calls per support, ~3x Tier 1's
  scalar loop. Net, constant-time sampling (write + gen) is 55 / 93 / 98% of the gap.
- Decoder is 68 / 33 / 27%. In situ the shipped Tier 2 polymul is slower than
  Tier 1's Comba polymul at every level (−73k / −178k / −357k).
- T3 has the same write/gen cost as T2 (same RVV code); its gap to T1 is the polymul.

## Files

| file | purpose |
|---|---|
| `cfg.sh` | tags -> Makefile.hw overrides |
| `build_spec.sh`, `build_extra.sh` | hw_build_fast spec; probe + split builds next to the KEM bench (build-t1t2s/) |
| `support_probe.c` | standalone timing of the write |
| `k3_run.sh` | interleaved timing (exp_k3_time), kinds kem split probe |
| `perf_attr.sh` | in-situ perf sample attribution (refuses to run while a timing job is active) |
| `analyze.py` | tables |
| `../EXP-t3t2-attrib/kem_split.c` | split harness (`-DSPLIT_SUPPORT` added here) |

## Data

Tracked: `data/k3/summary-s1.md`, `data/k3/perf_attr.csv`.

Archived (not tracked): the per-round CSVs of session s1 (`raw-s1/`, 165 files)
and the perf sample IP lists and addr2line chains (`raw-perf/`), with the whole
`data/` tree (192 files) in `~/Thesis/archive/t1t2-support-raw-2026-12-10.tar.gz`. To regenerate:

```bash
tar xzf ~/Thesis/archive/t1t2-support-raw-2026-12-10.tar.gz -C experiments
python3 experiments/EXP-t1t2-support/analyze.py experiments/EXP-t1t2-support/data/k3/raw-s1 \
  experiments/EXP-t1t2-support/data/k3/perf_attr.csv
```

The perf pass (21:16:45-21:19:19 host time) shared core 7 with an EXP-rm-swar
timing run of another session. Shares are per-process user cycles and agree with
the uncontended split within 3%. The s1 timing rounds (21:14:03-21:14:48) ran alone.

## Reproduce (cloudv)

```bash
bash scripts/bench/hw_build_fast.sh experiments/EXP-t1t2-support/build_spec.sh
bash experiments/EXP-t1t2-support/k3_run.sh 5 "T1 T1nl T2 T3" "kem split probe" data-t1t2s
bash experiments/EXP-t1t2-support/perf_attr.sh data-t1t2s-perf
```
