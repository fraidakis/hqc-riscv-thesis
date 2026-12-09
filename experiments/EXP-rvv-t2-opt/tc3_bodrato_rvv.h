/* experiments/EXP-rvv-t2-opt/tc3_bodrato_rvv.h
 *
 * Toom-Cook 3-way (Bodrato points {0, 1, x, x+1, inf}, x = X^64) on top of the
 * Tier 2 Karatsuba trees. Same algorithm, split and interpolation sequence as
 * EXP-toom3-bodrato/tc3_bodrato.h (see there for the derivation); here the
 * streaming XOR passes are RVV and the passes are fused:
 *
 *   eval (a and b in one loop)                       RVV, edges scalar
 *   W3 = Px1 + Px;  W1 = P1 + P0                      RVV
 *   W2 = ((Px + P0)/x + W3 + Pinf (x^3+1)) / (x+1)    one scalar pass
 *   W3 = ((W3 + W1)/x) / (x+1)                        one scalar pass
 *       (division by x+1 is a serial prefix XOR: kept scalar, ~1 word/cycle)
 *   recomposition C1..C3 into r                       one RVV pass, 4-5 segments
 *
 * Needs TC3_K, TC3_L, TC3_M, TC3_KMUL_K/L/M and the VSETVL/VTYPE/VLE/VSE/VXOR
 * builders with LMUL token T2TLM. Control flow and addresses depend only on
 * public sizes.
 */
#ifndef EXP_RVV_T2OPT_TC3_BODRATO_RVV_H
#define EXP_RVV_T2OPT_TC3_BODRATO_RVV_H

#include <stddef.h>
#include <stdint.h>

#define TC3_N  (2u * TC3_K + TC3_L)

/* Probe-only switches (wrong results; t2probe timing of the Toom layer):
 *   TC3_SKIP bit 1 eval, 2 W3/W1, 4 div1, 8 div2, 16 recomposition
 *   TC3_NOMUL=1     sub-products not computed */
#ifndef TC3_SKIP
#define TC3_SKIP 0
#endif
#if defined(TC3_NOMUL) && TC3_NOMUL
#undef TC3_KMUL_K
#undef TC3_KMUL_L
#undef TC3_KMUL_M
#define TC3_KMUL_K(r, a, b, t) ((void)0)
#define TC3_KMUL_L(r, a, b, t) ((void)0)
#define TC3_KMUL_M(r, a, b, t) ((void)0)
#endif

#if (TC3_L > TC3_K) || (TC3_M < TC3_K + 1) || (TC3_M < TC3_L + 2) || (TC3_K > TC3_L + 2) \
    || (2u * TC3_L < TC3_K) || (TC3_L < 2u)
#error "tc3_bodrato_rvv.h: unsupported TC3_K / TC3_L / TC3_M"
#endif

/* d[i] (^)= s1[i] ^ s2[i] ^ ... for i < n; NULL sources are skipped. Every
 * call site passes compile-time NULLs/flags, so the tests fold away. */
static __attribute__((always_inline)) inline
void tc3v_xn(uint64_t *d, int acc, const uint64_t *s1, const uint64_t *s2,
             const uint64_t *s3, const uint64_t *s4, const uint64_t *s5,
             const uint64_t *s6, size_t n)
{
#define TC3V_XN_LOAD(i, vl, x)                                                  \
    do {                                                                        \
        x = VLE(T2TLM)(s1 + (i), vl);                                           \
        if (s2) x = VXOR(T2TLM)(x, VLE(T2TLM)(s2 + (i), vl), vl);               \
        if (s3) x = VXOR(T2TLM)(x, VLE(T2TLM)(s3 + (i), vl), vl);               \
        if (s4) x = VXOR(T2TLM)(x, VLE(T2TLM)(s4 + (i), vl), vl);               \
        if (s5) x = VXOR(T2TLM)(x, VLE(T2TLM)(s5 + (i), vl), vl);               \
        if (s6) x = VXOR(T2TLM)(x, VLE(T2TLM)(s6 + (i), vl), vl);               \
        if (acc) x = VXOR(T2TLM)(x, VLE(T2TLM)(d + (i), vl), vl);               \
    } while (0)
#if T2VPIPE
    /* Software-pipelined: chunk j+1's loads are issued before chunk j's store
     * (dst never overlaps a source except d itself at the same index). */
    if (n == 0) return;
    size_t i = 0, vl = VSETVL(T2TLM)(n);
    VTYPE(T2TLM) x;
    TC3V_XN_LOAD(0, vl, x);
    for (;;) {
        size_t ni = i + vl;
        if (ni >= n) { VSE(T2TLM)(d + i, x, vl); break; }
        size_t nvl = VSETVL(T2TLM)(n - ni);
        VTYPE(T2TLM) y;
        TC3V_XN_LOAD(ni, nvl, y);
        VSE(T2TLM)(d + i, x, vl);
        x = y; i = ni; vl = nvl;
    }
#else
    for (size_t i = 0; i < n;) {
        size_t vl = VSETVL(T2TLM)(n - i);
        VTYPE(T2TLM) x;
        TC3V_XN_LOAD(i, vl, x);
        VSE(T2TLM)(d + i, x, vl);
        i += vl;
    }
#endif
#undef TC3V_XN_LOAD
}

/* Scalar evaluation of word i (the edges the vector loop does not cover). */
static __attribute__((always_inline)) inline
void tc3v_eval_word(uint64_t *e1, uint64_t *ex, uint64_t *ex1,
                    const uint64_t *a, size_t i)
{
    const uint64_t *a0 = a, *a1 = a + TC3_K, *a2 = a + 2u * TC3_K;
    uint64_t s = 0;
    if (i >= 1u && i - 1u < TC3_K) s ^= a1[i - 1u];
    if (i >= 2u && i - 2u < TC3_L) s ^= a2[i - 2u];
    uint64_t v0 = 0, v1 = 0;
    if (i < TC3_K) {
        v0 = a0[i];
        v1 = a0[i] ^ a1[i] ^ (i < TC3_L ? a2[i] : 0);
        e1[i] = v1;
    }
    ex[i] = v0 ^ s;
    ex1[i] = v1 ^ s;
}

/* e1 = A0+A1+A2 (k words), ex = A0 + x A1 + x^2 A2, ex1 = e1 + x A1 + x^2 A2
 * (m words), for a and b. Vector body covers i in [2, L), where all five
 * inputs a0[i], a1[i], a2[i], a1[i-1], a2[i-2] exist. */
static inline void tc3v_eval2(uint64_t * __restrict__ e1a, uint64_t * __restrict__ exa,
                              uint64_t * __restrict__ ex1a, const uint64_t * __restrict__ a,
                              uint64_t * __restrict__ e1b, uint64_t * __restrict__ exb,
                              uint64_t * __restrict__ ex1b, const uint64_t * __restrict__ b)
{
    for (size_t i = 0; i < 2u; i++) {
        tc3v_eval_word(e1a, exa, ex1a, a, i);
        tc3v_eval_word(e1b, exb, ex1b, b, i);
    }
    for (size_t i = 2u; i < TC3_L;) {
        size_t vl = VSETVL(T2TLM)(TC3_L - i);
#define TC3V_EVAL_ONE(E1, EX, EX1, P)                                                     \
        do {                                                                                \
            VTYPE(T2TLM) v0 = VLE(T2TLM)((P) + i, vl);                                      \
            VTYPE(T2TLM) v1 = VLE(T2TLM)((P) + TC3_K + i, vl);                              \
            VTYPE(T2TLM) v2 = VLE(T2TLM)((P) + 2u * TC3_K + i, vl);                         \
            VTYPE(T2TLM) s = VXOR(T2TLM)(VLE(T2TLM)((P) + TC3_K + i - 1u, vl),              \
                                         VLE(T2TLM)((P) + 2u * TC3_K + i - 2u, vl), vl);    \
            VTYPE(T2TLM) e = VXOR(T2TLM)(VXOR(T2TLM)(v0, v1, vl), v2, vl);                  \
            VSE(T2TLM)((E1) + i, e, vl);                                                    \
            VSE(T2TLM)((EX) + i, VXOR(T2TLM)(v0, s, vl), vl);                               \
            VSE(T2TLM)((EX1) + i, VXOR(T2TLM)(e, s, vl), vl);                               \
        } while (0)
        TC3V_EVAL_ONE(e1a, exa, ex1a, a);
        TC3V_EVAL_ONE(e1b, exb, ex1b, b);
#undef TC3V_EVAL_ONE
        i += vl;
    }
    for (size_t i = TC3_L; i < TC3_M; i++) {
        tc3v_eval_word(e1a, exa, ex1a, a, i);
        tc3v_eval_word(e1b, exb, ex1b, b, i);
    }
}

#if TC3 != 4
static void tc3_mul(uint64_t * __restrict__ r,
                    const uint64_t * __restrict__ a,
                    const uint64_t * __restrict__ b)
{
    uint64_t ea1[TC3_K], eb1[TC3_K];
    uint64_t eax[TC3_M], ebx[TC3_M], eax1[TC3_M], ebx1[TC3_M];
    uint64_t p1[2u * TC3_M];                  /* TC3=3: zero tail [2k, 2m) */
    uint64_t px[2u * TC3_M + 1u], px1[2u * TC3_M];  /* TC3=3: px[2m] = 0 */
    uint64_t tmp[4u * TC3_M];

    if (!(TC3_SKIP & 1)) tc3v_eval2(ea1, eax, eax1, a, eb1, ebx, ebx1, b);

    uint64_t *p0   = r;                 /* 2k words, = C0 */
    uint64_t *pinf = r + 4u * TC3_K;    /* 2l words, = C4 */

    TC3_KMUL_K(p0, a, b, tmp);
    TC3_KMUL_L(pinf, a + 2u * TC3_K, b + 2u * TC3_K, tmp);
    TC3_KMUL_K(p1, ea1, eb1, tmp);
    TC3_KMUL_M(px, eax, ebx, tmp);
    TC3_KMUL_M(px1, eax1, ebx1, tmp);

    const uint64_t *N0 = (const uint64_t *)0;
#if TC3 == 3
    /* Branch-free variant. The two exact divisions by (x+1) are serial prefix
     * XORs; everything else is folded into two vector passes that produce
     * their inputs:
     *   V1: W3 = Px1 + Px  (to w3b),  T = W3 + (Px + P0)/x + Pinf + x^3 Pinf
     *   S1: W2 = prefix(T)            (in place in px)
     *   V2: W1 = P1 + P0   (to w1b),  T = (W3 + W1)/x
     *   S2: W3 = prefix(T)            (in place in w3b)
     * Zero padding replaces every boundary test: px[2m], r[2k..2m], P1's tail
     * [2k, 2m) and r[2n, 4k+2m) (Pinf read past its 2l words). */
    uint64_t w3b[2u * TC3_M], w1b[2u * TC3_M], tt[2u * TC3_M];
    uint64_t *w3 = w3b, *w1 = w1b, *w2 = px;
    px[2u * TC3_M] = 0;
    for (size_t i = 2u * TC3_K; i <= 2u * TC3_M; i++) r[i] = 0;
    for (size_t i = 2u * TC3_N; i < 4u * TC3_K + 2u * TC3_M; i++) r[i] = 0;
    for (size_t i = 2u * TC3_K; i < 2u * TC3_M; i++) p1[i] = 0;

    for (size_t i = 0; i < 3u; i++) {
        w3[i] = px1[i] ^ px[i];
        tt[i] = w3[i] ^ px[i + 1u] ^ p0[i + 1u] ^ pinf[i];
    }
    for (size_t i = 3u; i < 2u * TC3_M;) {
        size_t vl = VSETVL(T2TLM)(2u * TC3_M - i);
        VTYPE(T2TLM) w = VXOR(T2TLM)(VLE(T2TLM)(px1 + i, vl), VLE(T2TLM)(px + i, vl), vl);
        VSE(T2TLM)(w3 + i, w, vl);
        w = VXOR(T2TLM)(w, VLE(T2TLM)(px + i + 1u, vl), vl);
        w = VXOR(T2TLM)(w, VLE(T2TLM)(p0 + i + 1u, vl), vl);
        w = VXOR(T2TLM)(w, VLE(T2TLM)(pinf + i, vl), vl);
        w = VXOR(T2TLM)(w, VLE(T2TLM)(pinf + i - 3u, vl), vl);
        VSE(T2TLM)(tt + i, w, vl);
        i += vl;
    }
    if (!(TC3_SKIP & 4)) {
        uint64_t q = 0;
        for (size_t i = 0; i < 2u * TC3_M; i++) { q ^= tt[i]; w2[i] = q; }
    }
    for (size_t i = 0; i + 1u < 2u * TC3_M;) {
        size_t vl = VSETVL(T2TLM)(2u * TC3_M - 1u - i);
        VSE(T2TLM)(w1 + i, VXOR(T2TLM)(VLE(T2TLM)(p1 + i, vl), VLE(T2TLM)(p0 + i, vl), vl), vl);
        VTYPE(T2TLM) t = VXOR(T2TLM)(VLE(T2TLM)(w3 + i + 1u, vl), VLE(T2TLM)(p1 + i + 1u, vl), vl);
        VSE(T2TLM)(tt + i, VXOR(T2TLM)(t, VLE(T2TLM)(p0 + i + 1u, vl), vl), vl);
        i += vl;
    }
    w1[2u * TC3_M - 1u] = p1[2u * TC3_M - 1u] ^ p0[2u * TC3_M - 1u];
    if (!(TC3_SKIP & 8)) {
        uint64_t q = 0;
        for (size_t i = 0; i + 1u < 2u * TC3_M; i++) { q ^= tt[i]; w3[i] = q; }
        w3[2u * TC3_M - 1u] = 0;
    }
#else
    uint64_t *w3 = px1, *w1 = p1, *w2 = px;

    /* W3 = Px1 + Px;  W1 = P1 + P0 */
    if (!(TC3_SKIP & 2)) tc3v_xn(w3, 1, px, N0, N0, N0, N0, N0, 2u * TC3_M);
    if (!(TC3_SKIP & 2)) tc3v_xn(w1, 1, p0, N0, N0, N0, N0, N0, 2u * TC3_K);

    /* W2 = ((Px + P0)/x + W3 + Pinf + x^3 Pinf) / (x+1), in place in px.
     * Reads px[i+1] before writing px[i] (forward). */
    if (!(TC3_SKIP & 4)) {
        uint64_t q = 0;
        for (size_t i = 0; i < 2u * TC3_M; i++) {
            uint64_t t = w3[i];
            if (i + 1u < 2u * TC3_M) t ^= px[i + 1u];
            if (i + 1u < 2u * TC3_K) t ^= p0[i + 1u];
            if (i < 2u * TC3_L) t ^= pinf[i];
            if (i >= 3u && i - 3u < 2u * TC3_L) t ^= pinf[i - 3u];
            q ^= t;
            w2[i] = q;
        }
    }

    /* W3 = ((W3 + W1)/x) / (x+1), in place, forward. */
    if (!(TC3_SKIP & 8)) {
        uint64_t q = 0;
        for (size_t i = 0; i + 1u < 2u * TC3_M; i++) {
            q ^= w3[i + 1u];
            if (i + 1u < 2u * TC3_K) q ^= w1[i + 1u];
            w3[i] = q;
        }
        w3[2u * TC3_M - 1u] = 0;
    }

#endif

    /* Recomposition in one pass over r[k, 5k) (5k <= 2n since 2l >= k):
     *   [k,2k):  r ^= W1 + Pinf + W2              (C1 low half on P0 high)
     *   [2k,3k): r  = C2 low + C1 high            (Pinf term only below 2l)
     *   [3k,4k): r  = C2 high + C3 low
     *   [4k,5k): r ^= C3 high                     (on Pinf)
     * Pinf reads (r[4k..)) of the first segments precede the last segment's
     * writes; no segment reads a word an earlier segment wrote. */
    if (!(TC3_SKIP & 16)) {
        const size_t K = TC3_K;
        const size_t p2 = (2u * TC3_L < 2u * TC3_K) ? 2u * TC3_L : 2u * TC3_K;  /* min(2l,2k) */
        tc3v_xn(r + K, 1, w1, pinf, w2, N0, N0, N0, K);
        tc3v_xn(r + 2u * K, 0, w2, w3, w1 + K, pinf + K, w2 + K, N0, p2 - K);
        if (p2 < 2u * K)
            tc3v_xn(r + K + p2, 0, w2 + (p2 - K), w3 + (p2 - K), w1 + p2, w2 + p2, N0, N0,
                    2u * K - p2);
        tc3v_xn(r + 3u * K, 0, w2 + K, w3 + K, w3, N0, N0, N0, K);
        tc3v_xn(r + 4u * K, 1, w3 + K, N0, N0, N0, N0, N0, K);
    }
}

#else /* TC3 == 4 */
/* TC3=4: minimum-traffic variant of TC3=3.
 *   one vector pass  : T1 = Px1+Px + (Px+P0)/x + Pinf + x^3 Pinf
 *                      T2 = (Px1+Px + P1+P0)/x
 *                      (pre-division W3 and W1 are never stored)
 *   one scalar loop  : W2 = prefix(T1) (into px), W3 = prefix(T2) (into px1),
 *                      two independent chains
 *   recomposition    : W1 = P1+P0 recomputed on the fly; segment order
 *                      [2k,4k) first, then [k,2k), then [4k,5k), so P0's high
 *                      half r[k,2k) is read before it is overwritten.
 * Dead eval buffers hold T1/T2 (footprint -2m words vs TC3=3). */
static void tc3_mul(uint64_t * __restrict__ r,
                    const uint64_t * __restrict__ a,
                    const uint64_t * __restrict__ b)
{
    uint64_t ev[2u * TC3_K + 4u * TC3_M];         /* eval, then T1 | T2 */
    uint64_t p1[2u * TC3_M];                       /* zero tail [2k, 2m) */
    uint64_t px[2u * TC3_M + 1u], px1[2u * TC3_M + 1u];
    uint64_t tmp[4u * TC3_M];
    uint64_t *ea1 = ev, *eb1 = ev + TC3_K;
    uint64_t *eax = ev + 2u * TC3_K, *ebx = eax + TC3_M, *eax1 = ebx + TC3_M, *ebx1 = eax1 + TC3_M;
    const uint64_t *N0 = (const uint64_t *)0;

    if (!(TC3_SKIP & 1)) tc3v_eval2(ea1, eax, eax1, a, eb1, ebx, ebx1, b);

    uint64_t *p0   = r;
    uint64_t *pinf = r + 4u * TC3_K;
    TC3_KMUL_K(p0, a, b, tmp);
    TC3_KMUL_L(pinf, a + 2u * TC3_K, b + 2u * TC3_K, tmp);
    TC3_KMUL_K(p1, ea1, eb1, tmp);
    TC3_KMUL_M(px, eax, ebx, tmp);
    TC3_KMUL_M(px1, eax1, ebx1, tmp);

    uint64_t *t1 = ev, *t2 = ev + 2u * TC3_M;
    px[2u * TC3_M] = 0;
    px1[2u * TC3_M] = 0;
    for (size_t i = 2u * TC3_K; i <= 2u * TC3_M; i++) r[i] = 0;
    for (size_t i = 2u * TC3_N; i < 4u * TC3_K + 2u * TC3_M; i++) r[i] = 0;
    for (size_t i = 2u * TC3_K; i < 2u * TC3_M; i++) p1[i] = 0;

    /* T1[i] = px1[i]^px[i]^px[i+1]^p0[i+1]^pinf[i]^pinf[i-3]  (i < 2m)
     * T2[i] = px1[i+1]^px[i+1]^p1[i+1]^p0[i+1]                (i < 2m-1) */
    for (size_t i = 0; i < 3u; i++) {
        t1[i] = px1[i] ^ px[i] ^ px[i + 1u] ^ p0[i + 1u] ^ pinf[i];
        t2[i] = px1[i + 1u] ^ px[i + 1u] ^ p1[i + 1u] ^ p0[i + 1u];
    }
    for (size_t i = 3u; i + 1u < 2u * TC3_M;) {
        size_t vl = VSETVL(T2TLM)(2u * TC3_M - 1u - i);
        VTYPE(T2TLM) u = VXOR(T2TLM)(VLE(T2TLM)(px + i + 1u, vl), VLE(T2TLM)(p0 + i + 1u, vl), vl);
        VTYPE(T2TLM) x = VXOR(T2TLM)(VLE(T2TLM)(px1 + i, vl), VLE(T2TLM)(px + i, vl), vl);
        x = VXOR(T2TLM)(x, u, vl);
        x = VXOR(T2TLM)(x, VLE(T2TLM)(pinf + i, vl), vl);
        x = VXOR(T2TLM)(x, VLE(T2TLM)(pinf + i - 3u, vl), vl);
        VSE(T2TLM)(t1 + i, x, vl);
        VTYPE(T2TLM) y = VXOR(T2TLM)(VLE(T2TLM)(px1 + i + 1u, vl), VLE(T2TLM)(p1 + i + 1u, vl), vl);
        VSE(T2TLM)(t2 + i, VXOR(T2TLM)(y, u, vl), vl);
        i += vl;
    }
    {
        const size_t i = 2u * TC3_M - 1u;   /* px[2m] = p0[2m] = 0 */
        t1[i] = px1[i] ^ px[i] ^ pinf[i] ^ pinf[i - 3u];
    }
    if (!(TC3_SKIP & 4)) {
        uint64_t q1 = 0, q2 = 0;
        for (size_t i = 0; i + 1u < 2u * TC3_M; i++) {
            q1 ^= t1[i]; px[i] = q1;
            q2 ^= t2[i]; px1[i] = q2;
        }
        px[2u * TC3_M - 1u] = q1 ^ t1[2u * TC3_M - 1u];
        px1[2u * TC3_M - 1u] = 0;
    }
    const uint64_t *w2 = px, *w3 = px1;

    if (!(TC3_SKIP & 16)) {
        const size_t K = TC3_K;
        const size_t p2 = (2u * TC3_L < 2u * TC3_K) ? 2u * TC3_L : 2u * TC3_K;
        /* [2k, k+p2): C2 low + C1 high, W1 = P1 + P0 on the fly (P0 high intact) */
        tc3v_xn(r + 2u * K, 0, w2, w3, p1 + K, p0 + K, pinf + K, w2 + K, p2 - K);
        if (p2 < 2u * K)
            tc3v_xn(r + K + p2, 0, w2 + (p2 - K), w3 + (p2 - K), p1 + p2, p0 + p2, w2 + p2, N0,
                    2u * K - p2);
        /* [3k, 4k): C2 high + C3 low */
        tc3v_xn(r + 3u * K, 0, w2 + K, w3 + K, w3, N0, N0, N0, K);
        /* [k, 2k): C1 low on P0 high; reads P0 low r[0,k) and Pinf r[4k,5k) */
        tc3v_xn(r + K, 1, p1, p0, pinf, w2, N0, N0, K);
        /* [4k, 5k): C3 high on Pinf */
        tc3v_xn(r + 4u * K, 1, w3 + K, N0, N0, N0, N0, N0, K);
    }
}
#endif /* TC3 == 4 */

#endif /* EXP_RVV_T2OPT_TC3_BODRATO_RVV_H */
