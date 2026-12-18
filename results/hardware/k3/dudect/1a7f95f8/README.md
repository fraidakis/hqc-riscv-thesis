# dudect on the K3 X100, commit 1a7f95f8

The stock runs were made on 2026-12-15, 21:21–21:30 Athens, by `scripts/bench/run_final_k3.sh` step 2d, and the fixed-SK runs on 21:32–22:22 Athens. Setup:
- `make -f Makefile.hw SUITE=dudect MODE=publish N_MAX=1000000 BATCH_SIZE=10000` with the track's `DECODE`
- cores 3 and 7, one job per core
- threshold |t| < 4.5

| Target | Variants × levels | Result |
|---|---|---|
| `vect_mul` (`dudect_polymul_*`) | scalar_zb, vector_rvv, vector_zvk × 128/192/256 | **no leakage**, all 9 at n = 1,000,000 (max \|t\| = 1.91) |
| `crypto_kem_dec`, stock harness (`dudect_kem_*`) | same | LEAKAGE DETECTED at n = 10,000 in all 9 (\|t\| 7.6–60.8) |
| `crypto_kem_dec`, fixed secret key (`dudect_kemfsk_*`, `-DDUDECT_KEM_FIXED_SK=1`) | same | **no leakage**, all 9 at n = 1,000,000 (max \|t\| = 2.18) |

**The stock KEM runs are not evidence of a leak in the code.** The stock harness compares a fixed secret key with random secret keys. Decapsulation re-expands the secret key from its seed, and the keygen support sampler loops until it has w distinct in-range values. So its iteration count differs from key to key, independently of the support it returns. Fixed and random keys therefore differ in time even for constant-time code. This is the "number of rejected candidates in key generation" difference that the constant-time discussion already names.
- All three variants show it, including the scalar one, and they show it with the same sign at each level.
- It is largest at HQC-192, where the zero-seed fixed key is far from the average iteration count.
- See `experiments/EXP-rm-swar/notes.md` (stock vs `kemfsk` test).

The meaningful KEM test keeps the secret key fixed and only re-encapsulates (`-DDUDECT_KEM_FIXED_SK=1`, logs `dudect_kemfsk_*`), so only the ciphertext, and with it everything the decoder sees, varies between the classes. It passes for all three implementations at all levels. It was built with the same flags as the stock runs plus the define (each variant's Makefile.hw `EXTRA_CFLAGS` restated on the command line).
