/* experiments/dropped/EXP-karatsuba-kway/eqcheck.c (copy of EXP-zbc-regleaf/eqcheck.c) — vect_mul
 * of a plan (renamed vm_x) vs shipped scalar_zb (renamed vm_ref) on random
 * inputs, incl. all-ones and sparse edge cases. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "parameters.h"
#include "hqc_parameters.h"
void vm_x(uint64_t *o, const uint64_t *a, const uint64_t *b);
void vm_ref(uint64_t *o, const uint64_t *a, const uint64_t *b);
static uint64_t s = 0x9E3779B97F4A7C15ull;
static uint64_t rnd(void) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
int main(void) {
    static uint64_t a[VEC_N_SIZE_64], b[VEC_N_SIZE_64], o1[VEC_N_SIZE_64], o2[VEC_N_SIZE_64];
    const int T = 1000;
    for (int t = 0; t < T; t++) {
        for (int i = 0; i < VEC_N_SIZE_64; i++) {
            a[i] = t == 0 ? ~0ull : (t == 1 ? (i == 0) : rnd());
            b[i] = t == 0 ? ~0ull : (t == 1 ? rnd() : rnd());
        }
        a[VEC_N_SIZE_64 - 1] &= HQC_PARAM_LAST_WORD_MASK_64;
        b[VEC_N_SIZE_64 - 1] &= HQC_PARAM_LAST_WORD_MASK_64;
        vm_x(o1, a, b); vm_ref(o2, a, b);
        if (memcmp(o1, o2, sizeof o1)) { printf("MISMATCH at trial %d\n", t); return 1; }
    }
    printf("OK %d/%d\n", T, T);
    return 0;
}
