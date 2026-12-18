# EXP-zkt-march: Zkt-safe -march for the optimized variants (before/after)

## Hypothesis

The optimized variants were built with `_zbb_zbs` in every `-march` (vector
tracks: `rv64gcv_zbc_zbb_zba[_zbs][_zvbc_zvbb]`). Zbs and the Zbb instructions
outside Zbkb are not on the Zkt data-independent-latency list. GCC used them on
secret data: in the K3 decaps (`check_zvkt.py --scalar`, project functions only)
there were `sext.h` x4-19, `max`, `bext`/`bexti`, `binvi` in
`crypto_kem_dec` (Tier 1), `sext.h` x3-18 in `reed_solomon_decode`, `bexti` in
`reed_muller_encode`/`fft_retrieve_error_poly`, and `bset` in
`vect_sample_fixed_weight*` (Tiers 2/3). vector_zvk had no `-fno-tree-vectorize`
on the K3, so GCC also auto-vectorized `vect_compare` (the constant-time
shared-secret comparison) into `vredor.vs` + `vmv.x.s` and
`reed_solomon_encode`/`_decode` into `vmv.x.s`, which are not on the Zvkt list.

The fix: no Zbb/Zbs in the optimized marches (`rv64gc_zbc`, `rv64gcv_zbc_zba`,
`rv64gcv_zbc_zba_zvbc_zvbb`), Zbb only for Keccak via
`src/common/fips202_zbb.c` (`target("arch=+zbb")` on the permutation), and
`-fno-tree-vectorize` for vector_zvk. The polymul has the same code either way, so the
cost should be small and limited to the decoder (Zbs `bext` → shift+and, Zbb
`sext.h`/`max` → 2-3 base instructions). The K3 has no Zbkb (`pack*`/`brev8`
SIGILL), so `-march=..._zbkb` is not an alternative.

## Implementation (in `src/` / build files, not in this folder)

- `cmake/options.cmake`, `cmake/hqc_core.cmake`, `CMakeLists.txt`, `Makefile.hw`,
  `scripts/bench/lib_bench.sh`, `scripts/bench/run_profile.sh`: new marches;
  `HQC_SCALAR_CT_MARCH` and a second vendor core `hqc_core_ct_<L>`;
  `HQC_KECCAK_ZBB` / `KECCAK_ZBB` (default on); decode-bench marches match the KEM.
- `src/common/fips202_zbb.c`: vendor `fips202.c` with Zbb on the permutation only
  (first on every function; see "Keccak wrapper" below).
- `src/decode/reed_muller_scalar.c` (`find_peaks`): barrier on `pos_mask`.
  Without Zbb, GCC turned the `|t|` select into a branch on `t` (trace check
  failed in scalar_zb decaps); with Zbb it had been `max`.
- `src/decode/reed_solomon_{scalar,rvv}.c`: `(i + k) % PARAM_DELTA` → one
  conditional subtraction. K3 GCC emitted `remu` (not on Zkt) for it; its
  operands are public loop counters, but this keeps the check free of a broad
  `crypto_kem_dec* remu` allowlist entry.
- `scripts/ci/check_zvkt.py --scalar` + `tests/ct/zkt_allowlist.txt` (Zba
  address arithmetic only), enabled in `kat.yml` for all three variants.

This folder only holds the before/after measurement: `build_spec.sh` rebuilds
the previous configuration (`T<n>B`) through `Makefile.hw` overrides plus the
`*_pre.c` decoder copies (sources before the barrier and the modulo change);
`T<n>N` is `Makefile.hw` as it is now. Tier 1 = scalar_zb, 2 = vector_rvv,
3 = vector_zvk.

## Correctness and constant time

- Spike KAT 100/100 at 128/192/256 for scalar_zb, vector_rvv, vector_zvk and
  scalar_ref (unchanged baseline).
- Spike trace check (`run_ct_trace.sh --level all`) PASS for the three
  optimized variants.
- `check_zvkt.py --scalar`: Spike KAT ELFs clean at all levels (both llvm-objdump
  and GNU objdump 2.46; scalar_zb needs no allowlist). New K3 binaries
  (4 kinds x 3 levels x 3 tiers, GCC 15.2 native, LTO for Tier 1): no
  violations in project functions once the allowlist covers the K3-only
  out-of-line copies: `gf_generate` (builds the public gf tables) and Tier 3's
  `fft_iterative` (Zba row pointers and uint32_t lengths), both inlined in the
  Spike builds, plus the bench harness (`emit_csv_row_hw`, `perf_hw_*`). A first
  audit missed these two because its filter only kept function names present
  in the Spike ELFs; the K3 audit now filters by the function definitions in
  the source tree. The rest is static glibc/libgcc.
- BASE fidelity: `T1B`/`T2B`/`T3B` `.text` is byte-identical to the HEAD
  (`eb18ddab`) `Makefile.hw` build for kem, decode and keccak at HQC-128.

## Results: Spike instret (riscv64-unknown-elf GCC, N_ITER=1, NEW = before the RS modulo change)

| | vect_mul | keypair | encaps | decaps |
|---|---|---|---|---|
| scalar_zb 128/192/256 | 0 | 0 | +0.07 / +0.04 / +0.04% | +1.36 / +1.06 / +1.00% |
| vector_rvv | 0 | 0 | +0.12 / +0.08 / +0.08% | +0.34 / +0.20 / +0.21% |
| vector_zvk | 0 | 0 | +0.16 / +0.11 / +0.15% | +0.24 / +0.15 / +0.20% |

## Results: K3 X100 cycles (session z1, NEW vs BASE)

KEM (keypair + encaps + decaps), 5 interleaved rounds x N_ITER=1000, core 7:

| | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| Tier 1 | 1,219,217 → 1,183,997 (−2.9%) | 2,808,839 → 2,797,487 (−0.4%) | 5,417,166 → 5,556,241 (+2.6%) |
| Tier 2 | 1,060,425 → 1,089,612 (+2.8%) | 2,379,940 → 2,396,888 (+0.7%) | 4,429,567 → 4,467,033 (+0.8%) |
| Tier 3 | 1,458,487 → 1,402,727 (−3.8%) | 3,670,915 → 3,465,058 (−5.6%) | 5,787,945 → 5,636,249 (−2.6%) |

Screen, 2 rounds (NEW vs BASE, 128 / 192 / 256):

- mul: Tier 1 +0.6 / +0.8 / −1.2%, Tier 2 −0.3 / −0.3 / +1.6%, **Tier 3 −10.5 /
  −10.8 / −6.1%**. The polymul code is the same; Tier 3's gain is
  `-fno-tree-vectorize`. The auto-vectorized scalar glue had fewer
  instructions (55k vs 70k at 128) but was slower.
- decode: Tier 1 +10.8 / −0.7 / +21.5%, Tier 2 +4.9 / +5.7 / +6.6%, Tier 3 +2.9 /
  +5.6 / +6.2%. The old decode bench of Tiers 2/3 was also auto-vectorized, unlike
  their KEM, which explains part of the gap.
- keccak: within ±1% except −2.7 / −3.3% at 256 for Tiers 1/2 (the wrapper
  reproduces the old Keccak code; layout).

Tier 1 decode: perf stat (`data/k3/perf/`) shows the same branch count, branch
misses +4 / −1 / +8% (≈ +100 misses per decode at 256, a few thousand cycles),
instructions +4.8 / +5.9 / +5.8%, and the cycle change varies with the level
(+5 / −5 / +21%, mean of 3 reps). perf record shows the cost spread over
`expand_and_sum` (Zbs `bext` → shift+and), `gf_mul` and the RM decoder. So it is
codegen and layout, with no new data-dependent path, and the trace check
confirms that. In the KEM, Tier 1 at 256 is +2.6% (≈ +140k cycles, the
decoder's share); at 128 the BASE runs spread 1,191k-1,229k, so −2.9% there is
within noise. Earlier sessions measured the shipped Tier 1 KEM at 1,189k /
2,761k / 5,459k (EXP-t1t2-support, N_ITER=100).

## Keccak wrapper: Zbb on the permutation only (session z2)

The z1 numbers above were measured with Zbb on every function of the wrapper.
At -O2 that also turns the vendor `keccak_inc_squeeze`'s `min()` of lengths
into `minu` (not on the Zkt list; -O3 builds had none). Only
`KeccakF1600_StatePermute` uses Zbb (`rori`, `andn`), so the wrapper now
declares only that function with the attribute.

- -O3 object code of the wrapper: byte-identical at both marches. K3 Tiers 2/3
  KEM `.text`: byte-identical (L128, L256), so their z1 numbers stand.
- K3 Tier 1 (LTO) changes: the small Keccak entry points no longer carry Zbb,
  so LTO now inlines them into their callers (9 instead of 18 Keccak-family
  symbols). `check_zvkt.py --scalar`: clean. KEM instret within 0.01%.
- K3 cycles, T1N (permutation only) vs T1W (all functions, = z1 T1N), 5 rounds:
  KEM +1.2 / +1.5 / −0.9%, keccak bench +1.6 / 0.0 / +1.5% (`summary-z2.md`).
  Mixed sign with flat instret: layout/inlining, not extra work. Shipped Tier 1
  KEM is now 1,201,337 / 2,833,595 / 5,517,166 cycles (z2).

## Verdict

Promoted (the build change is in `src/` and the build files). Constant-time
coverage now matches the claim: every scalar instruction the optimized builds
execute on secrets is on the Zkt list and every vector one on the Zvkt list,
checked statically in CI. The cost is −3.8% to +2.8% KEM cycles on the K3,
and Tier 3 gets faster at every level. Published Tier 1/2 KEM figures shift by
less than 3%; Tier 3 numbers improve by 2.6-5.6%.

## Re-measure on the final designs (session f1, 2026-12-18)

Sessions z1/z2 compared BASE and NEW builds of the decoders and samplers of that time; all of
them have been replaced since (message-only RS, batched RVV RM, SWAR sampler, fused Zvbc
nodes). `build_spec_final.sh` keeps today's sources (checkout 2ad16574 = 1a7f95f8 sources) and
changes only the build: `T<n>F` = the pre-Zkt build (`_zbb_zbs` in every march, `_zba` on the
vector tracks, vector_zvk without `-fno-tree-vectorize`, Keccak still `fips202_zbb.c`),
`T<n>N` = Makefile.hw as shipped. K3, cores 3/7, 5 interleaved rounds, N=1000 per run;
T1N is byte-identical to a plain `make -B`. Summary: `data/k3/summary-final.md`.

KEM cycles, N vs F (positive = the Zkt-safe build is slower):

| Track | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| Tier 1 (scalar_zb) | +0.45% | +0.25% | -0.05% |
| Tier 2 (vector_rvv) | +0.16% | +0.89% | +0.04% |
| Tier 3 (vector_zvk) | -12.1% | -12.2% | -3.3% |

The Zkt restriction now costs at most 0.9% of the KEM. For Tier 3 the shipped build is faster:
with auto-vectorization on, GCC vectorizes parts of the polymul on its own (78k vs 93k
instructions at L128) and the multiplication gets 1.31x / 1.31x / 1.10x slower (49.2k vs
37.6k cycles at L128); at L128 the polymul accounts for ~90% of the KEM difference
(~6 calls x 11.6k). Polymul alone, N vs F: Tier 1 +0.6 / +1.1 / +1.7%, Tier 2 -0.1 / -0.3 /
-0.0%.

## Data

Tracked: `data/k3/summary-z1.md` (`summarize_k3.py` tables for the screen and
the KEM rounds), `data/k3/summary-z2.md` (Keccak wrapper, Tier 1),
`data/k3/perf/decode_t1_perfstat.txt`,
`data/spike/instret_{base,new}.csv` (variant, level, op, instret).
Archived outside the repo: `~/Thesis/archive/zkt-march-raw-2026-12-10.tar.gz`
(the `data/` tree, 200 CSVs: 108 screen in `data/k3/raw-z1-screen/`, 90 KEM in
`data/k3/raw-z1-kem/`, 2 Spike). Regenerate with `tar xzf <archive> -C experiments` and
`python3 scripts/experiments/summarize_k3.py experiments/EXP-zkt-march/data/k3/raw-z1-{screen,kem} --base T1B --base T2B --base T3B`.
Session z2: `~/Thesis/archive/zkt-march-raw-z2-2026-12-10.tar.gz` (60 CSVs in
`data/k3/raw-z2-t1/`; tags T1W/T1N, kinds keccak/kem), same `tar xzf` and
`summarize_k3.py experiments/EXP-zkt-march/data/k3/raw-z2-t1 --base T1W`.

Session f1 (2026-12-18): tracked `data/k3/summary-final.md`; raw rounds, build log and the
Keccak step runs (`results/hardware/k3/attribution/keccak-steps-1a7f95f8.md`) in
`~/Thesis/archive/zkt-march-raw-f1-2026-12-18.tar.gz` (192 files: `data/k3/raw-f1/`,
`data/k3/raw-keccak-steps/`). Regenerate: `tar xzf … -C experiments` then
`summarize_k3.py experiments/EXP-zkt-march/data/k3/raw-f1`.

## Reproduce

```bash
# cloudv (repo copy at ~/hqc-tier1-opt; also copy scripts/experiments/lib_exp.sh)
# never build while a timing or dudect run is active on the host
scripts/bench/hw_build_fast.sh experiments/EXP-zkt-march/build_spec.sh
experiments/EXP-zkt-march/k3_run.sh 2 "T1B T1N T2B T2N T3B T3N" "mul keccak decode" data-zkt-screen
experiments/EXP-zkt-march/k3_run.sh 5 "T1B T1N T2B T2N T3B T3N" kem data-zkt-kem
# Zkt/Zvkt audit of a K3 binary (locally, after copying it back)
python3 scripts/ci/check_zvkt.py --scalar build-zkt/T1N/bench_hw_kem_hqc128_scalar_zb
```
