# EXP-rs-lazy-vec: Tier 1 lazy-reduction RS stages on Tiers 2/3

EXP-rs-ibm Next steps 3 (Tier 2/3 syndromes) and 4 (z poly on Tiers 2/3), after EXP-rs-lazy.
**Promoted 2026-12-12**: Tiers 2/3 build `src/decode/reed_solomon_scalar.c` (see Promotion).
The Tier 1 lazy stages (EXP-rs-lazy, promoted 2026-12-12) beat the shipped Tier 2/3 vector
stages by a wide margin in the stage splits (K3, cycles per call; Tier 1 with LTO as its KEM,
Tiers 2/3 without, as theirs):

| L | syndromes T1 lazy / T2 rvv / T3 zvbc | msg evals T1 lazy / T2 / T3 | z poly T1 lazy / T2,T3 (gf_mul) |
|---|---|---|---|
| 128 | 0.5k / 3.8k / 2.9k | 0.3k / 1.8k / 1.8k | 0.35k / 1.4k |
| 192 | 0.6k / 4.6k / 3.6k | 0.9k / 2.0k / 2.0k | 0.38k / 1.5k |
| 256 | 3.1k / 7.3k / 11.5k | 1.0k / 3.4k / 3.4k | 1.2k / 4.9k |

(T2/T3 from EXP-rs-ibm `summary-s1.md` split1, T1 from EXP-rs-lazy's stage split.) The vector
syndromes and evaluations are Horner chains with a bit-sliced GF(2^8) multiply, latency-bound
(IPC 0.18-0.93). Both vector marches have Zbc, so the packed-clmul stages run there as is.

## Hypothesis

Swap the Tier 2/3 syndromes, message evaluations and z poly for the Tier 1 lazy-reduction
stages. Expected RS saving at L128 about 3.3k + 1.5k + 1.0k (T2) and 2.4k + 1.5k + 1.0k (T3);
at L256 about 4.2k + 2.4k + 3.7k (T2) and 8.4k + 2.4k + 3.7k (T3).

## Implementation (`src/`)

- `rs_lazy_zbc.h`: `rs_lazy_syndromes`, `rs_lazy_z_poly`, `rs_lazy_msg_evals`, `rs_reduce4`,
  the Tier 1 code of `src/decode/reed_solomon_scalar.c` (57e8bbee) renamed, the syndrome input
  const; tables from `src/decode/rs_lazy_tables.h`.
- `reed_solomon_{rvv,zvbc}.c`: copies of `src/decode/` with an `RS_LAZY` bit mask (default 7;
  1 syndromes, 2 msg evals, 4 z poly). A set bit drops the shipped stage and aliases its name
  to the `rs_lazy_*` one, so EXP-rs-ibm's `time_rs_stages.c` times the swapped stage.
  `RS_LAZY=0` compiles to the same code as `src/decode` (objdump-identical, both tracks, all
  levels). The vector RS encoder is unchanged.

## Harness

- `run_eqcheck.sh ["TRACKS"] ["LEVELS"]` (`eqcheck.c` = EXP-rs-lazy's, `eq_tu.c`): each stage
  and the full decode against `src/decode/reed_solomon_<track>.c`. K3 only (RVV).
- `build_spec.sh` (tags T2/T3 × SHIPPED, LZ1/2/4/7; SHIPPED = `src/decode`, no LTO on any tag,
  as the vector KEMs), `k3_run.sh` (shared `exp_k3_time`).
- `run_sim.sh [RS_LAZY] [LEVELS]`: Spike overlay on vector_rvv / vector_zvk (KAT,
  `check_zvkt.py --scalar`, instret, CT trace unless `CT=0`).
- Stage split: EXP-rs-ibm's `run_rs_stages.sh` with `TRACKS="rvv zvbc"
  VARS="ship=src/decode lzv=experiments/EXP-rs-lazy-vec/src"`.
- cloudv tree: `~/hqc-rslazyvec` = `git archive` of HEAD 30dda476 (+ vendor submodule) plus this
  directory (`~/hqc-tier1-opt` predates EXP-rs-ibm).

## Results: stage 1 screen

**Correctness:** cross-compiles with `-Wall -Wextra -Werror` for every mask, track and level.
K3 eqcheck (EQ_N=1000, `-Werror`), RS_LAZY = 7, 4, 1, 2: 0 mismatches in every stage and in
the full decode (22k / 23k / 36k decodes), rvv and zvbc, all levels.
Spike L128 (`CT=0 run_sim.sh 7 128`): KAT PASS and `check_zvkt.py --scalar` PASS on vector_rvv
and vector_zvk (no new allowlist entries). Spike instret (clang) against `run_sim.sh 0`:
decode bench T2 37,144 → 33,268, T3 36,039 → 33,268; decaps T2 884,697 → 880,821, T3
720,452 → 717,681; keypair/encaps unchanged.

**K3 screen** (`k3_screen.sh … "T2_SHIPPED T2_LZ4 T2_LZ7 T3_SHIPPED T3_LZ4 T3_LZ7" decode`,
4 rounds on cores 3/7, 12:37:12-12:37:41 Athens; `data/k3/summary-screen.md`), decode = RM + RS:

| L | T2 SHIPPED → LZ4 → LZ7 | T3 SHIPPED → LZ4 → LZ7 |
|---|---|---|
| 128 | 26,608 → −4.1% → 20,864 (**−21.7%**, −5.7k) | 25,808 → −4.4% → 20,814 (**−19.3%**, −5.0k) |
| 192 | 38,021 → −10.2% → 28,702 (**−24.5%**, −9.3k) | 37,245 → −10.2% → 28,890 (**−22.4%**, −8.4k) |
| 256 | 66,124 → −5.0% → 54,954 (**−17.1%**, −11.2k) | 70,367 → −5.3% → 55,302 (**−21.4%**, −15.1k) |

- The cores agree within 0.5 points on every row.
- LZ7 matches the stage-split prediction at L128 (T2 −5.8k, T3 −4.9k) and L256 (T2 −10.3k,
  T3 −14.5k); at L192 it saves ~3k more than predicted, and LZ4 alone saves 3.9k there
  against a z poly of 1.5k (layout; not chased).
- With LZ7, T2 and T3 run the same RS decode (equal instret); the only Tier 2/3 RS difference
  left is the encoder.

**Scaled to the KEM** (decaps runs one decode; KEM from EXP-rs-ibm c1 / EXP-sample-scalar c1):
T2 −0.74% / −0.51% / −0.33% (774k / 1,839k / 3,373k), T3 −0.41% / −0.27% / −0.29%
(1,207k / 3,163k / 5,131k). After EXP-sample-scalar's promotion: T2 −0.85 / −0.55 / −0.34%,
T3 −0.45 / −0.27 / −0.30%. EXP-rs-ibm saw Tier 3 gain less in the KEM than in the decode bench
(its Next steps 2), so T3 may come in lower.

**Verdict:** clear decode win at every level and tier; the KEM gain is a few tenths of a
percent except T2 L128 (~0.75-0.85%).

## Results: stage 2 confirm, campaign c1 (`data/k3/summary-c1.md`)

`k3_run.sh 5 "T2_SHIPPED T2_LZ7 T3_SHIPPED T3_LZ7" "decode kem"`, cores 3/7, 12:49:06-12:51:26
Athens. Binaries (hw_build_fast.sh, 57 s) byte-identical to `make -B`; eqcheck OK on all six
LZ7 builds. Median cycles [min-max over rounds]:

| L | tier | decode SHIPPED → LZ7 | KEM SHIPPED → LZ7 |
|---|---|---|---|
| 128 | T2 | 26,645 → 20,782 (**−22.0%**) | 780,301 [779,086-782,189] → 774,015 [773,077-774,960] (**−0.78%**, −6.3k) |
| 192 | T2 | 38,074 → 28,877 (**−24.1%**) | 1,829,781 [1,828,723-1,830,393] → 1,820,309 [1,820,078-1,820,676] (**−0.52%**, −9.5k) |
| 256 | T2 | 66,209 → 54,660 (**−17.4%**) | 3,373,109 [3,371,605-3,373,965] → 3,366,025 [3,362,109-3,370,136] (**−0.21%**, −7.1k) |
| 128 | T3 | 25,757 → 20,835 (**−19.1%**) | 1,211,916 [1,208,922-1,213,050] → 1,213,417 [1,210,972-1,218,831] (+0.12%, +1.5k) |
| 192 | T3 | 37,137 → 28,842 (**−22.3%**) | 3,150,671 [3,150,045-3,152,123] → 3,141,548 [3,139,834-3,142,017] (**−0.29%**, −9.1k) |
| 256 | T3 | 70,282 → 54,952 (**−21.8%**) | 5,133,391 [5,131,449-5,135,283] → 5,117,854 [5,116,940-5,120,033] (**−0.30%**, −15.5k) |

(KEM change = ratio of medians; summarize_k3's verdict column, the median of per-core
ratios, reads −0.78 / −0.52 / −0.18% and +0.28 / −0.30 / −0.31%.)

- The decode bench repeats the screen within 0.6 points.
- KEM ranges are disjoint everywhere except T3 L128, which overlaps and is slightly slower
  in both cores (c3 +0.30%, c7 +0.27%) although its KEM instret falls by 2.8k. This is the
  same Tier 3 L128 effect as EXP-rs-ibm Next steps 2 (KEM −4.0k there vs −7.4k expected):
  the decode-bench saving (−4.9k) does not reach the Tier 3 L128 KEM.
- T2 L256 gets −7.1k in the KEM against −11.5k in the decode bench; T2 L128/192 and T3
  L192/256 match the bench saving.

**Verdict:** confirmed for Tier 2 at every level and Tier 3 at L192/256 (small: −0.2 to
−0.8% KEM); Tier 3 L128 is within noise, slightly slower.

## Promotion checks (stage 3, 2026-12-12)

- **dudect (K3, dev, n = 100,000, cores 3/7, 12:55-13:03 Athens; `data/k3/dudect/`):**
  `k3_dudect.sh` (T2_LZ7, T3_LZ7). No leakage in 12/12: `rs` (RS decoder alone, fixed vs
  random error pattern, EXP-rs-msg-only's `dudect_rs_shim.c`) max |t| 1.51; `kemfsk` (decaps
  with a fixed sk) max |t| 1.77 (threshold 4.5).
- **Spike, overlay (`run_sim.sh 7`, CT=1, on the working tree, which then also held the
  uncommitted EXP-sample-scalar `src/vector.c`):** vector_rvv KAT, `check_zvkt.py --scalar`
  and CT trace PASS at 128/192/256; vector_zvk KAT and zvkt PASS at 128/192/256, CT trace PASS
  at 128 (the run was cut off at L192 by a session restart; the promoted-tree run below covers
  the rest).
- **Spike, promoted tree (working tree = HEAD aa7132a6 + the promotion, CT=1):** KAT,
  `check_zvkt.py --scalar` (with the two allowlist entries below) and CT trace PASS for
  scalar_zb, vector_rvv and vector_zvk at 128/192/256 (9/9 each). scalar_zb decaps instret
  1,683,648 / 4,075,385 / 7,999,114 (unchanged by the promotion); decode-bench instret on
  Tiers 2/3 33,317 / 42,297 / 104,243 (equal on both tiers); decaps vector_rvv 880,870 /
  2,100,915 / 5,025,039, vector_zvk 717,730 / 1,599,417 / 2,628,762.
- **eqcheck:** 0 mismatches in every LZ7 build's `spec_post`, and for the promoted
  `src/decode/reed_solomon_scalar.c` built with each vector march (`PROM=1 run_eqcheck.sh`,
  EQ_N=1000, `-Werror`) against the snapshot, all stages and the full decode, all levels.

## Promotion (2026-12-12)

With the Tier 1 stages in, the Tier 2/3 RS files had no vector code left (their encoder was
already the scalar vendor one) and decoded with the same code as `reed_solomon_scalar.c`. So
the promotion builds that file on every tier instead of editing the two vector files:

- `Makefile.hw` (`DECODE=rvv|zvbc`, KEM chain and decode bench) and `CMakeLists.txt`
  (`HQC_DECODE_IMPL=rvv|zvbc|zvbc_BD|rs_zvbc_exp`) take `src/decode/reed_solomon_scalar.c`
  with the variant's march. The per-file `-march` property CMake set on the old RS files is
  gone (on the shared file it would also apply to scalar_zb targets in the same build dir).
- `src/decode/reed_solomon_rvv.c` and `reed_solomon_zvbc.c` moved (`git mv`) to
  `experiments/dropped/snapshots/reed_solomon_pre_lazy_vec/` (include path adjusted). This
  experiment's SHIPPED tags (`build_spec.sh`, `k3_dudect.sh`) and the eqcheck reference take
  them from there; `build_spec.sh` gained `T2_PROM`/`T3_PROM` (= the promoted file).
- `reed_solomon_scalar.c`: header comment only; its `.text` is unchanged at every level
  (Tier 1 objects compared before/after).
- `tests/ct/zkt_allowlist.txt`: two entries. With the vector marches (Zba) the compilers
  build the packed power-table words in `reed_solomon_decode` inline as `lui; slli.uw; addi;
  slli` (constants only, no data operand), and the unused vendor `compute_generator_poly`
  (not LTO'd away there) indexes the public `gf_log` table with `sh1add`. The experiment's
  Spike overlay had passed `check_zvkt.py --scalar` only because CMake compiled the old RS
  files with a per-file Zba-free march; the K3 GCC builds (Makefile.hw, Zba) of the timed
  LZ7 code already had the same `slli.uw` (checked on the K3 binaries). Rather than keep a
  different march for the RS file in CMake than on the K3, the instructions are allowlisted.
- **Promoted code vs timed code:** plain Makefile.hw builds of the promoted tree
  (`~/hqc-rslazyvec-prom` = HEAD 30dda476 + the promotion) are byte-identical to the PROM
  tags (12/12). PROM is not byte-identical to the timed LZ7: `reed_solomon_decode` is the same
  instruction sequence (only address offsets differ), but PROM also links the unused
  `compute_generator_poly` (+112 B in the KEM). Re-timed in p1 (`data/k3/summary-p1.md`,
  3 rounds, cores 3/7, 13:08:26-13:11:00 Athens):

| L | T2 KEM SHIPPED → LZ7 / PROM | T3 KEM SHIPPED → LZ7 / PROM |
|---|---|---|
| 128 | 780,082 → −0.72% / **−0.86%** | 1,214,001 → +0.12% / **−0.59%** |
| 192 | 1,829,318 → −0.37% / **−0.47%** | 3,151,846 → −0.29% / **−0.31%** |
| 256 | 3,374,089 → −0.27% / **−0.28%** | 5,134,751 → −0.36% / **−0.27%** |

  (verdict-column ratios; decode PROM −21.9 / −24.2 / −16.3% on T2, −18.7 / −22.6 / −21.5% on
  T3, equal to LZ7 within noise.) T3 L128 now gains too, consistent with a layout effect there.

## Next steps

1. **Close-out:** thesis text (`07-kernel-optimization.tex`: the vector RS syndromes and
   message evaluations, Zvbc syndromes; `10-conclusions.tex`) now describes code that is
   only in the snapshot: on Tiers 2/3 the RS decoder is the Tier 1 one, and only the RM
   decoder is vectorized. Regenerate `results/hardware/k3/benchmarks/components/decode/*_latest.csv`.
2. `scripts/bench/run_ablation.sh` and `cmake/options.cmake` keep historical descriptions of
   the vector RS (ablation report text); the `zvbc_BD` / `rs_zvbc_exp` decode impls are now
   aliases of `rvv`.
3. The RS decoder is now the same on all tiers; what remains there is the BM (4.6k / 5.2k /
   18-20k) and `correct_msg_errors` (1.2-2.6k, a dependent prefix-product chain).

## Data

Tracked: `data/k3/summary-screen.md` (screen), `data/k3/summary-c1.md` (campaign),
`data/k3/summary-p1.md` (promoted vs timed), `data/k3/dudect/*.txt` (12 logs; per-sample CSVs
stay on cloudv in `~/hqc-rslazyvec/data-rslazyvec-dudect/`). Archived:
`~/Thesis/archive/rs-lazy-vec-raw-2026-12-12.tar.gz`, 328 files (`raw-screen/` = screen
per-round CSVs, build log and `screen-lzv.log`; `raw-c1/` = c1 CSVs + `c1.log`; `raw-p1/` =
p1 CSVs + `p1.log`; plus the summaries and dudect logs).

Regenerate: `tar xzf ~/Thesis/archive/rs-lazy-vec-raw-2026-12-12.tar.gz -C experiments`, then
`scripts/experiments/summarize_k3.py experiments/EXP-rs-lazy-vec/data/k3/raw-c1/data-c1 --base T2_SHIPPED --base T3_SHIPPED --verdict 1`
(likewise `raw-screen/data-screen-lzv`, `raw-p1/data-p1`).
