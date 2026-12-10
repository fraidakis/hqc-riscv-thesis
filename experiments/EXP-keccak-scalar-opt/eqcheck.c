/* experiments/EXP-keccak-scalar-opt/eqcheck.c — fips202_opt.c (cfg macros)
 * vs the unmodified vendor fips202.c, through the incremental API HQC uses
 * (SHAKE128/256 init/absorb/finalize/squeeze, SHA3-256/512 init/absorb/finalize).
 *
 * Each test draws a message length (0..6000 bytes, edges around the rate
 * included), a source misalignment (0..7), and a random split into absorb
 * calls; for SHAKE also an output length and a random split into squeeze calls
 * at a random destination misalignment. Both implementations get the same
 * calls. Build (see run_eqcheck.sh):
 *   cc -O2 -I<vendor fips202 dir> [cfg -D...] eqcheck.c fips202_opt.c ref.o
 * where ref.o = vendor fips202.c compiled with -include ref_rename.h.
 * Prints "OK <n>" or the first mismatch, and exits non-zero on mismatch. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fips202.h"

void ref_shake128_inc_init(shake128incctx *state);
void ref_shake128_inc_absorb(shake128incctx *state, const uint8_t *input, size_t inlen);
void ref_shake128_inc_finalize(shake128incctx *state);
void ref_shake128_inc_squeeze(uint8_t *output, size_t outlen, shake128incctx *state);
void ref_shake256_inc_init(shake256incctx *state);
void ref_shake256_inc_absorb(shake256incctx *state, const uint8_t *input, size_t inlen);
void ref_shake256_inc_finalize(shake256incctx *state);
void ref_shake256_inc_squeeze(uint8_t *output, size_t outlen, shake256incctx *state);
void ref_sha3_256_inc_init(sha3_256incctx *state);
void ref_sha3_256_inc_absorb(sha3_256incctx *state, const uint8_t *input, size_t inlen);
void ref_sha3_256_inc_finalize(uint8_t *output, sha3_256incctx *state);
void ref_sha3_512_inc_init(sha3_512incctx *state);
void ref_sha3_512_inc_absorb(sha3_512incctx *state, const uint8_t *input, size_t inlen);
void ref_sha3_512_inc_finalize(uint8_t *output, sha3_512incctx *state);

static uint64_t rs = 0x9e3779b97f4a7c15u;
static uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

#define MAXLEN 6000
static _Alignas(8) uint8_t msg[MAXLEN + 8];
static _Alignas(8) uint8_t out_ref[4096 + 8], out_new[4096 + 8];

/* Length near a multiple of the rate half the time, uniform otherwise. */
static size_t pick_len(size_t max, size_t rate) {
    if (rnd() & 1) {
        size_t k = rnd() % (max / rate + 1), d = rnd() % 17;
        size_t v = k * rate + d;
        v = v >= 8 ? v - 8 : 0;
        return v > max ? max : v;
    }
    return rnd() % (max + 1);
}

/* Next chunk: 0, 1..15, or up to 2 rates; never past `left`. */
static size_t pick_chunk(size_t left, size_t rate) {
    size_t c;
    switch (rnd() % 4) {
    case 0: c = rnd() % 2; break;
    case 1: c = 1 + rnd() % 15; break;
    default: c = rnd() % (2 * rate + 1); break;
    }
    return c > left ? left : c;
}

enum { SHAKE128, SHAKE256, SHA3_256, SHA3_512, NALG };
static const char *names[NALG] = {"shake128", "shake256", "sha3_256", "sha3_512"};
static const size_t rates[NALG] = {SHAKE128_RATE, SHAKE256_RATE, SHA3_256_RATE, SHA3_512_RATE};

static int run_one(int alg, int n) {
    size_t rate = rates[alg];
    size_t len = pick_len(MAXLEN, rate), soff = rnd() % 8, doff = rnd() % 8;
    const uint8_t *m = msg + soff;
    for (size_t i = 0; i < len; i++) msg[soff + i] = (uint8_t)rnd();
    shake128incctx a128, b128;
    shake256incctx a256, b256;
    sha3_256incctx h256a, h256b;
    sha3_512incctx h512a, h512b;
    size_t outlen = 0;
    switch (alg) {
    case SHAKE128: ref_shake128_inc_init(&a128); shake128_inc_init(&b128); break;
    case SHAKE256: ref_shake256_inc_init(&a256); shake256_inc_init(&b256); break;
    case SHA3_256: ref_sha3_256_inc_init(&h256a); sha3_256_inc_init(&h256b); break;
    case SHA3_512: ref_sha3_512_inc_init(&h512a); sha3_512_inc_init(&h512b); break;
    }
    size_t done = 0;
    do { /* at least one call; zero-length chunks are drawn too */
        size_t c = pick_chunk(len - done, rate);
        switch (alg) {
        case SHAKE128: ref_shake128_inc_absorb(&a128, m + done, c); shake128_inc_absorb(&b128, m + done, c); break;
        case SHAKE256: ref_shake256_inc_absorb(&a256, m + done, c); shake256_inc_absorb(&b256, m + done, c); break;
        case SHA3_256: ref_sha3_256_inc_absorb(&h256a, m + done, c); sha3_256_inc_absorb(&h256b, m + done, c); break;
        case SHA3_512: ref_sha3_512_inc_absorb(&h512a, m + done, c); sha3_512_inc_absorb(&h512b, m + done, c); break;
        }
        done += c;
    } while (done < len);
    memset(out_ref, 0, sizeof out_ref);
    memset(out_new, 0, sizeof out_new);
    switch (alg) {
    case SHA3_256:
        ref_sha3_256_inc_finalize(out_ref + doff, &h256a);
        sha3_256_inc_finalize(out_new + doff, &h256b);
        outlen = 32;
        break;
    case SHA3_512:
        ref_sha3_512_inc_finalize(out_ref + doff, &h512a);
        sha3_512_inc_finalize(out_new + doff, &h512b);
        outlen = 64;
        break;
    default:
        if (alg == SHAKE128) { ref_shake128_inc_finalize(&a128); shake128_inc_finalize(&b128); }
        else { ref_shake256_inc_finalize(&a256); shake256_inc_finalize(&b256); }
        outlen = pick_len(4096, rate);
        for (size_t done = 0; done < outlen;) {
            size_t c = pick_chunk(outlen - done, rate);
            if (alg == SHAKE128) {
                ref_shake128_inc_squeeze(out_ref + doff + done, c, &a128);
                shake128_inc_squeeze(out_new + doff + done, c, &b128);
            } else {
                ref_shake256_inc_squeeze(out_ref + doff + done, c, &a256);
                shake256_inc_squeeze(out_new + doff + done, c, &b256);
            }
            done += c;
        }
        /* The leftover-byte counters must agree too (they steer later calls). */
        if ((alg == SHAKE128 && a128.ctx[25] != b128.ctx[25]) ||
            (alg == SHAKE256 && a256.ctx[25] != b256.ctx[25])) {
            printf("MISMATCH %s #%d: leftover counter (len %zu, out %zu)\n", names[alg], n, len, outlen);
            return 1;
        }
        break;
    }
    if (memcmp(out_ref, out_new, sizeof out_ref)) {
        for (size_t i = 0; i < sizeof out_ref; i++)
            if (out_ref[i] != out_new[i]) {
                printf("MISMATCH %s #%d: byte %zu (len %zu soff %zu, out %zu doff %zu)\n", names[alg], n, i,
                       len, soff, outlen, doff);
                break;
            }
        return 1;
    }
    return 0;
}

int main(void) {
    int n = 0;
    for (int r = 0; r < 4000; r++, n++)
        if (run_one((int)(rnd() % NALG), n)) return 1;
    printf("OK %d\n", n);
    return 0;
}
