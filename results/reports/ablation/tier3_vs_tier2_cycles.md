# Tier 3 (`vector_zvk`) vs Tier 2 (`vector_rvv`): why fewer instructions take more cycles, and a Tier 3 that is faster

Date: 2026-12-07. Tooling, raw data and reproduction steps: `experiments/EXP-t3t2-attrib/`
(`notes.md`). Prototypes: `experiments/EXP-zvbc-dual-unit/` (P1) and
`experiments/EXP-zvbc-fused-node/` (P2). No tracked source, generated header, thesis file or
`*_latest.csv` was changed.

**Main cause.** On the SpacemiT X100:
- A `vclmul` occupies the vector unit for 2 cycles per vector register at any vl. That gives
  2 clmul/cycle, below the ≈2.8/cycle of scalar `clmul`.
- The Tier 3 leaf also serializes on a vector load/xor/store RMW chain through memory (~14
  cycles per link).
- That chain also stops the following scalar combine code from overlapping.

So the 2.1× fewer polymul instructions turn into 2.0–2.3× more polymul cycles, and polymul
is more than 100% of the KEM gap.

**Best measured Tier 3 / Tier 2 (KEM cycles, HQC-128 / 192 / 256):**

| Platform | Best Tier 3 | KEM / T2 |
|---|---|---|
| K3 (X100) | **P2ns1** (fused dual-unit node + Zvbc decoder) | **0.914 / 0.909 / 0.907** |
| gem5 O3-4w | T3C (mode C leaf) | 0.904 / 0.843 / 0.750 |
| gem5 O3-4w | P2ns1 | 0.898 / 0.846 / 0.870 |

---

## Setup

| | K3 | gem5 | Spike |
|---|---|---|---|
| Core | SpacemiT X100, VLEN 256 (cloudv, shared host, load 3.1–3.6) | O3 4-wide, SE, 1.5 GHz, VLEN 256 (`hqc_se.py --core o3_4w`) | `zvl256b` |
| Compiler | GCC 15.2 | riscv64-linux-gnu-gcc 16.1 | clang 21 (CMake `vector_zvk` flags) |
| Build | `Makefile.hw` overrides, `make -B`, explicit `DECODE` | static, `-O3 -fno-tree-vectorize`, no Zvbb (objdump-checked) | `run_bench.sh --platform sim` |
| Counting | `rdcycle`/`rdinstret` (mmap'd perf event), core 7 | per-region `m5 dumpstats` | instret |
| Sampling | final session: 3 interleaved rounds × N_ITER=100, median | deterministic | deterministic |

Configurations (identical names on all platforms):

| Tag | Polymul | Decoder | Flags |
|---|---|---|---|
| `T2` | Tier 2 (`karatsuba_rvv`) | rvv | as shipped (`-fno-tree-vectorize`) |
| `T3` | Tier 3 (`karatsuba_zvbc`) | zvbc | as shipped: auto-vec **on**, `_zvbb` |
| `T3par` | Tier 3 | zvbc | Tier 2 flags (auto-vec off, no `_zvbb`) |
| `T3C` | Tier 3 + EXP-zvbc-leaf-regacc mode C leaf | zvbc | Tier 2 flags |
| `T2av` | Tier 2 | rvv | auto-vec on (parity the other way) |
| `Hdec` | Tier 2 | **zvbc** | Tier 2 flags, `-march …_zvbc` |
| `T2ns`, `Hdecns` | Tier 2, polymul TU with GCC sched1 off | rvv / zvbc | parity controls for P2ns1 |
| `P1` | EXP-zvbc-dual-unit | zvbc | Tier 2 flags |
| `P2`, `P2ns1` | EXP-zvbc-fused-node, sched1 on / off | zvbc | Tier 2 flags |

Baseline drift against the numbers in the task:
- **K3, same session:** T2 KEM 916,808 (task: 933,627, −1.8%); T3 KEM 1,327,305 (+0.2%);
  polymul 56,744 / 127,838 (+1.0% / +0.3%).
- **K3 decode bench:** 144,976 (rvv) / 134,135 (zvbc). The task's 149,421 / 135,095 came
  from a decode bench built without `-fno-tree-vectorize`. Here the decode flags match the
  KEM flags.
- **gem5 KEM:** T2 676,510, T3par 687,669 (task: 682,230 / 688,388).
- **Spike:** polymul instret matches the task exactly. KEM instret from the current tree
  is ~2.5% higher than the tracked `*_latest.csv`, so all Spike comparisons below use
  same-tree baselines.

---

## 1. Gap breakdown

### 1.1 K3 (X100): KEM cycles per component (`kem_split`, sum over keypair+encaps+decaps)

`kem_split` wraps each component's entry point (`-Wl,--wrap`) and charges exclusive time,
so Keccak inside sampling counts as Keccak. Polymul is called 6 times per KEM (keypair 1,
encaps 2, decaps 3).

| L | Config | polymul | decode (RM+RS+FFT) | Keccak | sampling | encode+other | **total (split)** | bench_kem total | residual |
|---|---|---|---|---|---|---|---|---|---|
| 128 | T2 | 333,922 | 145,549 | 243,514 | 146,654 | 43,653 | **914,722** | 916,808 | −0.2% |
| 128 | T3 | 767,626 | 134,541 | 249,823 | 147,464 | 34,843 | **1,335,987** | 1,327,305 | +0.7% |
| 128 | T3par | 693,114 | 133,105 | 243,479 | 146,640 | 42,438 | **1,259,546** | 1,257,186 | +0.2% |
| 192 | T2 | 1,007,417 | 201,565 | 466,523 | 400,474 | 79,025 | **2,158,724** | 2,160,542 | −0.1% |
| 192 | T3 | 2,339,159 | 183,279 | 465,384 | 401,468 | 63,443 | **3,457,526** | 3,462,658 | −0.1% |
| 192 | T3par | 2,110,045 | 180,876 | 466,816 | 400,495 | 79,418 | **3,242,070** | 3,261,365 | −0.6% |
| 256 | T2 | 2,134,168 | 369,933 | 723,985 | 803,099 | 144,755 | **4,173,573** | 4,183,549 | −0.2% |
| 256 | T3 | 3,554,599 | 333,202 | 717,794 | 803,958 | 116,255 | **5,526,147** | 5,586,710 | −1.1% |
| 256 | T3par | 3,347,795 | 330,065 | 723,587 | 803,368 | 146,093 | **5,353,701** | 5,356,967 | −0.1% |

The residual is ≤1.1%. It comes from wrapper overhead (a calibrated empty boundary pair is
subtracted) and run-to-run noise. Rounds agree within ±0.5%.

**Gap T3 − T2 (cycles) and its components:**

| L | KEM gap | polymul | decode | Keccak | sampling | encode+other | polymul share |
|---|---|---|---|---|---|---|---|
| 128 | +421,265 | +433,704 | −11,008 | +6,309 | +810 | −8,810 | **103%** |
| 192 | +1,298,802 | +1,331,742 | −18,286 | −1,139 | +994 | −15,582 | **103%** |
| 256 | +1,352,574 | +1,420,431 | −36,731 | −6,191 | +859 | −28,500 | **105%** |

- **The Zvbc decoder already wins on the X100.** RS −5.3 to −25k and FFT −7 to −13k per
  KEM; `Hdec` isolates it below.
- **The "other" column moves with the shipped flags.** In T3, auto-vec shifts work between
  "other" and Keccak/sampling (instret changes there too). T3par has no such shift.
- **Instret (K3 `rdinstret`, GCC):** T3par polymul retires 426,558 vs 899,274 (0.47×) at
  L128, 1,264,380 vs 2,708,682 at L192, and 1,957,608 vs 6,281,250 (0.31×) at L256. Its
  polymul IPC is 0.56–0.58 vs 2.2–2.8 (perf stat).

### 1.2 gem5 O3-4w: KEM cycles per component (split runs; plain = uninstrumented)

| L | Config | polymul | decode | Keccak | sampling | encode+other | total (split) | **plain total** | plain / T2 |
|---|---|---|---|---|---|---|---|---|---|
| 128 | T2 | 280,491 | 76,112 | 235,616 | 54,885 | 35,018 | 682,122 | **676,510** | 1.000 |
| 128 | T3par | 301,966 | 62,044 | 235,378 | 55,026 | 35,844 | 690,258 | **687,669** | 1.016 |
| 128 | T3C | 230,504 | 61,937 | 235,213 | 55,552 | 35,576 | 618,782 | **611,856** | 0.904 |
| 192 | T2 | 894,761 | 97,097 | 468,723 | 136,113 | 62,711 | 1,659,405 | **1,691,423** | 1.000 |
| 192 | T3par | 922,943 | 79,065 | 467,847 | 136,001 | 62,965 | 1,668,821 | **1,666,529** | 0.985 |
| 192 | T3C | 681,894 | 80,305 | 468,568 | 135,957 | 64,067 | 1,430,791 | **1,426,416** | 0.843 |
| 256 | T2 | 1,997,014 | 203,945 | 725,003 | 264,443 | 115,773 | 3,306,178 | **3,278,625** | 1.000 |
| 256 | T3par | 1,557,625 | 173,170 | 724,797 | 264,935 | 115,902 | 2,836,429 | **2,829,048** | 0.863 |
| 256 | T3C | 1,185,510 | 175,517 | 724,813 | 264,583 | 115,731 | 2,466,154 | **2,460,401** | 0.750 |

- **Shipped T3 isn't simulated.** gem5 does not implement Zvbb, so it compares T3par.
- **Split vs plain differ by −1.9 to +1.1%.** The `--wrap` calls change code layout and
  inlining; plain totals are the reference.
- **On gem5 the polymul gap is small or negative:** +21k / +28k / −439k cycles per KEM.

### 1.3 Spike instret (same tree)

| Config | polymul 128 / 192 / 256 | KEM 128 / 192 / 256 |
|---|---|---|
| T2 | 148,479 / 449,808 / 1,043,726 | 2,063,679 / 4,848,971 / 9,946,234 |
| T3 | 70,070 / 207,443 / 318,972 (0.47 / 0.46 / 0.31×) | 1,532,544 / 3,315,758 / 5,400,637 (0.74 / 0.68 / 0.54×) |
| T3C | 49,251 / 145,622 / 219,886 | 1,407,630 / 2,944,832 / 4,806,121 |
| P1 | 116,921 / 351,414 / 507,313 | 1,813,650 / 4,179,584 / 6,530,683 |
| P2 | 121,003 / 367,161 / 884,368 | 1,838,142 / 4,274,066 / 8,793,013 |

Per-component Spike traces (`run_profile.sh --trace`) were not run. The K3 `rdinstret`
split (§1.1) gives the per-component instruction counts for the GCC builds that were timed.

---

## 2. Root causes (K3), ranked by cycles lost

### 2.1 X100 micro-benchmarks

Sources: `data/k3/probe2_run1.csv`, `probe3_run{1,2}.csv`. Cycles per instruction,
throughput, independent ops:

| Op | m1 | m2 | m4 | m8 | Note |
|---|---|---|---|---|---|
| `vclmul.vx` | 2 | 4 | 8 | 16 | same at every vl (e.g. m4 vl=9 = vl=16); latency = occupancy |
| `vxor.vv` | 1 | 2 | 4 | 8 | |
| `vle64.v` | 1 | 2 | 6 | 12 | |
| `vse64.v` | 2 | 4 | 8 | 16 | |
| `vslideup.vi` / `vslidedown.vi` | | 4 / 5 | 8 / – | | partly conflicts with vclmul and vxor (6+6 mix: 42 vs 24+24) |
| `vsetvli` (same/new vtype, LMUL change) | ≈0 | | | | |

- **Throughput of the two multipliers:**

  | Unit | Rate | 64×64 products per cycle |
  |---|---|---|
  | Zvbc `vclmul` | 2 clmul/cycle | 1 (it needs lo+hi) |
  | scalar `clmul` | 0.354–0.375 cycles/op, i.e. 2.7–2.8/cycle | 1.4 |

  Even with full lanes, **Zvbc delivers less raw carry-less-multiply throughput than
  scalar Zbc on this core.**
- **The two units do overlap in an ALU-only loop:** 2 vclmul.m2 + 16 scalar clmul take 16
  cycles, the same as the vector part alone (v4 + s32 = v4).
- **Separate vector pipes:** vclmul, vxor, vle and vse overlap each other (6+6 mixes cost
  the larger of the two).
- **Vector RMW link (`vle; vxor; vse` on an overlapping address):** 14.1 (m1), 14.5 (m2),
  16.5–17.0 (m4) cycles.
- **Vector block, then scalar block (one iteration):**

  | Block | Cycles alone | Followed by 192 scalar clmul/xor (64.7 alone) | Overlap |
  |---|---|---|---|
  | 16 dependent vclmul.m4 | 128 | 144 | 48 cycles |
  | 8-link vector RMW chain | 136 | 183 | 17 cycles |

  The same RMW chain followed by scalar RMW code (instead of clmul/xor) takes 197 cycles,
  an overlap of only 4. Adding a second scalar block after the vclmul chain still hides only
  49 cycles, so the overlap is window-limited at ~150 scalar instructions.
- **Crossing between domains is not a cost by itself:** 2 `vse` → 18 `ld` takes 24.7 cycles
  vs 23.0 for 18 `sd` → 18 `ld`.

### 2.2 Leaf model

The X100 vector leaf costs about the sum of vclmul occupancy and the RMW chain:

    leaf ≈ 8 · (2n)  [2n vclmul/vclmulh at m4]  +  14 · (#RMW links)

The original Tier 3 leaf has 2n RMWs; mode C has n+1.

| Leaf | n | model | measured (`node_probe`) | error |
|---|---|---|---|---|
| T3par | 8 | 128 + 224 = 352 | 350 | +0.6% |
| T3par | 9 | 144 + 252 = 396 | 396 | 0% |
| T3par | 14 | 224 + 392 = 616 | 607 | +1.5% |
| T3par | 15 | 240 + 420 = 660 | 642 | +2.8% |
| T3C | 8 | 128 + 126 = 254 | 252 | +0.8% |
| T3C | 9 | 144 + 140 = 284 | 284 | 0% |
| T3C | 14 | 224 + 210 = 434 | 440 | −1.4% |
| T3C | 15 | 240 + 224 = 464 | 500 | −7.2% |
| T2 scalar leaf | 9 | | 201 (607 instr, IPC 3.0) | |
| T2 scalar leaf | 15 | | 514 | |

The two terms add up rather than overlap: the vclmuls queued behind a stalled RMW link do
not proceed. Public documentation does not say why. What it does say (checked 2026-12-08):

- **Vector issue.** The K3 paper ([SpacemiT, preview 2026-01-29][k3paper], §3.1.4) describes
  a decoupled vector unit. After decode and scalar rename, vector instructions go into "a
  dedicated vector instruction buffer" and are issued from it: up to two memory and two
  compute instructions at a time, each as 128-bit micro-ops ("an instruction with LMUL=1 is
  issued as two 128-bit micro-ops"). The paper gives neither the issue order from that
  buffer nor its size.
- **Vector memory hazards.** Vector loads and stores are split into an address phase in the
  scalar LSU and a data phase in the vector unit (§3.1.4). The LSU has "a micro-operation
  (uop)-granularity hazard predictor" that "delays the execution of conflicting
  instructions" (§3.1.3). The paper does not mention store-to-load forwarding for vector
  accesses. The RMW link is a true read-after-write on partly overlapping addresses, so a
  load held until the older store completes is a plausible source of the ~14 cycles per
  link. This is an inference.
- **The vclmul term.** [rvv-bench][rvvbench] measures `vclmul[h].v[vx]` at 2 / 4 / 8 / 16
  cycles for e64 m1 / m2 / m4 / m8 and states that throughput is independent of vl. This
  matches probe2 A. `vxor.vv` is 1 / 2 / 4 / 8 there. With 128-bit micro-ops and two
  arithmetic pipes, this fits `vclmul` running on only one pipe (inference; the paper does
  not say which pipes implement clmul).

Two explanations fit the additive leaf, and the probes cannot tell them apart:
1. in-order issue from the vector instruction buffer;
2. a small buffer that fills with the stalled RMW micro-ops, so later vclmuls cannot enter.

No PMU event shows either one. Both give the same design rule: no memory chain in the vector
stream, and vector work interleaved with scalar work in small pieces (§4.1).

[k3paper]: https://forum.spacemit.com/uploads/short-url/60aJ8cYNmrFWqHn4ddwwSzMLjlY.pdf
[rvvbench]: https://camel-cdr.github.io/rvv-bench-results/spacemit_x100/index.html

### 2.3 Where the polymul cycles go, per call (`node_probe`)

Method: inclusive cycles per tree node.
- **Leaves** = Σ count × leaf time.
- **Bottom combine self** = Σ bottom nodes − leaves.
- **Upper** = vect_mul − Σ bottom nodes.

| L | Config | vect_mul | leaves | bottom combine self | upper levels + reduce |
|---|---|---|---|---|---|
| 128 | T2 | 55,631 | 47,572 | −5,345 (hidden) | 13,404 |
| 128 | T3par | 114,083 | 94,444 | +3,941 | 15,698 |
| 192 | T2 | 168,496 | 144,340 | −16,678 | 40,834 |
| 192 | T3par | 346,890 | 279,187 | +17,889 | 49,814 |
| 256 | T2 | 344,829 | 337,728 | −45,692 | 52,793 |
| 256 | T3par | 552,920 | 448,721 | +29,935 | 74,264 |

Leaf counts: L128 has 206×n9 + 37×n8; L192 has 664×n9 + 65×n8; L256 has 176×n15 + 553×n14.

**Ranking.** Per polymul call, T3par − T2. Multiply by 6 for the KEM.

| # | Cause | L128 | L192 | L256 | Evidence |
|---|---|---|---|---|---|
| 1 | **Vector RMW chain in the leaf** (2n overlapping vle/vxor/vse links, ~14 cycles each, serial) | 60.2k of the 94.4k leaf time | 182k of 279k | 291k of 449k | probe3 G; leaf model; mode C (n+1 links) cuts vect_mul 114.1k → 85.6k at L128, matching 243 leaves × 8 fewer links × 14 = 27k |
| 2 | **vclmul occupancy scales with LMUL, not vl** (n=9 uses 9 of 16 m4 lanes, still 8 cycles) | 34.4k of leaf time (T2's whole leaf time: 47.6k) | 104k | 166k | probe2 A; P1's n=8 leaf at m2 costs 167 vs 252 at m4 |
| | → leaves combined (1+2) vs T2 | **+46.9k (80% of gap)** | **+134.8k (76%)** | **+111.0k (53%)** | |
| 3 | **Bottom combine no longer overlaps.** Scalar combine after a vector leaf waits; in T2 it hides in the scalar leaf tail. | **+9.3k (16%)** | **+34.6k (19%)** | **+75.6k (36%)** | combine self +3.9k vs −5.3k; probe3 E (scalar after a vector memory chain overlaps 17 cycles) |
| 4 | Upper levels (same RVV helper code in both; likely vector-unit contention with leaf work) | +2.3k (4%) | +9.0k (5%) | +21.5k (10%) | `node_probe`; contention is an inference |
| 5 | Shipped T3 build flags (GCC auto-vec + `_zvbb`) | +13.8k per call (T3 127.8k vs T3par 114.1k); KEM +70k (1.448 vs 1.371 × T2) | KEM +201k | KEM +230k | T3 vs T3par; T2av is also slower (1.08 / 1.12 / 1.03 × T2) |

Suspects that cost (almost) nothing:
- **vsetvl/vtype changes:** free (probe2 D). The polymul binaries contain 241–270 vsetvli.
- **Vector↔scalar store→load crossings** at the leaf/combine boundary: no extra cost per se
  (probe2 B3). Their effect shows up only as the lost overlap in #3.
- **L1D misses:** ≤0.4% of L1D loads in every polymul binary (perf stat).
- **Branch mispredictions:** about the same for T2 and T3.

**T2's scalar clmul IPC.** The T2 n=9 leaf retires 607 instructions in 201 cycles (IPC 3.0).
Its 162 clmul/clmulh are only 0.8 clmul/cycle against a 2.8/cycle peak: the scalar leaf is
bound by instruction throughput (184 ld + 146 sd + 198 xor per kmul_18), not by the clmul
units. That idle multiplier capacity, plus a vector unit that can run beside it, is what P2
exploits.

### 2.4 Why T3 retires fewer instructions but takes more cycles

| Leaf (n=9) | Instructions | Cycles | IPC |
|---|---|---|---|
| T2 scalar | 607 | 201 | 3.0 |
| T3par vector | 180 | 396 | 0.45 |

- **The multiplies:** T3's 18 `vclmul[h].vx` replace 162 scalar `clmul[h]`, but each holds
  the vector unit for 8 cycles. That is 144 cycles of multiplier occupancy vs ≈58 for the
  scalar clmuls at 2.8/cycle.
- **The accumulation:** T3's 18 RMWs (54 instructions) replace ~160 scalar loads, stores and
  xors, but they form a serial ~14-cycle-per-link chain (~252 cycles). The scalar version
  has wide ILP.
- **Above the leaves:** the vector chain keeps the scalar combine from overlapping (+9 to
  +76k per call).

---

## 3. gem5 vs K3, and how to cite gem5

**gem5's model** (read from `/opt/gem5/src`):
- `vclmul[h].v[vx]` is `SimdMultOp`, mapped to the `SIMD_Unit` pool (×4), opLat 1,
  pipelined.
- Vector arithmetic and unit-stride loads/stores are split into per-register micro-ops
  (vl=9 → 3 µops at VLEN 256); µops with vl 0 are skipped, so cost scales with vl.
- `vsetvli` is not serializing.
- In the LSQ, a load fully covered by an older store forwards in 1 cycle. A partial overlap
  (the leaf's RMW pattern) is rescheduled until the store writes back
  (`lsq0.rescheduledLoads`).

**gem5 measurements (node probes):**

| Item | gem5 | K3 |
|---|---|---|
| T3par n=9 leaf | 183 cycles, IPC 0.92, ~22 rescheduled loads, 56 SimdMult µops | 396 |
| T3C n=9 leaf | 124 cycles, ~18 rescheduled loads | 284 |
| T2 n=9 scalar leaf | 195 cycles | 201 |
| vclmul work per 18-vclmul leaf | ≈14 SIMD-unit cycles | 144 |

So on gem5 the vector leaf is already faster than the scalar one. The T3par deficit at L128
comes only from the RMW stalls and the lost combine overlap: kmul_18 572 vs 3 × 183, against
530 vs 3 × 195 for T2.

**Same cause as on the K3?** Partly:

| Effect | gem5 | K3 |
|---|---|---|
| RMW store→load chain is costly; removing it helps | yes (mode C polymul −24%) | yes (−25%) |
| Combine overlap lost after vector leaves | yes | yes |
| Zvbc decoder win (RS+FFT, L128) | yes (−14k) | yes (−13k) |
| vclmul occupancy (cause #2, ~36–37% of T3 leaf time) | **absent** | dominant |
| Net T3par / T2 | 1.02 / 0.99 / 0.86 | 1.37 / 1.51 / 1.28 |
| T3C / T2 | 0.90 / 0.84 / 0.75 | 1.18 / 1.26 / 1.06 |
| Compiler scheduling (sched1 off for the T2 polymul) | +16% KEM | −7% polymul |

**Citation guidance:**
- Cite gem5 Tier 3 numbers only as **"an idealized Zvbc unit (vclmul fully pipelined, 4 SIMD
  units, cost proportional to vl)"**, i.e. an upper bound or what-if for a well-provisioned
  Zvbc implementation. Do not cite gem5's T3 ≈ T2 (or T3C < T2) as evidence about real
  Zvbc silicon; use the K3 for that.
- Qualitative results that both platforms agree on can be cited from either: the RMW chain
  matters, the Zvbc decoder gains 1–3%, and the fused dual-unit node beats T2 (gem5 0.90 /
  0.85 / 0.87, K3 0.91 / 0.91 / 0.91).
- Never carry compiler-flag or scheduling conclusions from gem5 to the X100, or the other way.

---

## 4. Improvements

### 4.1 Measured (KEM cycles / T2; K3 from one session, 3 rounds × N_ITER=100, core 7)

| Config | Change | K3 128 / 192 / 256 | gem5 128 / 192 / 256 | Spike KEM instret 128 | Effort |
|---|---|---|---|---|---|
| T3 | as shipped | 1.448 / 1.603 / 1.335 | (Zvbb n/a) | 1,532,544 | – |
| T3par | Tier 2 flags | 1.371 / 1.510 / 1.280 | 1.016 / 0.985 / 0.863 | – | flags only |
| T3C | + mode C leaf | 1.178 / 1.255 / 1.061 | **0.904 / 0.843 / 0.750** | 1,407,630 | done (EXP-zvbc-leaf-regacc) |
| Hdec | T2 polymul + Zvbc decoder | 0.987 / 0.990 / 0.991 | 0.981 / 0.972 / 0.992 | – | none (build config) |
| P1 | dual unit, leaf after leaf | 1.042 / 1.063 / 1.044 | 0.941 / 0.907 / 0.828 | 1,813,650 | small |
| P2 | fused node, GCC sched1 on | 1.000 / 1.026 / 1.296 | 0.903 / – / – | 1,838,142 | medium |
| **P2ns1** | **fused node, sched1 off for the polymul TU, + Zvbc decoder** | **0.914 / 0.909 / 0.907** | 0.898 / 0.846 / 0.870 | 1,838,142 (clang) | medium |
| *T2ns* | *control: T2 polymul with sched1 off* | 0.997 / 0.976 / 0.974 | 1.162 / 1.163 / 1.150 | – | |
| *Hdecns* | *control: T2ns + Zvbc decoder (same flags and decoder as P2ns1)* | 0.985 / 0.966 / 0.967 | 1.133 / 1.146 / 1.143 | – | |
| *T2av* | *control: T2 with auto-vec on* | 1.079 / 1.115 / 1.026 | – | – | |

- **K3 polymul cycles per call:**

  | Config | 128 | 192 | 256 |
  |---|---|---|---|
  | T2 | 56,744 | 167,076 | 351,893 |
  | T2ns | 52,608 | 157,971 | 336,938 |
  | P2ns1 | **45,538** | **138,381** | **286,104** |

  P2ns1 is 0.80 / 0.83 / 0.81 × T2 and 0.87 / 0.88 / 0.85 × T2ns. In the KEM it is
  0.928 / 0.941 / 0.938 × Hdecns, so the fused node wins even after the flag and decoder
  effects are removed.
- **Bottom nodes on the K3:**

  | Node | T2 | P2ns1 |
  |---|---|---|
  | kmul_17 | 505 | 378 |
  | kmul_18 | 535 | 394 |
  | kmul_28 | 1,174 | 893 |
  | kmul_29 | 1,250 | 979 |

- **Correctness:**
  - Diff test vs the vendor `vect_mul` on the K3: P1 and P2, including the exact P2ns1
    build, match on 2368 / 2742 / 3192 inputs.
  - Spike KAT 100/100 at all levels for P1 and P2.
- **Constant time:** no secret-dependent branches or addresses; slide amounts and LMUL
  depend on public n and VLEN. dudect polymul in quick mode (n=100k, no `nice -20`, no sudo)
  showed no leakage for P2ns1 at HQC-128 (t=0.76/1.07) and HQC-256 (t=−0.89/−1.00).
  dudect was not run for P1 or for P2ns1 at HQC-192, and publish mode (10M) was not run.

**Why P2 works when P1 does not.** On the X100 a vector leaf only overlaps with scalar
code if two things hold:
1. **No memory chain.** P2's vector leaf accumulates in registers with
   vslideup/vslidedown and stores once.
2. **Interleaving finer than the ~150-instruction window.** Vector row i is placed between
   scalar rows of the other two sub-products.

In `leaf_probe` (three n=9 leaves): fused 423 cycles; three scalar leaves 482; the same
leaves in sequence 523–527; and the register leaf alone 206 vs 170 for the scalar leaf.
A vector-only leaf therefore cannot win; only the combination does. GCC's sched1 undoes
the interleaving by hoisting the vector rows into two bursts (objdump), hence `P2ns1`.

### 4.2 Not prototyped / rejected with numbers

- **Pure register-accumulating vector leaf (vR8/vR9) everywhere:** 206 cycles vs 170 for
  the scalar leaf (n=9, `leaf_probe`). Slides cost 4–5 cycles at m2 and conflict with
  vclmul and vxor. Rejected.
- **Original load-only "column" leaf (shifted b, 4 vclmul per row):** doubles the vclmul
  element work. By the probe costs it is ≥128 cycles of vclmul occupancy for n=8, before
  loads. Not better than vR8 (169); not built.
- **P1 variants (zmid on the vector unit, forced m4):** K3 1.051 / 1.047 × T2 at L128.
  Rejected.
- **Rebalancing the fused node** (the vector unit is idle part of the time: vR9 ≈ 206 vs
  ≈ 344 for the two scalar leaves): could move some zmid rows to Zvbc. Untested; the upper
  bound is the remaining ~50 cycles per node (kmul_18 394 vs ≈344).
- **Threshold / hybrid-threshold sweeps for the zvbc tree (T=8/32, `--rvv-hybrid-threshold
  0`):** not run.
- **sched1 off as a Tier 2 optimization:** −7% polymul / −2.4 to −2.6% KEM on the K3 at
  L192/256, but +16% on gem5. It is tuned to one microarchitecture; listed only as a control.

### 4.3 Recommendation

On Zbc+Zvbc cores, Tier 3 should be **the fused dual-unit polymul (EXP-zvbc-fused-node,
built as P2ns1) plus the Zvbc decoder**:
- It is the only measured Tier 3 that beats Tier 2 on the K3 at every level (KEM −8.6%,
  −9.1%, −9.3%).
- It still beats a same-flags, same-decoder control by 6–7%.
- It beats T2 on gem5 too (−10 / −15 / −13%).

Before promoting it to `src/`:
1. Make the interleaving independent of the compiler. Either emit the fused node so the
   compiler cannot reorder it (e.g. inline asm, or a check of the generated objdump), or at
   least make the GCC pragma part of the variant's build. Clang ignores it, and Spike
   builds use clang.
2. Run dudect in publish mode at all levels.
3. Rerun the KAT ctest matrix inside the real CMake build.

The no-code fallback is `Hdec` (0.99× T2 on both platforms).

### 4.4 All tiers on the K3, speedup vs ref

Session `tiers` (2026-12-07; tables in `data/k3/tiers/analysis.md`): one session, 3 rounds × N_ITER=100, core 7, builds as
shipped by `Makefile.hw`.
- **ref:** `POLYMUL=scalar_ref DECODE=ref`
- **Tier 1:** `POLYMUL=scalar_zb DECODE=ref`, the decoder from the `lib_bench.sh` track map

Its T2/T3/P2ns1 totals match the final session within 0.5%.

**KEM cycles** (×ref = speedup over ref):

| Config | HQC-128 | ×ref | HQC-192 | ×ref | HQC-256 | ×ref |
|---|---|---|---|---|---|---|
| ref | 31,352,592 | 1.0 | 94,474,099 | 1.0 | 247,779,127 | 1.0 |
| Tier 1 | 1,278,461 | 24.5 | 3,245,929 | 29.1 | 6,864,124 | 36.1 |
| Tier 2 | 917,462 | 34.2 | 2,161,550 | 43.7 | 4,184,305 | 59.2 |
| Tier 3 shipped | 1,334,137 | 23.5 | 3,453,945 | 27.4 | 5,576,879 | 44.4 |
| **Tier 3 P2ns1** | **837,676** | **37.4** | **1,965,499** | **48.1** | **3,781,476** | **65.5** |

**`vect_mul` cycles per call** (mul bench):

| Config | HQC-128 | ×ref | HQC-192 | ×ref | HQC-256 | ×ref |
|---|---|---|---|---|---|---|
| ref | 5,709,438 | 1 | 17,914,439 | 1 | 42,004,305 | 1 |
| Tier 1 | 67,435 | 85 | 218,944 | 82 | 539,531 | 78 |
| Tier 2 | 56,265 | 101 | 167,389 | 107 | 352,629 | 119 |
| Tier 3 shipped | 128,334 | 44 | 390,399 | 46 | 591,699 | 71 |
| **Tier 3 P2ns1** | **45,508** | **125** | **138,076** | **130** | **286,582** | **147** |

- **Shipped Tier 3 is slower than Tier 1 on the X100 at HQC-128/192:** KEM 1.04 / 1.06 ×
  Tier 1. It is faster only at HQC-256 (0.81×).
- **P2ns1 vs Tier 1:** KEM 0.655 / 0.606 / 0.551 ×.
- **Ref's standalone polymul bench is slower than its in-KEM polymul:** 6 × 5.71M exceeds
  the 31.35M KEM. Instret agrees (6 × 18.24M + 2.8M non-polymul = KEM 112.2M), so the vendor
  polymul simply runs at a higher IPC inside the KEM (3.6 vs 3.2). Use the KEM speedups for
  ref.
- **No component split for ref and Tier 1:** the `--wrap` instrumentation did not attach in
  the scalar-only builds (everything lands in "other"), so only bench totals are given.

---

## 5. Not done / open questions

- **No X100 PMU events beyond the generic ones.** The X60 raw codes read 0 on the X100. Two
  things are inferred from the probes and the leaf model, not from counters or documentation:
  the ~150-instruction window, and vector work stalling behind a pending RMW link.
  - **Confirmed by public sources:** the decoupled vector unit, its 128-bit micro-ops, and the
    LSU hazard predictor (K3 paper), plus the vl-independent `vclmul` throughput (rvv-bench).
  - **Not documented anywhere:** the vector issue order and the size of the vector instruction
    buffer (§2.2).
- **In-situ Keccak is 1–4% slower next to P1/P2/P2ns1** (e.g. +26k at L256). This is likely
  I-cache pressure from the larger unrolled polymul (Spike code size 14–30 KB vs 10–15 KB);
  not verified.
- **Spike per-component traces** (`run_profile.sh --trace`) were not run; the K3 `rdinstret`
  split is used instead.
- **A gem5 bug hung the first T2ns L256 plain/split runs** after their last measured region.
  - **Cause:** gem5 v26.0.0.0 keeps the `vle*ff` fault-only-first state (`faultIdx`,
    `trimVl`) in mutable StaticInst members that are never reset. After one element-0 fault
    on that load (for example a squashed wrong-path load on O3), every later execution
    loads nothing and sets vl = 0, so glibc's `__strlen_vector` in the final `printf` spun
    (Exec trace, 2026-12-08). This is upstream issue
    [gem5#3847](https://github.com/gem5/gem5/issues/3847), still open; fix PR #3403 was
    closed unmerged.
  - **Scope:** in our binaries, `vle*ff` occurs only in glibc's `str*`/`memchr` vector
    variants, which HQC code never calls in a measured region, so no measured number is
    affected.
  - **Fix:** `gem5_build.sh` now links `gem5_scalar_str.c` (scalar versions of those
    functions) and rejects any binary that still links a vector variant. `gem5_run.sh`
    caps each run with `GEM5_TIMEOUT`.
  - **Result:** the rerun exits normally with `ss OK`. KEM 3,771,741 cycles (1.150 × T2);
    polymul 412,562 per call. The salvaged hung run gave 3,778,023, within 0.17%.
- **The shipped T3 (Zvbb) cannot run on gem5.** No clang build of P2 was measured on the K3.
- **Measurement environment:** the K3 sessions ran on a shared host (load 3.1–3.6, CPU
  governor `userspace`). Cycle counts are unaffected by frequency, and rounds agree within
  ±0.5%.

## Files

New, all under `experiments/` plus this report:
- `experiments/EXP-t3t2-attrib/`: tools, `notes.md`, `data/` (summaries; the raw per-round
  K3 CSVs are archived outside the repo, see `notes.md` § Data)
- `experiments/EXP-zvbc-dual-unit/`: `gen_dual.py`, `gf2x_dual.c`, `karatsuba_dual*_gen.h`,
  `notes.md`
- `experiments/EXP-zvbc-fused-node/`: `gen_fused.py`, `gf2x_fused.c`,
  `karatsuba_fused_gen.h`, `t2_nosched.c`, `run_diff.sh`, `notes.md`
- `experiments/manifest.yaml`: three entries appended (`validate_manifest.py` OK)
- `results/reports/ablation/tier3_vs_tier2_cycles.md`
