# EXP-karatsuba-kway: k-way (Weimerskirch–Paar) Karatsuba nodes in the Tier 1 tree

Date: 2026-12-10. Platforms: Spike (KAT, instret) and SpacemiT K3 X100 (cloudv), core 7,
GCC 15.2, Makefile.hw `-O3`, shared host.

**Verdict: dropped.** Every k-way plan is slower on Spike and on the K3 (polymul +12% to +43%
cycles).

## Hypothesis

Jang et al. (JCE 2026, `jang2026simd`; code: github.com/jihoonjang98/gf2x_opt_SIMD) pick
the GF(2)[x] multiplication tree per operand length by timing candidates on the target:
2-way Karatsuba, 3-way (6 products), 5-way (15 products) and Toom-3 at three split sizes.
For HQC their measured winners put Toom-3 on top, 2-way in the middle, and 3-way/5-way at
small odd lengths near the leaves. Their "3-/5-Karatsuba" is the generalized (pairwise,
Weimerskirch–Paar) Karatsuba, not Montgomery's 13-product 5-way formula.

The shipped Tier 1 tree (`scalar_zb`) is 2-way everywhere down to T = 16 (HQC-128:
277 → 139/138 → 70/69 → 35/34 → 18/17 → 9/8 leaves). Asymptotically k-way is worse
(log₃6 ≈ 1.63 and log₅15 ≈ 1.68, vs log₂3 ≈ 1.58). A k-way node near the leaves changes the
leaf sizes and replaces two combine levels with one. Leaf clmul work per plan
(`gen_kway.py --stats`, clmul+clmulh pairs per multiplication):

| plan | k-way at | L128 | L192 | L256 | leaf calls L128/L192/L256 |
|---|---|---|---|---|---|
| K2 | — (shipped) | 19,054 | 57,944 | 147,988 | 243 / 729 / 729 |
| K3L | 17, 18, 28, 29 → 3-way | −10.3% | −10.6% | −6.4% | 486 / 1458 / 1458 |
| K3M | 56, 57 → 3-way | 0 | 0 | −8.7% | 243 / 729 / 1458 |
| K5 | 35 → 5-way (5 × 7) | +2.7% | +2.6% | 0 | 375 / 1119 / 729 |
| K3LM | 17, 18, 19, 56, 57 → 3-way | −10.3% | −10.6% | −12.7% | 486 / 1458 / 2916 |

The 3-way plans cut leaf work by 6–13% but double or quadruple the leaf calls and use smaller
Comba leaves (n = 5..7 at L128/192). On the X100 a leaf call has fixed costs (loading n words
of b, the out-of-line call), and EXP-zbc-regleaf found Spike instret misleading about tree
shape. So only K3 cycles can decide.

Not covered here: Toom-3 on top (EXP-toom3-bodrato / TC3LR16x; skipped for Tier 1 by
decision on 2026-12-09) and a measured per-size search over all plans (next step if a fixed
plan wins).

## Implementation

- `gen_kway.py` imports the shipped generator. 2-way nodes are emitted with its helpers, so
  plan K2 is textually identical to `src/mult/karatsuba_zbc/karatsuba_specialized_gen.h`
  (checked with diff, leaf macros expanded). Leaves of new sizes come from its
  `emit_comba_leaf`; 8/9/14/15 are the shipped leaves.
- k-way node, parts of m = ⌈n/k⌉ words (the last one shorter):
  `D_i = a_i b_i` goes straight to `r[2im..]` (the D_i tile `r[0..2n)` exactly, like z0/z2 in
  the 2-way node). For each pair i < j, in order of i + j: `ta/tb = a_i ^ a_j` (the shorter
  part zero-padded), `dp = D_ij`, and `acc[(i+j-1)m..] (^)= dp ^ D_i ^ D_j`, assign-on-first-
  write. Then one pass `r[m..2n) ^= acc`. The acc words past `r[2n)` are zero (the product has
  2n words) and are skipped. Scratch per k-way node: (2k+2)m words. The generator checks that
  every root stays within the shipped `TMP_BUFFER_WORDS = 4·VEC_N_SIZE_64`.
- `gf2x_kway.c` `#include`s the shipped `gf2x_clmul.c` unchanged (leaves, combine helpers,
  reduce, vect_mul, TU-wide GCC pragma) and skips only its tree, by defining the include guard;
  `kmul_277/561/901` come from `kway_plans_gen.h` (`KW_PLAN` = index into `PLANS`).
- Control flow and addresses depend only on the sizes (constant time like the shipped tree).

Scripts:

- `cfg.sh` (tags).
- `run_sim.sh TAG [LEVELS]`: scratch-tree overlay of the scalar_zb polymul. It runs the KAT and
  prints `vect_mul` instret; `KEM=1` adds the KEM instret.
- `eqcheck.c`: copy of EXP-zbc-regleaf's, 1000 inputs vs shipped; `spec_post` runs it on the K3.
- `build_spec.sh` (for `hw_build_fast.sh`; `POLYMUL_SRC` override) and `k3_run.sh` (default:
  2 rounds of `mul` for screening).

## Results

CT: not run (no k-way plan is a candidate on Spike); the nodes are straight-line in the sizes.

### Spike (2026-12-10, `run_sim.sh`, GCC toolchain, N_ITER=1, `KEM=1`)

KAT 100/100 at all levels for every plan. K2 gives exactly the shipped instret (same tree).

| plan | vect_mul L128 | L192 | L256 | KEM total L128 | L192 | L256 |
|---|---|---|---|---|---|---|
| SHIPPED = K2 | 147,540 | 455,710 | 1,014,312 | 3,918,469 | 9,187,655 | 17,906,023 |
| K3L | 165,172 (+12.0%) | 508,122 (+11.5%) | 1,204,728 (+18.8%) | +2.7% | +3.4% | +6.4% |
| K3M | = | = | 1,159,303 (+14.3%) | = | = | +4.9% |
| K5 | 170,024 (+15.2%) | 523,440 (+14.9%) | = | +3.4% | +4.4% | = |
| K3LM | 165,172 (+12.0%) | 508,122 (+11.5%) | 1,282,915 (+26.5%) | +2.7% | +3.4% | +9.0% |

Every k-way plan executes more instructions, although K3L/K3M/K3LM do 6–13% less leaf clmul
work. Per 3-way node at n = 18 (L128) the leaf saving is ~27 clmul pairs (~110 instructions).
Against that come the extra fixed cost of six n = 6 leaf calls instead of three n = 9 ones
(operand loads and stores, call overhead) and the pairwise combine (three operand-sum pairs,
three 2m-word accumulations, one (2n−m)-word pass). That is about 300–400 more instructions,
and there are 81 such nodes per multiplication. K5 loses the same way, and also adds leaf work.

The pairwise combine is written for clarity, not speed. Jang et al.'s 3-way recombination
(one fused loop) would save roughly a third of it, which is not enough to change the sign.
Spike understated cycles for *smaller* leaves in EXP-zbc-regleaf, which makes a reversal on
the K3 unlikely.

### K3 X100 screen (session k1, 2026-12-10)

`data/k3/summary-k1.md`: 2 interleaved rounds of `mul`, N_ITER=1000, each distinct binary once.
`hw_build_fast.sh` eqcheck: every plan `OK 1000/1000` vs shipped at all levels. With GCC, K2 (and
K3M at L128/192, K5 at L256) is byte-identical to the shipped binary.

| plan | vect_mul L128 | L192 | L256 |
|---|---|---|---|
| SHIPPED | 45,550 | 138,854 | 297,052 |
| K3L | +12.4% | +13.3% | +25.2% |
| K3M | = | = | +18.7% |
| K5 | +16.7% | +16.2% | = |
| K3LM | = K3L | = K3L | +42.6% |

The K3 agrees with Spike. At L128/192 cycles grow as much as instructions (IPC ~3.2 for every
plan); at L256 they grow more (IPC 3.44 shipped, 3.0 for K3LM). A likely reason why Jang et al.'s
k-way nodes pay off for them and not here (not measured): their leaves are 128/256-bit SIMD
products, where the per-call and recombination costs weigh less against the multiplications. With 64-bit Zbc Comba
leaves at n = 8..15, 2-way splitting down to T = 16 stays best. Not pursued: a fused 3-way
recombination (worth roughly a third of the combine, not the +12%), and a measured per-size
search (no plan wins anywhere to seed it).

## Data

- Tracked: `data/k3/summary-k1.md` (K3 screen, session k1).
- Archived: `~/Thesis/archive/karatsuba-kway-raw-2026-12-11.tar.gz`, the whole `data/` tree
  (21 files: `raw-k1` 20 per-round CSVs and the summary). Paths in it are relative to
  `experiments/dropped/`.
- Regenerate the table:
  `tar xzf ~/Thesis/archive/karatsuba-kway-raw-2026-12-11.tar.gz -C experiments/dropped` then
  `python3 scripts/experiments/summarize_k3.py experiments/dropped/EXP-karatsuba-kway/data/k3/raw-k1 --base SHIPPED`.
