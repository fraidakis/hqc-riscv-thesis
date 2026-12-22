<!-- Keccak steps inside the KEM, K3 X100, 2026-12-22 16:19 Athens. kem_split column "keccak" (all SHAKE256 and
     SHA3-512 calls of keypair + encaps + decaps), N_ITER=30, 4 interleaved rounds on cores 3 and 7, median.
     Built and run by experiments/EXP-ref-official/k3_keccak.sh:
       REF     scalar_ref: vendor fips202.c, rv64gc
       +Zbb    REF with Zbb on the permutation only
       +sched  +Zbb and optimize("no-schedule-insns") on the permutation = the shipped permutation
       Scalar  scalar_zb: +sched with the word-wise absorb/squeeze (src/common/fips202_zbb.c)
     Replaces keccak-steps-1a7f95f8.md for the paper: that benchmark (bench_hw_keccak) also times the
     fixed-weight samplers, which hides part of the gain, and its baseline was built with Zbs/Zbc. -->
# Keccak steps on the K3 X100 (stage time inside the KEM)

Cycles / instructions per KEM:

| L | REF | +Zbb | +sched | Scalar |
|---|---|---|---|---|
| 128 | 476,470 / 1,531,144 | 282,558 / 967,285 | 245,128 / 836,860 | 174,356 / 603,121 |
| 192 | 917,724 / 2,950,914 | 541,214 / 1,863,186 | 469,148 / 1,611,586 | 332,764 / 1,152,570 |
| 256 | 1,409,812 / 4,532,968 | 831,384 / 2,865,385 | 722,192 / 2,479,660 | 505,866 / 1,762,761 |

Speedup, cycles / instructions:

| L | Zbb alone | scheduling | permutation (both) | word-wise | total |
|---|---|---|---|---|---|
| 128 | 1.69 / 1.58 | 1.15 / 1.16 | 1.94 / 1.83 | 1.41 / 1.39 | 2.73 / 2.54 |
| 192 | 1.70 / 1.58 | 1.15 / 1.16 | 1.96 / 1.83 | 1.41 / 1.40 | 2.76 / 2.56 |
| 256 | 1.70 / 1.58 | 1.15 / 1.16 | 1.95 / 1.83 | 1.43 / 1.41 | 2.79 / 2.57 |
