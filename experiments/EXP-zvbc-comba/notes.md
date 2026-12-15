# EXP-zvbc-comba: the Tier 1/2 upgrades in Tier 3

## Why

Tier 3 (`vector_zvk`) already gets every non-polymul upgrade of Tiers 1/2 through
shared files:
- `HQC_DECODE_IMPL=zvbc` = the RVV RM (batched) + the Tier 1 RS with barriers (`reed_solomon_scalar.c`).
- `fips202_zbb.c` Keccak.
- The support write and the sampling duplicate check in `src/vector.c`.
- The Zkt-safe march.

Its polymul (`src/mult/karatsuba_zvbc/gf2x_vclmul.c`) is still the pre-Comba design:
- a row-wise vclmul leaf with 2n vector load/xor/store RMWs of `r`;
- the overlap-save combine with three loops;
- no sched setting.

On the K3 the T3 KEM is 1.05M cycles at HQC-128 against 0.62M for T2 (98a2f5a), and
EXP-t3t2-attrib puts the polymul at 102-105% of that gap.

The user's decision: Tier 3 keeps Zvbc in the polymul and ships the best Zvbc design with
the T1/T2 upgrades around it. Candidates are judged against T3_SHIPPED, and T2 is shown
for reference.

## Design

Every candidate uses the shipped **Tier 2 tree**: `gen_t3.py` runs
`gen_karatsuba_specialized.py --mode rvv` and only swaps the leaves. That tree gives:
- z0/z2 written directly into `r`;
- the refined one-pass combine (`scalar_combine_refined` at n ≤ 29, `rvv_combine_refined` above);
- scalar ta/tb prep at n ≤ 29 and `rvv_xor_u64` above;
- aligned buffers;
- GCC sched1 off for the TU (`T3_SCHED=1`).

Everything is in `gf2x_t3.c` and selected with `T3_MODE`:

| Tag | T3_MODE | Leaves |
|---|---|---|
| `T3_R` | 1 | the shipped vclmul leaf (verbatim, renamed `vclmul_leaf_mem`) |
| `T3_CR` | 2 | EXP-zvbc-leaf-regacc mode C: hi(a_i b) ^ lo(a_(i+1) b) in registers, n+1 RMWs instead of 2n |
| `T3_FC` | 3 | fused bottom nodes (`fused_comba_gen.h`): z2 on Zvbc accumulating in registers (the EXP-zvbc-fused-node VR_/VG_ rows), z0 and then zmid as Comba columns, with the vector units spread evenly over the columns |

How T3_FC is built:
- The Comba columns follow `emit_comba_leaf`: the same row blocks and the same empty-asm column barrier.
- Operands are prefixed per product (`x0_`, `xm_`). z0 and zmid run one after the other, so only one product's 18 operands are pinned at a time.
- The leaf shapes are fixed for VLEN 256 (`FUSED_VLEN`), and `vect_mul` traps on any other VLEN.

### T3_FC register pressure (GCC 15.2, local objdump)

The first version spilled heavily: kmul_17 had 271 stack loads/stores, kmul_28 589.

1. A memory barrier at the top of the fused body did not help. The spilled values were column product temporaries, not forwarded prep values.
2. GCC's **tree reassociation** turns each column's two XOR chains into one tree that computes every product before summing. With 18 pinned operands, the node's pointers and the vector rows' scalars, that leaves too few free GPRs.
3. Fix: `#pragma GCC optimize("no-tree-reassoc")` for the TU (`T3_NOREASSOC`, on by default in mode 3), plus an empty-asm memory barrier between Comba row blocks. Without that barrier, GCC keeps the earlier block's column results live for the `r[k] ^=` of the next block instead of rereading them.

The bottom nodes then make only their callee-saved saves:

| node | stack ld/sd before | after | instructions after | vclmul.vx positions |
|---|---|---|---|---|
| kmul_17 (L128) | 271 | 20 | 982 | 98 140 246 388 462 506 580 714 |
| kmul_18 (L128/192) | 366 | 24 | 1010 | |
| kmul_28 (L256) | 589 | 28 | 2287 | |
| kmul_29 (L256) | 502 | 32 | 2617 | 159 294 428 ... 2163 (14, ~130 apart) |

Smaller row blocks (`gen_t3.py --max-pinned 12..16`) also remove most HQC-128 spills, but
they cost more instructions and do not fix HQC-256. The default (19, as `COMBA_MAX_PINNED`)
with no-reassoc is the leanest at every level.

## Stage 1: screen

### Spike (clang, `CT=0 run_sim.sh TAG "128 192 256"`)

The KAT passes 100/100 and `check_zvkt.py --scalar` passes for T3_R, T3_CR and T3_FC at
all three levels. The instret is clang codegen: the pragmas are GCC-only, and T3_FC moves
two thirds of the leaf work back to scalar Comba, so it retires more instructions by design.

| L | vect_mul T3_SHIPPED | T3_R | T3_CR | T3_FC | KEM (kp+enc+dec) T3_SHIPPED | T3_R | T3_CR | T3_FC |
|---|---|---|---|---|---|---|---|---|
| 128 | 69,547 | 69,650 | 47,741 | 92,742 | 1,409,750 | 1,410,368 | 1,278,914 | 1,548,920 |
| 192 | 205,530 | 206,502 | 141,652 | 276,939 | 3,232,766 | 3,238,598 | 2,849,498 | 3,661,220 |
| 256 | 318,067 | 316,203 | 214,134 | 631,747 | 5,408,096 | 5,396,912 | 4,784,498 | 7,290,176 |

### K3 (`k3_screen.sh ... "T3_SHIPPED T2_SHIPPED T3_R T3_CR T3_FC" mul`)

Session s1: 2026-12-12, 22:13-22:15 Athens time, from `~/hqc-zvbccomba` (28122fb3 + this
experiment). GCC 15.2, N_ITER=1000, 4 rounds on cores 3 and 7. eqcheck against the shipped
scalar_zb gives OK 1000/1000 for every candidate at every level. Full table:
`data/k3/summary-s1.md`.

vect_mul, median cycles:

| L | T3_SHIPPED | T3_R | T3_CR | T3_FC | T2_SHIPPED | T3_FC / T3_SHIPPED | T3_FC / T2 |
|---|---|---|---|---|---|---|---|
| 128 | 115,606 | 123,178 (+6.6%) | 68,280 (−40.9%) | **37,538** | 43,331 | 0.325 | **0.866** |
| 192 | 350,132 | 370,735 (+5.9%) | 205,050 (−41.4%) | **113,064** | 130,128 | 0.323 | **0.869** |
| 256 | 557,600 | 588,202 (+5.5%) | 319,538 (−42.7%) | **239,015** | 264,494 | 0.428 | **0.903** |

The ratios are identical on both cores to within 0.25 points.

- **T3_FC is the finalist.** At every level it is 2.3-3.1x faster than T3_SHIPPED and
  10-13% faster than the Tier 2 polymul. The old fused node (row-wise scalar rows) lost to the
  Comba T2 (45.5k vs 43.3k at L128). With Comba columns in its place it wins.
- **T3_CR** gives −41 to −43%, but it stays 1.2-1.6x slower than T2: the n+1 vector RMWs
  remain a serial store→load chain.
- **T3_R** is 5.5-6.6% slower than T3_SHIPPED. With the row-wise RMW leaf, the T2 tree's
  sched1-off setting and the refined combine do not pay off. The leaf dominates, and it seems
  to lose more from sched1 off than the combine gains. Not measured separately (no `T3_SCHED=0`
  tag), since the RMW leaf is out either way.

Predicted KEM effect: about 6 vect_mul calls per KEM (keypair 1, encaps 2, decaps 3). At
HQC-128, T3_FC saves ~6 × 78k ≈ 470k of the ~1.05M-cycle T3 KEM, which puts it near or below
T2's 0.62M. EXP-zvbc-fused-node saw in-situ Keccak run +3.6% slower at L256 next to the larger
polymul code, so the KEM run in stage 2 is what decides.

## Stage 2: confirm

### K3 (session c1, 2026-12-12, 22:26-22:28 Athens time)

`k3_run.sh 5 "T3_FC T3_SHIPPED T2_SHIPPED" "mul kem"`: 5 rounds on cores 3 and 7, GCC 15.2,
N_ITER=1000. The kem value is keypair + encaps + decaps. Full table: `data/k3/summary-c1.md`.

| L | vect_mul T3_FC | / T3_SHIPPED | / T2 | KEM T3_SHIPPED | KEM T2 | **KEM T3_FC** | / T3_SHIPPED | **/ T2** |
|---|---|---|---|---|---|---|---|---|
| 128 | 37,754 | 0.328 | 0.872 | 1,054,204 | 616,387 | **583,217** | 0.554 | **0.947** |
| 192 | 113,062 | 0.323 | 0.870 | 2,863,397 | 1,542,116 | **1,439,955** | 0.503 | **0.934** |
| 256 | 238,527 | 0.428 | 0.901 | 4,681,349 | 2,930,507 | **2,783,413** | 0.597 | **0.954** |

- Every per-core delta is within 0.5 points of the pooled one.
- The vect_mul ratios repeat the screen to within 0.4 points.
- One L256 T3_FC KEM round was high (max 2.905M). The other rounds are at 2.777-2.79M.
- With T3_FC, **Tier 3 is the fastest tier on the K3**: 5-7% below Tier 2 in KEM and 40-50% below the shipped Tier 3.

### gem5 O3-4w (kronos, session g1)

Built with `gem5_build.sh` (riscv64-linux-gnu-gcc 16.1, no Zvbb). It uses the EXP-t3t2-attrib
`kem_split.c` harness and links `gem5_scalar_str.c`. Snapshot `kronos:~/hqc-gem5-test/zvbccomba`.
All 24 runs exited 0 and report `ss OK`. Per-region stats: `data/gem5/summary-g1.csv`.
In the table, KEM comes from the `_plain` runs and the polymul (in-KEM) from the `_split` runs.

| L | KEM T2 | KEM T3 | **KEM T3FC** | / T3 | **/ T2** | T3FCs0 / T2 | polymul T3FC / T2 |
|---|---|---|---|---|---|---|---|
| 128 | 538,492 | 623,610 | **502,322** | 0.806 | **0.933** | 0.968 | 0.845 |
| 192 | 1,331,381 | 1,549,102 | **1,215,795** | 0.785 | **0.913** | 0.936 | 0.830 |
| 256 | 3,019,902 | 2,689,479 | **2,416,353** | 0.898 | **0.800** | 0.894 | 0.683 |

- On gem5 too, T3FC beats both T2 and the shipped T3 at every level.
- T3FCs0 (GCC's sched1 back on) is 2-12% slower than T3FC. So sched1 off helps on gem5 as
  well, although EXP-zvbc-fused-node saw it slow T2 down there. It costs the most at L256,
  where the larger nodes give sched1 more room to cluster the vector rows.

## Stage 3: promotion (2026-12-12)

T3_FC was promoted into `src/mult/karatsuba_zvbc/`. The pre-change sources are in
`experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/`.

What changed:

- `gf2x_vclmul.c` = `gf2x_t3.c` at `T3_MODE=3`. The tree and the fused nodes are emitted by
  `scripts/gen/gen_karatsuba_specialized.py --mode zvbc`. The old row-leaf tree is still
  available as `--mode zvbc_rowleaf`, which writes into the snapshot directory and is used by
  the older EXP-zvbc-* generators.
- `rvv_xor_u64` / `rvv_combine_refined` moved into `src/mult/karatsuba_rvv/karatsuba_rvv_combine.h`,
  shared by Tier 2 and Tier 3. The Tier 2 K3 binaries are byte-identical before and after
  (T2_PROM vs T2_SHIPPED, every level and kind).
- The leaf shapes are fixed per VLEN. The build passes `HQC_ZVBC_VLEN`, which defaults to
  `HQC_VLEN` if that is set, otherwise 256 (CMake uses `HQC_VECTOR_BITS`). The supported values
  are 128/256/512. `vect_mul` traps (illegal instruction) if `vlenb` at run time differs.
- The codegen guard is `scripts/test/check_zvbc_codegen.sh`, a step in the KAT workflow for
  vector_zvk. It compiles `gf2x_vclmul.c` with GCC at each level and checks every function that
  contains `vclmul.vx`:
  - at most 48 stack ld/sd;
  - at most 3.4 instructions per clmul;
  - largest gap between vclmuls at most 2.5× the average spacing.

  The three negative controls fail 6/6: sched1 on, tree-reassoc on, and both on.

Checks:

| Check | Result |
|---|---|
| Object identity (local GCC 15.2) | promoted `gf2x_vclmul.o` = experiment `T3_MODE=3`, all levels |
| K3 binaries | T3_PROM vs T3_FC: every loaded section identical, all levels and kinds (only the build-id differs) |
| KAT (Spike), all levels | scalar_zb, vector_rvv, vector_zvk, scalar_ref: PASS |
| `check_zvkt.py --scalar` | vector_zvk 128/192/256 PASS (also scalar_zb, vector_rvv) |
| vclmul opcode + ISA string | PASS |
| VLEN 128 / 512 KATs (`HQC_VECTOR_BITS`, Spike `zvl<N>b`) | 6/6 PASS |
| VLEN mismatch (VLEN-128 build on zvl256b) | traps, mcause 3 |
| `check_zvbc_codegen.sh` on the K3's GCC (Bianbu 15.2) | ok, all levels |
| CT trace (`run_ct_trace.sh --level all`) | PASS for vector_zvk (polymul, keypair, encaps, decaps at 128/192/256), and for scalar_zb and vector_rvv |
| dudect polymul (K3, n = 100k) | no leakage: t1 0.70 / -1.46 / 1.27 |
| dudect kemfsk (fixed sk, n = 100k) | no leakage: t1 0.50 / 0.12 / -0.33 |
| dudect kem (stock harness) | LEAKAGE at n = 5000, t1 -5.9 / 31.2 / -7.2; the pre-change Tier 3 does the same (-6.3 / 28.7 / -9.5) |

The stock `kem` harness draws a fresh (sk, ct) pair per class-B measurement. The secret-key
re-expansion (`vect_sample_fixed_weight1`) has a key-dependent rejection count, and class A's
fixed key comes from a zero PRNG seed. So the harness flags every variant, as EXP-rm-swar
already recorded. The control run on the snapshot polymul (`PSRC=...` in `k3_dudect.sh`) gives
t-values of the same order. The fixed-sk test (kemfsk) measures decapsulation with a secret y and
r2, and it passes.

Compiler dependence remains. Both pragmas are GCC-only, and clang builds (Spike) are correct
but don't keep the interleaving. The codegen guard covers the GCC builds that are timed.

## Data

Tracked:

- `data/k3/summary-s1.md` (stage-1 screen);
- `data/k3/summary-c1.md` (stage-2 confirm);
- `data/gem5/summary-g1.csv` (gem5 per-region stats);
- `data/k3/dudect/d1/` (promoted polymul, kem, kemfsk);
- `data/k3/dudect/d1-shipped-control/` (stock kem on the snapshot polymul).

Archived: `~/Thesis/archive/zvbc-comba-raw-2026-12-12.tar.gz`, 161 files (the whole
`data/` tree, with the per-round CSVs in `data/k3/raw-s1/` and `raw-c1/` and the run logs).
To regenerate the tables:

```bash
tar xzf ~/Thesis/archive/zvbc-comba-raw-2026-12-12.tar.gz -C experiments
scripts/experiments/summarize_k3.py experiments/EXP-zvbc-comba/data/k3/raw-c1 \
    --base T3_SHIPPED --base T2_SHIPPED --verdict 1
```

The gem5 snapshot `kronos:~/hqc-gem5-test/zvbccomba` was removed on 2026-12-15. Its text
output (gem5 `stats.txt`/`config.ini`, run logs; 420 files, no ELFs or binaries) is in
`~/Thesis/archive/kronos-gem5-snapshots-raw-2026-12-15.tar.gz` (928 files, shared with
EXP-t3t2-attrib), under `zvbccomba/`. Extract with
`tar xzf <archive> -C <dir> zvbccomba`.
