/* experiments/EXP-t3t2-attrib/kem_split.c
 *
 * In-situ component attribution for the HQC KEM (keypair / encaps / decaps).
 *
 * The KEM chain is linked with -Wl,--wrap=<sym> on cross-TU entry points
 * (see WRAP_SYMS in build_kem_split.sh). Each __wrap_<sym> charges the time
 * since the last boundary to the component on top of a small stack, pushes
 * its own component, calls __real_<sym>, and pops. Time is therefore
 * EXCLUSIVE: SHAKE inside sampling counts as keccak, FFT inside RS as fft.
 *
 * Components:
 *   polymul  vect_mul
 *   rm       reed_muller_decode
 *   rs       reed_solomon_decode (minus fft)
 *   fft      fft, fft_retrieve_error_poly (0 with -DSPLIT_NO_FFT: decoders without FFT)
 *   encode   code_encode (RM + RS encode)
 *   keccak   xof_init, xof_get_bytes, hash_g/h/i/j
 *   sample   vect_sample_fixed_weight1/2, vect_set_random (minus keccak)
 *   support  -DSPLIT_SUPPORT only: vect_write_support_to_vector (out of sample)
 *   other    everything not wrapped (vect_add, parsing, compare, ...)
 *
 * Backends (compile-time):
 *   default        Linux: user-mode cycle/instret counters read through the
 *                  mmap'd perf_event page (rdpmc-style, perf_user_access=1);
 *                  falls back to read() if the page does not allow it.
 *   -DSPLIT_GEM5   gem5 SE: m5_dump_reset_stats at every boundary; the
 *                  label of each dumped region is printed at the end so
 *                  gem5_summarize.py can attribute O3 stats per component.
 *
 * Output (Linux): CSV, medians/means over N_ITER iterations per op and
 * component, plus the uninstrumented-path totals for overhead checking.
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "parameters.h"
#include "symmetric.h"
#include "vector.h"
#include "gf2x.h"
#include "code.h"
#include "reed_muller.h"
#include "reed_solomon.h"
#include "fft.h"

#ifndef N_ITER
#define N_ITER 100
#endif
#ifndef N_WARMUP
#define N_WARMUP 10
#endif
#ifndef SPLIT_TAG
#define SPLIT_TAG "unknown"
#endif

#ifdef SPLIT_SUPPORT
/* EXP-t1t2-support: vect_write_support_to_vector gets its own component */
enum { C_OTHER, C_POLY, C_RM, C_RS, C_FFT, C_ENC, C_KECCAK, C_SAMPLE, C_SUPPORT, NC };
static const char *cname[NC] = {"other", "polymul", "rm", "rs", "fft",
                                "encode", "keccak", "sample", "support"};
#else
enum { C_OTHER, C_POLY, C_RM, C_RS, C_FFT, C_ENC, C_KECCAK, C_SAMPLE, NC };
static const char *cname[NC] = {"other", "polymul", "rm", "rs", "fft",
                                "encode", "keccak", "sample"};
#endif
enum { OP_KEYPAIR, OP_ENCAPS, OP_DECAPS, NOP };
static const char *opname[NOP] = {"keypair", "encaps", "decaps"};

/* ══════════════════════════════════════════════════════════════════════════
 * Backend: counter read
 * ══════════════════════════════════════════════════════════════════════════ */
#ifdef SPLIT_GEM5
#define T3T2_NO_PERF
#endif
#include "ctr.h"

#ifdef SPLIT_GEM5
#define MAX_REGIONS 8192
static uint8_t region_label[MAX_REGIONS]; /* component id */
static uint8_t region_op[MAX_REGIONS];
static int n_regions;
static int g5_active;
#else
static ctr_t ctr_cyc, ctr_ins;
#endif

/* ══════════════════════════════════════════════════════════════════════════
 * Attribution state
 * ══════════════════════════════════════════════════════════════════════════ */
static int stk[16];
static int sp;
static int cur_op = -1;
static uint64_t acc_cyc[NC], acc_ins[NC];
static uint32_t ncalls[NOP][NC];
#ifndef SPLIT_GEM5
static uint64_t last_cyc, last_ins;
#endif

static inline void boundary(void)
{
#ifdef SPLIT_GEM5
    if (!g5_active)
        return;
    m5_dump_reset_stats();
    if (n_regions < MAX_REGIONS) {
        region_label[n_regions] = (uint8_t)stk[sp];
        region_op[n_regions] = (uint8_t)(cur_op < 0 ? 255 : cur_op);
        n_regions++;
    }
#else
    uint64_t c = ctr_read(&ctr_cyc);
    uint64_t i = ctr_read(&ctr_ins);
    acc_cyc[stk[sp]] += c - last_cyc;
    acc_ins[stk[sp]] += i - last_ins;
    /* re-read so the bookkeeping above is charged to nobody */
    last_cyc = ctr_read(&ctr_cyc);
    last_ins = ctr_read(&ctr_ins);
#endif
}

static inline void enter(int c)
{
    boundary();
    stk[++sp] = c;
    if (cur_op >= 0)
        ncalls[cur_op][c]++;
}
static inline void leave(void)
{
    boundary();
    sp--;
}

/* ══════════════════════════════════════════════════════════════════════════
 * Wrappers
 * ══════════════════════════════════════════════════════════════════════════ */
#define WRAP_VOID(comp, name, params, args) \
    void __real_##name params;              \
    void __wrap_##name params               \
    {                                       \
        enter(comp);                        \
        __real_##name args;                 \
        leave();                            \
    }

WRAP_VOID(C_POLY, vect_mul, (uint64_t *o, const uint64_t *a, const uint64_t *b), (o, a, b))
WRAP_VOID(C_RM, reed_muller_decode, (uint64_t *m, const uint64_t *c), (m, c))
WRAP_VOID(C_RS, reed_solomon_decode, (uint64_t *m, uint64_t *c), (m, c))
#ifndef SPLIT_NO_FFT /* message-only RS decoders (src/decode/) have no FFT */
WRAP_VOID(C_FFT, fft, (uint16_t *w, const uint16_t *f, size_t n), (w, f, n))
WRAP_VOID(C_FFT, fft_retrieve_error_poly, (uint8_t *e, const uint16_t *w), (e, w))
#endif
WRAP_VOID(C_ENC, code_encode, (uint64_t *em, const uint64_t *m), (em, m))
WRAP_VOID(C_KECCAK, xof_init, (shake256_xof_ctx *x, const uint8_t *s, uint32_t n), (x, s, n))
WRAP_VOID(C_KECCAK, xof_get_bytes, (shake256_xof_ctx *x, uint8_t *o, uint32_t n), (x, o, n))
WRAP_VOID(C_KECCAK, hash_g,
          (uint8_t *o, const uint8_t h[SEED_BYTES], const uint8_t m[VEC_K_SIZE_BYTES],
           const uint8_t s[SALT_BYTES]),
          (o, h, m, s))
WRAP_VOID(C_KECCAK, hash_h, (uint8_t *o, const uint8_t pk[PUBLIC_KEY_BYTES]), (o, pk))
WRAP_VOID(C_KECCAK, hash_i, (uint8_t *o, const uint8_t *s), (o, s))
WRAP_VOID(C_KECCAK, hash_j,
          (uint8_t *o, const uint8_t h[SEED_BYTES], const uint8_t s[VEC_K_SIZE_BYTES],
           const ciphertext_kem_t *c),
          (o, h, s, c))
#ifdef SPLIT_SUPPORT
/* Same body as vect_sample_fixed_weight1/2 in src/vector.c, with the two calls
 * made from here (cross-TU) so the support write is charged on its own. The
 * write itself is the out-of-line copy in vector.c. */
#define WRAP_SAMPLE(n)                                                     \
    void __real_vect_sample_fixed_weight##n(shake256_xof_ctx *, uint64_t *, uint16_t); \
    void __wrap_vect_sample_fixed_weight##n(shake256_xof_ctx *x, uint64_t *v, uint16_t w) \
    {                                                                      \
        uint32_t support[PARAM_OMEGA_R] = {0};                             \
        enter(C_SAMPLE);                                                   \
        vect_generate_random_support##n(x, support, w);                    \
        enter(C_SUPPORT);                                                  \
        vect_write_support_to_vector(v, support, w);                       \
        leave();                                                           \
        leave();                                                           \
    }
WRAP_SAMPLE(1)
WRAP_SAMPLE(2)
#else
WRAP_VOID(C_SAMPLE, vect_sample_fixed_weight1, (shake256_xof_ctx *x, uint64_t *v, uint16_t w), (x, v, w))
WRAP_VOID(C_SAMPLE, vect_sample_fixed_weight2, (shake256_xof_ctx *x, uint64_t *v, uint16_t w), (x, v, w))
#endif
WRAP_VOID(C_SAMPLE, vect_set_random, (shake256_xof_ctx *x, uint64_t *v), (x, v))

/* ══════════════════════════════════════════════════════════════════════════
 * Driver
 * ══════════════════════════════════════════════════════════════════════════ */
static uint8_t pk[CRYPTO_PUBLICKEYBYTES], sk[CRYPTO_SECRETKEYBYTES];
static uint8_t ct[CRYPTO_CIPHERTEXTBYTES], ss_e[CRYPTO_BYTES], ss_d[CRYPTO_BYTES];

static void run_op(int op)
{
    switch (op) {
    case OP_KEYPAIR: crypto_kem_keypair(pk, sk); break;
    case OP_ENCAPS: crypto_kem_enc(ct, ss_e, pk); break;
    default: crypto_kem_dec(ss_d, ct, sk); break;
    }
}

#ifdef SPLIT_GEM5

int main(void)
{
    /* warm-up KEM, uninstrumented */
    for (int op = 0; op < NOP; op++)
        run_op(op);
    sp = 0;
    stk[0] = C_OTHER;
    g5_active = 1;
    m5_reset_stats();
    for (int op = 0; op < NOP; op++) {
        cur_op = op;
        run_op(op);
        boundary(); /* closes the trailing "other" region of this op */
    }
    g5_active = 0;
    int ok = !memcmp(ss_e, ss_d, CRYPTO_BYTES);
    printf("kem_split gem5 tag=%s level=%d ss %s regions=%d\n", SPLIT_TAG, SECURITY_LEVEL,
           ok ? "OK" : "MISMATCH", n_regions);
    printf("REGIONS");
    for (int i = 0; i < n_regions; i++)
        printf(" %s:%s", region_op[i] == 255 ? "none" : opname[region_op[i]], cname[region_label[i]]);
    printf("\n");
    return !ok;
}

#else

static uint64_t s_cyc[NOP][NC + 1][N_ITER];
static uint64_t s_ins[NOP][NC + 1][N_ITER];
static uint64_t s_raw_cyc[NOP][N_ITER], s_raw_ins[NOP][N_ITER];
static int g_instrument = 1;

static int cmp_u64(const void *a, const void *b)
{
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}
static uint64_t median(uint64_t *v, int n)
{
    qsort(v, (size_t)n, sizeof(*v), cmp_u64);
    return (n & 1) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
}
static double mean(const uint64_t *v, int n)
{
    double s = 0;
    for (int i = 0; i < n; i++)
        s += (double)v[i];
    return s / n;
}

int main(void)
{
    if (ctr_open(&ctr_cyc, PERF_COUNT_HW_CPU_CYCLES) || ctr_open(&ctr_ins, PERF_COUNT_HW_INSTRUCTIONS))
        return 1;
    ioctl(ctr_cyc.fd, PERF_EVENT_IOC_ENABLE, 0);
    ioctl(ctr_ins.fd, PERF_EVENT_IOC_ENABLE, 0);

    /* calibration: cost of one empty boundary pair */
    uint64_t cal_c[64], cal_i[64];
    for (int k = 0; k < 64; k++) {
        uint64_t c0 = ctr_read(&ctr_cyc), i0 = ctr_read(&ctr_ins);
        enter(C_OTHER);
        leave();
        uint64_t c1 = ctr_read(&ctr_cyc), i1 = ctr_read(&ctr_ins);
        cal_c[k] = c1 - c0;
        cal_i[k] = i1 - i0;
    }
    memset(acc_cyc, 0, sizeof acc_cyc);
    memset(acc_ins, 0, sizeof acc_ins);

    for (int it = -N_WARMUP; it < N_ITER; it++) {
        for (int op = 0; op < NOP; op++) {
            /* instrumented pass */
            memset(acc_cyc, 0, sizeof acc_cyc);
            memset(acc_ins, 0, sizeof acc_ins);
            if (it == 0)
                memset(ncalls[op], 0, sizeof ncalls[op]);
            cur_op = (it == 0) ? op : -1;
            sp = 0;
            stk[0] = C_OTHER;
            g_instrument = 1;
            last_cyc = ctr_read(&ctr_cyc);
            last_ins = ctr_read(&ctr_ins);
            run_op(op);
            boundary();
            cur_op = -1;
            if (it >= 0) {
                uint64_t tc = 0, ti = 0;
                for (int c = 0; c < NC; c++) {
                    s_cyc[op][c][it] = acc_cyc[c];
                    s_ins[op][c][it] = acc_ins[c];
                    tc += acc_cyc[c];
                    ti += acc_ins[c];
                }
                s_cyc[op][NC][it] = tc;
                s_ins[op][NC][it] = ti;
            }
        }
        if (memcmp(ss_e, ss_d, CRYPTO_BYTES)) {
            fprintf(stderr, "ERROR: ss mismatch\n");
            return 1;
        }
    }

    printf("# kem_split tag=%s level=%d n_iter=%d n_warmup=%d fast_ctr=%d,%d "
           "boundary_pair_cyc=%lu boundary_pair_ins=%lu\n",
           SPLIT_TAG, SECURITY_LEVEL, N_ITER, N_WARMUP, ctr_cyc.fast, ctr_ins.fast,
           (unsigned long)median(cal_c, 64), (unsigned long)median(cal_i, 64));
    printf("tag,level,op,component,calls,median_cycles,mean_cycles,median_instret,mean_instret\n");
    for (int op = 0; op < NOP; op++) {
        for (int c = 0; c <= NC; c++) {
            uint32_t calls = 0;
            if (c < NC)
                calls = ncalls[op][c];
            else
                for (int k = 1; k < NC; k++)
                    calls += ncalls[op][k];
            double mc = mean(s_cyc[op][c], N_ITER), mi = mean(s_ins[op][c], N_ITER);
            printf("%s,%d,%s,%s,%u,%lu,%.0f,%lu,%.0f\n", SPLIT_TAG, SECURITY_LEVEL, opname[op],
                   c < NC ? cname[c] : "TOTAL", calls, (unsigned long)median(s_cyc[op][c], N_ITER), mc,
                   (unsigned long)median(s_ins[op][c], N_ITER), mi);
        }
    }
    (void)s_raw_cyc;
    (void)s_raw_ins;
    (void)g_instrument;
    return 0;
}
#endif
