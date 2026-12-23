# HQC-RISCV: Hardware-Accelerated HQC on RISC-V

[![KAT](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/kat.yml/badge.svg)](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/kat.yml)
[![Constant-time trace](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/ct-trace.yml/badge.svg)](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/ct-trace.yml)
[![Thesis](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/thesis.yml/badge.svg)](https://github.com/fraidakis/hqc-riscv-thesis/actions/workflows/thesis.yml)

**Up to 87× faster HQC on a real RISC-V processor, using only ratified ISA
extensions.** [HQC](https://pqc-hqc.org) is the code-based key-encapsulation
mechanism (KEM) that NIST selected in 2025 as its second post-quantum KEM. This
repository redesigns its polynomial multiplication, decoder, sampler and hashing
for the RISC-V scalar and vector extensions (Zbc, RVV 1.0, Zvbc), without custom
instructions or accelerators. It is the code behind the thesis **"Hardware-Accelerated
HQC on RISC-V Vector Extension"**.

## Results

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/kem-speedup-dark.svg">
  <img alt="KEM speedup over the reference on the SpacemiT K3. vector_zvk reaches 56.5× at HQC-128, 68.9× at HQC-192 and 87.0× at HQC-256." src="docs/assets/kem-speedup-light.svg" width="760">
</picture>

- **HQC-256 goes from 116 ms to 1.3 ms** for key generation, encapsulation and
  decapsulation together, on one core at 2.0 GHz.
- **Output is bit-identical to the reference.** Every variant reproduces all 100
  official known-answer vectors (public key, secret key, ciphertext, shared secret) at
  every level, in simulation and [on the hardware](results/hardware/k3/kat/README.md).
- **Checked for constant-time behaviour.** For the optimized variants, CI compares
  execution traces across secrets and checks the instructions against the Zkt/Zvkt
  data-independent-latency lists. On the chip, [timing tests](results/hardware/k3/dudect/1a7f95f8/README.md)
  with 1 million samples per configuration found no leakage in the multiplication or
  in fixed-key decapsulation.

Median cycles for the complete KEM (speedup over the reference):

| Variant | Main extensions | HQC-128 | HQC-192 | HQC-256 |
|---|---|---:|---:|---:|
| `scalar_ref` | none (NIST reference code) | 31,485,825 | 94,209,855 | 231,632,610 |
| `scalar_zb` | Zbc | 818,161 (38.5×) | 2,045,425 (46.1×) | 4,030,540 (57.5×) |
| `vector_rvv` | Zbc + RVV | 586,179 (53.7×) | 1,469,004 (64.1×) | 2,815,942 (82.3×) |
| `vector_zvk` | Zbc + RVV + Zvbc | 556,954 (56.5×) | 1,366,578 (68.9×) | 2,663,079 (87.0×) |

<sub>SpacemiT K3, X100 core, VLEN 256, GCC 15.2, 10,000 iterations. Sum of the median
key generation, encapsulation and decapsulation cycles in
[`results/hardware/k3/benchmarks/kem/`](results/hardware/k3/benchmarks/kem/). The
reference is the unmodified HQC v5.0 code (`vendor/hqc-ref`) at `rv64gc -O3` without auto-vectorization.
Redraw the chart with `scripts/report/plot_readme_speedup.py`.</sub>

### Where the speedup comes from

Cycles per stage at HQC-256, summed over the three KEM operations
([source](results/hardware/k3/attribution/ref-official.md)):

| Stage | Reference | `vector_zvk` | Speedup | Main change |
|---|---:|---:|---:|---|
| Polynomial multiplication | 224,344,079 | 1,458,518 | 154× | Karatsuba over carry-less multiply, scalar and vector units interleaved |
| Fixed-weight sampling | 4,399,158 | 495,461 | 8.9× | packed duplicate check, vectorized support write |
| Keccak | 1,408,187 | 504,098 | 2.8× | word-wise absorb/squeeze, Zbb rotations |
| Reed–Solomon decoding | 856,133 | 26,826 | 32× | corrects only the message symbols, no additive FFT |
| Reed–Muller decoding | 467,426 | 30,190 | 15× | RVV, batched across codewords |

### Fewer instructions was not faster

The first Zvbc multiplier executed 43–61% fewer instructions than the RVV
version, yet took 2.1–2.7× its cycles on the K3. It kept loading and storing its
partial result in memory, and the vector carry-less multiply is slower than the scalar
one on this core. The final design keeps the partial results in registers and runs
scalar and vector products side by side. It is 2.3–3.1× faster than the first version
and takes 10–13% fewer cycles than the RVV multiplier
([measurements](experiments/EXP-zvbc-comba/data/k3/summary-c1.md),
[design notes](experiments/EXP-zvbc-comba/notes.md)).

## Variants

The variants are defined in `CMakeLists.txt` (`POLYMUL_VARIANTS`). The runnable set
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
