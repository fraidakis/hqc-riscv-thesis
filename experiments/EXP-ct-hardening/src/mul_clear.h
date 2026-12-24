/* mul_clear.h — vect_mul = shipped vect_mul + clearing of its dead stack frame.
 * unreduced[2n] holds the full product (u*y in decryption, u public) and tmp_buf[] the
 * Karatsuba operand sums. clear_frame() is called from the same depth as the shipped
 * function, so its buffer covers both arrays and the frames of the recursion below them.
 * It clears all of tmp_buf, also the part the tree never touches: an upper bound on the cost.
 */
#include "crypto_memset.h"

__attribute__((noinline)) void vect_mul_inner(uint64_t *o, const uint64_t *a, const uint64_t *b);
void vect_mul(uint64_t *o, const uint64_t *a, const uint64_t *b);

static __attribute__((noinline)) void clear_frame(void) {
    uint64_t dead[2 * VEC_N_SIZE_64 + TMP_BUFFER_WORDS + 256];
    memset_zero(dead, sizeof dead);
}

void vect_mul(uint64_t *o, const uint64_t *a, const uint64_t *b) {
    vect_mul_inner(o, a, b);
    clear_frame();
}
