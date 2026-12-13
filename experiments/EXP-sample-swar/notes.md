# EXP-sample-swar: packed 16-bit duplicate check in both fixed-weight samplers

**Promoted 2026-12-13** into `src/vector.c` (`scalar_zb`, `vector_rvv`, `vector_zvk`; see
Promotion). Screen 2026-12-12, confirm and promotion checks 2026-12-13: every tier faster at
every level, KEM -4.5 to -5.2% on vector_zvk.

## Hypothesis

After EXP-sample-scalar, all three tiers run the scalar `support_contains_value`
(`src/vector.c`) in both samplers: `lw, xor, seqz, or` per (candidate, entry) pair. Pairs
per KEM: three sampler-1 calls (y, x in KeyGen, y in Decaps) at about w²/2 each, and six
sampler-2 calls (r2, e, r1 in Encaps and the Decaps re-encryption) at w(w-1)/2. With
w = 66/75 at L128 and 131/149 at L256, that is 2.2k to 11k pairs per call. "sample"
(rejection sampling minus Keccak minus the support write) was 61k / 131k / 215k cycles
in EXP-t1t2-support s3, about 10% of the Tier 3 KEM at L128.

Every support entry is < PARAM_N <= 57,637 < 2^16, so four entries fit in a 64-bit word.
Comparing the candidate against four packed entries at once should cut the dedupe loop to
about a third of its instructions.

## Change (`src/vector.c`, copy of `src/vector.c` at 3de879d8)

`SAMPLE_SWAR=1` (default; `0` builds the shipped code):

- A second copy of the support is kept as 16-bit lanes, lane i = entry i, four per word;
  unused lanes are 0xFFFF, which no entry equals.
- `swar_contains`: x = word ^ (value * 0x0001000100010001); a lane of x is zero iff it
  holds value; `((x & 0x7FFF..) + 0x7FFF..) | x` has the lane's top bit set iff the lane is
  nonzero (each lane sum is < 2^16, so no carry crosses lanes: exact, no false positives).
  AND over the words, then test the top bits. Inner loop (GCC 15.2, all marches):
  `ld, xor, and, add, or, and` = 6 instructions per 4 pairs, against 16 before.
- Sampler 1: scans words 0 .. ceil(i/4) (lanes >= i are 0xFFFF), then sets lane i when the
  candidate is accepted (the accept bit is already the public rejection outcome that moves i).
- Sampler 2: walks i downwards as before; lane j holds the final support[j] for j > i
  (lanes <= i are 0xFFFF), so it scans words floor((i+1)/4) .. ceil(w/4), then writes lane
  i with the final value. Word ranges depend only on i and w (public).
- Zkt: on the vector marches GCC first zero-extended the 32-bit value with Zba
  `slli.uw`/`add.uw`/`zext.w` (not on the Zkt list) in both the broadcast and the lane
  insert. `value & 0xFFFF` (a no-op here) fixes the broadcast; the lane insert also pins the
  masked value with an empty asm, since GCC otherwise folds `(v & 0xFFFF) ^ 0xFFFF` into a
  form that needs `zext.w`.

## Harness

- `eqcheck.c` + `run_eqcheck.sh [TRIALS] [LEVELS]`: links `eqcheck.c` once against
  `src/vector.c` and once against this copy, with a stub `xof_get_bytes` over a seeded
  xorshift stream, and requires identical output (supports of both samplers and the
  vectors from `vect_sample_fixed_weight1/2`, weights omega / omega_r / omega_e) plus
  range, distinctness and weight checks. Modes: uniform bytes; only every third byte
  nonzero (sampler-1 candidates in [0, 256), sampler-2 entries within n/256 of i);
  mostly 0x00/0xFF bytes (sampler-2 entries at i or near n - 1, so replaced entries
  collide later). Runs on the host (x86, scalar path) or the K3 (`CC=gcc EXTRA=-march=...`).
- `build_spec.sh` (hw_build_fast; tags T1/T2/T3 x SHIPPED/SWAR, kind kem; `spec_post` runs
  the eqcheck natively with the tier's -march), `k3_run.sh` (exp_k3_time),
  `run_sim.sh [TAG] [LEVELS]` (Spike overlay on scalar_zb, vector_rvv, vector_zvk: KAT,
  `check_zvkt.py --scalar`, instret; CT trace unless `CT=0`).

## Stage 1 screen

**Correctness.** Host eqcheck (x86 GCC, scalar path): MATCH at all levels, 3,000 trials x 3
modes (1.07M sampler-2 entries equal to their own index at L256, i.e. replaced duplicates or i drawn directly). K3 eqcheck (GCC 15.2, 1,000 trials,
`-O3 -march=` rv64gc_zbc, rv64gcv_zbc_zba, rv64gcv_zbc_zba_zvbc_zvbb): MATCH at all
levels, with the same hashes as on x86. (The build_spec `spec_post` eqcheck did not compile
during the screen, a missing `-Iinclude`, since fixed; the K3 run above was made by hand on
the same tree and compiler right after.)
Spike L128 (`CT=0 run_sim.sh SWAR 128`, GCC 15.2 cross): KAT PASS and
`check_zvkt.py --scalar` PASS on scalar_zb, vector_rvv, vector_zvk. Cross-compiled objects
at all three levels and marches: zvkt clean. K3-native SWAR KEM binaries (all tiers and
levels): no finding in `vect_generate_random_support*` / `vect_sample_*` (the only findings
are in the statically linked glibc, as for SHIPPED).

Spike KEM instret at L128 (keypair + encaps + decaps):

| track | SHIPPED | SWAR | delta |
|---|---:|---:|---:|
| scalar_zb | 2,939,952 | 2,867,277 | -72.7k (-2.47%) |
| vector_rvv | 1,736,030 | 1,662,470 | -73.6k (-4.24%) |
| vector_zvk | 1,548,920 | 1,475,360 | -73.6k (-4.75%) |

**K3** (`k3_screen.sh ... kem`, 4 rounds on cores 3/7, 2026-12-12 23:55:57-23:56:55 Athens,
no other job; `data/k3/summary-screen.md`). KEM median cycles:

| L | tier | SHIPPED | SWAR | delta | per core |
|---|---|---:|---:|---:|---|
| 128 | T1 | 839,352 | 814,120 | -25.2k (**-2.98%**) | c3 -2.97%, c7 -3.00% |
| 128 | T2 | 616,742 | 589,210 | -27.5k (**-4.47%**) | c3 -4.41%, c7 -4.54% |
| 128 | T3 | 583,846 | 555,464 | -28.4k (**-4.81%**) | c3 -4.92%, c7 -4.71% |
| 192 | T1 | 2,134,588 | 2,075,249 | -59.3k (**-2.80%**) | c3 -2.85%, c7 -2.75% |
| 192 | T2 | 1,550,212 | 1,474,124 | -76.1k (**-4.96%**) | c3 -4.89%, c7 -5.02% |
| 192 | T3 | 1,453,930 | 1,374,584 | -79.3k (**-5.46%**) | c3 -5.46%, c7 -5.46% |
| 256 | T1 | 4,142,070 | 4,025,905 | -116.2k (**-2.76%**) | c3 -2.64%, c7 -2.88% |
| 256 | T2 | 2,921,426 | 2,806,364 | -115.1k (**-3.97%**) | c3 -3.98%, c7 -3.97% |
| 256 | T3 | 2,789,354 | 2,663,484 | -125.9k (**-4.54%**) | c3 -4.59%, c7 -4.49% |

Faster on every tier and level, well beyond the 1% noise threshold; the cores agree.
SHIPPED here matches the regenerated `results/hardware/k3/` KEM totals (T3 584k / 1,430k
/ 2,790k).

## Stage 2 confirm (session c1)

`k3_run.sh 5 "T1_SHIPPED T1_SWAR T2_SHIPPED T2_SWAR T3_SHIPPED T3_SWAR" kem`, the screen's
binaries, 5 rounds on cores 3/7, 2026-12-13 00:07:22-00:07:37 Athens, no other job
(`data/k3/summary-c1.md`). KEM median cycles:

| L | tier | SHIPPED | SWAR | delta | per core |
|---|---|---:|---:|---:|---|
| 128 | T1 | 840,129 | 813,838 | -26.3k (**-3.08%**) | c3 -3.13%, c7 -3.03% |
| 128 | T2 | 616,515 | 589,428 | -27.1k (**-4.40%**) | c3 -4.50%, c7 -4.29% |
| 128 | T3 | 583,634 | 555,603 | -28.0k (**-4.82%**) | c3 -4.77%, c7 -4.87% |
| 192 | T1 | 2,132,584 | 2,071,080 | -61.5k (**-2.92%**) | c3 -2.82%, c7 -3.01% |
| 192 | T2 | 1,550,741 | 1,473,864 | -76.9k (**-4.94%**) | c3 -4.99%, c7 -4.89% |
| 192 | T3 | 1,452,143 | 1,375,805 | -76.3k (**-5.23%**) | c3 -5.15%, c7 -5.30% |
| 256 | T1 | 4,140,927 | 4,026,016 | -114.9k (**-2.81%**) | c3 -2.75%, c7 -2.87% |
| 256 | T2 | 2,920,428 | 2,802,803 | -117.6k (**-4.06%**) | c3 -4.08%, c7 -4.05% |
| 256 | T3 | 2,788,487 | 2,663,027 | -125.5k (**-4.48%**) | c3 -4.50%, c7 -4.45% |

Within 0.25 percentage points of the screen everywhere; both cores agree.

## Stage 3: promotion checks (2026-12-13)

- **Spike, experiment overlay** (`run_sim.sh SWAR "128 192 256"`, CT=1, GCC 15.2 cross): KAT,
  `check_zvkt.py --scalar` and CT trace PASS on scalar_zb, vector_rvv and vector_zvk at all
  three levels (9/9 each).
- **dudect** (`k3_dudect.sh "T1_SWAR:… T2_SWAR:… T3_SWAR:…" dev`, n = 100,000, cores 3/7,
  2026-12-13 00:13-00:19 Athens, no other job; `data/k3/dudect/`): `crypto_kem_dec` with a
  fixed sk (`-DDUDECT_KEM_FIXED_SK=1`; decaps re-encrypts, so sampler 2 runs the packed
  check on secret r1, r2, e supports). No leakage in 9/9 (threshold |t| 4.5):

  | L | T1 t1 / t2 | T2 t1 / t2 | T3 t1 / t2 |
  |---|---|---|---|
  | 128 | 2.151 / 1.427 | -1.153 / -0.554 | -0.100 / 1.932 |
  | 192 | 0.444 / 0.364 | -1.722 / -1.022 | -0.266 / -0.815 |
  | 256 | 0.539 / 1.789 | -0.478 / -0.727 | 0.094 / 0.832 |

  Sampler 1 (KeyGen, and the y re-expansion in Decaps from the fixed sk) is the same in both
  classes here. Its control flow and addresses depend on the accepted count i as before
  (word range, lane insert at i >> 2, like the existing `support[i]` store), i.e. only on the
  rejection outcomes, which the vendor sampler exposes as well; the CT trace covers the rest.
- **Tier 1 LTO layout** (the concern from EXP-sample-scalar, where 4 bytes moved the L256
  KEM by 1.7%): none, because the timed SWAR binaries are the promoted ones (next item).

## Promotion (2026-12-13)

- `src/vector.c`: the packed check written out without the `SAMPLE_SWAR` switch, under
  `#if !defined(HQC_REF_SUPPORT_WRITE)`. `scalar_ref` (the vendor baseline, which already
  keeps the 8-word support write under that macro) keeps `support_contains_value`. The
  `HQC_REF_SUPPORT_WRITE` comments in `CMakeLists.txt` and `Makefile.hw` say so.
- Pre-change file: `experiments/dropped/snapshots/vector_pre_sample_swar/vector.c` (= src at
  3de879d8; README row added). In this directory SHIPPED now means that snapshot (build_spec,
  run_sim, k3_dudect; `run_eqcheck.sh` compares against it), PROM is a plain build, and
  REF_SHIPPED / REF_PROM build scalar_ref.
- **Binary identity (K3, GCC 15.2, hw_build_fast, `build-sampleswar-prom`):** PROM KEM
  binaries are byte-identical to the SWAR ones at every tier and level (T1 under LTO
  included), and to the binaries timed in the screen and in c1; REF_PROM = REF_SHIPPED at
  every level; T1_PROM and T3_PROM = `make -B` (VERIFY). So the stage 2 numbers and the dudect
  runs hold for the promoted code as is.
- **Spike on the promoted tree** (`run_sim.sh PROM "128 192 256"`, CT=1): KAT, zvkt and CT
  trace PASS on scalar_zb, vector_rvv, vector_zvk at all levels; KEM instret identical to the
  SWAR overlay. scalar_ref (`CT=0 VARIANTS=scalar_ref run_sim.sh PROM`): KAT PASS at all
  levels (its zvkt check fails by design: Zbb/Zbs march, not constant-time under GCC).
- Host eqcheck after the switch to the snapshot reference: MATCH at all levels (300 trials,
  same hashes as before the promotion).

## Next steps

1. Regenerate the K3 results (`results/hardware/k3/benchmarks/`, last at f395e9c) and update
   the thesis/paper numbers that quote KEM totals.
2. Tier 3's remaining non-polymul items (estimates at L128): Keccak ~30% (scalar KWS, IPC
   3.17; vector ruled out; co-scheduling with the support write dropped,
   `experiments/dropped/EXP-cosched-write-keccak/`), support write ~11%, sampling now ~5%.

## Data

Tracked: `data/k3/summary-screen.md`, `data/k3/summary-c1.md`, `data/k3/dudect/*.txt` (9 logs;
the per-sample CSVs stay on cloudv in `~/hqc-sampleswar/data-dudect/`).
Archived (not tracked): `raw-screen/` (per-round CSVs, `screen.md`, `build.log`, `screen.log`)
with the whole `data/` tree in `~/Thesis/archive/sample-swar-raw-2026-12-13.tar.gz` (78 files). Regenerate:
`tar xzf ~/Thesis/archive/sample-swar-raw-2026-12-13.tar.gz -C experiments`, then
`scripts/experiments/summarize_k3.py experiments/EXP-sample-swar/data/k3/raw-screen/data-screen-20261213-0255 --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED --verdict 1`.

Session c1: the per-round CSVs, status file and `c1.log` (`raw-c1/`) are in
`~/Thesis/archive/sample-swar-raw-c1-2026-12-13.tar.gz` (94 files with the summaries;
`tar xzf … -C experiments`, then
`scripts/experiments/summarize_k3.py experiments/EXP-sample-swar/data/k3/raw-c1/data-c1 --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED --verdict 1`).
