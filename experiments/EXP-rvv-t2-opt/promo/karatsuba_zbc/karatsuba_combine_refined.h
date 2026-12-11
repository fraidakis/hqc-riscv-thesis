#ifndef HQC_KARATSUBA_COMBINE_REFINED_H
#define HQC_KARATSUBA_COMBINE_REFINED_H

/* karatsuba_combine_refined.h
 *
 * One-pass refined Karatsuba recombine, shared by the scalar_zb tree (every
 * node) and the vector_rvv tree (nodes n <= RVV_HYBRID_THRESHOLD = 29).
 * Called from the generated karatsuba_specialized_gen.h /
 * karatsuba_rvv_specialized_gen.h.
 */

#include <stddef.h>
#include <stdint.h>

/* scalar_combine_refined: one-pass refined Karatsuba combine, in place.
 * On entry r[0..2n0) = z0, r[2n0..2n0+2n1) = z2, zm[0..2n0) = zmid.
 *   t        = z0[n0+i] ^ z2[i]
 *   r[n0+i]  = t ^ z0[i]     ^ zmid[i]
 *   r[2n0+i] = t ^ z2[n0+i] ^ zmid[n0+i]
 * Reads r[0..4n0), writes r[n0..3n0). Iteration i reads r[i], r[n0+i],
 * r[2n0+i], r[3n0+i] and writes only r[n0+i], r[2n0+i]; no later iteration
 * reads those, so no save is needed. z2 has 2n1 words: r[3n0+i] is part of
 * it only while n0+i < 2n1. */
static __attribute__((always_inline)) inline
void scalar_combine_refined(uint64_t * __restrict__ r,
                            const uint64_t * __restrict__ zm,
                            size_t n0, size_t n1)
{
    const size_t m = 2 * n1 - n0;
    uint64_t *r1 = r + n0, *r2 = r + 2 * n0;
    const uint64_t *r3 = r + 3 * n0, *zh = zm + n0;
    for (size_t i = 0; i < m; i++) {
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i] ^ zm[i];
        uint64_t y = t ^ r3[i] ^ zh[i];
        r1[i] = x;
        r2[i] = y;
    }
    for (size_t i = m; i < n0; i++) {
        uint64_t t = r1[i] ^ r2[i];
        uint64_t x = t ^ r[i] ^ zm[i];
        uint64_t y = t ^ zh[i];
        r1[i] = x;
        r2[i] = y;
    }
}

#endif /* HQC_KARATSUBA_COMBINE_REFINED_H */
