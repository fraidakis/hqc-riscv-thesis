/* experiments/EXP-rm-rvv-batch/eqcheck.c — batched RVV reed_muller_decode vs the
 * shipped decoder, in one TU. Builds on the K3 (or any rv64gcv host):
 *   gcc -O3 -march=rv64gcv_zbc_zba -DSECURITY_LEVEL=L -DHQC_L <vendor -I paths> \
 *       -Isrc/common experiments/EXP-rm-rvv-batch/eqcheck.c
 * Inputs per level: all-zero and all-one words, uniform random words, and
 * encoded random messages with i.i.d. bit flips at rates 0.05..0.50 (the
 * decoder's real operating range, plus near-ties at high noise).
 * Prints "OK <n>" or the first mismatch, and exits non-zero on mismatch. */
#include "reed_muller_rvv_batch.c"
#include <stdio.h>
#include <stdlib.h>

static uint64_t rs = 0x9e3779b97f4a7c15u;
static uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

static uint64_t cdw[VEC_N1N2_SIZE_64], m_ref[VEC_N1_SIZE_64], m_new[VEC_N1_SIZE_64], msg[VEC_N1_SIZE_64];

static int check(const char *what, int n) {
    memset(m_ref, 0, sizeof m_ref);
    memset(m_new, 0, sizeof m_new);
    reed_muller_decode_shipped(m_ref, cdw);
    reed_muller_decode(m_new, cdw);
    if (memcmp(m_ref, m_new, VEC_N1_SIZE_BYTES)) {
        const uint8_t *a = (const uint8_t *)m_ref, *b = (const uint8_t *)m_new;
        for (int i = 0; i < VEC_N1_SIZE_BYTES; i++)
            if (a[i] != b[i]) {
                printf("MISMATCH %s #%d byte %d: shipped %u new %u\n", what, n, i, a[i], b[i]);
                break;
            }
        return 1;
    }
    return 0;
}

int main(void) {
    int n = 0;
    memset(cdw, 0, sizeof cdw);
    if (check("zero", n++)) return 1;
    memset(cdw, 0xff, sizeof cdw);
    if (check("ones", n++)) return 1;
    for (int r = 0; r < 2000; r++) {
        for (size_t i = 0; i < VEC_N1N2_SIZE_64; i++) cdw[i] = rnd();
        if (check("random", n++)) return 1;
    }
    for (int r = 0; r < 4000; r++) {
        for (size_t i = 0; i < VEC_N1_SIZE_64; i++) msg[i] = rnd();
        memset(cdw, 0, sizeof cdw);
        reed_muller_encode(cdw, msg);
        /* flip rate (r % 10 + 1) / 20 : 0.05 .. 0.50 */
        uint32_t thr = (uint32_t)(((uint64_t)(r % 10 + 1) << 32) / 20);
        for (size_t i = 0; i < PARAM_N1N2; i++)
            if ((uint32_t)rnd() < thr) cdw[i / 64] ^= UINT64_C(1) << (i % 64);
        if (check("noisy", n++)) return 1;
    }
    printf("OK %d\n", n);
    return 0;
}
