# EXP-keccak-scalar-opt — K3 session k2: why the asm permutation gains more on Tier 1

SpacemiT X100 (cloudv), core 7, GCC 15.2 (Bianbu 15.2.0-16ubuntu1bb5, default
`-mtune=spacemit-x100`), Makefile.hw `-O3 -fno-tree-vectorize`, N_ITER=1000,
N_WARMUP=50, 5 interleaved rounds (shuffled per round and level), median of
per-run medians. KEM = keypair + encaps + decaps. `[n]` = instret.
Raw: `raw-k2/` (archived, see notes.md `## Data`).

Builds (only the Makefile.hw flags differ; sources are identical):

| build | `-march` | LTO |
|---|---|---|
| T1   | rv64gc_zbc_zbb_zbs (scalar_zb)        | yes (Makefile.hw default for scalar) |
| T1L0 | rv64gc_zbc_zbb_zbs                    | no  |
| T2   | rv64gcv_zbc_zbb_zba_zbs (vector_rvv)  | no  (Makefile.hw default for vector) |
| T2L1 | rv64gcv_zbc_zbb_zba_zbs               | yes (builds fine on GCC 15.2) |

Caveat: the "keccak" bench replays the decaps Keccak call pattern *including*
`src/vector.c` fixed-weight sampling, which has an RVV-intrinsics path when
`__riscv_vector` is defined. Absolute bench numbers therefore differ between T1
and T2 for non-Keccak reasons (T1 bench instret is 2x T2's); compare only the
deltas, which come from the same permutation calls.

## Keccak bench (cycles; Δ vs same build SHIPPED)

| build | L128 SHIPPED | KW | KWU | L256 SHIPPED | KW | KWU |
|---|---|---|---|---|---|---|
| T1   | 306,180 | −11.4% | −19.5% | 1,425,747 | −10.3% | −18.2% |
| T1L0 | 300,688 | −13.5% | −21.4% | 1,336,285 |  −9.4% | −15.2% |
| T2   | 258,739 | −15.6% | −18.4% |   915,244 | −16.2% | −18.6% |
| T2L1 | 257,934 | −15.2% | −17.9% |   897,423 | −14.7% | −17.3% |

## KEM (cycles; Δ vs same build SHIPPED)

| build | L128 SHIPPED | KW | KWU | L192 SHIPPED | KW | KWU | L256 SHIPPED | KW | KWU |
|---|---|---|---|---|---|---|---|---|---|
| T1   | 1,210,145 | −8.4% | −12.2% | 2,799,760 | −4.8% | −8.2% | 5,406,940 | −2.7% | −5.9% |
| T1L0 | 1,155,741 | −5.6% |  −9.3% | 2,738,597 | −4.9% | −7.5% | 5,388,939 | −4.5% | −7.2% |
| T2   | 1,061,667 | −7.0% |  −8.1% | 2,379,949 | −5.6% | −6.7% | 4,427,211 | −4.6% | −5.6% |
| T2L1 | 1,056,799 | −7.3% |  −8.4% | 2,372,668 | −5.5% | −6.7% | 4,449,255 | −6.2% | −6.7% |

## The asm increment (KW → KWU), cycles saved / instret saved

| build | keccak L128 | L192 | L256 | KEM L128 | L192 | L256 |
|---|---|---|---|---|---|---|
| T1   | 24,824 / 117,116 | 50,097 / 231,148 | 113,408 / 359,052 | 46,269 / 218,769 | 96,295 / 416,791 | 174,323 / 643,320 |
| T1L0 | 23,879 / 117,116 | 46,844 / 231,150 |  77,127 / 359,053 | 42,491 / 218,822 | 73,779 / 416,840 | 143,368 / 643,368 |
| T2   |  7,158 /  51,908 | 14,011 / 102,450 |  22,384 / 159,140 | 11,921 /  96,984 | 24,935 / 184,751 |  41,108 / 285,153 |
| T2L1 |  7,045 /  51,843 | 14,088 / 102,349 |  22,634 / 159,009 | 11,991 /  96,733 | 28,206 / 184,397 |  20,783 / 284,716 |

LTO does not explain it: the instruction count the asm removes is the same with
and without LTO (117,116 vs 117,116 at L128), and the cycle savings follow the
`-march` split (T1/T1L0 ≈ 3–4x T2/T2L1).

## Cause: the K3's GCC spills the vendor C permutation more without `v`

`KeccakF1600_StatePermute` (vendor C, two rounds per loop iteration) compiled by
the K3's GCC, counted in the linked binaries and reproduced on single-file
compiles (`objdump -d --disassemble=KeccakF1600_StatePermute`, ops on `(sp)`):

| `-march` | size | xor/rori/andn | ld / sd | sp-relative ops |
|---|---|---|---|---|
| rv64gc_zbc_zbb_zbs (T1)       | 1626 B | 152 / 58 / 50 | 120 / 110 | 178 |
| rv64gcv_zbc_zbb_zba_zbs (T2)  | 1464 B | 152 / 58 / 50 |  88 /  76 | 112 |

Single-file sweep (same compiler, `-O3 -fno-tree-vectorize`):

| `-march` | default | pre-RA sched off | `-fsched-pressure` | `-mtune=generic-ooo` | `-mtune=rocket` |
|---|---|---|---|---|---|
| rv64gc_zbc_zbb_zbs      | 178 | 100 | 178 | 178 | 122 |
| rv64gc_zbc_zbb_zba_zbs  | 178 | 100 | 178 | 178 | 122 |
| rv64gcv_zbc_zbb_zbs     | 112 |  82 | 112 | 122 | 122 |
| rv64gcv_zbc_zbb_zba_zbs | 112 |  82 | 112 | 122 | 122 |

The arithmetic is identical; the T1 build executes ~65k more instructions per
L128 bench (117k − 52k), all spill/reload code, and the PQRV asm (which keeps
the state in registers) removes them. `v` is the switch, not `zba` and not LTO.
Turning the pre-RA scheduling pass off for this one function cuts the spills on
both tiers (configs KS/KWS, timed in session k3). `sched-pressure` produces a
byte-identical binary (KWP == KW).

## Side finding: LTO is not a win for Tier 1 on the K3

T1 (LTO) vs T1L0 (no LTO), KEM cycles: SHIPPED +4.7% / +2.2% / +0.3% at
L128/192/256, KW +1.7% / +2.3% / +2.3%, KWU +1.4% / +1.5% / +1.7%. LTO adds
instructions (KEM L128 +106k instret, L256 +1.27M) and does not save cycles in
any KEM cell. Makefile.hw's "LTO gives 1–3% on scalar code" predates GCC 15.2 on
the K3. Worth a separate check on the shipped Tier 1 before any decision (not
part of this experiment). T2 + LTO (T2L1) is within ±1% of T2 at L128/L192.
