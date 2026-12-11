# EXP-zbc-regleaf: register-resident (Comba) leaf + refined combine for Tier 1

Date: 2026-12-08. Platform: SpacemiT K3 X100 (cloudv), core 7, GCC 15.2,
Makefile.hw `-O3 -flto`, userspace governor at 2.0 GHz, shared host (load 2.3–3.1).

## Hypothesis

The shipped Tier 1 (`scalar_zb`) leaf scans operands row by row and accumulates
in memory (`r[i+j] ^= lo; r[i+j+1] ^= hi`). On the X100 the n=9 leaf retires 607
instructions in 201 cycles. Its 162 clmul/clmulh run at 0.8/cycle against a
2.8/cycle peak (`results/reports/ablation/tier3_vs_tier2_cycles.md` §2.4), so
the limit is load/store/xor traffic, not the multiplier.

A product-scanning (Comba) leaf computes each output word in registers and
stores it once. For n=9 that is 162 clmul + ~162 xor + 18 ld + 18 sd. A refined
Karatsuba combine (one pass with `t = z0_hi ^ z2_lo`) removes the overlap-save
copy and 1/3 of the combine's loads.

## Implementation

- `gen_regleaf.py`:
  - **leaves**: `clmul_leaf_comba_n<N>` for N = 2..18. Each output column is two
    linear XOR chains (lo, hi) and is stored before the next column starts.
  - **Column barrier**: an empty `asm volatile` with `"+r"` on the pinned operands.
    It emits no instructions. Without it, GCC (and clang) compute later columns'
    independent clmuls early and spill ~190 words per n=9 leaf.
  - **Row blocks for big leaves**: leaves with n ≥ 12 are split into row blocks of
    h rows (h + n ≤ 19 pinned GPRs). Only the n overlap columns between blocks
    are read-modify-write.
  - **tree**: imports `scripts/gen/gen_karatsuba_specialized.py --mode zbc` and
    replaces two hooks: leaf calls become `LEAF_<n>()` and the recombine becomes
    `KCOMBINE()`. Tree shape and ta/tb prep are byte-for-byte the shipped ones.
    `T1` (defaults) reproduces the shipped Spike instret exactly (182,726 at L128).
- `gf2x_clmul_regleaf.c`: one source for every config via `-D`:
  - `REGLEAF`, `REFINED`, `KT` (8/16), `TC3`. `TC3` adds the
    `EXP-toom3-bodrato/tc3_bodrato.h` layer.
  - `LEAF_NOINLINE`, `LEAF_NOSCHED` (sched1 off for the leaf functions only).
  - `NOSCHED1` (sched1 off for the whole TU).
- `cfg.sh` (TAG → flags), `k3_build.sh` (Makefile.hw command-line overrides +
  `eqcheck.c` vs shipped), `k3_run.sh` (interleaved, shuffled, core 7),
  `run_sim.sh` (Spike KAT + instret on a scratch tree copy). The timing loop, tree
  overlay and summary (`summarize_k3.py`) are shared, in `scripts/experiments/`.
- No tracked `src/`, generated header, thesis or `*_latest.csv` file was changed.

| Tag | Leaf | Combine | Tree | Notes |
|---|---|---|---|---|
| SHIPPED | row-wise (src) | shipped | T=16 | `src/` as-is |
| T1R | row-wise | refined | T=16 | |
| T1Ls | Comba, inlined | shipped | T=16 | sched1 on |
| T1Lni | Comba, noinline | shipped | T=16 | sched1 on |
| T1LRsni | Comba, noinline | refined | T=16 | sched1 on |
| T1LRni | Comba, noinline | refined | T=16 | **sched1 off for the whole TU** (`NOSCHED1`, see `cfg.sh`) |
| T1LRx | Comba, noinline | refined | T=16 | sched1 off in leaves only |
| T1LR8 | Comba, inlined | refined | T=8 | TU sched1 off |
| CTL8 | row-wise | shipped | T=8 | = EXP-toom3-bodrato control |
| TC3_8 | row-wise | shipped | Toom-3 + T=8 | = EXP-toom3-bodrato |
| TC3LR8 | Comba, inlined | refined | Toom-3 + T=8 | TU sched1 off |
| TC3LR16x | Comba, noinline | refined | Toom-3 + T=16 | sched1 off in leaves only |
| T2 | — | — | — | `vector_rvv` + rvv decoder (reference line) |

## Results (K3, 5 interleaved rounds × N_ITER=1000; median of per-run medians [min–max])

Full tables: `data/k3/summary.md`. Raw CSVs: archived (see Data).

### vect_mul cycles

| Config | HQC-128 | HQC-192 | HQC-256 | vs shipped (128/192/256) |
|---|---|---|---|---|
| SHIPPED | 66,722 | 220,055 | 538,143 | 1 |
| T1R (refined combine only) | 63,647 | 202,373 | 514,147 | −4.6 / −8.0 / −4.5% |
| T1Ls (Comba leaf only) | 50,139 | 162,103 | 441,502 | −24.9 / −26.3 / −18.0% |
| **T1LRni** (Comba + refined) | **45,352** | **138,783** | **296,860** | **−32.0 / −36.9 / −44.8%** |
| T1LRx | 46,673 | 144,237 | 298,827 | |
| T1LR8 | 51,020 | 153,732 | 296,373 | |
| CTL8 (row-wise, T=8) | 87,807 | 279,051 | 385,044 | +32 / +27 / −28% |
| TC3_8 (Toom-3, row-wise) | 56,637 | 170,907 | 576,631 | −15 / −22 / +7% |
| TC3LR8 | 44,033 | 129,139 | 297,435 | |
| **TC3LR16x** (Toom-3 + Comba + refined) | **43,036** | **126,667** | **293,548** | **−35.5 / −42.4 / −45.5%** |
| T2 (`vector_rvv`) | 56,051 | 166,289 | 349,946 | |

- **Tier 1 now beats Tier 2 polymul at every level.** TC3LR16x is 0.77 / 0.76 /
  0.84 × T2. T1LRni (no Toom) is 0.81 / 0.83 / 0.85 × T2.
- **The best Tier 1 matches or beats the best Tier 3 prototype.** P2ns1
  (EXP-zvbc-fused-node, different session) is 45,538 / 138,381 / 286,104.
- **The leaf is most of the win, the refined combine adds ~8–11%.**
  - Comba leaf kept out of line, without the refined combine (T1Lni, single probe
    round, load 6.7; confirmed by the 5-round 2x2 below): 50,966 / 158,004 / 322,179, i.e. −24 / −28 / −40%.
  - Adding the refined combine (T1LRni) gives −32 / −37 / −45%.
- **Do not inline the big leaves.** At L256, inlining the n=14/15 Comba leaves
  into the tree costs a lot: T1Ls 441.5k vs T1Lni 322k. At L128 the inlined and
  out-of-line versions are about equal.
- **Toom-3 adds 3–9% on top of the Comba leaf** (TC3LR16x vs T1LRni). With the
  row-wise leaf it is mixed: −15% / −22% at L128/192, +7% at L256.
- **Spike instret does not predict X100 cycles for the tree shape.**
  - The T=8 control is −9% instret on Spike (clang) but +32% cycles on K3 at L128.
  - Under GCC its instret is also +13% (232k vs 206k), because the generic row-wise
    leaf for n=4/5/7 compiles worse than the specialized n=8/9 leaves.
  - The T=16 threshold stays right for the row-wise leaf.
- **sched1**:
  - Turning it off for the whole TU (`NOSCHED1`, used in T1L and T1LR, single
    probe round only) hurts: 55.1k vs 49.8k for T1Ls.
  - Turning it off only in out-of-line leaves (`x` configs) is ±3% vs leaving it
    on (`ni`) and not consistently better.
  - GCC's sched1 with the column barrier leaves ~30 spill ld/sd in the n=9 leaf.
    The X100 absorbs them.

### KEM cycles (keypair + encaps + decaps; Tier 1 track = ref decoder)

| Config | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| SHIPPED | 1,280,571 | 3,265,806 | 6,884,955 |
| T1LRni | 1,187,289 (−7.3%) | 2,785,809 (−14.7%) | 5,418,301 (−21.3%) |
| TC3LR16x | 1,156,677 (−9.7%) | 2,673,928 (−18.1%) | 5,379,244 (−21.9%) |
| T2 | 919,265 | 2,162,279 | 4,160,632 |

The Tier 1 KEM is still 1.24–1.29 × T2. What remains is outside polymul: the
vendor `ref` RM/RS decoder and the rest of the Tier 1 track.

### Mechanism (perf stat, whole mul bench, user mode, core 3)

| Config | L | cycles | instructions | IPC | L1D loads | L1D stores |
|---|---|---|---|---|---|---|
| SHIPPED | 128 | 199.1M | 605.1M | 3.04 | 166.3M | 124.7M |
| T1LRni | 128 | 140.1M | 435.5M | 3.11 | 86.0M (−48%) | 53.1M (−57%) |
| TC3LR16x | 128 | 133.3M | 437.3M | 3.28 | 79.6M | 48.6M |
| T2 | 128 | 170.0M | 430.6M | 2.53 | 114.3M | 85.2M |
| SHIPPED | 256 | 1636.7M | 4899.0M | 2.99 | 1567.2M | 999.4M |
| T1LRni | 256 | 920.1M | 3105.7M | 3.38 | 531.3M (−66%) | 360.1M (−64%) |
| TC3LR16x | 256 | 877.1M | 2711.9M | 3.09 | 571.4M | 351.7M |

The win comes from the memory traffic that is removed. IPC stays at ~3.1–3.4.

## Tier 2 (vector_rvv) with the Comba leaf

Tier 2 uses the same scalar leaf and an RVV combine at nodes with n > 29 (scalar
below). `gf2x_rvv_regleaf.c` is a wrapper. It defines the Comba leaves,
suppresses `clmul_leaf_specialized.h`, renames the four leaf calls, and
`#include`s the unmodified `src/mult/karatsuba_rvv/gf2x_clmul.c`. The Tier 2
combine is unchanged (no refined combine).
- **T2W** = wrapper with REGLEAF=0. It matches shipped T2 exactly in Spike instret
  and on K3.
- **T2L** = Comba leaf, inlined.
- **T2Lni** = Comba leaf, out of line.
- **T2Lx** = Comba leaf, out of line, sched1 off in the leaf only.

Second session, same protocol: 5 rounds, load 3.1–4.1. Tier 1 configs were
re-run for comparison and reproduce the first session within 0.6%. Data:
`data/k3/summary-t2.md` (raw CSVs archived, see Data).

| vect_mul cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| T2 (shipped) | 56,578 | 166,536 | 349,311 |
| T2Lx | **48,298 (−14.6%)** | **145,819 (−12.4%)** | 293,089 (−16.1%) |
| T2Lni | 49,802 (−12.0%) | 150,619 (−9.6%) | **282,865 (−19.0%)** |
| T2L | 49,479 (−12.5%) | 150,816 (−9.4%) | 287,211 (−17.8%) |
| T1LRni (Tier 1, Comba + refined) | 45,270 | 139,510 | 297,749 |
| TC3LR16x (Tier 1, + Toom-3) | 42,776 | 126,644 | 293,832 |

| KEM cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| T2 (shipped) | 918,481 | 2,165,226 | 4,157,356 |
| T2Lx | **870,711 (−5.2%)** | **2,045,449 (−5.5%)** | 3,809,783 (−8.4%) |
| T2Lni | 882,153 (−4.0%) | 2,059,245 (−4.9%) | **3,748,489 (−9.8%)** |

- **The Comba leaf helps Tier 2 less than Tier 1:** −12…−19% vs −32…−45%
  polymul. Tier 2's leaf share is smaller because its upper-level combine is
  already vectorized.
- **After the change, Tier 1 (scalar only) is faster than Tier 2 at
  HQC-128/192.** T1LRni 45.3k vs T2Lx 48.3k; TC3LR16x 42.8k.
  - The Tier 1 build also has the refined combine. The Tier 2 RVV combine
    (overlap-save copy + two xor3 passes, `rvv_*_u64` helpers) does not, so on
    the X100 the scalar refined pass now beats it.
  - At HQC-256, Tier 2 still wins narrowly: T2Lni 282.9k vs 293.8k.
  - The refined combine for Tier 2 is in the next section.
- **Best Tier 2 setting differs by level.** `x` (sched1 off in the leaf) is best
  at L128/192 and `ni` at L256. The differences are 1–4%.
- **dudect polymul (dev, 100k) shows no leakage:**

  | Config | L128 t1 / t2 | L256 t1 / t2 |
  |---|---|---|
  | T2Lni | 1.63 / 1.84 | 0.12 / 1.00 |
  | T2L | 0.75 / 0.76 | 0.42 / 0.20 |

- **Correctness:** Spike KAT 100/100 for T2W/T2L/T2Lni at all levels, and K3
  eqcheck OK for all four configs at all levels.

## Tier 2 with the Comba leaf + refined combine (2026-12-09)

**How it is built:**
- `gen_regleaf.py` also emits `tree_rvv_t16_gen.h`. This is the shipped Tier 2
  tree: the generator defaults reproduce `karatsuba_rvv_specialized_gen.h` byte
  for byte.
- The tree has hooks for the leaf (`LEAF_<n>`) and for both recombine paths:
  `KCOMB_S` at nodes n ≤ 29 (scalar loops in the shipped code) and `KCOMB_V`
  above (`rvv_copy_u64` + `rvv_xor3_u64`).
- `t2_tree_hooks.h` defines the recombines. The Tier 2 source includes it
  through its existing `RVV_ABLATION_HEADER` hook (`T2TREE=1`).
- New: `t2_comb_v_refined`, the one-pass formula in RVV (LMUL=m2, in place,
  6 loads + 2 stores per element). It needs no overlap save, because a chunk
  has vl ≤ n0.

| Tag | Leaf | Recombine n ≤ 29 | Recombine n > 29 |
|---|---|---|---|
| T2HW | shipped | shipped scalar | shipped RVV |
| T2LRs | Comba | refined scalar | shipped RVV |
| T2LRv | Comba | refined scalar | **refined RVV** |
| T2LRa | Comba | refined scalar | refined scalar |

`_ni` = leaf out of line; `_x` = leaf out of line, sched1 off in the leaf.

**Baseline check.** T2HW is the hooked tree with everything shipped. It equals
T2 within 1% (L128 57.1k [55.8–58.4] vs 56.6k; L192/256 within 0.9%). The
hook path also enlarges the unused stack tmp buffer, from 4n to 16n words,
because the Tier 2 source sizes it on `RVV_ABLATION_HEADER`.

**Session.** Third session, same protocol (5 rounds), load 3.2–6.5. The Tier 1
and T2L* configs reproduce earlier sessions within 0.6%. Data:
`data/k3/summary-t2r.md` (raw CSVs archived, see Data).

| vect_mul cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| T2 (shipped) | 56,552 | 167,236 | 349,815 |
| T2Lx / T2Lni (Comba leaf only) | 48,294 / 49,988 | 145,656 / 150,600 | 293,055 / 283,049 |
| T2LRs_x / T2LRs_ni | 47,484 / 49,309 | 143,342 / 148,751 | 288,445 / 277,828 |
| T2LRa_x / T2LRa_ni | 44,873 / 46,308 | 135,890 / 140,890 | 280,439 / 269,739 |
| **T2LRv_x** / T2LRv_ni | **44,321** / 46,187 | **133,487** / 137,897 | 277,833 / **266,815** |
| T1LRni (Tier 1, no Toom) | 45,278 | 138,901 | 297,126 |
| TC3LR16x (Tier 1 + Toom-3) | **43,039** | **126,516** | 293,626 |

| KEM cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| T2 (shipped) | 918,437 | 2,164,929 | 4,156,347 |
| T2Lx / T2Lni (leaf only) | 870,091 | 2,044,705 | 3,752,412 |
| **T2LRv_x** / T2LRv_ni | **854,968 (−6.9%)** | **1,956,207 (−9.6%)** | 3,719,899 / **3,659,751 (−11.9%)** |

**Findings:**
- **Leaf + refined RVV combine vs shipped Tier 2:** polymul −21.6% / −20.2% /
  −23.7% (best leaf setting per level), KEM −6.9% / −9.6% / −11.9%. The refined
  RVV combine adds −8.2% / −8.4% / −5.7% on top of the Comba leaf alone.
- **The upper-level RVV combine is where the gain is.** Refining only the
  scalar n ≤ 29 nodes (T2LRs) gives just −1.7% / −1.6% / −1.9% over leaf-only.
- **Vector beats scalar at the upper levels, by 1–4%.** Doing the refined
  combine in scalar there too (T2LRa) is that much slower than refined RVV
  (T2LRv), so the vector unit still pays off for the upper levels once the
  combine is one pass.
- **Tier ranking after the change:**
  - Without Toom-3 on either tier, Tier 2 is ahead again at every level:
    T2LRv_x 44.3k vs T1LRni 45.3k (L128); 133.5k vs 138.9k (L192); 266.8k vs
    297.1k (L256).
  - Tier 1 + Toom-3 (TC3LR16x) is still the fastest polymul at HQC-128/192.
    Toom-3 on Tier 2 is untested.
  - At HQC-256, Tier 2 (T2LRv_ni) is the fastest overall.
  - KEM: Tier 2 stays far ahead of Tier 1, because of its decoder.
- **Best leaf setting is unchanged:** `x` at L128/192, `ni` at L256.
- **dudect polymul (dev, 100k): no leakage.**

  | Config | L128 t1 / t2 | L256 t1 / t2 |
  |---|---|---|
  | T2LRv_x | 0.50 / 0.66 | −0.58 / −0.63 |
  | T2LRv_ni | −0.01 / −1.21 | −0.27 / −0.91 |

- **Correctness:**
  - K3 eqcheck OK for all 7 configs at all levels.
  - Spike KAT 100/100 for T2HW / T2LRs_ni / T2LRv_ni / T2LRa_ni at all levels.
  - T2HW Spike instret is 148,437 vs 148,479 shipped: the same algorithm, but
    the recombine is written as a function instead of generated loops.

## 2x2 ablation: leaf x combine (session abl22, 2026-12-09)

**Why.** The leaf-only (T1Lni) vs leaf + refined (T1LRni) comparison above was
confounded: T1Lni was a single probe round, and T1LRni also turns sched1 off for
the whole TU (`NOSCHED1=1`), which the tag table used to say was on. This session
measures the clean 2x2 {row-wise, Comba} x {shipped, refined}, all with sched1 on
and the leaves out of line, plus T1LRni to isolate sched1.

**Protocol.** Same as above (5 interleaved shuffled rounds, core 7, N_ITER=1000,
mul only), load 2.3-3.9. Built with `hw_build_fast.sh`; eqcheck 1000/1000 for every
tag and level. SHIPPED / T1R / T1LRni reproduce the first session within 0.5%, and
T1Lni matches its earlier single probe (50,963 vs 50,966). Data:
`data/k3/summary-abl22.md`.

| vect_mul cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| SHIPPED (row-wise, shipped combine) | 66,768 | 220,650 | 539,487 |
| T1R (row-wise, refined) | 63,770 | 201,809 | 514,675 |
| T1Lni (Comba, shipped combine) | 50,963 | 157,186 | 322,514 |
| T1LRsni (Comba, refined), sched1 on | 47,486 | 146,295 | 298,629 |
| T1LRni (Comba, refined), sched1 off TU-wide | 45,367 | 139,374 | 297,037 |

Incremental speedups, leaf first (the paper's order):

| Step | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| + Comba leaf (SHIPPED -> T1Lni) | 1.310x | 1.404x | 1.673x |
| + refined combine (T1Lni -> T1LRsni) | 1.073x | 1.074x | 1.080x |
| + sched1 off TU-wide (T1LRsni -> T1LRni) | 1.047x | 1.050x | 1.005x |
| total (SHIPPED -> T1LRni) | 1.472x | 1.583x | 1.816x |

Other order: refined combine first is 1.047x / 1.093x / 1.048x, and then the Comba leaf is
1.343x / 1.380x / 1.723x.

**Findings:**
- **The two changes are close to independent.** Refined combine saves 2,998 /
  18,841 / 24,812 cycles on the row-wise leaf and 3,477 / 10,891 / 23,885 on
  the Comba leaf. At L128/L256 that is additive within 1% of shipped. At L192
  it is sub-additive: the combine saves 8k fewer cycles on top of the Comba leaf.
- **The earlier "super-additive" reading at L128 was the sched1 confound.** The
  refined combine on the Comba leaf adds 1.07-1.08x at every level, not ~1.11x.
- **Turning sched1 off TU-wide is a third, separate effect.** It gives 1.05x at L128/192 and
  nothing at L256. Instret drops too (146.0k vs 156.2k at L128, about 42 instructions per
  leaf call), which is consistent with the spills that sched1 creates in the Comba leaf.
  T1LRx (sched1 off only in the leaves) is 46,673 at L128, so only part of the effect is
  in the leaf. The pragma also covers the nodes and the combine.
- **Paper implication:** the 1.47x / 1.59x / 1.81x quoted for "the two changes"
  includes the sched1 setting. Either report T1LRsni (1.41x / 1.51x / 1.81x) for
  the two algorithmic changes, or name the compiler setting as a third step.

## Correctness and constant time

- **Bit-exact on K3 (GCC 15.2):** `eqcheck.c` (1000 inputs incl. all-ones and
  sparse) passes for every config at all 3 levels.
- **Spike KAT 100/100 (clang):** passes for every config at all 3 levels (39 of
  39 runs, `data/spike_kat_instret.txt`).
- **dudect polymul, K3, dev mode (N=100k), `data/k3/dudect/`:** no leakage.

  | Config | L128 t1 / t2 | L256 t1 / t2 |
  |---|---|---|
  | T1LRni | 1.63 / 1.00 | 0.55 / 1.44 |
  | TC3LR16x | 0.68 / 1.70 | −0.54 / −0.47 |

  The leaf has no data-dependent branches or addresses. All control flow
  depends on public sizes only.

## Caveats / not done

- **Spike instret here is clang.** clang ignores the GCC `optimize` attribute and
  spills the Comba leaf heavily (250 ld/sd for n=9 without the barrier), so
  Spike shows only −19% instret for T1LRni at L128. The K3 GCC instret is −29%.
  A thesis claim about instret should name the compiler.
- **The column barrier relies on compiler behaviour.** It is an empty asm on
  register operands, not an ISA feature. A hand-written asm leaf would remove
  the remaining ~30 spills per n=9 leaf and make the result
  compiler-independent. Expected gain is small, a few %.
- **Not yet measured:** dudect publish mode (10M) and the X60 (BPI-F3, in-order).
  The X60 favoured compact loops for I-cache reasons, and the Comba leaves are
  fully unrolled: n=9 is ~1.7 KB of code.
- **Tier 2:** Comba leaf and refined combine done (see the Tier 2 sections).
- **Promotion to `src/` would require:**
  - porting the generator hooks into `scripts/gen/gen_karatsuba_specialized.py`;
  - a CMake/Makefile.hw variant;
  - X60 numbers;
  - deciding between T1LRni (simpler) and TC3LR16x (+3–9%, adds the Toom layer).

## Promotion of T1R to `src/` (2026-12-09)

The refined combine alone (T1R: row-wise leaf, refined one-pass combine, no pragma)
is now the shipped `scalar_zb`. The generator (`_scalar_helper_recomposition_directwrite`)
emits `scalar_combine_refined`, which is copied from `combine_refined` here, and the
ablation file uses the same helper, so `scalar_zb_ACB` is T1R as well. The Comba leaf
(T1LRni) is still pending.

- **Tag meaning from this date:** `T1` (defaults) reproduces the *pre-promotion*
  shipped code (saved-copy combine). `SHIPPED` is T1R's algorithm. The eqcheck
  "vs shipped" in `build_spec.sh`/`k3_build.sh` therefore compares against T1R, and
  the "/ SHIPPED" column (then "/ shipped T1") of `scripts/experiments/summarize_k3.py` is now relative to T1R. New tag `AC`
  = `src/` ablation `scalar_zb_AC` (reference, no eqcheck, covered by KAT).
- **Bit-exact:** eqcheck 1000/1000 for T1 and T1R vs the new `src/` at every level
  (GCC 15.2). `hw_build_fast.sh` reports SHIPPED and T1R as the *same binary* at all
  levels (mul and kem).
- **Spike/clang:** KAT pass for scalar_zb and all ablations (A, AC, ACB, ABC_nosplit)
  at all levels. vect_mul instret 169,464 / 524,087 / 1,179,889, equal to T1R
  (ACB 169,461 / 524,081 / 1,179,893).
- **K3 session promo** (`data/k3/summary-promo.md`, load 4.1-4.4): SHIPPED 63,717 /
  200,589 / 514,217, within 0.6% of abl22's T1R. T1 → SHIPPED 1.054 / 1.094 / 1.047x.
  **AC → SHIPPED (paper Tier 1 step 3) 1.363 / 1.361 / 1.270x cycles**, 1.296 /
  1.290 / 1.193x instret.
- **dudect polymul (dev, 100k), K3:** no leakage. L128 t1/t2 0.17 / 0.42, L256
  0.31 / 0.57 (`data/k3/dudect/dudect_T1R_{128,256}.txt`).
- **Now stale vs `src/`, not refreshed on purpose:** the refresh waits for the Comba
  promotion, which changes the same numbers again. This covers the Spike 182,726
  scalar_zb instret in thesis ch08 (4×),
  `figures/ch8-results/microbench-{bar-chart,polymul-table}.tex`,
  `figures/ch9-discussion/code-size-dual-axis.tex` and the deck
  (`sections/06-scalar.tex`), the thesis ch06 prose on the overlap save (~l.300-315),
  and the `scalar_zb`/`scalar_zb_ACB` `*_latest.csv` files (sim, hw, k3 ablation).
  The gem5 O3 4-wide AC → ACB re-run for the paper (TODO in
  `docs/paper/sections/4-implementation.tex`) is also still open.

## Promotion of T1LRni to `src/` (2026-12-09)

`scalar_zb` is now T1LRni: Comba leaves out of line, refined combine, and GCC's pre-RA
scheduler off for the whole TU (GCC-guarded pragma at the top of `gf2x_clmul.c`). Tier 2
(`vector_rvv`) is not part of this promotion. It keeps the row-wise leaves of
`clmul_leaf_specialized.h`, which also stay for `scalar_zb_ACB`. T2LRv is a separate later step (done 2026-12-11, see "Promotion of T2LRv to `src/`").

- **Code:**
  - `scripts/gen/gen_karatsuba_specialized.py --mode zbc` now also writes
    `src/mult/karatsuba_zbc/clmul_leaf_comba_gen.h`. `emit_comba_leaf` is ported unchanged
    from `gen_regleaf.py`; the n=8/9/14/15 leaves are token-identical to `regleaf_leaves_gen.h`
    apart from macro names and the fixed `noinline`.
  - The tree header's `LEAF_CALL_N*` dispatch has a new `HQC_COMBA_LEAF` branch. The tree code
    itself is unchanged.
  - The rvv, zvbc and memset headers regenerate byte-identically.
  - The pre-change source is in `experiments/dropped/snapshots/karatsuba_zbc_pre_comba/`.
- **Ablation:**
  - New variant `scalar_zb_ACBL` (`-DABLATION_REGLEAF=1`, pragma only under that flag). Paper
    Tier 1 step 4 = ACB → ACBL. ACB is unchanged (row-wise leaf, no pragma).
  - `run_ablation.sh` now runs ref → A → AC → ACB → scalar_zb.
- **Tag meaning from this date:**
  - `SHIPPED` is T1LRni. The eqcheck "vs shipped" in `build_spec.sh`/`k3_build.sh` therefore
    compares against T1LRni, and `summarize_k3.py`'s "/ SHIPPED" column is relative to it.
  - `T1R` reproduces the previous shipped code.
  - New tags `ACB` / `ACBL` build the `src/` ablation (reference, no eqcheck).
- **Bit-exact (GCC 15.2, K3):** eqcheck 1000/1000 for T1, T1R and T1LRni against the new
  `src/` at every level. `hw_build_fast.sh` lists SHIPPED and T1LRni as the *same binary* at all
  levels (mul and kem). So the dudect results of T1LRni (Correctness section) cover the shipped
  code, and no new dudect run was needed.
- **Spike** (CMake `build/spike`, GCC toolchain):
  - KAT pass for all 36 targets, including `scalar_zb` and `scalar_zb_ACBL` at all levels.
  - vect_mul instret: scalar_zb 147,540 / 455,710 / 1,014,312 (identical to T1LRni in
    `data/spike_kat_instret.txt`); ACBL 147,537 / 455,704 / 1,014,319; ACB unchanged at
    169,461 / 524,081 / 1,179,893.
- **K3 session promo-comba** (`data/k3/summary-promo-comba.md`, 5 rounds, load 2.2-2.5).
  SHIPPED 45,334 / 139,614 / 296,856 cycles, within 0.2% of abl22's T1LRni.

  | Paper Tier 1 step (cycles; instret) | HQC-128 | HQC-192 | HQC-256 |
  |---|---|---|---|
  | 3: AC → ACB | 1.366x; 1.296x | 1.354x; 1.290x | 1.268x; 1.193x |
  | 4: ACB → ACBL | 1.407x; 1.328x | 1.445x; 1.343x | 1.731x; 1.527x |
  | 4 on the champion binaries: T1R → SHIPPED | 1.408x | 1.440x | 1.733x |
  | KEM, T1R → SHIPPED | 1.056x | 1.133x | 1.243x |

- **perf stat** (`data/k3/perf_stat_promo_comba.md`; core 3, 3 runs, median, multiplexed;
  direction only). From T1R to SHIPPED:
  - L1D loads fall 1.82x / 1.82x / 2.74x, and stores 2.40x / 2.37x / 2.71x.
  - Instructions fall 1.28x / 1.31x / 1.52x.
  - IPC rises from 2.9-3.0 to 3.10 / 3.08 / 3.35.
  - This replaces the old row-wise/saved-copy → T1LRni ratios that the paper quotes
    ("1.9-3.0x").
- **Still stale, refreshed in a follow-up commit:**
  - the `scalar_zb`/ACB/ACBL `*_latest.csv` files (sim, k3, ablation);
  - the Spike 182,726 instret in thesis ch08 (4×) and the figures and deck listed in the T1R
    section;
  - the ch06 leaf prose;
  - the paper TODOs in §4 (cite these numbers, gem5 O3 4-wide steps 3/4).

## Why the Comba leaf is fully unrolled (2026-12-10)

`clmul_leaf_comba_gen.h` is 2,036 lines because every leaf is fully unrolled. That is needed:
the leaf is fast because the a/b words stay in named registers, and that only works with
compile-time indices. Two loop versions were compiled and compared with the shipped leaves.

**Setup.** GCC 15.2, `-O3 -march=rv64gc_zbc_zbb_zbs -mabi=lp64d -fno-tree-vectorize`, sched1 off
(the shipped TU setting). Each leaf is a noinline function, and the table gives static
instruction counts from `objdump`. The unrolled leaves have no branches, so static = dynamic per
call. No K3 timing; the counts alone settle the question.

- **Shipped:** the generated leaves (row blocks + column barrier).
- **Rolled loop:** product-scanning loops kept rolled (`#pragma GCC unroll 1`). It reloads
  `a[i]` and `b[k-i]` for every partial product: the inner loop is 7 instructions
  (2 ld, clmul/clmulh, xor, index update, branch) per product.
- **GCC-unrolled loop:** the same loops with `#pragma GCC unroll 64`, so GCC unrolls them, but
  without the column barrier and the row blocks.

| Leaf | Shipped: insns, ld / sd | GCC-unrolled loop: insns, ld / sd | Rolled loop: insns |
|---|---|---|---|
| n=8 | 322, 28 / 28 | 324, 39 / 39 | > 7·128 = 896 |
| n=9 | 401, 39 / 39 | 431, 60 / 60 | > 7·162 = 1,134 |
| n=14 | 981, 96 / 89 | 1,338, 322 / 239 | > 7·392 = 2,744 |
| n=15 | 1,103, 98 / 84 | 1,548, 391 / 279 | > 7·450 = 3,150 |

The rolled-loop column is a lower bound: 7 instructions for each of the 2n² clmul/clmulh
products. It leaves out the per-column loop overhead.

**Findings:**
- **Rolled:** at least 2.8x the shipped leaf's instructions at n=9. That is also more than the old
  row-wise leaf (607 instructions at n=9, see Hypothesis). Keeping operands in memory throws away
  the gain.
- **GCC-unrolled:** matches the shipped leaf at n=8. At n=9 it already spills (60 vs 39 ld), and at
  n=14/15 the loads go up 3.4–4x. The column barrier and the row blocks are what keep large leaves
  in registers, so the generator is still needed.
- **Writing the chains:** they must stay `lo ^= ...` statements on named variables. A compact
  layout tried in the same session (one `t0 ^ t1 ^ ...` expression per column) gives the same
  GIMPLE apart from anonymous temporaries. GCC's TER folds those into their use at expansion,
  which reorders the products, and n=9 then has 80 ld / 71 sd instead of 39 / 39. The layout was
  dropped; the shipped header is unchanged.

## Promotion of T2LRv to `src/` (2026-12-11)

`vector_rvv` (Tier 2) is now T2LRv: Tier 1's algorithm, with the vector unit doing the linear loops of
the upper nodes. It has the same Comba leaves (with the column barrier) and the same refined one-pass
combine as `scalar_zb`, and RVV prep and combine at nodes n > 29.

**Code:**
- `scripts/gen/gen_karatsuba_specialized.py --mode rvv`:
  - The leaves call `clmul_leaf_comba_n*`.
  - Nodes n ≤ 29 emit `scalar_combine_refined`, and nodes above emit `rvv_combine_refined`. The prep
    is unchanged (scalar below 29, `rvv_xor_u64` above).
  - `zbc`, the zbc memset header and `zvbc` (including the build-time per-VLEN headers) regenerate
    byte-identically. `rvv_D` (ablation `vector_rvv_D`) follows the rvv tree, so it is now Tier 1's
    algorithm, all-scalar, in the RVV TU.
- `src/mult/karatsuba_rvv/gf2x_clmul.c`:
  - Includes `../karatsuba_zbc/clmul_leaf_comba_gen.h` and the new shared
    `../karatsuba_zbc/karatsuba_combine_refined.h`.
  - `rvv_combine_refined` is `t2_comb_v_refined` from `t2_tree_hooks.h` (m2, in place).
  - `rvv_copy_u64`, `rvv_xor3_u64` and the row-wise leaf include are gone.
- The Comba header's leaves now carry `COMBA_LEAF_ATTR_SMALL` (n ≤ 9) / `COMBA_LEAF_ATTR_LARGE`
  (n ≥ 10). Both default to `noinline`, so Tier 1 is unchanged: GCC 15.2 (cross and K3 native)
  emits an identical polymul object at all levels, for `scalar_zb` and `scalar_zb_ACBL`.
- The pre-change Tier 2 is in `experiments/dropped/snapshots/karatsuba_rvv_pre_comba/`.
  `gf2x_rvv_regleaf.c` now builds its T2* tags from that snapshot, so they keep their meaning, and the
  new tag `T2PRE` is the old shipped Tier 2 (GCC: same code as `HEAD`'s file).

**sched1 setting** (`HQC_RVV_LEAF_SCHED`). Sessions promo-t2 and promo-t2s3, 5 rounds, load
2.2–4.7; tables in `data/k3/summary-promo-t2.md`. Same binary: S1 = S0 at L256, and S3 = S2 at L128/192.

| vect_mul cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| T2PRE (old `vector_rvv`) | 57,855 | 170,300 | 354,579 |
| S0: sched1 on | 45,844 | 137,776 | 267,318 / 266,996 |
| S1: off in the n ≤ 9 leaves (= LEAF_MIX) | 43,975 | 132,297 | (= S0) |
| S2: off TU-wide (as Tier 1) | **43,327** | **130,105** | 275,352 / 275,452 |
| **S3: off TU-wide, on for the n ≥ 10 leaves** | (= S2) | (= S2) | **264,495** |
| T2LRv_x / T2LRv_ni (wrapper, continuity) | 43,870 / 45,917 | 132,475 / 137,711 | 277,563 / 267,193 |
| Tier 1 (`scalar_zb`) | 45,679 | 139,830 | 294,052 |

At L256 the two values are from session promo-t2 / promo-t2s3, and S3 only ran in promo-t2s3.

- **S3 is the fastest at every level and is the default.**
  - At L128/192 it is 1.5% / 1.7% faster than S1. Turning sched1 off for the tree and the RVV code
    helps too, not only the n ≤ 9 leaves.
  - At L256 it is 0.9% faster than S0 (non-overlapping ranges) and 4.0% faster than S2. sched1 helps
    the n = 14/15 leaves: S2 brings them down from 1,316 / 1,490 to 981 / 1,103 instructions, but
    they run slower.
- The wrapper tags reproduce their earlier sessions: T2LRv_x 43.9k vs 44.3k, T2LRv_ni 267.2k vs 266.8k.

**Shipped (S3) vs the old Tier 2:**

| | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| vect_mul cycles | −25.1% (1.34x) | −23.6% (1.31x) | −25.4% (1.34x) |
| KEM cycles (rvv decoder) | 870,616 (−9.3%) | 1,957,529 (−11.2%) | 3,600,429 (−12.7%) |
| vect_mul vs Tier 1 | 0.949x (Tier 2 5.1% faster) | 0.930x | 0.899x |
| K3 GCC vect_mul instret | 123,688 (−18%) | 371,816 (−18%) | 823,801 (−21%) |

The HQC-256 rows compare S3 (session promo-t2s3) with T2PRE (session promo-t2). S0 is 0.1% apart
between the two sessions. Tier 2 is ahead of Tier 1 at every level again.

**Correctness and constant time:**
- **Bit-exact:** K3 eqcheck 1000/1000 vs `src/` `scalar_zb` for every T2* tag at every level.
  `hw_build_fast.sh` lists `T2` (`src/` as-is) and `T2S3` as the same binary at every level (mul
  and kem), so the timings and the dudect runs cover the shipped code.
- **Spike** (CMake, clang):
  - ctest 33/33. `run_kat.sh --variant vector_rvv` 100/100 at all levels.
  - `run_ct_trace.sh --variant vector_rvv --level all` 12/12.
  - `check_zvkt.py --scalar` ok.
  - Spike vect_mul instret 123,927 / 372,696 / 1,116,826 vs T2PRE 149,127 / 449,802 / 1,039,817.
    clang ignores the GCC attributes and spills the Comba leaves (see Caveats), so L256 rises in
    Spike instret while it falls 21% in K3 GCC instret.
- **dudect** (dev, 100k, core 7), `data/k3/dudect/dudect_T2*_*.txt`:
  - polymul passes at L128 / 192 / 256: t1/t2 −0.29/−0.60, 0.19/1.22, −1.37/−0.07.
  - KEM with a fixed sk (`-DDUDECT_KEM_FIXED_SK=1`, `kemfsk`) passes at L128 / 192 / 256:
    0.24/−1.44, 3.78/3.28 (repeat 0.66/−0.24), 0.36/−1.16.
  - The stock KEM harness flags L128 (t1 −7.7) and L256 (−8.7) after 5k samples. It flags T2PRE the
    same way (L128 t1 −7.2). This is the per-key sampler timing that EXP-rm-swar found, not this change.

**Now stale, not refreshed here** (same as for Tier 1):
- the `vector_rvv*` `*_latest.csv` files (sim, k3, ablation);
- the thesis ch06/ch08 Tier 2 numbers, figures and prose, and the deck;
- the paper's Tier 2 paragraph. It cites T2LRv_ni (46,187 / 137,897 / 266,815), which is now
  43,327 / 130,105 / 264,495, and it still has the gem5 O3 4-wide + Spike TODO;
- the `run_ablation.sh` Tier 2 step "scalar_zb → vector_rvv_V". It now measures the RVV prep and
  combine on top of Tier 1's algorithm.

## Data

Tracked: `data/k3/summary.md`, `summary-t2.md`, `summary-t2r.md` (tables from
`scripts/experiments/summarize_k3.py`), `data/k3/dudect/*.txt`, `data/spike_kat_instret.txt`, `data/k3/summary-abl22.md` (2x2 ablation),
`data/k3/summary-promo.md` (T1R promotion check), `data/k3/summary-promo-comba.md` and
`data/k3/perf_stat_promo_comba.md` (T1LRni promotion check), `data/k3/summary-promo-t2.md` (T2LRv
promotion and Tier 2 sched1 setting).

Not tracked: the raw per-round timing CSVs of the three sessions (`data/k3/raw/`,
`raw-t2/`, `raw-t2r/`, 960 files). They are archived outside the repo, with the full
`data/` tree as of 2026-12-09 (976 files), in
`~/Thesis/archive/zbc-regleaf-raw-2026-12-09.tar.gz`. To regenerate a summary, extract
it (`tar xzf <archive> -C experiments`) and run
`python3 scripts/experiments/summarize_k3.py experiments/EXP-zbc-regleaf/data/k3/raw-<session>`.


The 75 raw CSVs of the 2x2 ablation session (`raw-abl22/`) are archived with the
`data/` tree as of that session in
`~/Thesis/archive/zbc-regleaf-raw-abl22-2026-12-09.tar.gz`. Regenerate with
`tar xzf <archive> -C experiments` and
`python3 scripts/experiments/summarize_k3.py experiments/EXP-zbc-regleaf/data/k3/raw-abl22`.

The 45 raw CSVs of the promotion session (`raw-promo/`, tracked summary
`data/k3/summary-promo.md`, dudect logs `data/k3/dudect/dudect_T1R_*.txt`) are archived
with the `data/` tree as of that session (66 files) in
`~/Thesis/archive/zbc-regleaf-raw-promo-2026-12-09.tar.gz`. Regenerate with
`tar xzf <archive> -C experiments` and
`python3 scripts/experiments/summarize_k3.py experiments/EXP-zbc-regleaf/data/k3/raw-promo`.

The 150 raw CSVs of the Comba promotion session (`raw-promo-comba/`, tracked summary
`data/k3/summary-promo-comba.md`) and its 18 perf-stat outputs (`raw-promo-comba-perf/`, tracked
table `data/k3/perf_stat_promo_comba.md`) are archived with the `data/` tree as of that session
(191 files) in `~/Thesis/archive/zbc-regleaf-raw-promo-comba-2026-12-09.tar.gz`. Regenerate with
`tar xzf <archive> -C experiments` and
`python3 scripts/experiments/summarize_k3.py experiments/EXP-zbc-regleaf/data/k3/raw-promo-comba --base T1R`.

The 231 raw files of the T2LRv promotion sessions (`raw-promo-t2/`, 200 CSVs + `campaign.log`;
`raw-promo-t2s3/`, 30 CSVs; tracked summary `data/k3/summary-promo-t2.md`, dudect logs
`data/k3/dudect/dudect_T2*_*.txt`) are archived with the `data/` tree as of that session (266 files) in
`~/Thesis/archive/zbc-regleaf-raw-promo-t2-2026-12-11.tar.gz`. Regenerate with
`tar xzf <archive> -C experiments` and
`python3 scripts/experiments/summarize_k3.py experiments/EXP-zbc-regleaf/data/k3/raw-promo-t2 --base T2PRE`
(and `raw-promo-t2s3 --base T2S0`).

## Reproduce

```bash
python3 experiments/EXP-zbc-regleaf/gen_regleaf.py all                 # headers
WORK=/tmp/x ./experiments/EXP-zbc-regleaf/run_sim.sh T1LRni            # Spike KAT + instret
# cloudv (repo copy at ~/hqc-tier1-opt):
./experiments/EXP-zbc-regleaf/k3_build.sh "SHIPPED T1LRni TC3LR16x T2"
./experiments/EXP-zbc-regleaf/k3_run.sh 5 "SHIPPED T1LRni TC3LR16x T2" "mul kem" data-opt
python3 scripts/experiments/summarize_k3.py data-opt
```
