/*
 * overlap_probe.c — EXP-cosched-write-keccak feasibility probe (K3 X100, native GCC).
 *
 * Does the X100 run scalar Keccak rounds in the shadow of the vector support write?
 * The write is the shipped RVV path of vect_write_support_to_vector (EXP-support-rvv
 * SC2, src/vector.c at 3de879d8): passes of 12 m2 strips held in registers, per entry
 * one vmseq + 12 masked vor. It is vector-bound with idle scalar pipes and no vector
 * memory chain, the first condition EXP-t3t2-attrib found for scalar/vector overlap.
 * The second is interleaving finer than the ~150-instruction window, so the fused loop
 * runs R Keccak-f1600 rounds after every G entries of the entry loop. Round: kround2, the
 * state in memory (double-buffered), one output plane at a time, ~12 live scalar registers;
 * kround (whole state in locals) is only the correctness reference. The fused write uses
 * FS strips so that it keeps vector registers free (v1: 12 strips + kround inlined spilled
 * 17 vector registers and ~180 stack words per entry, and lost to running the two in turn).
 *
 * Per (G, R) it times, in cycles per call (minimum over repetitions):
 *   write    the write alone (FS strips; the shipped 12-strip time is printed first)
 *   keccak   the same number of rounds alone (ROUNDS = passes * floor(w / G) * R)
 *   seq      write, then the rounds
 *   fused    the fused loop
 * hidden = write + keccak - fused; frac = hidden / min(write, keccak).
 * The fused output vector and Keccak state are checked against write + rounds.
 *
 * Build (one binary per level; -fno-schedule-insns for the sched1-off variant):
 *   gcc -O3 -march=rv64gcv_zbc_zba_zbb -DNW=277 -DW=75 overlap_probe.c -o op128
 *   gcc -O3 -march=rv64gcv_zbc_zba_zbb -DNW=901 -DW=149 overlap_probe.c -o op256
 * Run on a timing core after the busy check: taskset -c 7 ./op128
 */
#include <riscv_vector.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../EXP-t3t2-attrib/ctr.h"

#ifndef NW
#define NW 277 /* VEC_N_SIZE_64 at HQC-128 */
#endif
#ifndef W
#define W 75 /* PARAM_OMEGA_R at HQC-128 */
#endif
#ifndef NBITS
#define NBITS (NW * 64 - 60)
#endif
#ifndef N_REP
#define N_REP 400
#endif

/* The shipped write keeps 12 m2 strips in registers (REP12). The fused loop needs vector
 * registers to spare, so it and its own write-alone baseline use FS strips (-DFS=4|6|8|12). */
#ifndef FS
#define FS 4
#endif
#define REP12(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11)
#if FS == 4
#define REPF(X) X(0) X(1) X(2) X(3)
#elif FS == 6
#define REPF(X) X(0) X(1) X(2) X(3) X(4) X(5)
#elif FS == 8
#define REPF(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)
#else
#define REPF REP12
#endif

static const uint64_t RC[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808AULL, 0x8000000080008000ULL,
    0x000000000000808BULL, 0x0000000080000001ULL, 0x8000000080008081ULL, 0x8000000000008009ULL,
    0x000000000000008AULL, 0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000AULL,
    0x000000008000808BULL, 0x800000000000008BULL, 0x8000000000008089ULL, 0x8000000000008003ULL,
    0x8000000000008002ULL, 0x8000000000000080ULL, 0x000000000000800AULL, 0x800000008000000AULL,
    0x8000000080008081ULL, 0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL};

#define ROL(a, o) (((a) << (o)) | ((a) >> (64 - (o))))

/* One Keccak-f1600 round on A[25] in memory (rho offsets / pi as in FIPS 202). */
static inline __attribute__((always_inline)) void kround(uint64_t *A, uint64_t rc) {
    uint64_t a[25], b[25], c[5], d[5];
    for (int i = 0; i < 25; i++) a[i] = A[i];
    for (int x = 0; x < 5; x++) c[x] = a[x] ^ a[x + 5] ^ a[x + 10] ^ a[x + 15] ^ a[x + 20];
    for (int x = 0; x < 5; x++) d[x] = c[(x + 4) % 5] ^ ROL(c[(x + 1) % 5], 1);
    for (int i = 0; i < 25; i++) a[i] ^= d[i % 5];
    b[0] = a[0];
    b[10] = ROL(a[1], 1);   b[20] = ROL(a[2], 62);  b[5] = ROL(a[3], 28);   b[15] = ROL(a[4], 27);
    b[16] = ROL(a[5], 36);  b[1] = ROL(a[6], 44);   b[11] = ROL(a[7], 6);   b[21] = ROL(a[8], 55);
    b[6] = ROL(a[9], 20);   b[7] = ROL(a[10], 3);   b[17] = ROL(a[11], 10); b[2] = ROL(a[12], 43);
    b[12] = ROL(a[13], 25); b[22] = ROL(a[14], 39); b[23] = ROL(a[15], 41); b[8] = ROL(a[16], 45);
    b[18] = ROL(a[17], 15); b[3] = ROL(a[18], 21);  b[13] = ROL(a[19], 8);  b[14] = ROL(a[20], 18);
    b[24] = ROL(a[21], 2);  b[9] = ROL(a[22], 61);  b[19] = ROL(a[23], 56); b[4] = ROL(a[24], 14);
    for (int y = 0; y < 25; y += 5)
        for (int x = 0; x < 5; x++) A[y + x] = b[y + x] ^ (~b[y + (x + 1) % 5] & b[y + (x + 2) % 5]);
    A[0] ^= rc;
}

static __attribute__((noinline)) void keccak_rounds(uint64_t *A, unsigned rounds, unsigned r0) {
    for (unsigned r = 0; r < rounds; r++) kround(A, RC[(r0 + r) % 24]);
}

/* Write prologue/epilogue shared by the plain and fused loops (as in src/vector.c). */
#define PASS_BEGIN(STRIPS, REP)                                                         \
    const size_t n = NW;                                                                \
    const size_t VL = __riscv_vsetvlmax_e64m2();                                        \
    unsigned lg = 0;                                                                    \
    while (((size_t)1 << lg) < VL) lg++;                                                \
    const vuint64m2_t vid = __riscv_vid_v_u64m2(VL);                                    \
    const vuint64m2_t zero = __riscv_vmv_v_x_u64m2(0, VL);                              \
    for (size_t base = 0; base < n; base += (size_t)STRIPS * VL) {                      \
        REP(LOAD)
#define LOAD(k)                                                                         \
    vuint64m2_t a##k;                                                                   \
    size_t l##k;                                                                        \
    {                                                                                   \
        size_t st = base + (size_t)(k) * VL;                                            \
        l##k = st < n ? (n - st < VL ? n - st : VL) : 0;                                \
        a##k = __riscv_vle64_v_u64m2_tu(zero, v + (l##k ? st : 0), l##k);               \
    }
#define ENTRY(jj, REP)                                                                     \
    {                                                                                   \
        const uint32_t s = support[jj];                                                 \
        const size_t dd = (size_t)(s >> 6) - base;                                      \
        const size_t strip = dd >> lg;                                                  \
        const vbool32_t hit = __riscv_vmseq_vx_u64m2_b32(vid, dd & (VL - 1), VL);       \
        REP(OR)                                                                         \
    }
#define OR(k) a##k = __riscv_vor_vx_u64m2_mu(hit, a##k, a##k, (uint64_t)(strip == (size_t)(k)) << (s & 63), VL);
#define STORE(k) \
    if (l##k) __riscv_vse64_v_u64m2(v + base + (size_t)(k) * VL, a##k, l##k);
#define PASS_END(REP) \
    REP(STORE)        \
    }

/* the shipped write (12 strips) */
static __attribute__((noinline)) void write_sc2(uint64_t *v, const uint32_t *support, unsigned weight) {
    PASS_BEGIN(12, REP12)
    for (size_t j = 0; j < weight; j++) ENTRY(j, REP12)
    PASS_END(REP12)
}

/* the same write with FS strips (the fused loop's write-alone baseline) */
static __attribute__((noinline)) void write_fs(uint64_t *v, const uint32_t *support, unsigned weight) {
    PASS_BEGIN(FS, REPF)
    for (size_t j = 0; j < weight; j++) ENTRY(j, REPF)
    PASS_END(REPF)
}

/* Streaming round: B = round(A), one output plane at a time (5 loads, D, rotations, chi,
 * 5 stores), C/D in registers: ~12 live scalar registers, so it fits next to the write. */
#define PL(i0, r0, i1, r1, i2, r2, i3, r3, i4, r4, p)                                   \
    {                                                                                   \
        uint64_t e0 = A[i0] ^ D[(i0) % 5], e1 = A[i1] ^ D[(i1) % 5], e2 = A[i2] ^ D[(i2) % 5], \
                 e3 = A[i3] ^ D[(i3) % 5], e4 = A[i4] ^ D[(i4) % 5];                     \
        if (r0) e0 = ROL(e0, (r0) ? (r0) : 1);                                          \
        e1 = ROL(e1, r1); e2 = ROL(e2, r2); e3 = ROL(e3, r3); e4 = ROL(e4, r4);         \
        B[5 * (p) + 0] = e0 ^ (~e1 & e2) ^ ((p) == 0 ? rc : 0);                         \
        B[5 * (p) + 1] = e1 ^ (~e2 & e3);                                               \
        B[5 * (p) + 2] = e2 ^ (~e3 & e4);                                               \
        B[5 * (p) + 3] = e3 ^ (~e4 & e0);                                               \
        B[5 * (p) + 4] = e4 ^ (~e0 & e1);                                               \
    }
static inline __attribute__((always_inline)) void kround2(const uint64_t *A, uint64_t *B, uint64_t rc) {
    uint64_t C[5], D[5];
    for (int x = 0; x < 5; x++) C[x] = A[x] ^ A[x + 5] ^ A[x + 10] ^ A[x + 15] ^ A[x + 20];
    for (int x = 0; x < 5; x++) D[x] = C[(x + 4) % 5] ^ ROL(C[(x + 1) % 5], 1);
    PL(0, 0, 6, 44, 12, 43, 18, 21, 24, 14, 0)
    PL(3, 28, 9, 20, 10, 3, 16, 45, 22, 61, 1)
    PL(1, 1, 7, 6, 13, 25, 19, 8, 20, 18, 2)
    PL(4, 27, 5, 36, 11, 10, 17, 15, 23, 56, 3)
    PL(2, 62, 8, 55, 14, 39, 15, 41, 21, 2, 4)
}

/* rounds alone with the streaming round; the state ends in S[rounds & 1] */
static __attribute__((noinline)) void keccak2_rounds(uint64_t (*S)[25], unsigned rounds) {
    for (unsigned r = 0; r < rounds; r++) kround2(S[r & 1], S[(r + 1) & 1], RC[r % 24]);
}

/* Fused: after every G entries, R Keccak rounds; leftover entries (weight % G) without. */
#define DEF_FUSED(G, R)                                                                         \
    static __attribute__((noinline)) unsigned fused_##G##_##R(uint64_t *v, const uint32_t *support, \
                                                              unsigned weight, uint64_t (*S)[25]) { \
        unsigned rr = 0;                                                                        \
        PASS_BEGIN(FS, REPF)                                                                    \
        size_t j = 0;                                                                           \
        for (; j + (G) <= weight; j += (G)) {                                                   \
            for (unsigned g = 0; g < (G); g++) ENTRY(j + g, REPF)                               \
            for (unsigned r = 0; r < (R); r++, rr++) kround2(S[rr & 1], S[(rr + 1) & 1], RC[rr % 24]); \
        }                                                                                       \
        for (; j < weight; j++) ENTRY(j, REPF)                                                  \
        PASS_END(REPF)                                                                          \
        return rr;                                                                              \
    }
DEF_FUSED(8, 1)
DEF_FUSED(4, 1)
DEF_FUSED(2, 1)
DEF_FUSED(1, 1)
DEF_FUSED(1, 2)
DEF_FUSED(1, 4)

typedef unsigned (*fused_fn)(uint64_t *, const uint32_t *, unsigned, uint64_t (*)[25]);

static ctr_t cc;
static uint64_t vbuf[NW + 8] __attribute__((aligned(64)));
static uint32_t sup[W];
static uint64_t St[2][25], St0[25];

static double best(int which, fused_fn f, unsigned rounds) {
    double b = 1e30;
    for (int rep = 0; rep < N_REP; rep++) {
        memset(vbuf, 0, sizeof vbuf);
        uint64_t c0 = ctr_read(&cc);
        switch (which) {
            case 0: write_fs(vbuf, sup, W); break;
            case 1: keccak2_rounds(St, rounds); break;
            case 2: write_fs(vbuf, sup, W); keccak2_rounds(St, rounds); break;
            case 3: f(vbuf, sup, W, St); break;
            case 4: write_sc2(vbuf, sup, W); break;
        }
        uint64_t c1 = ctr_read(&cc);
        if ((double)(c1 - c0) < b) b = (double)(c1 - c0);
    }
    return b;
}

int main(void) {
    if (ctr_open(&cc, PERF_COUNT_HW_CPU_CYCLES)) return 1;
    srand(1);
    for (unsigned i = 0; i < W; i++) {           /* distinct positions in [0, NBITS) */
        uint32_t s;
        int dup;
        do {
            s = (uint32_t)(((uint64_t)rand() << 16 ^ (uint64_t)rand()) % NBITS);
            dup = 0;
            for (unsigned k = 0; k < i; k++) dup |= sup[k] == s;
        } while (dup);
        sup[i] = s;
    }
    for (int i = 0; i < 25; i++) St0[i] = 0x9e3779b97f4a7c15ULL * (uint64_t)(i + 1);

    const struct { const char *name; fused_fn f; unsigned g, r; } cfg[] = {
        {"G8R1", fused_8_1, 8, 1}, {"G4R1", fused_4_1, 4, 1}, {"G2R1", fused_2_1, 2, 1},
        {"G1R1", fused_1_1, 1, 1}, {"G1R2", fused_1_2, 1, 2}, {"G1R4", fused_1_4, 1, 4}};
    (void)keccak_rounds;
    const size_t VL = __riscv_vsetvlmax_e64m2();
    const unsigned passes = (unsigned)((NW + FS * VL - 1) / (FS * VL));

    /* reference result: write alone, and rounds alone */
    static uint64_t vref[NW + 8];
    memset(vref, 0, sizeof vref);
    write_sc2(vref, sup, W);

    printf("# overlap_probe NW=%d W=%d VL=%zu FS=%d passes=%u fast_ctr=%d\n", NW, W, VL, FS, passes, cc.fast);
    {
        double t12 = best(4, 0, 0), t1 = best(1, 0, 24);
        printf("# shipped 12-strip write %.0f cycles; streaming Keccak %.0f cycles per 24 rounds\n", t12, t1);
    }
    printf("cfg,rounds,write,keccak,seq,fused,hidden,frac,ok\n");
    for (size_t c = 0; c < sizeof cfg / sizeof cfg[0]; c++) {
        unsigned rounds = passes * (W / cfg[c].g) * cfg[c].r;
        /* correctness of the fused loop */
        uint64_t Sref[25];
        memcpy(Sref, St0, sizeof Sref);
        keccak_rounds(Sref, rounds, 0);
        memcpy(St[0], St0, sizeof St0);
        memset(vbuf, 0, sizeof vbuf);
        unsigned got = cfg[c].f(vbuf, sup, W, St);
        int ok = got == rounds && !memcmp(vbuf, vref, sizeof vref) && !memcmp(St[rounds & 1], Sref, sizeof Sref);
        /* the rounds index RC by a counter that runs across passes, as keccak_rounds does */
        double tw = best(0, 0, 0), tk = best(1, 0, rounds), ts = best(2, 0, rounds),
               tf = best(3, cfg[c].f, rounds);
        double hid = tw + tk - tf, m = tw < tk ? tw : tk;
        printf("%s,%u,%.0f,%.0f,%.0f,%.0f,%.0f,%.2f,%s\n", cfg[c].name, rounds, tw, tk, ts, tf, hid,
               hid / m, ok ? "OK" : "FAIL");
        fflush(stdout);
    }
    return 0;
}
