# EXP-support-rvv: shared lane compare in the RVV support write

**Promoted 2026-12-12** (SC2 into `src/vector.c`, `vector_rvv` and `vector_zvk`; see Promotion).

`vect_write_support_to_vector` (`src/vector.c`) turns a support of `weight` positions into
an n-bit vector in constant time: every word is visited for every entry. In the shipped
tree it is the largest Tier 2 component not closed yet (EXP-t1t2-support session s3, K3
cycles): 17.2 / 20.3 / 22.3% of the Tier 2 KEM and 10.4 / 11.4 / 14.5% of Tier 3 (same code
on both), against a decoder of 3.1 / 1.7 / 1.8%.

## Hypothesis

The shipped RVV path runs one m8 strip (32 words at VLEN = 256) at a time and per entry
does one `vmseq.vx` of the word-index vector against `s >> 6` and one masked `vor.vx`:
two m8 operations, ~20 cycles per (strip x entry), IPC 0.36. Either the `vor` chain on
the single accumulator is latency-bound, or the vector unit is throughput-bound on
register operations. If the latter, the cost is the number of vector register
operations, and the compare can be shared: a lane's index inside a strip is the same for
every strip, so with G strips in registers one `vmseq` against `vid` serves all G, and
each strip then needs only a masked `vor` whose scalar bit is zero unless the entry's
word is in that strip. Register operations per 96 words: shipped 48 (3 x (8 + 8)),
m4 x 6: 28, m2 x 12: 26; floor 24 (one `vor` per output register).

## Implementation (`src/vector.c`, copy of `src/vector.c` at 645f8b55)

`SUPPORT_MODE` selects the RVV path; the scalar path and the rest of the file are
unchanged.

- `0`: shipped.
- `1` (SC): passes of `SUP_G` strips of VLMAX(e64, m`SUP_LMUL`) words in registers (loaded
  with `vle64` tail-undisturbed over a zero vector, so lanes past n stay zero and are not
  stored). Per entry: `d = (s >> 6) - base` (wraps below the pass base), `strip = d >> lg`
  (`lg = log2 VLMAX`, computed from the public VLMAX), one `vmseq.vx(vid, d & (VLMAX - 1))`,
  then per strip k `vor.vx` masked with `(strip == k) << (s & 63)` (`addi`/`seqz`/`sll`,
  no branch). Strips, passes, loads and stores depend only on n and VLEN. VLEN-agnostic.
- `2` (A2): the shipped loop with two m8 accumulators (even / odd entries), OR-ed before
  the store: the same vector work, half the `vor` chain (control for the latency
  question).

Tags (`build_spec.sh`): SHIPPED, A2, SC8 (m8 x 2), SC4 (m4 x 6), SC2 (m2 x 12). GCC 15.2
inner loops (rv64gcv_zbc_zba, objdump): no spill in any entry loop; SC4 32 instructions
per entry and pass (1 `vmseq` + 6 `vor`), SC2 56 (1 + 12). m2 x 14 reloads one group per
entry (`vl2re64`), so SC2 stops at 12. The only spill is the zero vector at pass start.

## Harness

- `eqcheck.c`: native (K3) check of the linked function against
  `v[s >> 6] |= 1 << (s & 63)`, vector pre-filled with random words and guarded on both
  sides; random, edge (0, n - 1, word and strip boundaries for strips of 1-64 words) and
  duplicate positions, weights 0-3, omega, omega_r, 255, 512. Built and run by
  `build_spec.sh`'s `spec_post` from the tag's KEM gcc line.
- `build_spec.sh` (hw_build_fast spec, kind kem; spec_post also builds
  EXP-t1t2-support's `support_probe.c` per tag), `k3_run.sh` (kinds kem, probe),
  `summarize_probe.py` (probe table), `run_sim.sh TAG [LEVELS]` (Spike overlay on
  vector_rvv / vector_zvk: KAT, `check_zvkt.py --scalar`, instret, CT trace unless `CT=0`).
- cloudv tree: `~/hqc-supportrvv` = `git archive` of HEAD 645f8b55 (+ vendor submodule) plus
  this directory.

## Results: stage 1 screen (`data/k3/summary-screen.md`)

**Correctness:** K3 eqcheck OK for every tag, level and tier (72,000 cases each). Spike
L128 (`CT=0 run_sim.sh TAG 128`, GCC toolchain): KAT PASS and `check_zvkt.py --scalar` PASS
for A2, SC8, SC4 and SC2 on vector_rvv and vector_zvk, no new allowlist entries. Spike
instret (SC2 vs SHIPPED) rises because Spike retires one instruction per vector op whatever
its LMUL: the cycle gain is a K3 effect, not visible in instret.

**K3 KEM** (k3_screen.sh, 4 rounds on cores 3/7, verdict = median of per-core ratios):

| L | T2 SHIPPED | A2 | SC8 | SC4 | SC2 | T3 SHIPPED | SC4 | SC2 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 128 | 669,721 | +0.65% | +0.67% | **−6.57%** | **−7.86%** | 1,106,856 | **−4.27%** | **−5.03%** |
| 192 | 1,698,704 | +0.14% | −1.48% | **−8.53%** | **−8.24%** | 3,023,005 | **−4.67%** | **−5.11%** |
| 256 | 3,239,023 | +0.73% | −1.71% | **−8.23%** | **−9.85%** | 4,998,818 | **−5.31%** | **−6.41%** |

Both cores agree within 1 point everywhere except T2 L192 SC2 (c3 −7.7%, c7 −8.8%; its
round range is 1,548k-1,585k).

**Support write alone** (support_probe, Tier 2 builds, per KEM = 3 calls at omega + 6 at
omega_r):

| L | SHIPPED | A2 | SC8 | SC4 | SC2 |
|---|---:|---:|---:|---:|---:|
| 128 | 116,151 (IPC 0.36) | 1.004 | 0.983 | 0.607 | **0.543** (IPC 1.85) |
| 192 | 343,134 | 1.007 | 0.898 | 0.607 | **0.537** |
| 256 | 718,992 | 1.006 | 0.926 | 0.625 | **0.553** |

- **Throughput-bound, not latency-bound:** A2 halves the `vor` chain and changes nothing.
  Every variant costs ~1.4 cycles per vector register operation (shipped: 11 cycles per
  m8 op; SC4 ~5.8 per m4 op; SC2 ~2.8 per m2 op), so the cost follows the register-op
  count: SC2 26 / 48 = 0.54 predicted, 0.54-0.55 measured; SC4 28 / 48 = 0.58 vs 0.61. SC2
  is within ~8% of the floor of this formulation (24 / 48 = 0.5).
- SC2 runs 2.8x the instructions of the shipped loop (3 scalar per `vor`) at IPC 1.87; the
  scalar side is not the limit yet. m1 would add ~2% vector work back at twice the scalar
  instructions and was not built.
- The KEM gain matches the probe: T2 SC2 saves 53k / 159k / 321k cycles in the write and
  53k / 131k / 318k in the KEM (L192 within its wider range; SC4 there: 135k vs 137k).

**Verdict:** clear win at every level on both vector tiers. Best: SC2 (T2 −7.9 / −8.2 /
−9.9%, T3 −5.0 / −5.1 / −6.4% KEM); SC4 is within 0.3-1.6 points and needs half the
instructions. Candidates for stage 2: SC2 and SC4.

## Results: stage 2 confirm, campaign c1 (`data/k3/summary-c1.md`)

`k3_run.sh 5 "T2_SHIPPED T2_SC4 T2_SC2 T3_SHIPPED T3_SC4 T3_SC2" "kem probe"`, cores 3/7,
16:57:16-16:57:40 Athens, host load 2.2-2.8. KEM, median cycles [min-max over rounds],
change = verdict column (median of per-core ratios):

| L | tier | SHIPPED | SC4 | SC2 |
|---|---|---|---|---|
| 128 | T2 | 669,485 [669,440-671,990] | 627,620 (**−6.39%**) | 615,414 [614,820-616,915] (**−8.14%**) |
| 192 | T2 | 1,697,957 [1,695,874-1,732,948] | 1,567,940 (**−8.04%**) | 1,549,209 [1,548,036-1,561,124] (**−9.21%**) |
| 256 | T2 | 3,240,125 [3,239,292-3,241,223] | 2,974,046 (**−8.21%**) | 2,919,755 [2,919,225-2,924,793] (**−9.86%**) |
| 128 | T3 | 1,106,332 [1,103,321-1,110,516] | 1,058,711 (**−4.44%**) | 1,053,253 [1,049,075-1,055,182] (**−4.75%**) |
| 192 | T3 | 3,022,376 [3,018,762-3,055,810] | 2,891,643 (**−4.81%**) | 2,877,799 [2,875,773-2,878,212] (**−5.27%**) |
| 256 | T3 | 5,000,853 [4,996,558-5,003,219] | 4,732,884 (**−5.34%**) | 4,679,724 [4,677,632-4,683,054] (**−6.41%**) |

- Every SC range is disjoint from SHIPPED; the cores agree within 1.1 points.
- The screen repeats within 0.3 points except T2 L192, where SC2 now reads −9.2% (screen
  −8.2%, whose wide range had put it behind SC4): SC2 is the fastest at every level and tier.
- Support write alone: SC2 0.542 / 0.537 / 0.553x, SC4 0.607 / 0.606 / 0.625x of SHIPPED,
  identical on T2 and T3 (same code), equal to the screen within 0.1%.
- KEM savings vs write savings (T2 SC2): 54k / 149k / 320k vs 53k / 159k / 321k cycles.

**Verdict:** confirmed. SC2 (m2 x 12) is the candidate for promotion: Tier 2 KEM −8.1 /
−9.2 / −9.9%, Tier 3 −4.8 / −5.3 / −6.4%.

## Promotion checks (stage 3, SC2, 2026-12-12)

- **dudect (K3, dev, n = 100,000, cores 3/7, 17:02:10-17:08:50 Athens; `data/k3/dudect/`):**
  `k3_dudect.sh`. No leakage in 15/15 (threshold |t| 4.5):

  | Test | What varies between the classes | Tags x levels | max \|t\| |
  |---|---|---|---|
  | `sup`: `vect_write_support_to_vector` alone (`dudect_support_shim.c` through the unchanged `dudect_polymul.c`; support = multiply-shift of the operand, weight omega_r) | support: fixed vs random | T2_SC2, T3_SC2, T2_SHIPPED x 128/192/256 | 1.49 (T2_SC2 L192) |
  | `kemfsk`: `crypto_kem_dec` with a fixed sk (`-DDUDECT_KEM_FIXED_SK=1`; decaps re-encrypts with secret r1, r2, e supports) | ciphertext: fixed vs fresh encapsulations | T2_SC2, T3_SC2 x 128/192/256 | 1.41 (T3_SC2 L192) |

- **Spike, overlay (`run_sim.sh SC2`, CT=1, GCC toolchain, tree = HEAD 47c9fb64):** KAT,
  `check_zvkt.py --scalar` (no new allowlist entries) and CT trace PASS on vector_rvv and
  vector_zvk at 128/192/256 (18/18). Instret, keypair / encaps / decaps: vector_rvv 279,524 /
  542,209 / 914,298 (L128), 688,677 / 1,348,054 / 2,199,032 (L192), 1,670,537 / 3,290,312 /
  5,239,802 (L256); vector_zvk 225,144 / 433,449 / 751,157, 521,511 / 1,013,722 / 1,697,533,
  871,778 / 1,692,794 / 2,843,524.
- **VLEN 128 and 512 (`run_vlen.sh`, the same KAT ELFs under `--isa=…_zvl<VLEN>b`):** KAT
  PASS on both tracks at 128/192/256 (12/12). At VLEN 128 an m2 strip is 4 words and a pass
  48; at 512, 16 and 192.

**Verdict:** SC2 passes every promotion check.

## Promotion (2026-12-12)

- `src/vector.c`: the RVV branch of `vect_write_support_to_vector` is the SC2 code written out
  for m2 and 12 strips (`SUPPORT_STRIPS`, `SUPPORT_REP`), without the experiment's
  LMUL / G switches; header and function comments updated. The scalar branch and the rest of
  the file are unchanged: the `rv64gc_zbc` (`scalar_zb`) object's `.text` is identical before
  and after at every level (GCC 15.2, objdump).
- Pre-change file: `experiments/dropped/snapshots/vector_pre_support_sc/vector.c` (README row
  added). This experiment's SHIPPED tags (`build_spec.sh`, `run_sim.sh`, `k3_dudect.sh`) now
  take it from there; `build_spec.sh` gained `T2_PROM` / `T3_PROM` (= a plain Makefile.hw
  build) and `run_sim.sh` the TAG `PROM` (`src/` as is).
- **Promoted code vs timed code:** the promoted function has the same instruction sequence
  as the timed SC2 one (465 instructions in the K3 binaries, same stack accesses); only the
  allocation of scalar registers differs (s1/s9 for s8/s7 in the entry loop), on the K3 (GCC
  15.2, both tiers, all levels) and with the local cross GCC. The PROM KEM binaries are
  byte-identical to `make -B` (hw_build_fast VERIFY) and pass eqcheck (72,000 cases per
  level). Re-timed in session p1 (`data/k3/summary-p1.md`, 3 rounds, cores 3/7,
  18:44:13-18:44:29 Athens), KEM median cycles:

  | L | T2 SHIPPED | T2 SC2 | T2 PROM | T3 SHIPPED | T3 SC2 | T3 PROM |
  |---|---:|---:|---:|---:|---:|---:|
  | 128 | 670,416 | 616,185 (−8.06%) | 616,942 (**−8.02%**) | 1,103,408 | 1,054,243 (−4.33%) | 1,051,705 (**−4.72%**) |
  | 192 | 1,699,342 | 1,549,366 (−9.70%) | 1,549,332 (**−9.16%**) | 3,019,757 | 2,882,475 (−4.82%) | 2,878,945 (**−4.95%**) |
  | 256 | 3,239,180 | 2,922,291 (−9.80%) | 2,919,380 (**−9.88%**) | 5,000,511 | 4,676,531 (−6.47%) | 4,677,297 (**−6.47%**) |

  (changes = verdict column, median of per-core ratios.) The support write alone is the same
  for PROM and SC2 within 0.1% (per call at omega / omega_r: 6,460 / 7,278, 18,800 / 21,325,
  40,545 / 46,040 cycles on T2 PROM).
- **Spike on the promoted tree** (`run_sim.sh PROM`, CT=1, working tree = HEAD f1e0686a + the
  promotion): KAT, `check_zvkt.py --scalar` and CT trace PASS on vector_rvv and vector_zvk at
  128/192/256 (18/18); `run_vlen.sh` KAT PASS at VLEN 128 and 512 (12/12). Decaps instret
  equals the SC2 overlay's within 1 (vector_rvv 914,297 / 2,199,031 / 5,239,801, vector_zvk
  751,157 / 1,697,533 / 2,843,524).

## Next steps

1. Regenerate the K3 KEM results (`results/hardware/k3/benchmarks/...`, last at 57e8bbe) and
   update the thesis figures and text that quote the Tier 2/3 KEM totals or the support
   write (`08-results.tex` mentions `vect_write_support_to_vector` only in a comment).
2. Tier 1: the same function is 29.5 / 35.1 / 37.4% of the Tier 1 KEM (scalar, ~4.75
   instructions per word x entry); the shared-compare idea does not carry over as is
   (no lanes), but the instruction count per (word x entry) is the lever there. Separate
   experiment.

## Data

Tracked: `data/k3/summary-screen.md` (Tier 2 and Tier 3 KEM screens, probe table),
`data/k3/summary-c1.md` (campaign), `data/k3/dudect/*.txt` (15 logs; the per-sample CSVs stay on
cloudv in `~/hqc-supportrvv/data-dudect/`). Archived:
`~/Thesis/archive/support-rvv-raw-2026-12-12.tar.gz`, 169 files (`raw-screen/`: `data-screen/`
= Tier 2 KEM per-round CSVs + `screen.md`, `data-screen-t3/` = Tier 3, `data-probe/` = probe
CSVs, plus `screen.log`, `screen-t3.log`, `probe.log`, `build-t2.log`; and the summary).

Regenerate: `tar xzf ~/Thesis/archive/support-rvv-raw-2026-12-12.tar.gz -C experiments`, then
`scripts/experiments/summarize_k3.py experiments/EXP-support-rvv/data/k3/raw-screen/data-screen --base T2_SHIPPED --verdict 1`
(likewise `data-screen-t3 --base T3_SHIPPED`) and
`experiments/EXP-support-rvv/summarize_probe.py experiments/EXP-support-rvv/data/k3/raw-screen/data-probe`.

Campaign c1: `data/k3/summary-c1.md` is tracked. The per-round CSVs (kem and probe), status
file and `c1.log` (`raw-c1/`, 182 files; 183 with the summary) are in `~/Thesis/archive/support-rvv-raw-c1-2026-12-12.tar.gz`
(`tar xzf … -C experiments`, then
`scripts/experiments/summarize_k3.py experiments/EXP-support-rvv/data/k3/raw-c1/data-c1 --base T2_SHIPPED --base T3_SHIPPED --verdict 1`
and `summarize_probe.py experiments/EXP-support-rvv/data/k3/raw-c1/data-c1`).

Session p1: `data/k3/summary-p1.md` is tracked. The per-round CSVs (kem and probe), status file,
`p1.log` and the PROM build log (`raw-p1/`, 111 files; 112 with the summary) are in
`~/Thesis/archive/support-rvv-raw-p1-2026-12-12.tar.gz` (`tar xzf … -C experiments`, then
`scripts/experiments/summarize_k3.py experiments/EXP-support-rvv/data/k3/raw-p1/data-p1 --base T2_SHIPPED --base T3_SHIPPED --verdict 1`
and `summarize_probe.py experiments/EXP-support-rvv/data/k3/raw-p1/data-p1`).
