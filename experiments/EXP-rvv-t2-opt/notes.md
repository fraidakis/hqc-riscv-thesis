# EXP-rvv-t2-opt: Tier 2 (vector_rvv) polymul past the best Tier 1

**Verdict: Tier 2 polymul is closed (2026-12-11).** The shipped `vector_rvv` stays
T2LRv (EXP-zbc-regleaf, `HQC_RVV_LEAF_SCHED=3`), at 43.3k / 130.1k / 264.5k K3
`vect_mul` cycles vs Tier 1's 45.7k / 139.8k / 294.1k.

- **Why it stops here.** The Comba leaves are 64–75% of the cycles. Without Zvbc
  they stay scalar, and RVV can only take the XOR prep/combine.
- **Non-algorithmic levers are exhausted.** The pipelining and RVV reduce from
  FIN give ±0.8% on the shipped build ("Promotion check" below). The LMUL,
  threshold and prep-fusion sweeps are within ±1–2%. Karatsuba inside the leaf
  is slower (`experiments/dropped/EXP-comba-karaleaf`). Vector work hides at
  most ~50–100 cycles under a scalar leaf.
- **The one remaining gain was declined.** FIN's RVV Toom-3 layer gives about
  −10% `vect_mul` at HQC-128/192. It was not taken for the thesis.

FIN stays in this directory, bit-exact and reproducible (see Reproduce).

Date: 2026-12-09. Platform: SpacemiT K3 X100 (cloudv), core 7, GCC 15.2,
Makefile.hw `-O3`, shared host (load 2.9–3.5). Builds on EXP-zbc-regleaf (Comba
leaf, refined combine) and EXP-toom3-bodrato (Toom-3 layer).

## Question

EXP-zbc-regleaf left Tier 2 behind Tier 1 at HQC-128/192: T2LRv_x 44.3k /
133.5k vs TC3LR16x (Tier 1 + Toom-3) 43.0k / 126.5k. Tier 2 is Tier 1 plus
RVV, so its best build should be at least as fast. Toom-3 had not been tried on
Tier 2. This experiment asks what else the vector unit can take over on the
X100.

## Result (final session, 5 interleaved rounds × N_ITER=1000, median [min–max])

| vect_mul cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| T2 (shipped `vector_rvv`) | 56,226 | 166,584 | 349,575 |
| T2LRv_x / T2LRv_ni (EXP-zbc-regleaf) | 44,115 / 46,012 | 133,311 / 137,806 | 277,667 / 267,059 |
| TC3LR16x (best Tier 1) | 42,802 | 126,683 | 293,796 |
| **FIN** (`-DT2BEST=1`) | **38,780** [38,746–38,887] | **116,215** [116,028–116,505] | **256,303** [255,972–256,769] |
| FIN vs shipped T2 | **−31.0%** | **−30.2%** | **−26.7%** |
| FIN vs T2LRv (best per level) | −12.1% | −12.8% | −4.0% |
| FIN vs TC3LR16x | 0.906× | 0.917× | 0.872× |

| KEM cycles (keypair+encaps+decaps, rvv decoder) | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| T2 (shipped) | 918,166 | 2,165,629 | 4,159,446 |
| T2LRv_x / T2LRv_ni | 855,897 / 859,737 | 1,955,027 / 2,025,679 | 3,723,332 / 3,659,601 |
| **FIN** | **814,635 (−11.3%)** | **1,856,072 (−14.3%)** | **3,615,037 (−13.1%)** |
| TC3LR16x (Tier 1 track, ref decoder) | 1,159,758 | 2,675,907 | 5,375,635 |

**FIN** (one switch, `T2BEST=1` in `gf2x_rvv_t2opt.c`):
- **HQC-128/192:** one Toom-3 (Bodrato) level, in RVV with fused passes (`TC3=4`),
  on Karatsuba T=16 subtrees ending in 11/12-word Comba leaves.
- **HQC-256:** no Toom. Karatsuba T=16 (14/15-word leaves), with the refined
  RVV combine and the RVV ta/tb prep at every node (`T2HYB=0`).
- **All levels:**
  - software-pipelined RVV loops (`T2VPIPE`);
  - RVV reduce (`T2RED`);
  - out-of-line Comba leaves with GCC sched1 off only for n ≤ 9 (`LEAF_MIX`).

FIN compiles to objects byte-identical to the per-level winners Y16prm
(128/192) and U0prm_h0 (256).

**Tier 2 is now ahead of every Tier 1 build at every level.** Across all
sessions, the gain over T2LRv comes from:

| Step | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| Toom-3 on Tier 2 (RVV passes, V16ni vs T2LRv) | −8% | −8% | lose (+5%) |
| Branch-free, fused Toom passes (TC3=3 → 4) | −1…−2% | −1…−2% | — |
| Software-pipelined RVV loops | −2…−3% | −2…−3% | −3% |
| All-vector bottom combine (L256 only, needs the pipelining) | — | — | −1% |
| Per-size sched1 for leaves + RVV reduce | −0.5…−1% | −0.5…−1% | −0.5% |

## What was tried (all bit-exact; summaries in `data/k3/`, see Data)

Tags are defined in `cfg.sh`. Suffixes:
- `x` = leaves out of line, sched1 off;
- `ni` = leaves out of line;
- `m` = `LEAF_MIX`;
- `p` = `T2VPIPE`;
- `r` = `T2RED`.

### Session 1: cheap sweeps and Toom-3 (`summary-s1.md`)

| vect_mul | L128 | L192 | L256 |
|---|---|---|---|
| U0x (= T2LRv_x, standalone TU) | 44,129 | 131,930 | 277,914 |
| U0ni (= T2LRv_ni) | 45,818 | 137,539 | 267,784 |
| Urx (RVV reduce) | 43,859 | 131,302 | 276,457 |
| Uc1x / Uc4x (combine LMUL m1 / m4; m2 default) | 45,008 / 44,424 | 134,564 / 133,427 | 284,035 / 277,398 |
| Up2x (prep LMUL m2) / Upfx (fused ta+tb loop) | 43,928 / 44,898 | 131,530 / 133,992 | 279,881 / 280,649 |
| Uh0x / Uh20x / Uh36x / Uh71x (scalar ≤ N) | 46,468 / 44,066 / 44,281 / 44,523 | 139,536 / 131,887 / 133,129 / 135,159 | 276,234 / 276,222 / 277,465 / 281,288 |
| Uax / Uani (accumulating zmid leaf, ACCMID) | 45,566 / 45,368 | 136,008 / 135,863 | 281,411 / 267,749 |
| S16x / S16ni (Toom-3, scalar passes) | 42,764 / 41,811 | 125,476 / 123,767 | 284,426 / 286,378 |
| V16x / **V16ni** (Toom-3, RVV passes) | 41,717 / **40,699** | 123,383 / 122,593 | 282,392 / 280,362 |
| V16m4x (RVV Toom passes m4) | 41,232 | **122,089** | 280,895 |
| V8x / V8ni (Toom-3, T=8) | 41,566 / 43,312 | 124,697 / 130,601 | 284,879 / 275,366 |
| TC3LR16x (Tier 1) | 42,810 | 126,363 | 293,907 |

- **Toom-3 makes Tier 2 faster than Tier 1 at HQC-128/192 right away.** The RVV
  passes beat the scalar Toom layer by 2–3%. Toom loses at HQC-256 (see below).
- **LMUL, prep fusion, hybrid threshold and ACCMID:** within ±1–2%, nothing
  consistent.

### Phase 0: where the cycles go (`t2probe.c`, `probe_summary.txt`)

`t2probe.c` times every leaf size and tree node inclusively, and
`t2probe_summarize.py` splits `vect_mul` into buckets:
- **leaves**;
- **bottom** (scalar prep/combine, N ≤ 29);
- **upper** (RVV prep/combine);
- **top** (reduce, and the Toom layer).

The bucket sums match the measured `vect_mul` within ~1%.

| Config | L | leaves | bottom | upper | top |
|---|---|---|---|---|---|
| U0x | 128 | 65% | 12% | 20% | 2% |
| U0ni | 256 | 75% | 8% | 16% | 1% |
| V16ni | 128 | 64% | 12% | 10% | 14% |
| V16ni | 256 | 63% | 11% | 17% | 9% |
| W16prm | 128 | 67% | 13% | 10% | 11% |
| U0prm | 256 | 74% | 11% | 15% | 0.3% |

**Comba leaf cost** (cycles/call, L128 build; `raw-probe2/` in the archive, see Data):

| n | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 |
|---|---|---|---|---|---|---|---|---|---|
| ni (sched1 on) | 106 | 127 | 153 | 184 | 201 | 246 | 256 | 286 | 333 |
| x (sched1 off) | 99 | 120 | 190 | 313 | 228 | 278 | 270 | 295 | 342 |
| cycles per clmul pair (ni) | 1.66 | 1.57 | 1.53 | 1.52 | 1.40 | 1.46 | 1.31 | 1.27 | 1.30 |

- **The leaf is instruction-bound.** IPC is 3.1–3.7, about 4.8 instructions
  per 64×64 product, against a scalar clmul throughput of 2.8/cycle.
- **Sizes 12–16 are the most efficient.**
- **Turning sched1 off helps only n ≤ 9** and hurts badly at 10/11. This gave
  `LEAF_MIX`.
- **The row-block size (MAX_PINNED 17/21/24/26 vs the default 19) never
  helps.** Regenerate the variant headers with:

  ```bash
  MAX_PINNED=<n> python3 -c "import sys; sys.path[:0]=['experiments/EXP-zbc-regleaf','scripts/gen']; import gen_regleaf as g; open('experiments/EXP-rvv-t2-opt/leaves_mp<n>.h','w').write(g.gen_leaves())"
  ```

**Why Toom-3 loses at HQC-256.**
- It changes the leaves from 14/15 (1.3 cycles/pair) to 9/10 (1.55
  cycles/pair).
- It cuts clmul pairs by 24%, but leaf cycles by only ~10%.
- Its layer cost grows with the working set: 18.8k in context vs 12.7k in
  isolation (`P3_nomul*`).

### X100 vector behaviour found on the way (`ovl_probe.c`, `alias_probe.c`)

- **4K aliasing is severe.** An RVV XOR job (4 sources, 1 destination) whose
  streams are 4K-aliased with its own recent stores runs 3–5× slower:
  - stride 8 KB: 64 words in 913–932 cycles;
  - stride 8 KB + 576 B: 187–208 cycles.

  The K3 paper's uop-granularity hazard predictor in the LSU (EXP-t3t2-attrib
  §2.2) is a plausible mechanism. That is an inference.
- **The Karatsuba tree is not affected.** Sweeping tmp vs r over every 64 B
  offset mod 4K changes `kmul_277` / `kmul_901` by < 0.3% (`alias_128.csv`,
  `alias_256.csv`).
- **Software pipelining (`T2VPIPE`) does help.** Loading the next chunk before
  storing the current one, in every RVV loop, gives −2…−3% at all levels.
  This is consistent with store→load hazards between consecutive in-place
  chunks, even without exact aliasing.
- **Vector XOR work hardly overlaps with the scalar Comba leaf that follows
  it.** Job + leaf costs about job + leaf minus ≤ 50–100 cycles. The amount
  varies between runs, and nothing is hidden for jobs ≤ 32 words in the first
  run.
- **So the planned Phase 3b was not built.** That phase would defer and
  interleave the RVV combines under the leaves with a static scheduler. Its
  ceiling on this core is ~50–100 cycles per leaf call, and it would need
  ~16 KB of extra stack for per-node zmid buffers.

### Session 2: branch-free Toom, pipelining, mixed leaves (`summary-s2.md`)

| vect_mul | L128 | L192 | L256 |
|---|---|---|---|
| W16ni (TC3=3: branch-free fused) | 40,100 | 120,306 | 276,633 |
| W16pni (+ T2VPIPE) | 39,849 | 118,592 | 269,891 |
| **W16prm** (+ RVV reduce + LEAF_MIX) | **39,141** | **117,773** | 264,589 |
| U0pni / U0px (no Toom + T2VPIPE) | 45,035 / 43,180 | 135,149 / 129,695 | 259,888 / 269,781 |
| **U0prni** / U0prm | 44,685 / 42,990 | 134,252 / 129,105 | **258,730** / 258,747 |

`TC3=3`:
- replaces the scalar division loops, which kept their boundary tests as
  per-word branches (22 instructions/word), with zero padding and two vector
  passes;
- leaves only a bare scalar prefix-XOR per division.

### Session 3: minimum-traffic Toom, all-vector bottom (`summary-s3.md`)

| vect_mul | L128 | L192 | L256 |
|---|---|---|---|
| W16prm (TC3=3) | 39,284 | 117,625 | 265,848 |
| **Y16prm** (TC3=4) | **38,712** | 116,292 | 260,978 |
| Y16prm_acc (+ ACCMID) | 39,293 | **115,944** | 267,311 |
| Y16prm_h0 (all-vector bottom) / Y16prm_m1 | 39,368 / 39,449 | 117,509 / 117,698 | 264,845 / 263,489 |
| Y8prm (T=8) | 39,814 | 119,377 | 270,692 |
| U0prm | 42,894 | 129,102 | 258,531 |
| **U0prm_h0** (all-vector bottom) | 44,435 | 134,100 | **256,248** |
| U0prm_acc / U0prm_c1 / U0prm_c4 | 42,256 / 43,190 / 43,579 | 130,033 / 130,048 / 131,161 | 263,179 / 260,623 / 261,778 |

`TC3=4` (in `tc3_bodrato_rvv.h`):
- one vector pass builds both division inputs, without storing the
  pre-division W3/W1;
- one scalar loop runs both prefix-XOR chains;
- W1 = P1+P0 is recomputed in the recomposition, with the segment order
  changed so that P0's high half is still intact when it is read;
- dead eval buffers are reused.

At L192, Y16prm_acc and Y16prm are within 0.3%. FIN takes Y16prm, so that
L128 and L192 use the same build.

### Mechanism (perf stat, whole mul bench, user mode, core 3; `perf_stat_final.txt`)

The bench holds its own perf counters, so these counts are multiplexed and
scaled (~40% coverage). Use them for direction only.

| Config | L | cycles | instructions | IPC | L1D loads | L1D stores |
|---|---|---|---|---|---|---|
| T2LRv_x | 128 | 145.9M | 383.1M | 2.63 | 82.6M | 47.7M |
| FIN | 128 | 131.2M | 348.4M (−9%) | 2.65 | 63.7M (−23%) | 38.2M (−20%) |
| T2LRv_x | 192 | 390.7M | 1089.1M | 2.79 | 240.6M | 144.4M |
| FIN | 192 | 348.9M | 984.0M (−10%) | 2.82 | 215.5M (−10%) | 128.3M (−11%) |
| T2LRv_ni | 256 | 829.0M | 2510.6M | 3.03 | 406.6M | 260.3M |
| FIN | 256 | 804.5M | 2377.5M (−5%) | 2.96 | 386.5M (−5%) | 253.7M (−3%) |

The gain is less work and less memory traffic, not more overlap: IPC is
unchanged. K3 `rdinstret` for vect_mul: 112,230 / 340,858 / 773,735, vs
123,687 / 371,818 / 823,802 for T2LRv.

## Correctness and constant time

- **eqcheck on K3** (GCC 15.2, 1000 inputs incl. all-ones/sparse, vs shipped
  `scalar_zb`): OK for every timed config at all 3 levels (45 configs × 3
  levels).
- **Spike KAT 100/100** (clang, `run_sim.sh`) at all levels for U0x, Uax, Urx,
  S16x, V16x, V8x, Y16prm, U0prm_h0 and FIN.
  - Spike instret is clang codegen. clang ignores the per-function
    `optimize` attribute and spills the Comba leaves, so FIN shows 147,201 /
    452,560 / 1,066,858 there. That says nothing about K3 cycles (see the
    EXP-zbc-regleaf caveat).
- **dudect polymul, dev mode (100k), K3, FIN** (`data/k3/dudect/`): no leakage.

  | L | t1 | t2 |
  |---|---|---|
  | 128 | 0.295 | −0.101 |
  | 192 | −1.291 | −0.598 |
  | 256 | −1.082 | −0.689 |

  All control flow and addresses depend only on the public sizes. The Toom
  padding and the segment bounds are compile-time constants.

## Caveats / not done

- **dudect publish mode (10M) not run.**
- **The column barrier and LEAF_MIX rely on GCC behaviour.** That is the empty
  asm and the per-function `optimize("no-schedule-insns")` attribute. A
  hand-written asm leaf would make the result compiler-independent.
  Instruction counts say the Comba leaves are already within ~10% of the
  Comba minimum (n=9: 398 vs ~360), so asm would mainly buy robustness, not
  speed.
- **Remaining headroom (closed 2026-12-11):** the leaf is 64–75% of cycles and
  instruction-bound, so the next step would be algorithmic. Karatsuba inside
  the leaf was measured slower (EXP-comba-karaleaf). A cheaper Toom layer at
  HQC-256 was not tried.
- **FIN was not promoted.** Promoting it would have needed the tree hooks moved
  into `scripts/gen/gen_karatsuba_specialized.py`, a CMake / Makefile.hw
  variant, and a per-level split (Toom at 128/192 only) in the thesis
  narrative. Toom-3 was declined for the thesis.

## Promotion check of T2VPIPE + T2RED (2026-12-11, not promoted)

After T2LRv was promoted (`vector_rvv`, `HQC_RVV_LEAF_SCHED=3`), the remaining
non-algorithmic FIN steps were ported onto the shipped file, behind a switch
`HQC_RVV_VPIPE` (`promo/karatsuba_rvv/gf2x_clmul.c`):
- the software-pipelined RVV combine (`T2VPIPE`);
- the RVV reduction (`T2RED`);
- optionally hybrid threshold 27, which puts only the HQC-256 nodes 28/29 on RVV
  (that is `T2HYB=0` at HQC-256; nodes ≤ 29 are 17/18 at HQC-128/192).

Before timing it passed:
- eqcheck 1000/1000 on the K3 at all levels;
- Spike KAT for every `vector_rvv*` target;
- the constant-time trace and Zvkt/Zkt check at all levels.

K3, 5 interleaved rounds, load 3.3–4.6 (`data/k3/summary-promo.md`):

| vect_mul cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| OLD (shipped) | 43,294 | 130,106 | 264,497 |
| VPIPE | 42,996 (−0.7%) | 130,852 (**+0.6%**) | 262,462 (−0.8%) |
| VPIPE + threshold 27 | (= VPIPE) | (= VPIPE) | 262,767 (−0.7%) |
| KEM, VPIPE(+27) vs OLD | 0.0% | −0.15% | −0.6% |

The −2…−3% of sessions 2–3 does not carry over to the shipped build. Part of it
was probably session-to-session drift (pipelined and plain builds were never
timed in the same session). The other difference: the shipped TU runs without
GCC's pre-RA scheduler, and the experiment TU did not. Threshold 27 adds nothing
to vect_mul at HQC-256. **Not promoted.** `src/` is unchanged.

To rebuild and re-time on cloudv:
`scripts/bench/hw_build_fast.sh experiments/EXP-rvv-t2-opt/build_spec_promo.sh "OLD VPIPE"`,
then `experiments/EXP-rvv-t2-opt/k3_run_promo.sh 5`.

The other Tier 2 candidate that keeps the algorithm, a Karatsuba step inside the
Comba leaf, was measured slower at every tree leaf size
(`experiments/dropped/EXP-comba-karaleaf/`). Any further Tier 2 gain needs an
algorithmic change (Toom-3, as in FIN).

## Data

Tracked in `data/k3/`: `summary-{s1,s2,s3,final}.md` (tables from
`scripts/experiments/summarize_k3.py`), `probe_summary.txt`, `ovl_probe.txt`,
`perf_stat_final.txt` and the dudect logs (`dudect/`).

Not tracked: the raw per-round timing CSVs of sessions `s1`, `s2`, `s3` and `final`
(`raw-s1/` … `raw-final/`, 1,080 files) and the per-node probe CSVs (`raw-probe/`,
`raw-probe2/`, `raw-probe3/`, 60 files; `probe_summary.txt` summarizes them). They are
archived outside the repo, with the full `data/` tree as of 2026-12-09 (1,150 files;
`dudect/` was then called `raw-dudect/`), in
`~/Thesis/archive/rvv-t2-opt-raw-2026-12-09.tar.gz`. To regenerate a summary, extract
it (`tar xzf <archive> -C experiments`) and run
`python3 scripts/experiments/summarize_k3.py experiments/EXP-rvv-t2-opt/data/k3/raw-<session>`.

Promotion check: `data/k3/summary-promo.md` is tracked. Its 70 raw CSVs
(`raw-promo/`) are in `~/Thesis/archive/rvv-t2-opt-promo-raw-2026-12-11.tar.gz`
(same extract-and-summarize commands, `--base OLD`). The tags in those files are
the ones used at build time: `VP29` = VPIPE and `VP` = VPIPE + threshold 27.

## Files

| File | Role |
|---|---|
| `gf2x_rvv_t2opt.c` | standalone Tier 2 polymul TU; every step is a `-D` switch (header comment), and `T2BEST=1` selects the winner |
| `tc3_bodrato_rvv.h` | RVV Toom-3 layer: TC3=2 (RVV passes), 3 (branch-free fused), 4 (minimum traffic); probe-only `TC3_NOMUL`/`TC3_SKIP` |
| `gen_t2opt.py` | trees with size-aware hooks (`LEAF_<n>`, `KPREP`, `KCOMB`, `KZPASS`) + accumulating Comba leaves; `t2tree_*_gen.h`, `t2opt_acc_leaves_gen.h` |
| `t2opt_leaves_mix_gen.h` | EXP-zbc-regleaf Comba leaves with per-size attributes (LEAF_MIX) |
| `cfg.sh` | TAG → flags |
| `k3_build.sh` / `k3_run.sh` / `k3_probe.sh` / `k3_dudect.sh` | cloudv build+eqcheck / interleaved timing / per-node probe / dudect |
| `build_spec.sh`, `k3_build_fast.sh` | spec for `scripts/bench/hw_build_fast.sh` (parallel, cached, byte-identical to `make -B`) and a drop-in wrapper for `k3_build.sh` |
| `t2probe.c`, `t2probe_summarize.py` | per-node cycle attribution |
| `ovl_probe.c`, `alias_probe.c` | X100 vector/scalar overlap and 4K-aliasing micro-benchmarks |
| `run_sim.sh` | Spike KAT + instret on a scratch copy of the tree |

## Reproduce

```bash
python3 experiments/EXP-rvv-t2-opt/gen_t2opt.py                      # trees + acc leaves
WORK=/tmp/x ./experiments/EXP-rvv-t2-opt/run_sim.sh FIN               # Spike KAT, all levels
# cloudv (repo copy at ~/hqc-tier1-opt; reference tags T2, T2LRv_*, TC3LR16x from EXP-zbc-regleaf/k3_build.sh):
./experiments/EXP-rvv-t2-opt/k3_build.sh "FIN"
./experiments/EXP-rvv-t2-opt/k3_run.sh 5 "T2 T2LRv_x T2LRv_ni TC3LR16x FIN" "mul kem" data-t2opt-final
python3 scripts/experiments/summarize_k3.py data-t2opt-final
./experiments/EXP-rvv-t2-opt/k3_probe.sh "FIN"                        # per-node split
./experiments/EXP-rvv-t2-opt/k3_dudect.sh FIN "128 192 256"
```
