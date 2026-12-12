/* experiments/EXP-rs-ibm/time_rs_stages.c — K3 cycle split of the RS decoder
 * by stage, for one track: RS_SRC is the decoder source (#included, so the
 * static stage functions are visible), RS_TRACK 0 = scalar
 * (reed_solomon_scalar.c), 1 = rvv, 2 = zvbc.
 *
 * Stages, each in its own noinline wrapper, run on the outputs of the stage
 * before (a real decode of a codeword with PARAM_DELTA symbol errors):
 *   syn   syndromes (incl. zeroing the 2*delta outputs; the scalar version
 *         accumulates into them)
 *   elp   Berlekamp-Massey (incl. zeroing sigma, as the decoder's {0} init)
 *   zpoly compute_z_poly
 *   eval  compute_msg_evals
 *   corr  correct_msg_errors
 *   full  memcpy of the received word + reed_solomon_decode
 *   empty the wrapper alone (call + loop overhead floor)
 * Each sample times REPS back-to-back calls (perf_event, tests/bench/perf_hw.h);
 * N_ITER samples after N_WARMUP. Prints per call: median and min cycles,
 * median instret.
 * Output: level,track,stage,median_cycles,min_cycles,median_instret
 *
 * VAR_NAME="x" labels the track <track>@x (run_rs_stages.sh VARS).
 * PROBE_NOINV=1: gf_inverse(a) becomes a no-op that keeps the data dependency
 * (upper bound of what removing the inversions can save); the decode is then
 * wrong, so the output check is skipped and the track is labelled <track>_noinv. */
#include <stdint.h>
#if defined(PROBE_NOINV) && PROBE_NOINV
static inline uint16_t probe_noinv(uint16_t a) { __asm__ volatile("" : "+r"(a)); return a; }
#include "gf.h"
#define gf_inverse(a) probe_noinv(a)
#define PROBE_SUFFIX "_noinv"
#else
#define PROBE_SUFFIX ""
#endif
#include RS_SRC
#include <stdio.h>
#include <stdlib.h>
#include "perf_hw.h"

#ifndef N_ITER
#define N_ITER 301
#endif
#ifndef N_WARMUP
#define N_WARMUP 20
#endif
#ifndef REPS
#define REPS 16
#endif

#ifdef VAR_NAME
#define VAR_SUFFIX "@" VAR_NAME
#else
#define VAR_SUFFIX ""
#endif
#if RS_TRACK == 0
#define TRACK_NAME "scalar" PROBE_SUFFIX VAR_SUFFIX
#define SYN compute_syndromes
#define ELP compute_elp
#elif RS_TRACK == 1
#define TRACK_NAME "rvv" PROBE_SUFFIX VAR_SUFFIX
#define SYN compute_syndromes_rvv
#define ELP compute_elp
#else
#define TRACK_NAME "zvbc" PROBE_SUFFIX VAR_SUFFIX
#define SYN compute_syndromes_rvv
#define ELP compute_elp_zvbc
#endif

static uint64_t msg[CEIL_DIVIDE(PARAM_K, 8)], cdw[VEC_N1_SIZE_64], cdw2[VEC_N1_SIZE_64];
static uint64_t dec[CEIL_DIVIDE(PARAM_K, 8)];
static uint8_t cb[PARAM_N1];
static uint16_t syn[2 * PARAM_DELTA], sig[1 << PARAM_FFT], zp[PARAM_DELTA + 1], deg;
static uint8_t s_all[PARAM_K], s_odd[PARAM_K], z_val[PARAM_K], out[PARAM_K];

#define NI __attribute__((noinline))
NI static void st_syn(void) { memset(syn, 0, sizeof syn); SYN(syn, cb); }
/* promoted decoders (src/decode since EXP-rs-ibm) call compute_elp_zbc */
#if !defined(RS_ELP) && defined(RS_ELP_ZBC_H)
#define RS_ELP compute_elp_zbc
#endif
#ifdef RS_ELP   /* the BM the decoder calls (EXP-rs-ibm sources) */
#undef ELP
#define ELP RS_ELP
#endif
NI static void st_elp(void) { memset(sig, 0, sizeof sig); deg = ELP(sig, syn); }
NI static void st_zpoly(void) { compute_z_poly(zp, sig, deg, syn); }
NI static void st_eval(void) { compute_msg_evals(s_all, s_odd, z_val, sig, zp); }
NI static void st_corr(void) { correct_msg_errors(out, cb, s_all, s_odd, z_val); }
NI static void st_full(void) { memcpy(cdw2, cdw, sizeof cdw); reed_solomon_decode(dec, cdw2); }
NI static void st_empty(void) { __asm__ volatile("" ::: "memory"); }

static perf_hw_ctx ctx;
static uint64_t sc[N_ITER], si[N_ITER];
static int cmpu(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return x < y ? -1 : x > y;
}

static void timeit(const char *name, void (*f)(void)) {
    for (int k = 0; k < N_WARMUP; k++) f();
    for (int k = 0; k < N_ITER; k++) {
        perf_hw_sample ps;
        perf_hw_start(&ctx);
        for (int r = 0; r < REPS; r++) f();
        perf_hw_stop(&ctx);
        perf_hw_read(&ctx, &ps);
        sc[k] = ps.cycles; si[k] = ps.instret;
    }
    qsort(sc, N_ITER, sizeof sc[0], cmpu);
    qsort(si, N_ITER, sizeof si[0], cmpu);
    printf("%d,%s,%s,%.1f,%.1f,%.1f\n", SECURITY_LEVEL, TRACK_NAME, name,
           (double)sc[N_ITER / 2] / REPS, (double)sc[0] / REPS, (double)si[N_ITER / 2] / REPS);
}

static uint64_t rs_ = 0x9e3779b97f4a7c15u;
static uint64_t rnd(void) { rs_ ^= rs_ << 13; rs_ ^= rs_ >> 7; rs_ ^= rs_ << 17; return rs_; }

int main(void) {
    if (perf_hw_init(&ctx) != 0) return 2;
    /* random message, RS-encode, PARAM_DELTA errors at distinct positions */
    uint8_t *mb = (uint8_t *)msg, *c = (uint8_t *)cdw;
    for (int i = 0; i < PARAM_K; i++) mb[i] = (uint8_t)rnd();
    reed_solomon_encode(cdw, msg);
    uint8_t pos[PARAM_N1];
    for (int i = 0; i < PARAM_N1; i++) pos[i] = (uint8_t)i;
    for (int i = 0; i < PARAM_DELTA; i++) {
        int j = i + (int)(rnd() % (uint64_t)(PARAM_N1 - i));
        uint8_t t = pos[i]; pos[i] = pos[j]; pos[j] = t;
        c[pos[i]] ^= (uint8_t)(1 + rnd() % 255);
    }
    memcpy(cb, cdw, PARAM_N1);

    /* one staged pass to fill every intermediate, checked against the message */
    st_syn(); st_elp(); st_zpoly(); st_eval(); st_corr(); st_full();
    int ok_staged = !memcmp(out, msg, PARAM_K), ok_full = !memcmp(dec, msg, PARAM_K);
    printf("# level=%d track=%s errors=%d deg=%u staged_ok=%d full_ok=%d reps=%d n_iter=%d\n",
           SECURITY_LEVEL, TRACK_NAME, PARAM_DELTA, deg, ok_staged, ok_full, REPS, N_ITER);
#if !(defined(PROBE_NOINV) && PROBE_NOINV)
    if (!ok_staged || !ok_full || deg != PARAM_DELTA) return 1;
#endif

    timeit("syn", st_syn);
    timeit("elp", st_elp);
    timeit("zpoly", st_zpoly);
    timeit("eval", st_eval);
    timeit("corr", st_corr);
    timeit("full", st_full);
    timeit("empty", st_empty);
    perf_hw_close(&ctx);
    return 0;
}
