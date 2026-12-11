# EXP-comba-karaleaf: Karatsuba inside the Comba leaf (dropped)

## Question

The product-scanning (Comba) leaf shared by Tier 1 and Tier 2
(`src/mult/karatsuba_zbc/clmul_leaf_comba_gen.h`) is 64–75% of Tier 2 polymul
cycles. It is instruction-bound (IPC 3.1–3.7, ~4.8 instructions per 64×64
product) and within ~10% of the Comba instruction minimum (EXP-rvv-t2-opt
"Remaining headroom"). Does one Karatsuba step per word pair inside the leaf
(fewer clmul products per column) make the leaf faster on the K3 X100?

## Variants (`gen_karaleaf.py` → `karaleaf_gen.h`, n = 8…16)

Same column order and column barrier as the shipped Comba leaf.

- **KWP (Weimerskirch–Paar).** For i < j:
  a_i b_j + a_j b_i = (a_i+a_j)(b_i+b_j) + D_i + D_j, with D_i = a_i b_i.
  In column c the D terms cover a contiguous index range, so they are a prefix
  sum (c < n) or S_{n−1} + S_{c−n} (c ≥ n). Products drop from n² to n(n+1)/2,
  at the cost of 2 XORs per pair for the operand sums. The 2(n−1) prefix copies
  are kept in locals.
- **KWPr.** As KWP, but the high columns use a running suffix sum and recompute
  the D that leaves the range (n + (n−1) + n(n−1)/2 products). There are no
  prefix copies, so 2n + 7 words are live.

Both are bit-exact: host eqcheck (`eqcheck_host.c`, software clmul, 54,000 random,
all-ones and sparse cases) against a schoolbook reference, and an on-target
check against the Comba leaf at the start of `leafprobe.c`.

## Result: no gain at the tree's leaf sizes

K3 X100, `leafprobe.c` (GCC 15.2, -O3, rv64gc_zbc, core 7, 31 × 64 calls,
median), median of 3 rounds, 2026-12-11 17:46 Athens, load 3.5–4.2.
Each entry is the best of sched1 on/off for that leaf.

| n | Comba cyc (ins) | KWP | KWPr | best / Comba |
|---|---|---|---|---|
| 8 | 99.3 (332) | 107.0 (372) | **95.0 (336)** | 0.957 |
| 9 | 120.2 (405) | 137.8 (481) | 125.0 (445) | 1.040 |
| 10 | 158.0 (535) | 199.6 (605) | 166.0 (595) | 1.051 |
| 11 | 195.0 (717) | 215.3 (759) | 233.3 (778) | 1.104 |
| 12 | 193.2 (707) | 211.5 (746) | 211.9 (754) | 1.095 |
| 13 | 249.9 (920) | **246.5 (888)** | 256.4 (903) | 0.986 |
| 14 | 270.2 (1010) | 291.6 (1048) | 295.3 (1042) | 1.079 |
| 15 | 314.0 (1140) | 338.3 (1215) | 344.4 (1207) | 1.077 |
| 16 | 331.0 (1261) | 381.7 (1369) | 395.0 (1368) | 1.153 |

The trees use n = 8/9 (HQC-128/192) and 14/15 (HQC-256). The gate (≥8–10% fewer
cycles at a tree size) fails at every level, so the experiment stopped before
the tree integration.

**Why.** The saving is in clmul count (n=9: 106 instead of 162 clmul+clmulh for
KWPr). The leaf is not clmul-bound, though: Comba n=9 runs 1.35 clmul/cycle
against a ~2.8/cycle peak. What it pays for is instructions, and those go up:
- each pair needs two operand XORs;
- the D bookkeeping adds a few more per column;
- above all, register pressure. With all a/b words, the D sums and the column
  accumulators live, GCC spills 28–117 words per leaf (Comba: 12–87, counting
  the callee-saved saves).

This is the 31-GPR limit that EXP-rvv-t2-opt anticipated. The 2-word-digit
variant (Karatsuba 2×2 digits, per-digit operand sums) needs even more live
words (3n with precomputed sums), so it was not built.

**What would change this.** Only a register file large enough for the operand
sums. With Zvbc that is the vector register file, and Tier 3 already uses it.
On base RV64 + Zbc, the Comba leaf stays.

## Data

- Tracked: this file, `gen_karaleaf.py`, `karaleaf_gen.h`, `comba_all_gen.h`
  (all-size Comba leaves from the shipped generator), `eqcheck_host.c`,
  `leafprobe.c`, `k3_leafprobe.sh`.
- Archived: `~/Thesis/archive/comba-karaleaf-raw-2026-12-11.tar.gz` (6 per-round probe CSVs,
  `EXP-comba-karaleaf/data/k3/raw-probe/`). Restore with
  `tar xzf ~/Thesis/archive/comba-karaleaf-raw-2026-12-11.tar.gz -C experiments/dropped`.
  The table above is the median over the 3 rounds per (leaf, n, sched), the best sched per leaf.
  To re-measure, run `experiments/dropped/EXP-comba-karaleaf/k3_leafprobe.sh` on cloudv.
