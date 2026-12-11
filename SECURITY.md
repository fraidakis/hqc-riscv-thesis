# Security Policy

## Scope and status

This repository is research code for a thesis. It is **not intended for
production use** and has not been independently audited. The HQC reference
implementation it builds on is vendored unmodified as the `vendor/hqc-ref`
submodule. Report bugs in that code to the HQC team
(<https://pqc-hqc.org>), not here.

Reports are welcome for code in this repository, in particular for:

- **Constant-time violations** in the optimized variants (`scalar_zb`,
  `vector_rvv`, `vector_zvk`): secret-dependent branches, memory addresses, or
  instructions whose latency depends on their operands. This includes leaks that
  the compiler introduces, or that appear only on specific hardware.
- **Correctness bugs** that make encapsulation or decapsulation disagree with the
  NIST known-answer tests, or that could be triggered by a malformed ciphertext.
- **Problems in the CI workflows** (`.github/`), such as script injection.

## Reporting a vulnerability

Please report privately through GitHub's
[private vulnerability reporting](https://github.com/fraidakis/hqc-riscv-thesis/security/advisories/new)
rather than opening a public issue.

Helpful details: the variant and security level (`hqc128`/`192`/`256`), the
compiler and `-march` string, the platform (Spike, QEMU, gem5 or hardware),
and a reproducer or a trace showing the leak.
