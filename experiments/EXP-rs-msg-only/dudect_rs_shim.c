/* experiments/EXP-rs-msg-only/dudect_rs_shim.c — RS-decoder dudect target.
 * tests/ct/dudect/dudect_polymul.c is compiled with -Dvect_mul=rs_dudect_target,
 * so its fixed-vs-random operand a (VEC_N_SIZE_64 words >= 2 * PARAM_N1 bytes)
 * drives the received word and only this function is timed. Operand b is unused.
 *
 * Received word = c0 XOR e, where c0 is the RS codeword of a fixed public
 * message and e has an error at position i iff a[i] < RS_ERR_THR, with value
 * a[PARAM_N1 + i] | 1. RS_ERR_THR gives PARAM_DELTA / 2 errors on average,
 * so class B (uniform a) varies the number, positions and values of errors,
 * mostly within the correction capacity; class A repeats one fixed pattern.
 * The shim itself is branch-free and does the same work for both classes
 * (the encoding of the fixed message is recomputed in every call), so the
 * shipped decoder through the same shim is the reference.
 * The harness still prints target=vect_mul; the log file name carries the tag. */
#include <stdint.h>
#include <string.h>
#include "parameters.h"
#include "reed_solomon.h"
#include "ct_barrier.h"

#define RS_ERR_THR ((256u * PARAM_DELTA) / (2u * PARAM_N1))

void rs_dudect_target(uint64_t *o, const uint64_t *a, const uint64_t *b);

void rs_dudect_target(uint64_t *o, const uint64_t *a, const uint64_t *b) {
    (void)b;
    uint64_t m[CEIL_DIVIDE(PARAM_K, 8)] = {0};
    uint64_t c0[VEC_N1_SIZE_64] = {0};
    uint64_t r[VEC_N1_SIZE_64] = {0};
    uint8_t *mb = (uint8_t *)m, *cb = (uint8_t *)c0, *rb = (uint8_t *)r;
    const uint8_t *ab = (const uint8_t *)a;

    for (size_t i = 0; i < PARAM_K; i++) mb[i] = (uint8_t)(37u * i + 1u);
    reed_solomon_encode(c0, m);
    for (size_t i = 0; i < PARAM_N1; i++) {
        uint32_t lt = ((uint32_t)ab[i] - RS_ERR_THR) >> 31;   /* ab[i] < THR */
        uint8_t mask = (uint8_t)ct_barrier_u32(0u - lt);
        rb[i] = cb[i] ^ (uint8_t)((ab[PARAM_N1 + i] | 1u) & mask);
    }
    reed_solomon_decode(o, r);
}
