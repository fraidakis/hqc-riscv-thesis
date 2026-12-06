/* experiments/EXP-toom3-bodrato/tc3_bodrato.h
 *
 * One level of Toom-Cook 3-way over GF(2)[X] on top of the specialized
 * 2-way Karatsuba trees, as in the vendor AVX2 gf2x.c (Robert & Véron),
 * with Bodrato's evaluation points {0, 1, x, x+1, inf} and x = X^64.
 *
 * Because x is a one-word shift, evaluation and interpolation need only XOR,
 * word offsets, and two exact divisions by (x+1). Each division is a
 * word-level prefix XOR: q[i] = p[i] ^ q[i-1].
 *
 * Split (n = VEC_N_SIZE_64 words, y = X^(64k)):
 *   k = ceil(n/3), l = n - 2k, m = max(k+1, l+2)
 *   A = A0 + A1 y + A2 y^2  (|A0| = |A1| = k, |A2| = l)
 * Sub-products:
 *   P0   = A0 B0                 (k x k)  -> written to r[0, 2k)
 *   P1   = A(1) B(1)             (k x k)
 *   Px   = A(x) B(x)             (m x m)
 *   Px1  = A(x+1) B(x+1)         (m x m)
 *   Pinf = A2 B2                 (l x l)  -> written to r[4k, 2n)
 * Interpolation (vendor order, checked against a Python model):
 *   W3 = Px1 + Px;  W1 = P1 + P0;  W2 = (Px + P0)/x
 *   W2 = (W2 + W3 + Pinf (x^3 + 1)) / (x+1)
 *   W3 = (W3 + W1) / (x (x+1))
 *   C1 = W1 + Pinf + W2;  C2 = W2 + W3;  C3 = W3
 *   r  = P0 + C1 y + C2 y^2 + C3 y^3 + Pinf y^4
 *
 * The includer must define, before including this header:
 *   TC3_KMUL_K(r,a,b,tmp), TC3_KMUL_M(...), TC3_KMUL_L(...)  sub-multipliers
 *   TC3_K, TC3_L, TC3_M                                      sizes (words)
 * Control flow and addresses depend only on the public sizes.
 */
#ifndef EXP_TC3_BODRATO_H
#define EXP_TC3_BODRATO_H

#include <stddef.h>
#include <stdint.h>

#define TC3_N  (2u * TC3_K + TC3_L)

#if (TC3_L > TC3_K) || (TC3_M < TC3_K + 1) || (TC3_M < TC3_L + 2)
#error "tc3_bodrato.h: inconsistent TC3_K / TC3_L / TC3_M"
#endif

/* Evaluate one operand at 1, x and x+1.
 *   e1[0,k)   = A0 + A1 + A2
 *   ex[0,m)   = A0 + x A1 + x^2 A2
 *   ex1[0,m)  = e1 + x A1 + x^2 A2
 */
static inline void tc3_eval(uint64_t * __restrict__ e1,
                            uint64_t * __restrict__ ex,
                            uint64_t * __restrict__ ex1,
                            const uint64_t * __restrict__ a)
{
    const uint64_t *a0 = a;
    const uint64_t *a1 = a + TC3_K;
    const uint64_t *a2 = a + 2u * TC3_K;

    /* s = x A1 + x^2 A2, word i: A1[i-1] ^ A2[i-2] (out-of-range = 0) */
    for (size_t i = 0; i < TC3_M; i++) {
        uint64_t s = 0;
        if (i >= 1u && i - 1u < TC3_K) s ^= a1[i - 1u];
        if (i >= 2u && i - 2u < TC3_L) s ^= a2[i - 2u];
        uint64_t v0 = 0, v1 = 0;
        if (i < TC3_K) {
            v0 = a0[i];
            v1 = a0[i] ^ a1[i] ^ (i < TC3_L ? a2[i] : 0);
            e1[i] = v1;
        }
        ex[i]  = v0 ^ s;
        ex1[i] = v1 ^ s;
    }
}

static void tc3_mul(uint64_t * __restrict__ r,
                    const uint64_t * __restrict__ a,
                    const uint64_t * __restrict__ b)
{
    uint64_t ea1[TC3_K], eb1[TC3_K];
    uint64_t eax[TC3_M], ebx[TC3_M], eax1[TC3_M], ebx1[TC3_M];
    uint64_t p1[2u * TC3_K];
    uint64_t px[2u * TC3_M], px1[2u * TC3_M];
    uint64_t tmp[4u * TC3_M];

    tc3_eval(ea1, eax, eax1, a);
    tc3_eval(eb1, ebx, ebx1, b);

    uint64_t *p0   = r;                 /* 2k words, = C0 */
    uint64_t *pinf = r + 4u * TC3_K;    /* 2l words, = C4 */

    TC3_KMUL_K(p0, a, b, tmp);
    TC3_KMUL_L(pinf, a + 2u * TC3_K, b + 2u * TC3_K, tmp);
    TC3_KMUL_K(p1, ea1, eb1, tmp);
    TC3_KMUL_M(px, eax, ebx, tmp);
    TC3_KMUL_M(px1, eax1, ebx1, tmp);

#define P0Z(i)   ((i) < 2u * TC3_K ? p0[(i)] : 0)
#define W1Z(i)   ((i) < 2u * TC3_K ? w1[(i)] : 0)
#define PINFZ(i) ((i) < 2u * TC3_L ? pinf[(i)] : 0)

    uint64_t *w3 = px1;
    uint64_t *w1 = p1;
    uint64_t *w2 = px;

    /* W3 = Px1 + Px */
    for (size_t i = 0; i < 2u * TC3_M; i++)
        w3[i] ^= px[i];

    /* W1 = P1 + P0 */
    for (size_t i = 0; i < 2u * TC3_K; i++)
        w1[i] ^= p0[i];

    /* W2 = (Px + P0) / x   (in place, forward: reads i+1 before writing it) */
    for (size_t i = 0; i + 1u < 2u * TC3_M; i++)
        w2[i] = px[i + 1u] ^ P0Z(i + 1u);
    w2[2u * TC3_M - 1u] = 0;

    /* W2 = (W2 + W3 + Pinf + x^3 Pinf) / (x+1)   (prefix XOR) */
    {
        uint64_t q = 0;
        for (size_t i = 0; i < 2u * TC3_M; i++) {
            uint64_t t = w2[i] ^ w3[i] ^ PINFZ(i) ^ (i >= 3u ? PINFZ(i - 3u) : 0);
            q ^= t;
            w2[i] = q;
        }
    }

    /* W3 = ((W3 + W1) / x) / (x+1)   (in place, forward) */
    {
        uint64_t q = 0;
        for (size_t i = 0; i + 1u < 2u * TC3_M; i++) {
            q ^= w3[i + 1u] ^ W1Z(i + 1u);
            w3[i] = q;
        }
        w3[2u * TC3_M - 1u] = 0;
    }

    /* Recomposition. P0 occupies r[0,2k), Pinf occupies r[4k,2n).
     * C2 = W2 + W3 is assigned to r[2k,4k) (untouched so far).
     * C1 = W1 + Pinf + W2 is XORed into r[k,3k) (after P0 is no longer read).
     * C3 = W3 is XORed into r[3k, min(5k,2n)) (after Pinf is no longer read).
     * C1..C3 have exactly 2k significant words; the rest of W1..W3 is zero. */
    for (size_t i = 0; i < 2u * TC3_K; i++)
        r[2u * TC3_K + i] = w2[i] ^ w3[i];

    for (size_t i = 0; i < 2u * TC3_K; i++)
        r[TC3_K + i] ^= w1[i] ^ PINFZ(i) ^ w2[i];

    {
        const size_t c3_len = (5u * TC3_K <= 2u * TC3_N) ? 2u * TC3_K
                                                         : 2u * TC3_N - 3u * TC3_K;
        for (size_t i = 0; i < c3_len; i++)
            r[3u * TC3_K + i] ^= w3[i];
    }

#undef P0Z
#undef W1Z
#undef PINFZ
}

#endif /* EXP_TC3_BODRATO_H */
