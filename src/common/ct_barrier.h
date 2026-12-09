/* src/common/ct_barrier.h
 *
 * Value barrier for constant-time selects.
 *
 * A mask built from a comparison, such as -(a > b), lets the compiler prove the
 * mask is 0 or all-ones, and GCC then sometimes turns
 * (mask & x) | (~mask & y) back into a branch. The empty asm hides the value
 * from the optimizer, so the select stays branch-free. It emits no
 * instructions.
 *
 * An output-side barrier alone is not always enough: for a narrow input (e.g.
 * a uint8_t error flag) GCC may build -(x != 0) with a branch before the
 * barrier, and a mask that is only input-hidden can still be recognised as
 * 0/-1 and used to unswitch a loop. ct_mask_nonzero_u32 does both sides.
 *
 * Found by the Spike trace check (scripts/test/run_ct_trace.sh), which
 * catches the branches this prevents.
 */

#ifndef HQC_CT_BARRIER_H
#define HQC_CT_BARRIER_H

#include <stdint.h>

static inline uint32_t ct_barrier_u32(uint32_t x)
{
    __asm__ volatile("" : "+r"(x));
    return x;
}

/* All-ones if x != 0, else 0, without a branch. Barriers on both sides: on
 * the input so GCC cannot build the mask with a branch, on the output so it
 * cannot unswitch a loop on the (loop-invariant) mask. */
static inline uint32_t ct_mask_nonzero_u32(uint32_t x)
{
    x = ct_barrier_u32(x);
    return ct_barrier_u32(-((x | -x) >> 31));
}

#endif /* HQC_CT_BARRIER_H */
