# HQC-RISCV: Hardware-Accelerated HQC on RISC-V

[![KAT](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/kat.yml/badge.svg)](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/kat.yml)
[![Constant-time trace](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/ct-trace.yml/badge.svg)](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/ct-trace.yml)
[![Thesis](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/thesis.yml/badge.svg)](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/thesis.yml)

Implementation and evaluation framework for the thesis **"Hardware-Accelerated
HQC on RISC-V Vector Extension"**. It speeds up the HQC post-quantum KEM
(NIST reference v5.0, vendored as the `vendor/hqc-ref` submodule) on rv64 by
replacing its polynomial multiplication and decoder with kernels that use the
RISC-V bit-manipulation, vector and vector carry-less-multiply extensions.

## Variants

The tiers are defined in `CMakeLists.txt` (`POLYMUL_VARIANTS`). The runnable set
is in `scripts/implemented_variants.txt`.

| Variant | Polymul | Decoder | Default `-march` |
|---|---|---|---|
| `scalar_ref` | vendor `gf2x.c`; the whole KEM is unmodified vendor code (auto-vectorization off, `-falign-loops=32`) | vendor | `rv64gc` |
| `scalar_zb` | Karatsuba + Zbc `clmul`, product-scanning (Comba) leaves (`src/mult/karatsuba_zbc/`) | scalar: SWAR Hadamard RM, message-only RS, constant-time barriers (`src/decode/*_scalar.c`) | `rv64gc_zbc` |
| `vector_rvv` | Karatsuba, RVV hybrid, Comba leaves (`src/mult/karatsuba_rvv/`) | RVV RM batched across codewords (`src/decode/reed_muller_rvv.c`) + the scalar track's message-only RS (`reed_solomon_scalar.c`) | `rv64gcv_zbc_zba` |
| `vector_zvk` | the `vector_rvv` tree with fused bottom nodes: Zvbc `vclmul` rows accumulated in registers, interleaved with Comba `clmul` columns (`src/mult/karatsuba_zvbc/`; built for one VLEN, `HQC_VECTOR_BITS`, default 256) | same as `vector_rvv` | `rv64gcv_zbc_zba_zvbc_zvbb` |

Ablation variants (`scalar_zb_A`, `_AC`, `_ACB`, `_ACBL`; `vector_rvv_D`,
`_V`, `_VD`) build the intermediate optimization steps (`scalar_zb_ACBL` is the same
code as `scalar_zb`). The optimized RS decoders correct only the message
positions (error locations and values at the k message symbols, one batch
inversion), so they need no additive FFT; outputs equal the vendor decoder's for
every decodable word. Keccak is scalar. `scalar_ref`
uses the vendor `fips202.c`; the optimized variants use `src/common/fips202_zbb.c`,
the vendor code with word-wise incremental absorb/squeeze and Zbb (`rori`,
`andn`) for the Keccak permutation only. The optimized variants leave Zbb and Zbs out of `-march` so that
GCC can only emit instructions on the Zkt/Zvkt data-independent-latency lists
(Zba on the vector tracks is only used for addresses); `scripts/ci/check_zvkt.py
--scalar` checks this in CI.

## Layout

```
src/            optimized kernels: mult/<impl>/, decode/, common/ (RNG), vector.c
vendor/hqc-ref  NIST reference (submodule)
cmake/          per-level invariant core, build options and ISA strings
sim/            bare-metal runtime (startup, linker script) and Spike/QEMU runners
tests/          kat/ (known-answer tests), bench/ (benchmark harnesses), ct/ (constant-time)
scripts/        bench/, test/, report/, gen/ (Karatsuba tree generator), ci/, experiments/
results/        simulation/ (Spike) and hardware/{k3,x60}/ CSVs; only *_latest.csv is tracked
experiments/    one folder per optimization experiment, logged in manifest.yaml
docs/thesis/    thesis (Greek, LuaLaTeX) and presentation/ (beamer deck)
Makefile.hw     native GCC build for the hardware board (no CMake)
```

## Build and test

```bash
git submodule update --init
source toolchain/toolchain.env          # sets RISCV, CC (clang), SPIKE

cmake -S . -B build/spike -DCMAKE_TOOLCHAIN_FILE=toolchain/riscv-gcc.cmake -DBENCH_N_ITER=1
cmake --build build/spike -j"$(nproc)"  # KAT ELFs for every implemented variant

./scripts/test/run_kat.sh --variant vector_zvk --level all   # KAT under Spike
ctest --test-dir build/spike --output-on-failure             # all KATs
```

Benchmark targets are excluded from `all`; build them by name, for example
`bench_hqc128_scalar_zb` or `bench_polymul_hqc256_vector_zvk`.

## Measurement platforms

| Platform | What it gives | Entry point |
|---|---|---|
| Spike | deterministic instruction counts, KAT reference | `scripts/bench/run_bench.sh --platform sim` |
| gem5 O3 4-wide (SE, 1.5 GHz, VLEN 256) | cycle estimates | `experiments/EXP-t3t2-attrib/gem5_*.sh` |
| SpacemiT K3 (X100 cores) | real cycles, dudect, native KATs (`SUITE=kat run_all`) | `make -f Makefile.hw SUITE=bench LEVEL=128 POLYMUL=scalar_zb run_kem` |

`results/hardware/x60/` holds earlier BPI-F3 (SpacemiT X60) data. That board is
no longer available, so the data is historical.

Profiling: `scripts/bench/run_profile.sh`. Whole matrix:
`scripts/bench/run_full_analysis.sh`.

## Experiments

New optimizations start in `experiments/EXP-<name>/` and are logged in
`experiments/manifest.yaml`. They are not linked into the default build until
promoted. Promotion requires KATs at all three levels, benchmarks at
HQC-128/192/256 and constant-time checks: the Spike trace check
(`scripts/test/run_ct_trace.sh`) and dudect on the K3 (`tests/ct/dudect/`). Shared
experiment helpers (timing loop, Spike overlay runner, K3 summary) are in
`scripts/experiments/`. Abandoned work is in `experiments/dropped/`.

## Thesis

```bash
cd docs/thesis && make                 # build/main.pdf
cd docs/thesis/presentation && make    # defense deck
```

Read `docs/thesis/WRITING_GUIDE.md` before editing the prose.

## Further documentation

- `docs/hardware/`: benchmark and profiling methodology.
- `docs/archive/`: superseded architecture, runbook, plan and BPI-F3 notes,
  kept for provenance.

## Toolchain

Clang 21.1.1 (simulation builds), riscv64-unknown-elf-gcc 15.2.0, Spike, and
CMake ≥ 3.21. The hardware board builds natively with its own GCC. Python 3.10+
is needed for the analysis scripts (`pip install -r requirements.txt`). Exact
versions and commits behind the published results are in
[`toolchain/VERSIONS.md`](toolchain/VERSIONS.md).

## License

Academic thesis project. Upstream licenses are in the individual source files
(HQC reference: public domain).
