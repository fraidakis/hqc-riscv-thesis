# Constant-time tests

- [`dudect/`](dudect/) — statistical timing tests (dudect Welch t-test) for the
  polymul and the full KEM, built with `make -f Makefile.hw SUITE=dudect` and run
  on hardware. This is the CT evidence used for promotion.
- [`valgrind/`](valgrind/) — Valgrind Memcheck ("ctgrind") harness driven by
  `scripts/ci/check_ct.sh`. Only the native `scalar_ref` build can run under it;
  see its README for why it does not cover the RISC-V variants.
