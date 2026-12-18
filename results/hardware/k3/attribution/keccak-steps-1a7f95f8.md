<!-- Keccak step split on the K3 X100, 2026-12-18. Sources as at 1a7f95f8 (checkout 2ad16574,
     whose Keccak and bench sources are unchanged). bench_hw_keccak (Makefile.hw SUITE=bench
     MODE=publish POLYMUL=scalar_zb, N=10000 per run), 5 interleaved rounds on each of cores 3 and 7,
     order shuffled per round. Median over the 10 per-run medians; instret per run (deterministic).
       ref: vendor fips202.c, KECCAK_MARCH=rv64gc_zbc_zbs (no Zbb)   = run_bench.sh --keccak ref
       zbb: vendor fips202.c, KECCAK_MARCH=rv64gc_zbc_zbb_zbs
       opt: src/common/fips202_zbb.c (word-wise absorb/squeeze, Zbb on the permutation) = --keccak opt
     ref and opt match hw_keccak_{ref,opt}_latest.csv within 0.7%. -->
# Keccak steps on the K3 X100 (1a7f95f8 sources)

| L | ref cycles | zbb cycles | opt cycles | ref instret | zbb instret | opt instret | Zbb step cyc / instr | word-wise step cyc / instr | opt min-max spread |
|---|---|---|---|---|---|---|---|---|---|
| 128 | 362,298 | 256,592 | 198,045 | 1,142,525 | 837,585 | 632,718 | 1.41 / 1.36 | 1.30 / 1.32 | 0.15% |
| 192 | 824,941 | 602,034 | 483,497 | 2,540,997 | 1,939,596 | 1,534,393 | 1.37 / 1.31 | 1.25 / 1.26 | 0.05% |
| 256 | 1,404,139 | 1,082,538 | 898,652 | 4,396,755 | 3,462,953 | 2,825,482 | 1.30 / 1.27 | 1.20 / 1.23 | 0.07% |
