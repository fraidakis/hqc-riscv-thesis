# Constant-time tests

Two checks, covering different things:

- [`trace/`](trace/) — Spike trace-equivalence check: every trial of polymul,
  keypair, encaps and decaps must execute the same PCs and memory addresses
  (vector accesses per element). Deterministic, covers all variants and VLENs,
  catches secret-dependent branches, loop bounds, `vl` and addresses, including
  ones the compiler introduces. Run with `scripts/test/run_ct_trace.sh`.
- [`dudect/`](dudect/) — statistical timing test (dudect Welch t-test) of the
  polymul and of decapsulation on the K3. It covers what the trace cannot:
  operand-dependent instruction latency of the hardware (e.g. `clmul`,
  `vclmul`). Built with `make -f Makefile.hw SUITE=dudect`.
