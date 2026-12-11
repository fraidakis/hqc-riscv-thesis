# EXP-keccak-scalar-opt — K3 sessions r1/r2: per-function -mtune for the C permutation

SpacemiT X100 (cloudv), core 7, GCC 15.2 (Bianbu, default `-mtune=spacemit-x100`),
Makefile.hw `-O3 -fno-tree-vectorize`, Zkt-safe marches (T1 `rv64gc_zbc` + LTO,
T2 `rv64gcv_zbc_zba`), N_ITER=1000, N_WARMUP=50, interleaved rounds shuffled per round
and level, median of per-run medians. `BUILD_ROOT=build-kws-r`. Source tree: cloudv copy
as of 2026-12-11 15:16 Athens (includes the promoted KWS and the RS message-only decoder of
53cd2b89, hence lower KEM instret than session z1); all tags share it and differ only in
the Keccak source (`fips202_opt.c`).

KWS = `KECCAK_INC_WORD=1 KECCAK_PERM_SCHED=1` (= shipped `src/common/fips202_zbb.c`).
KWS6 / KWSR / KWS7 / KWSZ = KWS + `KECCAK_PERM_TUNE=3/1/2/4`, i.e. the permutation's
`target("arch=+zbb;tune=...")` with `sifive-p600-series` / `rocket` / `sifive-7-series` /
`size`. Native eqcheck 4000/4000 for all four (K3, `spec_post`).

## Compile-only sweep (`sweep_ra.sh`, session r1, 2026-12-11 ~15:20 Athens)

Stack loads/stores in `KeccakF1600_StatePermute` (`-c`, whole function / inside the
12-iteration two-round loop) and loop-body instructions:

| flags (on top of KWS unless noted) | T1 all / loop / insns | T2 all / loop / insns |
|---|---|---|
| KW (pre-RA sched on) | 178 / 138 / 404 | 112 / 65 / 331 |
| **KWS** | **100 / 60 / 327** | **82 / 40 / 306** |
| `-mtune=rocket` / `sifive-7-series` / `sifive-p600-series` / `thead-c906` / `size` | **82 / 40 / 306** | 82 / 40 / 306 |
| `-mtune=spacemit-x60` / `generic-ooo` | 100 / 60 / 327 | 82 / 40 / 306 |
| `-fira-algorithm=priority` | 98 / 55 / 321 | 107 / 59 / 327 |
| `-fno-ivopts` | 94 / 54 / 328 | 85 / 42 / 312 |
| `-fno-tree-pre` | 95 / 59 / 325 | 80 / 41 / 307 |
| `-Os` | 93 / 54 / 320 | 93 / 54 / 320 |
| `-fsched-pressure` (sched on), algorithm 1 / 2 | 150 / 103 / 371, 178 / 138 / 404 | 92 / 45 / 311, 112 / 65 / 331 |
| `-fselective-scheduling -fsel-sched-pipelining` (sched on) | 123 / 83 / 349 | 122 / 71 / 338 |
| `-fira-region=one/all/mixed`, `-fira-loop-pressure`, `-fno-ira-hoist-pressure`, `-flive-range-shrinkage`, `-fno-move-loop-invariants`, `-fno-tree-loop-im`, `-fno-tree-reassoc`, `-fno-gcse`, `-fno-tree-ter`, `-fno-tree-sink`, `-fno-code-hoisting`, `-fno-forward-propagate`, `-fno-tree-dominator-opts`, `-fno-web`, `-fno-lra-remat`, `-fno-caller-saves`, `-fno-expensive-optimizations`, `--param=ira-loop-reserved-regs=0`, `-funroll-loops`, `-O2`, `-O1` | no change or ±1–5 (none below 40 in the loop) | |

Combining the good tunes with any of the flags above never goes below 40 loop stack ops
(`-fira-region=one` / `-fno-tree-pre` save 1–2 outside the loop). The good tunes give the
same counts but differ in instruction order. The attribute form (`KECCAK_PERM_TUNE`)
compiles to the same permutation as the `-mtune` flag at both marches. Linked K3 binaries
(T1 with LTO): permutation stack ops 100 → 82 for all four tunes.

## Timing

Session r1 (screening, 2 rounds, 15:36–15:41 Athens): KWS, KWS6, KWS7, KWSR, KWSZ on T1 and
T2. KWS6 and KWSR were best or tied; KWS7/KWSZ not better. Session r2 (5 rounds,
15:47–15:54 Athens), tables below. Δ = KWS6 / KWSR vs KWS:

| | L128 | L192 | L256 |
|---|---|---|---|
| keccak T1 | −0.20% / −0.10% | −2.05% / −1.89% | +2.78% / +2.45% |
| keccak T2 | −0.12% / −0.14% | −0.39% / −0.44% | −0.37% / −0.40% |
| **kem T1** | −0.44% / **−0.49%** | −0.62% / **−0.68%** | −1.13% / **−1.22%** |
| kem T2 | −0.01% / +0.16% | −0.15% / −0.19% | −0.12% / −0.14% |

- The T1 keccak bench at L256 is slower with every new tune (+2.4–2.8%, in all 5 rounds of
  r2 and both of r1; some runs are bimodal, p25 at the KWS level). The T1 KEM at L256 is
  faster (−1.1 to −1.2%) with the same permutation, so this looks like a layout effect in
  that one bench binary, not the permutation. Not investigated further.
- T2 already had 40 loop stack ops; the tune only reorders, within ±0.2% KEM.


### keccak L128 (cycles, median of 5 rounds; instret)

| build | KWS | KWS6 | KWSR |
|---|---|---|---|
| T1 | 249,588 [866,662] | 249,096 [847,814] | 249,328 [847,814] |
| T2 | 215,390 [347,320] | 215,141 [347,320] | 215,099 [347,320] |

### keccak L192 (cycles, median of 5 rounds; instret)

| build | KWS | KWS6 | KWSR |
|---|---|---|---|
| T1 | 618,883 [1,957,673] | 606,213 [1,920,473] | 607,179 [1,920,473] |
| T2 | 447,980 [691,931] | 446,223 [691,931] | 446,001 [691,931] |

### keccak L256 (cycles, median of 5 rounds; instret)

| build | KWS | KWS6 | KWSR |
|---|---|---|---|
| T1 | 1,184,572 [4,289,554] | 1,217,500 [4,231,770] | 1,213,553 [4,231,771] |
| T2 | 756,601 [1,097,799] | 753,782 [1,097,799] | 753,557 [1,097,799] |

### kem L128 (cycles, median of 5 rounds; instret)

| build | KWS | KWS6 | KWSR |
|---|---|---|---|
| T1 | 955,540 [3,083,185] | 951,310 [3,047,966] | 950,827 [3,047,966] |
| T2 | 957,112 [1,723,252] | 957,063 [1,723,251] | 958,633 [1,723,251] |

### kem L192 (cycles, median of 5 rounds; instret)

| build | KWS | KWS6 | KWSR |
|---|---|---|---|
| T1 | 2,385,119 [7,391,180] | 2,370,253 [7,324,096] | 2,368,851 [7,324,096] |
| T2 | 2,205,359 [4,261,586] | 2,201,945 [4,261,586] | 2,201,147 [4,261,586] |

### kem L256 (cycles, median of 5 rounds; instret)

| build | KWS | KWS6 | KWSR |
|---|---|---|---|
| T1 | 4,859,674 [16,402,066] | 4,804,724 [16,298,529] | 4,800,330 [16,298,530] |
| T2 | 4,125,735 [8,838,201] | 4,120,894 [8,838,201] | 4,120,060 [8,838,202] |
