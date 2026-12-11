# K3 X100: timing on cores 3 and 7 in parallel

Date: 2026-12-11. Host: cloudv (SpacemiT K3), GCC 15.2, binaries from the EXP-zbc-regleaf and
EXP-rm-rvv-batch builds (`N_ITER=1000`, `N_WARMUP=50`).

## Question

Timing runs used one core, core 7. Cores 0–7 are all X100. Can two timing jobs run at the
same time, one per core, without changing the cycle counts?

## Topology

From `lscpu` and `/sys/devices/system/cpu/cpu*/cache` on cloudv:

- CPUs 0–7 are X100 and the only ones our affinity allows. CPUs 8–15 are A100.
- Two clusters of four X100: cores 0–3 share one 4 MiB L2, cores 4–7 another. L1I and L1D
  (64 KiB each) are private.
- All eight X100 are one frequency domain (`related_cpus` 0–7), `userspace` governor at a
  fixed 2.0 GHz. Loading more cores does not change the clock.

## Protocol

`k3_probe_cores.sh` (archived with the data) timed the same 8 binaries under five
conditions, shuffled within each round:

| Condition | What runs |
|---|---|
| ALONE7 | the set on core 7, nothing else of ours |
| ALONE3 | the set on core 3 alone |
| PAIR | the set on cores 3 and 7 at the same time, each in its own shuffled order |
| SAME | core 7 timed while cores 4, 5, 6 (same L2) loop the same binaries |
| OTHER | core 7 timed while cores 0, 1, 2 (other cluster) loop the same binaries |

Binaries: `mul` (scalar_zb, L128/L256), `decode` (vector_rvv, L128/L256; the L128 one had
the batched RM decoder, the L256 one the per-codeword decoder, which is irrelevant here because
every condition timed the same binary), `kem` (vector_rvv
L128/L256, scalar_zb L256, vector_zvk L256). The run went from 19:30 to 19:36 Athens time at
host load 2.3–5.6. Rounds 1–2 are complete. Round 3 has PAIR, SAME and OTHER, then the
script stopped itself because another job started on the host.

## Results

Median over rounds, as a change relative to ALONE7 on core 7. The ± is half the round-to-round
spread of ALONE7.

| Binary | ALONE7 (cycles) | ALONE3 | PAIR core 7 | PAIR core 3 | SAME | OTHER |
|---|---|---|---|---|---|---|
| mul 128 scalar_zb | 45,586 ±0.25% | +1.09% | +0.10% | +0.24% | +0.28% | +0.16% |
| mul 256 scalar_zb | 293,976 ±0.04% | +0.11% | +0.06% | +0.18% | +0.17% | +0.16% |
| decode 128 rvv | 39,022 ±0.28% | +0.25% | +0.14% | +0.21% | +0.37% | +0.23% |
| decode 256 rvv | 289,193 ±0.12% | +0.03% | −0.39% | +0.20% | +0.17% | −0.02% |
| kem 128 vector_rvv | 871,573 ±0.13% | +0.05% | +0.06% | +0.01% | +0.02% | +0.13% |
| kem 256 vector_rvv | 3,601,108 ±0.03% | −0.00% | +0.01% | +0.03% | +0.02% | −0.02% |
| kem 256 scalar_zb | 4,870,880 ±0.01% | −0.16% | −0.09% | −0.03% | +0.05% | −0.17% |
| kem 256 vector_zvk | 5,144,876 ±0.03% | −0.01% | +0.01% | +0.06% | +0.01% | +0.02% |

- **Running in parallel is within noise.** Under PAIR, both cores stay within ±0.4% of
  ALONE7, and the KEM within ±0.1%.
- **A loaded L2 neighbour is also within noise** (SAME: at most +0.37%, no consistent
  direction). The benchmark working sets fit in L1/L2, and the clock is fixed.
- **The cores are not quite identical.** Core 3 alone was +1.09% on `mul 128` in both of
  its rounds. That bench is short (46k cycles) and noisy, but the gap is the reason ratios
  are only taken within one core.

## How the scripts use it

- `scripts/experiments/lib_exp.sh`: the timing cores are `CORES`, default `"3 7"`, one per
  L2 cluster. `exp_k3_time` splits `ROUNDS` across the cores (core *i* runs rounds *i*,
  *i+n*, …). Each core times every tag, base tags included, in its own shuffled order, and
  writes `<TAG>_L<L>_r<R>c<CORE>_<KIND>.csv`. `exp_par_cores` runs a job list (dudect, probes)
  with one worker per core. `CORES=7` gives back the single-core behaviour and file names.
- `scripts/experiments/summarize_k3.py`: computes the ratio per core,
  median(tag)/median(base), then takes the median of the per-core ratios. The cycles column
  pools all cores. With `--verdict`, it also lists the per-core deltas.
- `scripts/bench/hw_build_fast.sh` and `exp_build_cpus` keep builds off the timing cores
  (`0,1,2,4,5,6`).
- `exp_busy` and `hw_build_fast.sh` treat any user process pinned to a single CPU as a
  measurement in progress, whatever its script name. Nothing else on cloudv runs with
  one-CPU affinity.

## Limits

- Only 2–3 rounds per condition.
- Every binary tested is L1/L2-resident. A benchmark with a working set well beyond 4 MiB, or
  heavy on DRAM bandwidth, should be re-checked (run ALONE7 against PAIR) before it is timed
  in parallel.
- Not tested: three or four timing cores, or two in the same cluster. SAME suggests a
  same-cluster neighbour is harmless too, but the default stays at one core per cluster.

## Data

Archived: `~/Thesis/archive/k3-core-check-raw-2026-12-11.tar.gz`, 134 files: 128 per-run
CSVs in `core-check/`, the run log, `k3_probe_cores.sh` and `summ.py`. To regenerate the
table: `tar xzf … -C /some/dir && python3 /some/dir/summ.py /some/dir/core-check`.
