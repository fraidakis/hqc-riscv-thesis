/* experiments/EXP-support-rvv/dudect_support_shim.c — support-write-only dudect target.
 * tests/ct/dudect/dudect_polymul.c is compiled with -Dvect_mul=support_dudect_target, so its
 * fixed-vs-random operand a becomes the support: entry j = (a32[j] * PARAM_N) >> 32 (the
 * multiply-shift of vect_generate_random_support2, constant-time; no division), weight
 * PARAM_OMEGA_R (r1, r2, e in encaps and in the decaps re-encryption). The output is zeroed
 * and vect_write_support_to_vector writes the support into it. Operand b is unused. The
 * conversion is inside the timed region but costs the same for every operand.
 * The harness still prints target=vect_mul; the log file name carries the tag. */
#include <stdint.h>
#include <string.h>
#include "parameters.h"
#include "vector.h"

void support_dudect_target(uint64_t *o, const uint64_t *a, const uint64_t *b);

void support_dudect_target(uint64_t *o, const uint64_t *a, const uint64_t *b) {
    uint32_t sup[PARAM_OMEGA_R];
    const uint32_t *a32 = (const uint32_t *)a;
    (void)b;
    for (size_t j = 0; j < PARAM_OMEGA_R; j++) {
        sup[j] = (uint32_t)(((uint64_t)a32[j] * PARAM_N) >> 32);
    }
    memset(o, 0, VEC_N_SIZE_64 * sizeof(uint64_t));
    vect_write_support_to_vector(o, sup, PARAM_OMEGA_R);
}
