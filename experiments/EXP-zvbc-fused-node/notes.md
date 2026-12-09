# EXP-zvbc-fused-node (P2): row-interleaved dual-unit bottom nodes

**Verdict: the only measured Tier 3 polymul that beats Tier 2 on the SpacemiT X100 at
all levels.** It needs GCC's pre-RA scheduler off for this translation unit
(`-DFUSED_NOSCHED=1` → `#pragma GCC optimize("no-schedule-insns")`). The P2ns1 config
is this experiment + the Zvbc decoder + Tier 2 flags.

## Design

Each bottom Karatsuba node (kmul_17/18 at L128/192, kmul_28/29 at L256) computes:

- **z2 on Zvbc, accumulating in registers** (no memory RMW of `r`):
  - Row i: `t = vclmul(b, a_i) ^ vclmulh(b, a_(i-1))`, then `accL ^= vslideup(t, i)`,
    `accH ^= vslidedown(t, VL-i)`. Two or three vector stores at the end.
  - n=8 runs at m2 (8 lanes at VLEN 256). n=9 = an 8×8 m2 core + X^8 (a8·B + b8·A)
    on the vector unit + 4 scalar clmul for words 16/17. n=14 runs at m4.
- **z0 and zmid on scalar Zbc**, row by row (the same assign-on-first-write rows as
  `clmul_leaf_specialized.h`).
- **Interleaving:** vector row i is followed by scalar row i of z0 and of zmid. The
  ta/tb preparation moves before the leaves.

Files:
- `gen_fused.py`: imports `scripts/gen/gen_karatsuba_specialized.py --mode zvbc` and
  only rewrites the bottom nodes. It writes `karatsuba_fused_gen.h`.
- `gf2x_fused.c`: the leaf macros, the fused functions, `reduce`, `vect_mul`.
  `FUSED_VLEN` = 128/256/512 selects LMUL; a runtime check traps on a VLEN mismatch.
- `run_diff.sh`: differential test vs the vendor `vect_mul`.
- `t2_nosched.c`: parity control, the Tier 2 polymul with the same pragma.

Why the scheduler must be off: with sched1 on, GCC hoists the vector rows into
bursts at the start and end of kmul_18. The objdump shows an ~870-instruction run
with no vector op, and the result is no faster than T2 (P2: KEM 1.000 / 1.026 /
**1.296** × T2). With sched1 off, the vector ops are spread evenly through the node.

## Results (K3: final same-session campaign, median of 3 rounds × N_ITER=100, core 7)

| | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| Diff test, exact P2ns1 build (GCC 15.2) | 2368/2368 | 2742/2742 | 3192/3192 |
| Spike KAT (clang, pragma ignored) | 100/100 | 100/100 | 100/100 |
| Spike polymul instret (T2 / T3) | 121,003 (148,479 / 70,070) | 367,161 (449,808 / 207,443) | 884,368 (1,043,726 / 318,972) |
| Spike KEM instret (T2 / T3) | 1,838,142 (2,063,679 / 1,532,544) | 4,274,066 | 8,793,013 |
| K3 `vect_mul` P2ns1 / T2 / T2ns | 45,538 / 56,744 / 52,608 | 138,381 / 167,076 / 157,971 | 286,104 / 351,893 / 336,938 |
| K3 KEM P2ns1 | 837,545 | 1,964,969 | 3,795,469 |
| K3 KEM / T2 | **0.914** | **0.909** | **0.907** |
| K3 KEM / Hdecns (same flags, same decoder) | 0.928 | 0.941 | 0.938 |
| gem5 O3-4w KEM / T2 | 0.898 | 0.846 | 0.870 |
| dudect polymul (K3, N=100k, dev mode) | no leakage, t=0.76/1.07 | not run | no leakage, t=−0.89/−1.00 |

Bottom nodes on the K3 (cycles; T2 / T2ns / P2ns1):

| Node | T2 | T2ns | P2ns1 |
|---|---|---|---|
| kmul_17 | 505 | 458 | 378 |
| kmul_18 | 535 | 490 | 394 |
| kmul_28 | 1,174 | 1,084 | 893 |
| kmul_29 | 1,250 | 1,188 | 979 |

In the isolated `leaf_probe` (three n=9 leaves), the fused node took 423 cycles vs
482 for three scalar leaves. The sequential orders took 523–527.

## Caveats and next steps

- **The interleaving depends on the compiler.** It relies on a GCC-only pragma, and
  clang (used for Spike) ignores it. Before promotion, the order should be fixed in
  the generator itself, for example by emitting the fused node with inline asm, or
  by checking the objdump in CI.
- **The flag cuts both ways.** Turning off sched1 also speeds up Tier 2 on the K3
  (T2ns: polymul −7%), but slows it on gem5 (KEM +15–16%). The parity rows above compare
  against T2ns/Hdecns.
- **The node is not balanced.** The vector side has slack: vR9 takes ~206 cycles vs
  ~344 for two scalar leaves. Moving some zmid rows to the vector unit is untested.
- **In-situ Keccak is slower** next to P2ns1 (+3.6% at L256, kem_split), probably
  I-cache pressure from the larger unrolled polymul (Spike code size 30 KB at L256
  vs 15 KB). Not verified with counters.
- dudect was a bounded quick-mode run (no `nice -20`, no sudo). Publish mode (10M)
  was not run.
- Constant time: no secret-dependent branches or addresses. Slide amounts and LMUL
  depend only on public n and VLEN.
