/* eqcheck_host.c — host (x86) check of karaleaf_gen.h against the shipped Comba
 * leaves, with a software clmul. gcc -O2 eqcheck_host.c -o eq && ./eq */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static inline uint64_t sw_clmul(uint64_t x, uint64_t y)
{ uint64_t r = 0; for (int i = 0; i < 64; i++) r ^= ((y >> i) & 1) ? x << i : 0; return r; }
static inline uint64_t sw_clmulh(uint64_t x, uint64_t y)
{ uint64_t r = 0; for (int i = 1; i < 64; i++) r ^= ((y >> i) & 1) ? x >> (64 - i) : 0; return r; }
#define KL_CLMUL sw_clmul
#define KL_CLMULH sw_clmulh
#define KL_COLUMN_BARRIER(...) do { } while (0)
#include "karaleaf_gen.h"
static void ref(uint64_t *r, const uint64_t *a, const uint64_t *b, int n)
{
    memset(r, 0, 16 * n);
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
        r[i + j] ^= sw_clmul(a[i], b[j]); r[i + j + 1] ^= sw_clmulh(a[i], b[j]);
    }
}
typedef void (*leaf_t)(uint64_t *, const uint64_t *, const uint64_t *);
int main(void)
{
    static const char *names[] = {"kwp", "kwpr"};
    leaf_t tab[2][17] = {
        {[8] = clmul_leaf_kwp_n8, [9] = clmul_leaf_kwp_n9, [10] = clmul_leaf_kwp_n10, [11] = clmul_leaf_kwp_n11,
         [12] = clmul_leaf_kwp_n12, [13] = clmul_leaf_kwp_n13, [14] = clmul_leaf_kwp_n14, [15] = clmul_leaf_kwp_n15,
         [16] = clmul_leaf_kwp_n16},
        {[8] = clmul_leaf_kwpr_n8, [9] = clmul_leaf_kwpr_n9, [10] = clmul_leaf_kwpr_n10, [11] = clmul_leaf_kwpr_n11,
         [12] = clmul_leaf_kwpr_n12, [13] = clmul_leaf_kwpr_n13, [14] = clmul_leaf_kwpr_n14, [15] = clmul_leaf_kwpr_n15,
         [16] = clmul_leaf_kwpr_n16},
    };
    uint64_t x = 0x9e3779b97f4a7c15ULL, a[16], b[16], r1[32], r2[32];
    int bad = 0, tot = 0;
    for (int v = 0; v < 2; v++) for (int n = 8; n <= 16; n++) for (int t = 0; t < 3000; t++) {
        leaf_t *f = tab[v];
        for (int i = 0; i < n; i++) {
            x ^= x << 13; x ^= x >> 7; x ^= x << 17; a[i] = x;
            x ^= x << 13; x ^= x >> 7; x ^= x << 17; b[i] = x;
            if (t == 0) a[i] = b[i] = ~0ULL;                       /* all ones */
            if (t == 1) { a[i] = (i == n - 1) ? 1ULL << 63 : 0; b[i] = (i == 0) ? 1 : 0; }
            if (t % 7 == 2) { a[i] &= a[i] >> 3 & a[i] >> 11; }    /* sparse */
        }
        ref(r1, a, b, n); memset(r2, 0xA5, sizeof r2); f[n](r2, a, b);
        tot++; if (memcmp(r1, r2, 16 * n)) { if (bad++ < 5) printf("MISMATCH %s n=%d t=%d\n", names[v], n, t); }
    }
    printf("%s %d/%d\n", bad ? "FAIL" : "OK", tot - bad, tot);
    return bad != 0;
}
