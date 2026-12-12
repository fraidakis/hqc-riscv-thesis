# EXP-sample-scalar: scalar duplicate check in Tier 2/3 rejection sampling

## Hypothesis

EXP-t1t2-support session s2 found that T2/T3 sampling (rejection sampling minus Keccak minus
the support write) costs 2.6x Tier 1's in K3 cycles: 160.5k vs 61.1k at L128, 251k vs 133k
at L192, 337k vs 217k at L256. The difference is `support_contains_value` (`src/vector.c`):
T2/T3 compile its RVV branch (LMUL=8 `vmseq`/masked `vor`, a log2(VLMAX)-step
`vslidedown`/`vor` fold, then `vse32` + a scalar load, once per candidate, over at most
`weight` entries). T1 compiles the scalar branch. If T2/T3 used the scalar loop as well, the
expected saving is ~100k / 118k / 120k cycles (~11.5 / 6 / 3.3% of the T2 KEM).

## Change

`src/vector.c` is copied to `src/vector.c` in this directory. The copy differs only in
`support_contains_value`: it always uses the scalar loop, with a `size_t` accumulator and
return type.

The `size_t` is needed. With the original `uint32_t` accumulator,
GCC zero-extends `!found` before `i += inc` in `vect_generate_random_support1`. On the
vector marches (`..._zba`) that is `zext.w` = `add.uw` (Zba, not on the Zkt list), so
`check_zvkt.py --scalar` failed on the first try. On rv64gc_zbc it is an `slli`/`srli`
pair. With `size_t` the extension disappears on all three marches (T1's
`vect_generate_random_support1` loses the two shifts and is otherwise identical).

Tags (`build_spec.sh`): `T2_SHIPPED`, `T2_SCAL` (vector_rvv), `T3_SHIPPED`, `T3_SCAL`
(vector_zvk). `SCAL` swaps the file in through a command-line `KEM_CHAIN` override
(Makefile.hw unchanged). Only the KEM depends on it (sampling has no component bench), so
the screen KIND is `kem`.

## Stage 1: screen

Spike (`CT=0 run_sim.sh SCAL 128`, GCC, 2026-12-12): KAT PASS and `check_zvkt.py --scalar`
PASS on vector_rvv and vector_zvk. Instret (scalar executes more instructions; cycles are
what matter):

| L128 instret | keypair | encaps | decaps |
|---|---:|---:|---:|
| vector_rvv SHIPPED | 244,302 | 476,941 | 835,245 |
| vector_rvv SCAL | 264,228 | 516,430 | 884,698 |
| vector_zvk SHIPPED | 189,922 | 368,181 | 671,000 |
| vector_zvk SCAL | 209,848 | 407,670 | 720,453 |

K3 (`k3_screen.sh ... kem`, session s1, 2026-12-12 11:38 Greek time, 4 interleaved rounds
on cores 3/7, N_ITER=100, clean HEAD 2b158043 tree in `~/hqc-sample-scalar` because the
shared `~/hqc-tier1-opt` differs from HEAD; no other job on the host, load 2.3).
`data/k3/summary-s1.md`. KEM cycles (keypair + encaps + decaps, median):

| L | Tier | SHIPPED | SCAL | delta | per core |
|---|---|---:|---:|---:|---|
| 128 | T2 | 774,074 | 675,168 | −98.9k (−12.76%) | c3 −12.82%, c7 −12.71% |
| 128 | T3 | 1,207,125 | 1,107,796 | −99.3k (−8.14%) | c3 −8.15%, c7 −8.13% |
| 192 | T2 | 1,839,174 | 1,704,945 | −134.2k (−7.28%) | c3 −7.27%, c7 −7.30% |
| 192 | T3 | 3,161,522 | 3,066,540 | −95.0k (−3.28%) | c3 −2.94%, c7 −3.62% |
| 256 | T2 | 3,375,009 | 3,250,992 | −124.0k (−3.69%) | c3 −3.79%, c7 −3.59% |
| 256 | T3 | 5,134,276 | 5,012,036 | −122.2k (−2.38%) | c3 −2.39%, c7 −2.37% |

Faster at every level and tier, well above the 1% noise threshold, and the two cores agree.
The absolute savings match the s2 prediction (~100k / 118k / 120k). Instructions go up
by 7-12% (the scalar loop), but IPC rises more.

## Stage 2: confirm

`k3_run.sh 5 "T2_SHIPPED T2_SCAL T3_SHIPPED T3_SCAL" kem` (session c1, 2026-12-12
12:11:32–12:11:49 Greek time, same binaries and tree as s1, cores 3/7, no other job on the
host). `data/k3/summary-c1.md`. KEM cycles (median of 5 rounds):

| L | Tier | SHIPPED | SCAL | delta | per core |
|---|---|---:|---:|---:|---|
| 128 | T2 | 774,112 | 674,570 | −99.5k (−12.82%) | c3 −12.94%, c7 −12.70% |
| 128 | T3 | 1,206,952 | 1,107,099 | −99.9k (−8.29%) | c3 −8.42%, c7 −8.16% |
| 192 | T2 | 1,839,155 | 1,704,827 | −134.3k (−7.29%) | c3 −7.27%, c7 −7.31% |
| 192 | T3 | 3,162,940 | 3,056,172 | −106.8k (−3.61%) | c3 −3.12%, c7 −4.10% |
| 256 | T2 | 3,373,314 | 3,250,666 | −122.6k (−3.65%) | c3 −3.63%, c7 −3.66% |
| 256 | T3 | 5,131,130 | 5,013,436 | −117.7k (−2.29%) | c3 −2.25%, c7 −2.32% |

Confirms the screen to within 0.3 points at every level. SCAL's worst round beats
SHIPPED's best everywhere.

## Stage 3: promotion (2026-12-12)

**Tier 1.** T1 already ran the scalar loop, so the only T1 change in SCAL was the `size_t`
accumulator. Timed anyway (`T1_SHIPPED T1_SCAL`, 5 rounds, kem, 12:32–12:33 Greek time,
`data/k3/summary-c1t1.md`): −0.33% / −0.08% (noise) at L128/L192, **+1.66% at L256**
(both cores), with ~800 fewer instructions. The cause is layout: the change removes 4 bytes from
`vect_generate_random_support1`, and every function after it under LTO moves by 4 bytes,
including the Comba leaves (`clmul_leaf_comba_n15` 58→54 mod 64, `n14` 14→10) and
`crypto_kem_dec`. The extension `size_t` removes is `zext.w` only with Zba; without it,
it's `slli`/`srli`, which is Zkt. So the promoted file keys the accumulator type on
`__riscv_zba`: `size_t` on the vector marches, `uint32_t` on rv64gc_zbc.

**Binary identity (K3, GCC 15.2).** The promoted `src/vector.c` built as `T*_FINAL`
(scratch spec on cloudv) gives KEM binaries byte-identical to `T1_SHIPPED` (T1) and to
`T2_SCAL`/`T3_SCAL` (T2/T3) at all three levels. So T1 doesn't change on the K3, and the
stage 2 numbers and the T2/T3 dudect runs below hold for the promoted code.

**Spike** (`CT=1 run_sim.sh SCAL "128 192 256"`, GCC): KAT 100/100, `check_zvkt.py
--scalar` PASS and CT trace PASS for vector_rvv and vector_zvk at all three levels (and for
the `size_t` scalar_zb, since superseded). The promoted tree's scalar_zb
(`CT=1 VARIANTS=scalar_zb run_sim.sh SHIPPED`, real `src/`): KAT, zvkt and CT trace PASS
at all three levels, `vect_mul` instret unchanged.

**dudect** (`k3_dudect.sh`, dev mode n = 100k, `crypto_kem_dec` with a fixed sk, 12:23–12:31
Greek time, cores 3/7, `data/k3/dudect/`): no leakage on any of the 9 runs.

| L | T1 (size_t, superseded) t1 / t2 | T2 t1 / t2 | T3 t1 / t2 |
|---|---|---|---|
| 128 | 1.134 / 1.424 | 1.348 / 1.918 | −1.293 / −0.652 |
| 192 | 0.614 / 0.732 | 0.979 / −0.271 | 0.283 / 0.761 |
| 256 | 1.173 / −0.355 | 0.137 / −1.092 | 1.016 / 1.061 |

Decaps exercises `vect_generate_random_support2` (r1, r2, e) on secret supports. The keygen
sampler `support1` re-expands the fixed sk, so this harness can't vary it. Its trip count
is allowlisted in the CT trace (rejections only).

Promoted to `src/vector.c`; the pre-change file is in
`experiments/dropped/snapshots/vector_pre_sample_scalar/`.

## Files

| file | purpose |
|---|---|
| `src/vector.c` | `src/vector.c` with the scalar `support_contains_value` |
| `build_spec.sh` | hw_build_fast spec (KEM_CHAIN override) |
| `k3_run.sh` | interleaved timing (exp_k3_time) |
| `run_sim.sh` | Spike scratch-tree KAT + zvkt + instret (+ CT trace with CT=1) |
| `k3_dudect.sh` | dudect on `crypto_kem_dec` with a fixed sk (SHIPPED / SCAL tags) |

## Data

Tracked: `data/k3/summary-s1.md` (screen), `summary-c1.md` (stage 2), `summary-c1t1.md`
(Tier 1 layout check), `dudect/dudect_kemfsk_T{1,2,3}_SCAL_{128,192,256}.txt`.
Archived: the whole `data/` tree including the per-round CSVs and logs (`raw-s1`, `raw-c1`,
`raw-c1t1`) in `~/Thesis/archive/sample-scalar-raw-2026-12-12.tar.gz` (154 files).
Regenerate a table:

```bash
tar xzf ~/Thesis/archive/sample-scalar-raw-2026-12-12.tar.gz -C experiments
python3 scripts/experiments/summarize_k3.py experiments/EXP-sample-scalar/data/k3/raw-c1 \
  --base T2_SHIPPED --base T3_SHIPPED --verdict 1
```
