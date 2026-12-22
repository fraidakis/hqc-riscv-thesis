# NIST KATs on the K3 X100

Run on 2026-12-22, 15:44 Athens, natively on the K3 (GCC 15.2.0, Bianbu
15.2.0-16ubuntu1bb5). The KEM sources are those of commit 1a7f95f8, the final
timing round.

```bash
make -f Makefile.hw SUITE=kat run_all
```

Each run generates 100 key pairs, encapsulations and decapsulations from the
seeds of the official `.rsp` files and compares the public key, secret key,
ciphertext and shared secret byte for byte. The Spike KATs
(`scripts/test/run_kat.sh`) use the same runner and make the same comparison.

| Implementation | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| scalar_ref | 100/100 | 100/100 | 100/100 |
| scalar_zb | 100/100 | 100/100 | 100/100 |
| vector_rvv | 100/100 | 100/100 | 100/100 |
| vector_zvk | 100/100 | 100/100 | 100/100 |

Log: `kat_latest.txt` (the 12 configurations were run in parallel).

**Same code as the benchmark.** Every KEM source file, compiled with the flags
of the KAT build and with those of the KEM benchmark (`SUITE=bench
MODE=publish`), gives byte-identical objects (159 pairs over the 12
configurations).
