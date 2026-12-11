/* experiments/EXP-rm-rvv-batch/dudect_rm_shim.c — RM-only dudect target (as EXP-rm-swar).
 * tests/ct/dudect/dudect_polymul.c is compiled with -Dvect_mul=rm_dudect_target,
 * so its fixed-vs-random operand a (VEC_N_SIZE_64 >= VEC_N1N2_SIZE_64 words) is
 * the received word and only reed_muller_decode is timed. Operand b is unused.
 * The harness still prints target=vect_mul; the log file name carries the tag. */
#include <stdint.h>
#include "parameters.h"
#include "reed_muller.h"

void rm_dudect_target(uint64_t *o, const uint64_t *a, const uint64_t *b);

void rm_dudect_target(uint64_t *o, const uint64_t *a, const uint64_t *b) {
    (void)b;
    reed_muller_decode(o, a);
}
