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

## Session s2: component breakdown of the shipped tree (2026-12-11, `data/k3/summary-s2.md`)

Re-run on HEAD 39340ce8 (KWS Keccak, Zkt-safe marches, message-only RS + SWAR RM on T1,
Comba leaf in T2). It was built from a clean `git archive` in `~/hqc-head-s2` on cloudv,
because the shared `~/hqc-tier1-opt` copy held another session's uncommitted T2 polymul.
3 interleaved rounds, kinds `kem split`, 17:44:52–17:45:15 Greek time, no other job on the
host. T1 = shipped (LTO); T1's shares come from the T1nl split (no LTO, KEM within 1%).
The instrumented split totals are within 0.6% of the plain KEM.

The message-only RS decoders link no `fft.c`, so `build_extra.sh` now drops the FFT wraps,
and `kem_split.c` compiles its FFT wrappers out with `-DSPLIT_NO_FFT` (fft column = 0).

Share of KEM cycles (keypair + encaps + decaps), from the split:

| L | Tier | KEM cycles | polymul | Keccak | RM | RS | sample | support write | encode | other |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 128 | T1 | 956,472 | 28.3% | 18.3% | 8.8% | 4.9% | 6.4% | 28.3% | 1.7% | 3.2% |
| 128 | T2 | 866,182 | 29.6% | 20.0% | 10.7% | 2.9% | 18.4% | 13.3% | 1.8% | 3.2% |
| 128 | T3 | 1,292,562 | 53.1% | 13.4% | 7.1% | 1.5% | 12.4% | 8.9% | 1.3% | 2.2% |
| 192 | T1 | 2,377,559 | 35.4% | 13.7% | 4.6% | 2.6% | 5.5% | 34.3% | 1.1% | 2.8% |
| 192 | T2 | 1,962,297 | 39.9% | 16.8% | 6.9% | 1.5% | 12.8% | 17.6% | 1.4% | 2.9% |
| 192 | T3 | 3,284,973 | 64.4% | 10.1% | 4.1% | 0.7% | 7.7% | 10.6% | 0.8% | 1.7% |
| 256 | T1 | 4,784,658 | 37.8% | 10.7% | 3.8% | 3.5% | 4.6% | 36.4% | 1.3% | 2.0% |
| 256 | T2 | 3,594,202 | 44.5% | 13.9% | 6.0% | 2.0% | 9.4% | 20.1% | 1.5% | 2.5% |
| 256 | T3 | 5,320,757 | 62.9% | 9.4% | 4.1% | 0.9% | 6.3% | 13.6% | 1.0% | 1.7% |

Findings:
- **T2/T3 sampling is 2.6x slower than T1's** (L128: 160.5k vs 61.1k cycles, while executing 3x
  fewer instructions; L192 251k vs 133k, L256 337k vs 217k). `sample` is rejection sampling
  minus Keccak minus the support write, and T2/T3 run the RVV branch of
  `support_contains_value` (`src/vector.c`): an LMUL=8 `vmseq`/`vor`, a `vslidedown`
  OR-reduction and a vector store, then a scalar load, for every candidate. T1 runs the
  scalar branch of the same function. Using it in T2/T3 would save ~100k cycles at L128 (~11%
  of the T2 KEM), ~118k at L192 and ~120k at L256. This is the largest cheap opportunity left;
  it needs KAT, a CT trace and dudect.
- **The T2 RVV RM decoder is slower than T1's SWAR scalar RM:** 93k vs 83k, 135k vs 111k and
  217k vs 178k cycles at L128/192/256 (measured before EXP-rm-rvv-batch was promoted in 60be7762).
- The support write is the biggest non-polymul item at L192/L256 for T2 (17.6–20.1%); RVV
  already makes it 2.3x faster than T1's scalar write.
- Keccak: 13.9–20.0% of T2. Vector Keccak is ruled out (EXP-keccak-rvv-x100).
- T3's polymul is 2.7x T2's at L128 (688k vs 258k; Zvbc `vclmul` on the X100, see
  EXP-t3t2-attrib). It is 53–64% of T3, which is why T3 is the slowest tier on the K3.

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

Session s2: `data/k3/summary-s2.md` is tracked. The 63 per-round CSVs and the campaign log
(`raw-s2/`, 65 files with the summary) are in `~/Thesis/archive/t1t2-support-raw-s2-2026-12-11.tar.gz`
(`tar xzf … -C experiments`, then `analyze.py experiments/EXP-t1t2-support/data/k3/raw-s2`).

The perf pass (21:16:45-21:19:19 host time) shared core 7 with an EXP-rm-swar
timing run of another session. Shares are per-process user cycles and agree with
the uncontended split within 3%. The s1 timing rounds (21:14:03-21:14:48) ran alone.

## Reproduce (cloudv)

```bash
bash scripts/bench/hw_build_fast.sh experiments/EXP-t1t2-support/build_spec.sh
bash experiments/EXP-t1t2-support/k3_run.sh 5 "T1 T1nl T2 T3" "kem split probe" data-t1t2s
bash experiments/EXP-t1t2-support/perf_attr.sh data-t1t2s-perf
```
