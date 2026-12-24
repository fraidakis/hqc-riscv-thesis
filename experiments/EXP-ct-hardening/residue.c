/* residue.c — what is left of the secrets on the stack after a KEM call?
 * Each operation runs on its own zero-filled thread stack; afterwards the whole stack is
 * searched for the secret support (32-bit entries, and the packed 16-bit lanes) and for the
 * unreduced products public * secret from vect_mul.
 * y: key generation and decapsulation. r2: encapsulation and decapsulation. */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "api.h"
#include "data_structures.h"
#include "gf2x.h"
#include "hqc.h"
#include "parameters.h"
#include "parsing.h"
#include "symmetric.h"
#include "vector.h"

#define STK (8u << 20)
static uint8_t pk[CRYPTO_PUBLICKEYBYTES], sk[CRYPTO_SECRETKEYBYTES], ct[CRYPTO_CIPHERTEXTBYTES];
static uint8_t k1[CRYPTO_BYTES], k2[CRYPTO_BYTES];
static uint8_t *stk;
static void *op_key(void *a) { (void)a; crypto_kem_keypair(pk, sk); return 0; }
static void *op_enc(void *a) { (void)a; crypto_kem_enc(ct, k1, pk); return 0; }
static void *op_dec(void *a) { (void)a; crypto_kem_dec(k2, ct, sk); return 0; }

static void run(void *(*f)(void *)) {
    pthread_attr_t at; pthread_t t;
    memset(stk, 0, STK);
    pthread_attr_init(&at);
    if (pthread_attr_setstack(&at, stk, STK) || pthread_create(&t, &at, f, 0)) { puts("thread error"); exit(2); }
    pthread_join(t, 0);
}
static int in(const uint64_t *v, uint64_t p) { return p < PARAM_N && ((v[p >> 6] >> (p & 63)) & 1); }

static void scan(const char *op, const char *what, const uint64_t *s, int w, const uint64_t *pub, const char *pn,
                 const uint64_t *known) {
    const uint32_t *u = (const uint32_t *)stk; const uint64_t *q = (const uint64_t *)stk;
    static uint8_t a[PARAM_N], b[PARAM_N];
    static uint64_t prod[VEC_N_SIZE_64];
    int na = 0, nb = 0, best = 0, tot = 0;
    memset(a, 0, sizeof a); memset(b, 0, sizeof b);
    for (size_t i = 0; i + 4 <= STK / 4; i++)      /* 4 consecutive 32-bit entries */
        if (in(s, u[i]) && in(s, u[i+1]) && in(s, u[i+2]) && in(s, u[i+3]))
            for (int k = 0; k < 4; k++) if (!a[u[i+k]]) { a[u[i+k]] = 1; na++; }
    for (size_t i = 0; i < STK / 8; i++) {         /* 4 lanes of one word */
        int ok = 1;
        for (int k = 0; k < 4; k++) ok &= in(s, (q[i] >> (16 * k)) & 0xFFFF);
        if (ok) for (int k = 0; k < 4; k++) { uint32_t p = (q[i] >> (16 * k)) & 0xFFFF; if (!b[p]) { b[p] = 1; nb++; } }
    }
    vect_mul(prod, pub, s);
    const int r = PARAM_N & 63, N = VEC_N_SIZE_64;
    for (size_t o = 0; o + 2 * N < STK / 8; o++) {
        int m = 0;
        for (int i = 0; i < N - 1; i++) {
            if (known && known[i] == prod[i]) continue;   /* word equals a public value */
            m += (q[o+i] ^ (q[o+i+N-1] >> r) ^ (q[o+i+N] << (64 - r))) == prod[i];
        }
        if (m > best) best = m;
    }
    for (int i = 0; i < N - 1; i++) tot += !(known && known[i] == prod[i]);
    printf("  %-7s %-3s 32-bit list %3d/%d  packed list %3d/%d  product %s*%s %3d/%d secret words\n", op, what, na, w, nb, w, pn, what, best, tot);
}

int main(void) {
    static uint64_t y[VEC_N_SIZE_64], r2[VEC_N_SIZE_64], h[VEC_N_SIZE_64], s[VEC_N_SIZE_64];
    static ciphertext_kem_t c;
    uint64_t m[PARAM_SECURITY_BYTES / 8] = {0};
    uint8_t hk[SEED_BYTES], kt[SHARED_SECRET_BYTES + SEED_BYTES];
    stk = aligned_alloc(65536, STK);
    run(op_key);
    hqc_dk_pke_from_string(y, sk + PUBLIC_KEY_BYTES);
    hqc_ek_pke_from_string(h, s, pk);
    scan("keygen", "y", y, PARAM_OMEGA, h, "h", s);        /* s = x + h*y */
    run(op_enc);
    hqc_c_kem_from_string(&c.c_pke, c.salt, ct);
    hqc_pke_decrypt(m, sk + PUBLIC_KEY_BYTES, &c.c_pke);
    hash_h(hk, pk); hash_g(kt, hk, (uint8_t *)m, c.salt);
    shake256_xof_ctx x = {0};
    xof_init(&x, kt + SHARED_SECRET_BYTES, SEED_BYTES);
    vect_sample_fixed_weight2(&x, r2, PARAM_OMEGA_R);
    scan("encaps", "r2", r2, PARAM_OMEGA_R, h, "h", c.c_pke.u); /* u = r1 + h*r2 */
    static uint64_t v[VEC_N_SIZE_64];                /* v = codeword + s*r2 + e, truncated */
    memcpy(v, c.c_pke.v, VEC_N1N2_SIZE_BYTES);
    scan("encaps", "r2", r2, PARAM_OMEGA_R, s, "s", v);
    run(op_dec);
    scan("decaps", "y", y, PARAM_OMEGA, c.c_pke.u, "u", 0);
    scan("decaps", "r2", r2, PARAM_OMEGA_R, s, "s", v);
    if (memcmp(k1, k2, sizeof k1)) { puts("shared secrets differ"); return 1; }
    return 0;
}
