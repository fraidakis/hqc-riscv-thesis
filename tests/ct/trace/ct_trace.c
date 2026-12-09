/* tests/ct/trace/ct_trace.c
 *
 * Spike trace-equivalence harness for constant-time checking.
 *
 * Runs each target operation several times on different secret inputs,
 * each call bracketed by ct_trace_begin() / ct_trace_end(). The driver
 * (scripts/test/ct_trace_check.py) runs this ELF under
 * `spike --log-commits`, cuts the commit log into one segment per call and
 * requires every segment of an operation to have the same sequence of
 * program counters and the same sequence of memory addresses (scalar and
 * per-element vector accesses). A difference means secret-dependent control
 * flow, loop bounds, vl, or memory addresses.
 *
 * It does not see operand-dependent instruction latency; that is a hardware
 * property (dudect on the K3 covers it).
 *
 * Every buffer the traced code touches is static, and each call is made
 * from the same call site with the same arguments, so a constant-time
 * implementation produces identical segments.
 *
 * Output (HTIF): one manifest line the driver parses:
 *   CT_TRACE ops=polymul:<n>,keypair:<n>,encaps:<n>,decaps:<n>
 * followed by one line per trial describing its input class.
 */

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "bench.h"       /* hqc_htif_puts, hqc_htif_putu64 */
#include "api.h"
#include "parameters.h"
#include "symmetric.h"   /* prng_init */
#include "gf2x.h"        /* vect_mul */

#ifndef CT_TRACE_POLYMUL_TRIALS
#  define CT_TRACE_POLYMUL_TRIALS 8
#endif
#ifndef CT_TRACE_KEYPAIR_TRIALS
#  define CT_TRACE_KEYPAIR_TRIALS 4
#endif
#ifndef CT_TRACE_ENCAPS_TRIALS
#  define CT_TRACE_ENCAPS_TRIALS 4
#endif
#ifndef CT_TRACE_DECAPS_TRIALS
#  define CT_TRACE_DECAPS_TRIALS 8   /* last four: see main() */
#endif
#if CT_TRACE_DECAPS_TRIALS < 5
#  error "CT_TRACE_DECAPS_TRIALS must be at least 5 (one valid ct + four special cases)"
#endif

/* ── Segment markers ──────────────────────────────────────────────────────
 * The driver finds these by symbol name. Distinct bodies keep GCC's
 * identical-code folding from merging them. */
__attribute__((noinline, used)) void ct_trace_begin(void)
{
    __asm__ volatile("addi x0, x0, 1" ::: "memory");
}

__attribute__((noinline, used)) void ct_trace_end(void)
{
    __asm__ volatile("addi x0, x0, 2" ::: "memory");
}

/* ── Static buffers (same addresses in every trial) ───────────────────── */
static uint64_t mul_a[VEC_N_SIZE_64];   /* secret operand (y, r2 in hqc.c) */
static uint64_t mul_b[VEC_N_SIZE_64];   /* public operand (h, s, u) */
static uint64_t mul_o[VEC_N_SIZE_64];

static uint8_t pk[CRYPTO_PUBLICKEYBYTES];
static uint8_t sk[CRYPTO_SECRETKEYBYTES];
static uint8_t ct[CRYPTO_CIPHERTEXTBYTES];
static uint8_t ss_enc[CRYPTO_BYTES];
static uint8_t ss_dec[CRYPTO_BYTES];

/* ── Input generation (outside the traced region) ─────────────────────── */
static uint64_t rng_state;

static uint64_t splitmix64(void)
{
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static void fill_bytes(uint8_t *dst, size_t len)
{
    for (size_t i = 0; i < len; i++)
        dst[i] = (uint8_t)splitmix64();
}

static void mask_top(uint64_t *v)
{
#if (PARAM_N % 64) != 0
    v[VEC_N_SIZE_64 - 1] &= (1ULL << (PARAM_N % 64)) - 1;
#else
    (void)v;
#endif
}

static void set_bit(uint64_t *v, uint32_t pos)
{
    v[pos / 64] |= 1ULL << (pos % 64);
}

/* Vector of exactly `weight` bits (positions may collide; fine here). */
static void sparse(uint64_t *v, uint32_t weight)
{
    memset(v, 0, VEC_N_SIZE_64 * sizeof(uint64_t));
    for (uint32_t i = 0; i < weight; i++)
        set_bit(v, (uint32_t)(splitmix64() % PARAM_N));
}

static void dense(uint64_t *v)
{
    for (size_t i = 0; i < VEC_N_SIZE_64; i++)
        v[i] = splitmix64();
    mask_top(v);
}

/* Secret-operand classes: extremes first, then realistic, then random. */
static const char *polymul_class(uint64_t *v, int trial)
{
    switch (trial) {
    case 0: sparse(v, PARAM_OMEGA_R); return "sparse w=omega_r";
    case 1: memset(v, 0, VEC_N_SIZE_64 * 8); return "zero";
    case 2: memset(v, 0xFF, VEC_N_SIZE_64 * 8); mask_top(v); return "all-ones";
    case 3: memset(v, 0, VEC_N_SIZE_64 * 8); set_bit(v, 0); return "x^0";
    case 4: memset(v, 0, VEC_N_SIZE_64 * 8); set_bit(v, PARAM_N - 1); return "x^(n-1)";
    case 5: sparse(v, PARAM_OMEGA); return "sparse w=omega";
    default: dense(v); return "dense random";
    }
}

static void seed_prng(uint64_t tag)
{
    uint8_t entropy[48];
    rng_state = tag;
    fill_bytes(entropy, sizeof(entropy));
    prng_init(entropy, NULL, sizeof(entropy), 0);
}

static void put_trial(const char *op, int trial, const char *desc)
{
    hqc_htif_puts("CT_TRIAL ");
    hqc_htif_puts(op);
    hqc_htif_puts(" ");
    hqc_htif_putu64((uint64_t)trial);
    hqc_htif_puts(" ");
    hqc_htif_puts(desc);
    hqc_htif_puts("\n");
}

/* ── Traced regions: identical call sites, arguments are static buffers ── */
__attribute__((noinline)) static void run_polymul(void)
{
    ct_trace_begin();
    vect_mul(mul_o, mul_a, mul_b);
    ct_trace_end();
}

__attribute__((noinline)) static void run_keypair(void)
{
    ct_trace_begin();
    crypto_kem_keypair(pk, sk);
    ct_trace_end();
}

__attribute__((noinline)) static void run_encaps(void)
{
    ct_trace_begin();
    crypto_kem_enc(ct, ss_enc, pk);
    ct_trace_end();
}

__attribute__((noinline)) static void run_decaps(void)
{
    ct_trace_begin();
    crypto_kem_dec(ss_dec, ct, sk);
    ct_trace_end();
}

int main(void)
{
    hqc_htif_puts("CT_TRACE ops=polymul:");
    hqc_htif_putu64(CT_TRACE_POLYMUL_TRIALS);
    hqc_htif_puts(",keypair:");
    hqc_htif_putu64(CT_TRACE_KEYPAIR_TRIALS);
    hqc_htif_puts(",encaps:");
    hqc_htif_putu64(CT_TRACE_ENCAPS_TRIALS);
    hqc_htif_puts(",decaps:");
    hqc_htif_putu64(CT_TRACE_DECAPS_TRIALS);
    hqc_htif_puts("\n");

    /* polymul: secret operand varies by class, public operand random. */
    for (int t = 0; t < CT_TRACE_POLYMUL_TRIALS; t++) {
        rng_state = 0x1000 + (uint64_t)t;
        const char *desc = polymul_class(mul_a, t);
        dense(mul_b);
        put_trial("polymul", t, desc);
        run_polymul();
    }

    /* keypair: the secret is the PRNG seed. */
    for (int t = 0; t < CT_TRACE_KEYPAIR_TRIALS; t++) {
        seed_prng(0x2000 + (uint64_t)t);
        put_trial("keypair", t, "seed");
        run_keypair();
    }

    /* encaps: fixed public key, the secret is m (from the PRNG). */
    seed_prng(0x3000);
    crypto_kem_keypair(pk, sk);
    for (int t = 0; t < CT_TRACE_ENCAPS_TRIALS; t++) {
        seed_prng(0x3100 + (uint64_t)t);
        put_trial("encaps", t, "seed");
        run_encaps();
    }

    /* decaps: fresh key pair and ciphertext per trial. The last four trials
     * exercise the decoder and the implicit-rejection path:
     *   N-4: one RS symbol error (one duplicated-RM codeword of v complemented;
     *        the all-ones word is an RM(1,7) codeword, so it decodes to a
     *        different symbol)
     *   N-3: PARAM_DELTA RS symbol errors, the most RS can correct
     *   N-2: 16 random bit flips over the whole ciphertext
     *   N-1: uniformly random ciphertext
     * Valid ciphertexts rarely reach RS with errors at HQC-128/192, so without
     * N-4/N-3 the RS error path would go untested there. */
    for (int t = 0; t < CT_TRACE_DECAPS_TRIALS; t++) {
        const char *desc = "valid ct";
        seed_prng(0x4000 + (uint64_t)t);
        crypto_kem_keypair(pk, sk);
        crypto_kem_enc(ct, ss_enc, pk);
        if (t == CT_TRACE_DECAPS_TRIALS - 4 || t == CT_TRACE_DECAPS_TRIALS - 3) {
            int n_err = (t == CT_TRACE_DECAPS_TRIALS - 4) ? 1 : PARAM_DELTA;
            uint8_t *v = ct + VEC_N_SIZE_BYTES;
            for (int e = 0; e < n_err; e++) {
                size_t block = (size_t)e * PARAM_N1 / PARAM_DELTA;   /* spread out */
                for (size_t b = 0; b < PARAM_N2 / 8; b++)
                    v[block * (PARAM_N2 / 8) + b] ^= 0xFF;
            }
            desc = (n_err == 1) ? "1 RS error" : "delta RS errors";
        } else if (t == CT_TRACE_DECAPS_TRIALS - 2) {
            for (size_t i = 0; i < 16; i++)
                ct[(splitmix64() % CRYPTO_CIPHERTEXTBYTES)] ^= (uint8_t)(1u << (i % 8));
            desc = "tampered ct";
        } else if (t == CT_TRACE_DECAPS_TRIALS - 1) {
            fill_bytes(ct, CRYPTO_CIPHERTEXTBYTES);
            desc = "random ct";
        }
        put_trial("decaps", t, desc);
        run_decaps();
    }

    hqc_htif_puts("CT_TRACE done\n");
    return 0;
}
