# EXP-zvbc-dual-unit (P1): vector leaf + scalar leaves per bottom node, leaf after leaf

**Verdict: rejected for the K3.** Correct, but slower than Tier 2 on the SpacemiT X100
(KEM 1.04–1.06× T2). It wins on gem5 (0.83–0.94×), which models a much faster Zvbc
unit. Superseded by `EXP-zvbc-fused-node` (P2).

## Idea

On the X100 the scalar `clmul` units and the vector `vclmul` unit run concurrently in
a tight ALU-only loop (`EXP-t3t2-attrib/x100_probe2.c` section C: v2+s16 = v2).
In every bottom Karatsuba node, one sub-product (default z2) goes to the Zvbc leaf
(EXP-zvbc-leaf-regacc mode C, LMUL picked from n) and the other two go to the
scalar Zbc leaves (`clmul_leaf_n8/n9/n14/n15`). The vector leaf is issued first.

- `gen_dual.py` imports `scripts/gen/gen_karatsuba_specialized.py --mode zvbc` and
  only rewrites the leaf calls. Options: `--vec-roles z2|z0|zmid`, `--vec-roles-large`.
- `gf2x_dual.c`: `DUAL_VARIANT=1` (z2; z0+z2 for n ≥ 10), `=2` (z2 everywhere),
  `=3` (zmid). `DUAL_FORCE_M4=1` disables the m2 path for n ≤ 8.

## Results

| | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| Diff test vs vendor `vect_mul` (K3, GCC 15.2) | 2368/2368 | 2742/2742 | 3192/3192 |
| Spike KAT | 100/100 | 100/100 | 100/100 |
| Spike polymul instret (T2 / T3) | 116,921 (148,479 / 70,070) | 351,414 | 507,313 |
| K3 `vect_mul` cycles (T2) | 63,737 (56,744) | 194,125 (167,076) | 385,932 (351,893) |
| K3 KEM / T2 | 1.042 | 1.063 | 1.044 |
| gem5 O3-4w KEM / T2 | 0.941 | 0.907 | 0.828 |

The variants at HQC-128 (K3 session s2, raw data archived per EXP-t3t2-attrib/notes.md; KEM / T2) were P1 1.039, P1zm 1.051 and
P1m4 1.047. P1z2 is the same tree as P1 at L128/L192.

## Why it fails on the X100

- **The vector leaf doesn't overlap the scalar leaves.** `node_probe` combos
  (K3, cycles) show it:

  | Item | Cycles |
  |---|---|
  | vector leaf n=9 (mode C) | 285 |
  | one scalar leaf | 201 |
  | two scalar leaves | 384 |
  | vector leaf, then 1 scalar leaf | 454 (sum 486) |
  | vector leaf, then 2 scalar leaves | 632 (sum 669) |

  Only about 5% of the work overlaps.
- **Cause: the memory chain.** The mode C leaf still does n+1 overlapping vector
  load/xor/store RMWs of `r` (~14–17 cycles per link, `x100_probe3` G). Scalar work
  issued after a vector memory chain overlaps only ~16 cycles (`x100_probe3` E:
  VM+SC 183 vs VM 136 + SC 65). After a pure vclmul block it overlaps ~48 cycles,
  and even that is window-limited to ~150 scalar instructions.
- **The fix is in P2.** It needs register accumulation in the vector leaf plus
  fine-grain (row) interleaving with the scalar code.

Constant time: no secret-dependent branches or addresses. dudect was not run for P1.
