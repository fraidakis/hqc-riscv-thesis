# Tool versions

Exact versions of the tools behind the published results (thesis, paper, deck).
Compiler and simulator versions change the measured numbers, so update this
file whenever a tool used for results is rebuilt or upgraded.

Recorded 2026-12-10.

## Simulation builds (Spike)

| Tool | Version | Commit | Notes |
|---|---|---|---|
| riscv64-unknown-elf-gcc | 15.2.0 | gcc `5115c7e447fc` | compiler of all simulation builds since 2026-06-23 (`riscv-gcc.cmake`); riscv-gnu-toolchain `f27c68dd6321` (2026-04-04); binutils `49d4d3fafa4e`, newlib `5e5e51f1dc56` |
| Spike (riscv-isa-sim) | 1.1.1-dev | `770ce31f7543` (2026-04-15) | built by `build-spike.sh` (pinned there) with `-O3 -march=native`; CI builds the same commit |
| CMake | 3.28.3 | | ≥ 3.21 required |
| Clang/LLVM | 21.1.1 | llvm-project `5a86dc996c26` | optional alternative (`riscv-clang.cmake`); default before 2026-06-23 |

Toolchain prefix: `$RISCV` from `toolchain/toolchain.env`.

Full commit hashes:

- llvm-project `5a86dc996c26299de63effc927075dcbfb924167`
- riscv-gnu-toolchain `f27c68dd632102a1eab85d97a90f3cdc4e90350c`
- riscv-isa-sim `770ce31f7543f57472b35e66600085ea81184bb2`

CI (`.github/actions/setup-riscv-env`) uses the riscv-gnu-toolchain release
`2026.10.29` prebuilt tarball (GCC 16.1.0) and Spike `770ce31f7543`. It checks
correctness only, so its GCC does not need to match the one above.

## Hardware: SpacemiT K3 X100 (`cloudv`)

| Item | Version |
|---|---|
| OS | Bianbu 4.0.7 |
| Kernel | 6.18.3-generic |
| GCC (native) | 15.2.0 (Bianbu 15.2.0-16ubuntu1bb5) |
| glibc | 2.43 |
| Build | `Makefile.hw`, `-O3 -static` |

`/proc/cpuinfo` ISA string:
`rv64imafdcvh_zicbom_zicbop_zicboz_zicntr_zicond_zicsr_zifencei_zihintntl_zihintpause_zihpm_zimop_zaamo_zalrsc_zawrs_zfa_zfbfmin_zfh_zfhmin_zca_zcb_zcd_zcmop_zba_zbb_zbc_zbs_zkt_zvbb_zvbc_zve32f`

## gem5 (`kronos`)

| Item | Version |
|---|---|
| gem5 | v26.0.0.0, commit `fed0e07e930fecf1e73dce94dd44e69a5bf70c46` (2026-10-21), `build/RISCV/gem5.opt` |
| Cross-compiler | riscv64-unknown-linux-gnu-gcc 16.1.0 (gcc `6afcc4f6d`), `-O3 -static` |
| Configuration | O3 4-wide, SE mode, 1.5 GHz, VLEN 256 |

## Python (analysis scripts and figures)

Python 3.12.3 (3.10+ required). Packages are listed in `requirements.txt`
at the repository root, as minimum versions set to the tested ones.
