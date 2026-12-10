/* experiments/EXP-keccak-scalar-opt/ref_rename.h — force-included (-include)
 * when compiling the unmodified vendor fips202.c for eqcheck, so its public
 * API becomes ref_* and links next to fips202_opt.c. */
#define shake128_absorb ref_shake128_absorb
#define shake128_squeezeblocks ref_shake128_squeezeblocks
#define shake128_inc_init ref_shake128_inc_init
#define shake128_inc_absorb ref_shake128_inc_absorb
#define shake128_inc_finalize ref_shake128_inc_finalize
#define shake128_inc_squeeze ref_shake128_inc_squeeze
#define shake256_absorb ref_shake256_absorb
#define shake256_squeezeblocks ref_shake256_squeezeblocks
#define shake256_inc_init ref_shake256_inc_init
#define shake256_inc_absorb ref_shake256_inc_absorb
#define shake256_inc_finalize ref_shake256_inc_finalize
#define shake256_inc_squeeze ref_shake256_inc_squeeze
#define shake128 ref_shake128
#define shake256 ref_shake256
#define sha3_256_inc_init ref_sha3_256_inc_init
#define sha3_256_inc_absorb ref_sha3_256_inc_absorb
#define sha3_256_inc_finalize ref_sha3_256_inc_finalize
#define sha3_256 ref_sha3_256
#define sha3_384_inc_init ref_sha3_384_inc_init
#define sha3_384_inc_absorb ref_sha3_384_inc_absorb
#define sha3_384_inc_finalize ref_sha3_384_inc_finalize
#define sha3_384 ref_sha3_384
#define sha3_512_inc_init ref_sha3_512_inc_init
#define sha3_512_inc_absorb ref_sha3_512_inc_absorb
#define sha3_512_inc_finalize ref_sha3_512_inc_finalize
#define sha3_512 ref_sha3_512
