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
scripts/        bench/, test/, report/, gen/ (Karatsuba tree generator), ci/, experiments/, release/
results/        simulation/ (Spike) and hardware/{k3,x60}/ CSVs; only *_latest.csv is tracked
experiments/    one folder per optimization experiment, logged in manifest.yaml
docs/thesis/    thesis (Greek, LuaLaTeX) and presentation/ (beamer deck)
Makefile.hw     native GCC build for the hardware board (no CMake)
```

## Build and test

Get the code. The NIST reference is a git submodule, so GitHub's "Download ZIP" and
release source archives are incomplete; use a clone (or the Zenodo archive, which
includes it):

```bash
git clone --recurse-submodules https://github.com/fraidakis/hqc-riscv-thesis.git
cd hqc-riscv-thesis
```

Install the tools once. On Ubuntu 24.04 (x86-64) the prebuilt GCC that CI uses is enough;
see [Toolchain](#toolchain) for the versions behind the published numbers:

```bash
sudo apt install git curl xz-utils cmake build-essential device-tree-compiler python3-numpy

export RISCV="$HOME/riscv-tools" && mkdir -p "$RISCV"
curl -fL https://github.com/riscv-collab/riscv-gnu-toolchain/releases/download/2026.10.29/riscv64-elf-ubuntu-24.04-gcc.tar.xz \
  | tar xJ --strip-components=1 -C "$RISCV"      # 0.5 GB download, 2.5 GB unpacked
./toolchain/build-spike.sh                       # pinned Spike; $RISCV/src can be deleted afterwards
```

Run the known-answer tests and the constant-time trace check of the three optimized
variants on Spike. Both scripts configure and build what they need under `build/spike/`,
with the decoder that belongs to each variant:

```bash
source toolchain/toolchain.env          # sets RISCV, GCC, SPIKE and PATH

for v in scalar_zb vector_rvv vector_zvk; do
  ./scripts/test/run_kat.sh      --variant $v --level all   # 100 vectors per level
  ./scripts/test/run_ct_trace.sh --variant $v --level all   # identical traces across secrets
done
```

CMake can also be used directly. One build directory has one decoder
(`HQC_DECODE_IMPL`, default `ref`), so this `ctest` run covers the multiplier of every
variant, including the ablations and `scalar_ref`, but always with a scalar decoder. It
does not replace the `run_kat.sh` runs above:

```bash
cmake -S . -B build/spike -DCMAKE_TOOLCHAIN_FILE=toolchain/riscv-gcc.cmake -DBENCH_N_ITER=1
cmake --build build/spike -j"$(nproc)"
ctest --test-dir build/spike -j4 --output-on-failure --no-tests=error   # scalar_ref takes minutes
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

Measurement summaries are tracked next to each experiment's notes. Paths under `~/Thesis/archive/` name
the per-run raw logs, which are kept offline and are not needed to build or test anything.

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
- `docs/COMMIT_IDS.md`: maps commit ids cited in results and notes from before
  2026-12-24 to the current ones.

## Toolchain

Simulation builds need riscv64-unknown-elf-gcc (14 or newer, for the Zvbc intrinsics),
Spike and CMake ≥ 3.21. The published simulation results use GCC 15.2.0. The prebuilt
GCC above is newer: every test passes with it, but instruction counts differ slightly.
Clang is optional (`toolchain/riscv-clang.cmake`). The hardware board builds natively
with its own GCC. Exact versions and commits behind the published results are in
[`toolchain/VERSIONS.md`](toolchain/VERSIONS.md).

`toolchain/toolchain.env` uses `$RISCV` if it is set, and otherwise searches a few usual
prefixes, `~/riscv-tools` first.

The analysis scripts need Python 3.10+ and a few packages:

```bash
sudo apt install python3-venv
python3 -m venv .venv && . .venv/bin/activate && pip install -r requirements.txt
```

## Citation

Use [`CITATION.cff`](CITATION.cff), or "Cite this repository" on GitHub.

## License

- **Code** (everything not listed below): [MIT](LICENSE).
- **Thesis, slides, figures, hardware notes and measurement data** (the text and figures in
  `docs/thesis/`, `docs/assets/`, `docs/hardware/`, and the data in `results/`):
  [CC BY 4.0](LICENSES/CC-BY-4.0.txt).
- **Not covered by either:** the university and department logos in
  `docs/thesis/figures/common/`, which belong to their owners.

Third-party code keeps its own terms, also where this repository modifies it: the HQC
reference (`vendor/hqc-ref`), the FIPS 202 code and tiny-AES are public domain, and the
PQRV Keccak in `experiments/EXP-keccak-scalar-opt/` is MIT, © 2024 Jipeng Zhang.
