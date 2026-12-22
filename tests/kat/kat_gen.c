/* tests/kat/kat_gen.c
 *
 * KAT runner for HQC on RISC-V: bare metal (Spike; optionally QEMU), or Linux
 * userspace on the board (Makefile.hw SUITE=kat, with kat_console_hosted.c).
 *
 * Behaviour:
 *   For each of 100 KAT test vectors:
 *     1. Init the AES-CTR DRBG with the pre-generated seed from kat_seeds_<LEVEL>.h
 *        (produced by gen_kat_seeds.py from the official .rsp file).
 *     2. Call crypto_kem_keypair, crypto_kem_enc, crypto_kem_dec.
 *     3. Verify ss_enc == ss_dec (shared-secret match).
 *     4. Emit all four outputs in hex, one console line each:
 *          "pk: <hex>\n", "sk: <hex>\n", "ct: <hex>\n", "ss: <hex>\n"
 *        This line format is parsed by kat_check.py. The shared secret alone
 *        would not cover the ciphertext: K is hashed from H(pk), m and the
 *        salt only.
 *   After all 100 vectors: emit "PASS <n>/100\n" or "FAIL at vector <k>\n"
 *   then call hqc_htif_exit(0) or hqc_htif_exit(1).
 *
 * Compile-time requirements:
 *   SECURITY_LEVEL must be defined (128 | 192 | 256) by CMakeLists.txt.
 *   HQC_KAT_MODE=1 is set by CMake. The KEM draws all its randomness from
 *   prng_get_bytes() (seeded below), not randombytes(), so the outputs do not
 *   depend on it.
 *
 * The generated KAT seed header is expected at:
 *   tests/kat/generated/kat_seeds_<SECURITY_LEVEL>.h
 * and provides:
 *   static const uint8_t kat_seeds[100][48];  — one 48-byte entropy seed per vector
 *   static const uint8_t kat_ss[100][32];     — expected shared secrets (from .rsp)
 */

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "api.h"
#include "symmetric.h"  /* prng_init, prng_get_bytes */
#include "bench.h"   /* hqc_htif_puts, hqc_htif_putu64, hqc_htif_exit */
#include "parameters.h"

/* Include the pre-generated seed+expected-output table. */
#if SECURITY_LEVEL == 128
#  include "generated/kat_seeds_128.h"
#elif SECURITY_LEVEL == 192
#  include "generated/kat_seeds_192.h"
#elif SECURITY_LEVEL == 256
#  include "generated/kat_seeds_256.h"
#else
#  error "SECURITY_LEVEL must be 128, 192, or 256"
#endif

#define KAT_COUNT 100

/* ── Static key/ciphertext/ss buffers (avoid large stack frames) ─────────── */
static uint8_t pk[CRYPTO_PUBLICKEYBYTES];
static uint8_t sk[CRYPTO_SECRETKEYBYTES];
static uint8_t ct[CRYPTO_CIPHERTEXTBYTES];
static uint8_t ss_enc[CRYPTO_BYTES];
static uint8_t ss_dec[CRYPTO_BYTES];

/* ── Hex-print helper ────────────────────────────────────────────────────── */
/* "xx: " + hex digits of the longest output (the ciphertext) + newline */
static char line[4 + 2 * CRYPTO_CIPHERTEXTBYTES + 1];
_Static_assert(CRYPTO_CIPHERTEXTBYTES >= CRYPTO_SECRETKEYBYTES &&
               CRYPTO_CIPHERTEXTBYTES >= CRYPTO_PUBLICKEYBYTES, "line[] too short");

static void print_field(const char label[2], const uint8_t *buf, size_t len)
{
    static const char hex_chars[16] = "0123456789abcdef";
    char *p = line;

    *p++ = label[0];
    *p++ = label[1];
    *p++ = ':';
    *p++ = ' ';
    for (size_t i = 0; i < len; i++) {
        *p++ = hex_chars[buf[i] >> 4];
        *p++ = hex_chars[buf[i] & 0xF];
    }
    *p++ = '\n';
    hqc_htif_write(line, (size_t)(p - line));
}

/* ── main ────────────────────────────────────────────────────────────────── */
int main(void)
{
    int failures = 0;

    for (int i = 0; i < KAT_COUNT; i++) {
        /* Seed the vendor SHAKE-256 PRNG for this KAT vector.
         * crypto_kem_keypair/enc/dec call prng_get_bytes() internally;
         * they do NOT use randombytes()/AES-CTR-DRBG. */
        prng_init((uint8_t *)kat_seeds[i], NULL, 48, 0);

        /* KeyGen */
        if (crypto_kem_keypair(pk, sk) != 0) {
            hqc_htif_puts("FAIL keypair at ");
            hqc_htif_putu64((uint64_t)i);
            hqc_htif_puts("\n");
            failures++;
            continue;
        }

        /* Encaps */
        if (crypto_kem_enc(ct, ss_enc, pk) != 0) {
            hqc_htif_puts("FAIL enc at ");
            hqc_htif_putu64((uint64_t)i);
            hqc_htif_puts("\n");
            failures++;
            continue;
        }

        /* Decaps */
        if (crypto_kem_dec(ss_dec, ct, sk) != 0) {
            hqc_htif_puts("FAIL dec at ");
            hqc_htif_putu64((uint64_t)i);
            hqc_htif_puts("\n");
            failures++;
            continue;
        }

        /* Shared-secret consistency check */
        if (memcmp(ss_enc, ss_dec, CRYPTO_BYTES) != 0) {
            hqc_htif_puts("FAIL ss_mismatch at ");
            hqc_htif_putu64((uint64_t)i);
            hqc_htif_puts("\n");
            failures++;
            continue;
        }

        /* Emit the outputs for external diff against .rsp */
        print_field("pk", pk, CRYPTO_PUBLICKEYBYTES);
        print_field("sk", sk, CRYPTO_SECRETKEYBYTES);
        print_field("ct", ct, CRYPTO_CIPHERTEXTBYTES);
        print_field("ss", ss_enc, CRYPTO_BYTES);
    }

    /* Summary line */
    int passed = KAT_COUNT - failures;
    if (failures == 0) {
        hqc_htif_puts("PASS ");
        hqc_htif_putu64(KAT_COUNT);
        hqc_htif_puts("/");
        hqc_htif_putu64(KAT_COUNT);
        hqc_htif_puts("\n");
        hqc_htif_exit(0);
    } else {
        hqc_htif_puts("FAIL ");
        hqc_htif_putu64((uint64_t)failures);
        hqc_htif_puts(" failures (");
        hqc_htif_putu64((uint64_t)passed);
        hqc_htif_puts("/");
        hqc_htif_putu64(KAT_COUNT);
        hqc_htif_puts(" passed)\n");
        hqc_htif_exit(1);
    }

    return 0;  /* unreachable — hqc_htif_exit never returns */
}
