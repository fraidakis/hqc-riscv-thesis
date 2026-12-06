# EXP-zvbc-leaf-regacc — fewer memory round-trips in the Zvbc leaf

Experiment copy of `src/mult/karatsuba_zvbc/gf2x_vclmul.c`. Only `vclmul_leaf()`
changes; the original leaf is kept as `vclmul_leaf_mem()` and used as fallback
when VLEN is too small. The mode is chosen with `-DREGACC_MODE=1|2|3` (default 3).

## Why

On the SpacemiT X100 (K3, VLEN=256), `vector_zvk` polymul is 2.3x slower than
`vector_rvv` even though it retires 2.7x fewer instructions.
`experiments/EXP-zvbc-leaf-regacc/vclmul_probe.c` shows:

- `vclmul`/`vclmulh` are pipelined: 2 elements per cycle, 3-cycle latency at m1.
- Vector loads and stores are slow: about 21 B/cycle for loads and 16 B/cycle
  for stores, so at m4 a `vle64` costs 6 cycles and a `vse64` 8.
- The leaf's 2n overlapping load/xor/store steps on `r` form a serial
  store→load forwarding chain: 16.5 cycles per step vs 11 on disjoint addresses.
- `vslide1up`/`vslideup` cost as much as `vclmul` (2 elements per cycle).

## Modes

| Mode | Idea | Result on X100 |
|---|---|---|
| A | Horner rule on two m8 accumulators (`vslide1up`), one store | worse: polymul +60% cycles |
| B | `lo ^ x*hi` at m4, then one m8 Horner chain | worse: polymul +50% |
| **C** | no slides: `hi(a_i b)` and `lo(a_{i+1} b)` share offset i+1, so XOR them in registers → n+1 load/xor/store steps instead of 2n | **better: polymul −25% cycles, −39% instructions** |

A and B fail because the slides compete with `vclmul` for the same unit,
while the old leaf's load/xor/store work runs on the load/store unit in parallel.

## Results (cloudv, X100 core 7, GCC 15.2 -O3, N_ITER=100, median cycles)

| Level | polymul tier3 → C | KEM total tier3 → C | tier2 KEM |
|---|---|---|---|
| 128 | 129,494 → 97,466 (−25%) | 1,191,796 → 1,038,367 (−13%) | 782,263 |
| 192 | 393,579 → 297,051 (−25%) | 3,094,420 → 2,534,380 (−18%) | 1,841,556 |
| 256 | 593,249 → 436,224 (−26%) | 4,780,036 → 3,925,353 (−18%) | 3,427,639 |

The full A/B/C numbers are in `experiments/manifest.yaml`.

## Spike instret (mode C, same config as the thesis numbers)

`run_bench.sh --platform sim`, clang 21.1.1,
`--isa=rv64gcv_zbc_zbb_zba_zvbc_zvbb_zvl256b`. The baseline was rebuilt from
the same tree and reproduces `results/simulation/*_latest.csv` (polymul exactly).

| Level | polymul tier3 → C | KEM total tier3 → C |
|---|---|---|
| 128 | 70,070 → 49,251 (−29.7%) | 1,491,549 → 1,366,635 (−8.4%) |
| 192 | 207,443 → 145,622 (−29.8%) | 3,192,506 → 2,821,580 (−11.6%) |
| 256 | 318,972 → 219,886 (−31.1%) | 5,138,699 → 4,544,183 (−11.6%) |

Polymul code size grows by 3.1 KB (7,848 → 10,976 B), partly because the
`vclmul_leaf_mem()` fallback is kept for VLEN < 256.

## Reproduce Spike/KAT

The CMake `vector_zvk` source path is hardcoded, so the run used a scratch copy
of the tree with this file copied over `src/mult/karatsuba_zvbc/gf2x_vclmul.c`
(and its include changed back to `"karatsuba_zvbc_specialized_gen.h"`). In that
copy, run `scripts/test/run_kat.sh --variant vector_zvk --level all` and
`scripts/bench/run_bench.sh --platform sim --mode mul|kem --variant vector_zvk --level all`.

## Reproduce on hardware (on a Zvbc board, from the repo root)

```bash
bash experiments/EXP-zvbc-leaf-regacc/run_diff.sh   # differential test vs vendor vect_mul
E=experiments/EXP-zvbc-leaf-regacc/gf2x_vclmul.c
make -B -f Makefile.hw SUITE=bench LEVEL=128 POLYMUL=vector_zvk DECODE=zvbc \
     POLYMUL_SRC=$E OUTDIR=build-hw-exp/m3 \
     EXTRA_CFLAGS="-DHQC_POLYMUL_ZVBC=1 -DREGACC_MODE=3" kem mul
taskset -c 7 ./build-hw-exp/m3/bench_hw_mul_hqc128_vector_zvk
```

Always pass `-B` and an explicit `DECODE`. `Makefile.hw` binary names don't
include `DECODE`, and make doesn't rebuild when a variable changes, so you can
end up running a stale binary with a different decoder.

## Before promotion (per workflow)

- [x] KAT at 128/192/256: 300/300 on Spike (`run_kat.sh`, 2026-12-05)
- [x] Spike instruction counts (see above)
- [ ] BPI-F3 (X60) cycles
- [ ] dudect / CT check. The leaf has no secret-dependent branches or
      addresses; n is a public size.
