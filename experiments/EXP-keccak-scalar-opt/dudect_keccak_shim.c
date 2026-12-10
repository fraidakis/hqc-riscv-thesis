/* experiments/EXP-keccak-scalar-opt/dudect_keccak_shim.c — Keccak-only dudect target.
 * tests/ct/dudect/dudect_polymul.c is compiled with -Dvect_mul=keccak_dudect_target,
 * so its fixed-vs-random operand a (VEC_N_SIZE_64 words) is the secret input and
 * only SHAKE256 is timed. Operand b is unused. The harness still prints
 * target=vect_mul; the log file name carries the test and tag.
 *
 * One call covers every path of fips202_opt.c that HQC uses (H = KD_HALF is a
 * multiple of 8, so `in`/`out` + H are 8-byte aligned):
 *   1. absorb H-1 bytes from an aligned buffer: word path, then a partial last lane;
 *   2. absorb from a misaligned buffer while the state sits mid-lane: head bytes,
 *      then lanes assembled from bytes;
 *   3. squeeze H-7 bytes into a misaligned buffer: byte-stored lanes, ends mid-lane;
 *   4. squeeze into an aligned buffer starting mid-lane: head bytes, then word path;
 *   with several full-block permutations in between.
 * All lengths and offsets are fixed, so only the data differs between the classes. */
#include <stddef.h>
#include <stdint.h>
#include "fips202.h"
#include "parameters.h"

#define KD_BYTES  (VEC_N_SIZE_64 * 8)
#define KD_HALF   ((VEC_N_SIZE_64 / 2) * 8)

void keccak_dudect_target(uint64_t *o, const uint64_t *a, const uint64_t *b);

void keccak_dudect_target(uint64_t *o, const uint64_t *a, const uint64_t *b) {
    (void)b;
    shake256incctx ctx;
    const uint8_t *in = (const uint8_t *)a;
    uint8_t *out = (uint8_t *)o;

    shake256_inc_init(&ctx);
    shake256_inc_absorb(&ctx, in, KD_HALF - 1);                          /* 1 */
    shake256_inc_absorb(&ctx, in + KD_HALF + 3, KD_BYTES - KD_HALF - 3); /* 2 */
    shake256_inc_finalize(&ctx);
    shake256_inc_squeeze(out + 5, KD_HALF - 7, &ctx);                    /* 3 */
    shake256_inc_squeeze(out + KD_HALF, KD_BYTES - KD_HALF, &ctx);       /* 4 */
}
