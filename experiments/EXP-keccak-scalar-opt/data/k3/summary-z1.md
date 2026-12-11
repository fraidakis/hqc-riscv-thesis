# EXP-keccak-scalar-opt — K3 session z1: KWS vs SHIPPED on the Zkt-safe march

SpacemiT X100 (cloudv), core 7, GCC 15.2 (Bianbu, default `-mtune=spacemit-x100`),
Makefile.hw `-O3 -fno-tree-vectorize` at the Zkt-safe marches (T1 `rv64gc_zbc` + LTO,
T2 `rv64gcv_zbc_zba`, T3 `rv64gcv_zbc_zba_zvbc_zvbb` + `-DHQC_POLYMUL_ZVBC=1`),
N_ITER=1000, N_WARMUP=50, 5 interleaved rounds (shuffled per round and level), median of
per-run medians; 2026-12-11 12:51–13:00 (Athens). KEM = keypair + encaps + decaps.
`BUILD_ROOT=build-kws-z`; raw data `raw-z1/` (archived, see notes.md `## Data`).

SHIPPED = Makefile.hw default, Keccak from the pre-promotion `src/common/fips202_zbb.c`
wrapper (vendor code, Zbb on the permutation only). KWS = `fips202_opt.c` with
`KECCAK_INC_WORD=1 KECCAK_PERM_SCHED=1` (and the default `KECCAK_ZBB=1`): the code that
`src/common/fips202_zbb.c` now holds (`.text` of all 18 binaries identical, see notes).

Permutation stack ops (`objdump --disassemble=KeccakF1600_StatePermute`, L128 KEM):
T1 178 → 100, T2 112 → 82, T3 112 → 82; `rori` 58 in all.

`(Δ%, −cycles)` = change vs the same tier's SHIPPED; `[n]` = instret.

### keccak L128 (cycles, median of 5 rounds; Δ vs same build SHIPPED; instret)

| build | SHIPPED | KWS |
|---|---|---|
| T1 | 311,708 [1,058,741] | 249,540 (-19.9%, −62,168) [866,662] |
| T2 | 258,028 [500,541] | 215,212 (-16.6%, −42,816) [347,320] |
| T3 | 258,425 [500,541] | 215,376 (-16.7%, −43,049) [347,320] |

### keccak L192 (cycles, median of 5 rounds; Δ vs same build SHIPPED; instret)

| build | SHIPPED | KWS |
|---|---|---|
| T1 | 727,113 [2,369,484] | 618,647 (-14.9%, −108,466) [1,957,673] |
| T2 | 537,551 [993,977] | 447,866 (-16.7%, −89,685) [691,931] |
| T3 | 536,724 [993,977] | 448,023 (-16.5%, −88,701) [691,931] |

### keccak L256 (cycles, median of 5 rounds; Δ vs same build SHIPPED; instret)

| build | SHIPPED | KWS |
|---|---|---|
| T1 | 1,400,636 [4,988,491] | 1,184,362 (-15.4%, −216,274) [4,289,555] |
| T2 | 888,986 [1,573,920] | 756,388 (-14.9%, −132,598) [1,097,799] |
| T3 | 889,143 [1,573,921] | 756,331 (-14.9%, −132,812) [1,097,799] |

### kem L128 (cycles, median of 5 rounds; Δ vs same build SHIPPED; instret)

| build | SHIPPED | KWS |
|---|---|---|
| T1 | 1,198,324 [3,764,108] | 1,076,337 (-10.2%, −121,987) [3,442,766] |
| T2 | 1,079,689 [2,080,424] | 995,054 (-7.8%, −84,635) [1,808,944] |
| T3 | 1,401,022 [1,541,284] | 1,327,934 (-5.2%, −73,088) [1,269,807] |

### kem L192 (cycles, median of 5 rounds; Δ vs same build SHIPPED; instret)

| build | SHIPPED | KWS |
|---|---|---|
| T1 | 2,834,178 [8,640,786] | 2,635,508 (-7.0%, −198,670) [7,932,358] |
| T2 | 2,394,606 [4,893,034] | 2,255,685 (-5.8%, −138,921) [4,369,222] |
| T3 | 3,463,724 [3,344,827] | 3,303,802 (-4.6%, −159,922) [2,821,019] |

### kem L256 (cycles, median of 5 rounds; Δ vs same build SHIPPED; instret)

| build | SHIPPED | KWS |
|---|---|---|
| T1 | 5,509,914 [18,423,628] | 5,175,976 (-6.1%, −333,938) [17,317,379] |
| T2 | 4,465,596 [9,909,324] | 4,242,427 (-5.0%, −223,169) [9,088,756] |
| T3 | 5,634,747 [5,382,188] | 5,418,426 (-3.8%, −216,321) [4,561,626] |
