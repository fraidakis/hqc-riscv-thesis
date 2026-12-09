#ifndef EXP_RVV_T2OPT_LEAVES_MIX_GEN_H
#define EXP_RVV_T2OPT_LEAVES_MIX_GEN_H
/* Derived from EXP-zbc-regleaf/regleaf_leaves_gen.h by EXP-rvv-t2-opt (per-size attributes:
 * LEAF_ATTR_SMALL for n <= 9, LEAF_ATTR_BIG above). Do not edit. */
/* Requires CLMUL/CLMULH/LEAF_ATTR, clmul_leaf_n8/9/14/15 and clmul_leaf_rw. */

/* n=2: 4 clmul + 4 clmulh, row blocks [(0, 2)]. */
static LEAF_ATTR_SMALL
void clmul_leaf_comba_n2(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1];
    {
    uint64_t a0 = a[0], a1 = a[1];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1));
    {
        uint64_t lo = CLMUL(a1, b1);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1));
    {
        uint64_t hi = CLMULH(a1, b1);
        r[3] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1));
    }
}

/* n=3: 9 clmul + 9 clmulh, row blocks [(0, 3)]. */
static LEAF_ATTR_SMALL
void clmul_leaf_comba_n3(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2));
    {
        uint64_t lo = CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2));
    {
        uint64_t lo = CLMUL(a2, b2);
        uint64_t hi = CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2));
    {
        uint64_t hi = CLMULH(a2, b2);
        r[5] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2));
    }
}

/* n=4: 16 clmul + 16 clmulh, row blocks [(0, 4)]. */
static LEAF_ATTR_SMALL
void clmul_leaf_comba_n4(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    {
        uint64_t lo = CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    {
        uint64_t lo = CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        uint64_t hi = CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    {
        uint64_t lo = CLMUL(a3, b3);
        uint64_t hi = CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    {
        uint64_t hi = CLMULH(a3, b3);
        r[7] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    }
}

/* n=5: 25 clmul + 25 clmulh, row blocks [(0, 5)]. */
static LEAF_ATTR_SMALL
void clmul_leaf_comba_n5(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t lo = CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t lo = CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        uint64_t hi = CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t lo = CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        uint64_t hi = CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t lo = CLMUL(a4, b4);
        uint64_t hi = CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    {
        uint64_t hi = CLMULH(a4, b4);
        r[9] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    }
}

/* n=6: 36 clmul + 36 clmulh, row blocks [(0, 6)]. */
static LEAF_ATTR_SMALL
void clmul_leaf_comba_n6(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        uint64_t hi = CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        uint64_t hi = CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        uint64_t hi = CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t lo = CLMUL(a5, b5);
        uint64_t hi = CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    {
        uint64_t hi = CLMULH(a5, b5);
        r[11] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    }
}

/* n=7: 49 clmul + 49 clmulh, row blocks [(0, 7)]. */
static LEAF_ATTR_SMALL
void clmul_leaf_comba_n7(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5], a6 = a[6];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        lo ^= CLMUL(a6, b0);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        lo ^= CLMUL(a6, b1);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        hi ^= CLMULH(a6, b0);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        lo ^= CLMUL(a6, b2);
        uint64_t hi = CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        hi ^= CLMULH(a6, b1);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        lo ^= CLMUL(a6, b3);
        uint64_t hi = CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        hi ^= CLMULH(a6, b2);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        lo ^= CLMUL(a6, b4);
        uint64_t hi = CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        hi ^= CLMULH(a6, b3);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a5, b6);
        lo ^= CLMUL(a6, b5);
        uint64_t hi = CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        hi ^= CLMULH(a6, b4);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t lo = CLMUL(a6, b6);
        uint64_t hi = CLMULH(a5, b6);
        hi ^= CLMULH(a6, b5);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    {
        uint64_t hi = CLMULH(a6, b6);
        r[13] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    }
}

/* n=8: 64 clmul + 64 clmulh, row blocks [(0, 8)]. */
static LEAF_ATTR_SMALL
void clmul_leaf_comba_n8(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5], a6 = a[6], a7 = a[7];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        lo ^= CLMUL(a6, b0);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        lo ^= CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        hi ^= CLMULH(a6, b0);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        lo ^= CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        hi ^= CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        lo ^= CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        uint64_t hi = CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        hi ^= CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a3, b7);
        lo ^= CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        lo ^= CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        uint64_t hi = CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        hi ^= CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        lo ^= CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        uint64_t hi = CLMULH(a3, b7);
        hi ^= CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        hi ^= CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a5, b7);
        lo ^= CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        uint64_t hi = CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        hi ^= CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        uint64_t hi = CLMULH(a5, b7);
        hi ^= CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t lo = CLMUL(a7, b7);
        uint64_t hi = CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    {
        uint64_t hi = CLMULH(a7, b7);
        r[15] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6));
    COLUMN_BARRIER("+r"(b7));
    }
}

/* n=9: 81 clmul + 81 clmulh, row blocks [(0, 9)]. */
static LEAF_ATTR_SMALL
void clmul_leaf_comba_n9(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5], a6 = a[6], a7 = a[7], a8 = a[8];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        lo ^= CLMUL(a6, b0);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        lo ^= CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        hi ^= CLMULH(a6, b0);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        lo ^= CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        lo ^= CLMUL(a8, b0);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        hi ^= CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a1, b8);
        lo ^= CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        lo ^= CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        lo ^= CLMUL(a8, b1);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        hi ^= CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        hi ^= CLMULH(a8, b0);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a2, b8);
        lo ^= CLMUL(a3, b7);
        lo ^= CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        lo ^= CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        lo ^= CLMUL(a8, b2);
        uint64_t hi = CLMULH(a1, b8);
        hi ^= CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        hi ^= CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        hi ^= CLMULH(a8, b1);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a3, b8);
        lo ^= CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        lo ^= CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        lo ^= CLMUL(a8, b3);
        uint64_t hi = CLMULH(a2, b8);
        hi ^= CLMULH(a3, b7);
        hi ^= CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        hi ^= CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        hi ^= CLMULH(a8, b2);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a4, b8);
        lo ^= CLMUL(a5, b7);
        lo ^= CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        lo ^= CLMUL(a8, b4);
        uint64_t hi = CLMULH(a3, b8);
        hi ^= CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        hi ^= CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        hi ^= CLMULH(a8, b3);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a5, b8);
        lo ^= CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        lo ^= CLMUL(a8, b5);
        uint64_t hi = CLMULH(a4, b8);
        hi ^= CLMULH(a5, b7);
        hi ^= CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        hi ^= CLMULH(a8, b4);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a6, b8);
        lo ^= CLMUL(a7, b7);
        lo ^= CLMUL(a8, b6);
        uint64_t hi = CLMULH(a5, b8);
        hi ^= CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        hi ^= CLMULH(a8, b5);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a7, b8);
        lo ^= CLMUL(a8, b7);
        uint64_t hi = CLMULH(a6, b8);
        hi ^= CLMULH(a7, b7);
        hi ^= CLMULH(a8, b6);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t lo = CLMUL(a8, b8);
        uint64_t hi = CLMULH(a7, b8);
        hi ^= CLMULH(a8, b7);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    {
        uint64_t hi = CLMULH(a8, b8);
        r[17] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5));
    COLUMN_BARRIER("+r"(b6), "+r"(b7), "+r"(b8));
    }
}

/* n=10: 100 clmul + 100 clmulh, row blocks [(0, 10)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n10(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5], a6 = a[6], a7 = a[7], a8 = a[8], a9 = a[9];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        lo ^= CLMUL(a6, b0);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        lo ^= CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        hi ^= CLMULH(a6, b0);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        lo ^= CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        lo ^= CLMUL(a8, b0);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        hi ^= CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a0, b9);
        lo ^= CLMUL(a1, b8);
        lo ^= CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        lo ^= CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        lo ^= CLMUL(a8, b1);
        lo ^= CLMUL(a9, b0);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        hi ^= CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        hi ^= CLMULH(a8, b0);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a1, b9);
        lo ^= CLMUL(a2, b8);
        lo ^= CLMUL(a3, b7);
        lo ^= CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        lo ^= CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        lo ^= CLMUL(a8, b2);
        lo ^= CLMUL(a9, b1);
        uint64_t hi = CLMULH(a0, b9);
        hi ^= CLMULH(a1, b8);
        hi ^= CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        hi ^= CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        hi ^= CLMULH(a8, b1);
        hi ^= CLMULH(a9, b0);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a2, b9);
        lo ^= CLMUL(a3, b8);
        lo ^= CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        lo ^= CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        lo ^= CLMUL(a8, b3);
        lo ^= CLMUL(a9, b2);
        uint64_t hi = CLMULH(a1, b9);
        hi ^= CLMULH(a2, b8);
        hi ^= CLMULH(a3, b7);
        hi ^= CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        hi ^= CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        hi ^= CLMULH(a8, b2);
        hi ^= CLMULH(a9, b1);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a3, b9);
        lo ^= CLMUL(a4, b8);
        lo ^= CLMUL(a5, b7);
        lo ^= CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        lo ^= CLMUL(a8, b4);
        lo ^= CLMUL(a9, b3);
        uint64_t hi = CLMULH(a2, b9);
        hi ^= CLMULH(a3, b8);
        hi ^= CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        hi ^= CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        hi ^= CLMULH(a8, b3);
        hi ^= CLMULH(a9, b2);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a4, b9);
        lo ^= CLMUL(a5, b8);
        lo ^= CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        lo ^= CLMUL(a8, b5);
        lo ^= CLMUL(a9, b4);
        uint64_t hi = CLMULH(a3, b9);
        hi ^= CLMULH(a4, b8);
        hi ^= CLMULH(a5, b7);
        hi ^= CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        hi ^= CLMULH(a8, b4);
        hi ^= CLMULH(a9, b3);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a5, b9);
        lo ^= CLMUL(a6, b8);
        lo ^= CLMUL(a7, b7);
        lo ^= CLMUL(a8, b6);
        lo ^= CLMUL(a9, b5);
        uint64_t hi = CLMULH(a4, b9);
        hi ^= CLMULH(a5, b8);
        hi ^= CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        hi ^= CLMULH(a8, b5);
        hi ^= CLMULH(a9, b4);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a6, b9);
        lo ^= CLMUL(a7, b8);
        lo ^= CLMUL(a8, b7);
        lo ^= CLMUL(a9, b6);
        uint64_t hi = CLMULH(a5, b9);
        hi ^= CLMULH(a6, b8);
        hi ^= CLMULH(a7, b7);
        hi ^= CLMULH(a8, b6);
        hi ^= CLMULH(a9, b5);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a7, b9);
        lo ^= CLMUL(a8, b8);
        lo ^= CLMUL(a9, b7);
        uint64_t hi = CLMULH(a6, b9);
        hi ^= CLMULH(a7, b8);
        hi ^= CLMULH(a8, b7);
        hi ^= CLMULH(a9, b6);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a8, b9);
        lo ^= CLMUL(a9, b8);
        uint64_t hi = CLMULH(a7, b9);
        hi ^= CLMULH(a8, b8);
        hi ^= CLMULH(a9, b7);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t lo = CLMUL(a9, b9);
        uint64_t hi = CLMULH(a8, b9);
        hi ^= CLMULH(a9, b8);
        r[18] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    {
        uint64_t hi = CLMULH(a9, b9);
        r[19] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4));
    COLUMN_BARRIER("+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    }
}

/* n=11: 121 clmul + 121 clmulh, row blocks [(0, 11)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n11(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9], b10 = b[10];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5], a6 = a[6], a7 = a[7], a8 = a[8], a9 = a[9], a10 = a[10];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        lo ^= CLMUL(a6, b0);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        lo ^= CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        hi ^= CLMULH(a6, b0);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        lo ^= CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        lo ^= CLMUL(a8, b0);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        hi ^= CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b9);
        lo ^= CLMUL(a1, b8);
        lo ^= CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        lo ^= CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        lo ^= CLMUL(a8, b1);
        lo ^= CLMUL(a9, b0);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        hi ^= CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        hi ^= CLMULH(a8, b0);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a0, b10);
        lo ^= CLMUL(a1, b9);
        lo ^= CLMUL(a2, b8);
        lo ^= CLMUL(a3, b7);
        lo ^= CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        lo ^= CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        lo ^= CLMUL(a8, b2);
        lo ^= CLMUL(a9, b1);
        lo ^= CLMUL(a10, b0);
        uint64_t hi = CLMULH(a0, b9);
        hi ^= CLMULH(a1, b8);
        hi ^= CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        hi ^= CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        hi ^= CLMULH(a8, b1);
        hi ^= CLMULH(a9, b0);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a1, b10);
        lo ^= CLMUL(a2, b9);
        lo ^= CLMUL(a3, b8);
        lo ^= CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        lo ^= CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        lo ^= CLMUL(a8, b3);
        lo ^= CLMUL(a9, b2);
        lo ^= CLMUL(a10, b1);
        uint64_t hi = CLMULH(a0, b10);
        hi ^= CLMULH(a1, b9);
        hi ^= CLMULH(a2, b8);
        hi ^= CLMULH(a3, b7);
        hi ^= CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        hi ^= CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        hi ^= CLMULH(a8, b2);
        hi ^= CLMULH(a9, b1);
        hi ^= CLMULH(a10, b0);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a2, b10);
        lo ^= CLMUL(a3, b9);
        lo ^= CLMUL(a4, b8);
        lo ^= CLMUL(a5, b7);
        lo ^= CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        lo ^= CLMUL(a8, b4);
        lo ^= CLMUL(a9, b3);
        lo ^= CLMUL(a10, b2);
        uint64_t hi = CLMULH(a1, b10);
        hi ^= CLMULH(a2, b9);
        hi ^= CLMULH(a3, b8);
        hi ^= CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        hi ^= CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        hi ^= CLMULH(a8, b3);
        hi ^= CLMULH(a9, b2);
        hi ^= CLMULH(a10, b1);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a3, b10);
        lo ^= CLMUL(a4, b9);
        lo ^= CLMUL(a5, b8);
        lo ^= CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        lo ^= CLMUL(a8, b5);
        lo ^= CLMUL(a9, b4);
        lo ^= CLMUL(a10, b3);
        uint64_t hi = CLMULH(a2, b10);
        hi ^= CLMULH(a3, b9);
        hi ^= CLMULH(a4, b8);
        hi ^= CLMULH(a5, b7);
        hi ^= CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        hi ^= CLMULH(a8, b4);
        hi ^= CLMULH(a9, b3);
        hi ^= CLMULH(a10, b2);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a4, b10);
        lo ^= CLMUL(a5, b9);
        lo ^= CLMUL(a6, b8);
        lo ^= CLMUL(a7, b7);
        lo ^= CLMUL(a8, b6);
        lo ^= CLMUL(a9, b5);
        lo ^= CLMUL(a10, b4);
        uint64_t hi = CLMULH(a3, b10);
        hi ^= CLMULH(a4, b9);
        hi ^= CLMULH(a5, b8);
        hi ^= CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        hi ^= CLMULH(a8, b5);
        hi ^= CLMULH(a9, b4);
        hi ^= CLMULH(a10, b3);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a5, b10);
        lo ^= CLMUL(a6, b9);
        lo ^= CLMUL(a7, b8);
        lo ^= CLMUL(a8, b7);
        lo ^= CLMUL(a9, b6);
        lo ^= CLMUL(a10, b5);
        uint64_t hi = CLMULH(a4, b10);
        hi ^= CLMULH(a5, b9);
        hi ^= CLMULH(a6, b8);
        hi ^= CLMULH(a7, b7);
        hi ^= CLMULH(a8, b6);
        hi ^= CLMULH(a9, b5);
        hi ^= CLMULH(a10, b4);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a6, b10);
        lo ^= CLMUL(a7, b9);
        lo ^= CLMUL(a8, b8);
        lo ^= CLMUL(a9, b7);
        lo ^= CLMUL(a10, b6);
        uint64_t hi = CLMULH(a5, b10);
        hi ^= CLMULH(a6, b9);
        hi ^= CLMULH(a7, b8);
        hi ^= CLMULH(a8, b7);
        hi ^= CLMULH(a9, b6);
        hi ^= CLMULH(a10, b5);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a7, b10);
        lo ^= CLMUL(a8, b9);
        lo ^= CLMUL(a9, b8);
        lo ^= CLMUL(a10, b7);
        uint64_t hi = CLMULH(a6, b10);
        hi ^= CLMULH(a7, b9);
        hi ^= CLMULH(a8, b8);
        hi ^= CLMULH(a9, b7);
        hi ^= CLMULH(a10, b6);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a8, b10);
        lo ^= CLMUL(a9, b9);
        lo ^= CLMUL(a10, b8);
        uint64_t hi = CLMULH(a7, b10);
        hi ^= CLMULH(a8, b9);
        hi ^= CLMULH(a9, b8);
        hi ^= CLMULH(a10, b7);
        r[18] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a9, b10);
        lo ^= CLMUL(a10, b9);
        uint64_t hi = CLMULH(a8, b10);
        hi ^= CLMULH(a9, b9);
        hi ^= CLMULH(a10, b8);
        r[19] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t lo = CLMUL(a10, b10);
        uint64_t hi = CLMULH(a9, b10);
        hi ^= CLMULH(a10, b9);
        r[20] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    {
        uint64_t hi = CLMULH(a10, b10);
        r[21] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3));
    COLUMN_BARRIER("+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    }
}

/* n=12: 144 clmul + 144 clmulh, row blocks [(0, 7), (7, 12)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n12(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9], b10 = b[10], b11 = b[11];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5], a6 = a[6];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        lo ^= CLMUL(a6, b0);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        lo ^= CLMUL(a6, b1);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        hi ^= CLMULH(a6, b0);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        lo ^= CLMUL(a6, b2);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        hi ^= CLMULH(a6, b1);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b9);
        lo ^= CLMUL(a1, b8);
        lo ^= CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        lo ^= CLMUL(a6, b3);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        hi ^= CLMULH(a6, b2);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b10);
        lo ^= CLMUL(a1, b9);
        lo ^= CLMUL(a2, b8);
        lo ^= CLMUL(a3, b7);
        lo ^= CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        lo ^= CLMUL(a6, b4);
        uint64_t hi = CLMULH(a0, b9);
        hi ^= CLMULH(a1, b8);
        hi ^= CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        hi ^= CLMULH(a6, b3);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a0, b11);
        lo ^= CLMUL(a1, b10);
        lo ^= CLMUL(a2, b9);
        lo ^= CLMUL(a3, b8);
        lo ^= CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        lo ^= CLMUL(a6, b5);
        uint64_t hi = CLMULH(a0, b10);
        hi ^= CLMULH(a1, b9);
        hi ^= CLMULH(a2, b8);
        hi ^= CLMULH(a3, b7);
        hi ^= CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        hi ^= CLMULH(a6, b4);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a1, b11);
        lo ^= CLMUL(a2, b10);
        lo ^= CLMUL(a3, b9);
        lo ^= CLMUL(a4, b8);
        lo ^= CLMUL(a5, b7);
        lo ^= CLMUL(a6, b6);
        uint64_t hi = CLMULH(a0, b11);
        hi ^= CLMULH(a1, b10);
        hi ^= CLMULH(a2, b9);
        hi ^= CLMULH(a3, b8);
        hi ^= CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        hi ^= CLMULH(a6, b5);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a2, b11);
        lo ^= CLMUL(a3, b10);
        lo ^= CLMUL(a4, b9);
        lo ^= CLMUL(a5, b8);
        lo ^= CLMUL(a6, b7);
        uint64_t hi = CLMULH(a1, b11);
        hi ^= CLMULH(a2, b10);
        hi ^= CLMULH(a3, b9);
        hi ^= CLMULH(a4, b8);
        hi ^= CLMULH(a5, b7);
        hi ^= CLMULH(a6, b6);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a3, b11);
        lo ^= CLMUL(a4, b10);
        lo ^= CLMUL(a5, b9);
        lo ^= CLMUL(a6, b8);
        uint64_t hi = CLMULH(a2, b11);
        hi ^= CLMULH(a3, b10);
        hi ^= CLMULH(a4, b9);
        hi ^= CLMULH(a5, b8);
        hi ^= CLMULH(a6, b7);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a4, b11);
        lo ^= CLMUL(a5, b10);
        lo ^= CLMUL(a6, b9);
        uint64_t hi = CLMULH(a3, b11);
        hi ^= CLMULH(a4, b10);
        hi ^= CLMULH(a5, b9);
        hi ^= CLMULH(a6, b8);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a5, b11);
        lo ^= CLMUL(a6, b10);
        uint64_t hi = CLMULH(a4, b11);
        hi ^= CLMULH(a5, b10);
        hi ^= CLMULH(a6, b9);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a6, b11);
        uint64_t hi = CLMULH(a5, b11);
        hi ^= CLMULH(a6, b10);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    {
        uint64_t hi = CLMULH(a6, b11);
        r[18] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7));
    COLUMN_BARRIER("+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    }
    {
    uint64_t a7 = a[7], a8 = a[8], a9 = a[9], a10 = a[10], a11 = a[11];
    {
        uint64_t lo = CLMUL(a7, b0);
        r[7] ^= lo;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b1);
        lo ^= CLMUL(a8, b0);
        uint64_t hi = CLMULH(a7, b0);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b2);
        lo ^= CLMUL(a8, b1);
        lo ^= CLMUL(a9, b0);
        uint64_t hi = CLMULH(a7, b1);
        hi ^= CLMULH(a8, b0);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b3);
        lo ^= CLMUL(a8, b2);
        lo ^= CLMUL(a9, b1);
        lo ^= CLMUL(a10, b0);
        uint64_t hi = CLMULH(a7, b2);
        hi ^= CLMULH(a8, b1);
        hi ^= CLMULH(a9, b0);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b4);
        lo ^= CLMUL(a8, b3);
        lo ^= CLMUL(a9, b2);
        lo ^= CLMUL(a10, b1);
        lo ^= CLMUL(a11, b0);
        uint64_t hi = CLMULH(a7, b3);
        hi ^= CLMULH(a8, b2);
        hi ^= CLMULH(a9, b1);
        hi ^= CLMULH(a10, b0);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b5);
        lo ^= CLMUL(a8, b4);
        lo ^= CLMUL(a9, b3);
        lo ^= CLMUL(a10, b2);
        lo ^= CLMUL(a11, b1);
        uint64_t hi = CLMULH(a7, b4);
        hi ^= CLMULH(a8, b3);
        hi ^= CLMULH(a9, b2);
        hi ^= CLMULH(a10, b1);
        hi ^= CLMULH(a11, b0);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b6);
        lo ^= CLMUL(a8, b5);
        lo ^= CLMUL(a9, b4);
        lo ^= CLMUL(a10, b3);
        lo ^= CLMUL(a11, b2);
        uint64_t hi = CLMULH(a7, b5);
        hi ^= CLMULH(a8, b4);
        hi ^= CLMULH(a9, b3);
        hi ^= CLMULH(a10, b2);
        hi ^= CLMULH(a11, b1);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b7);
        lo ^= CLMUL(a8, b6);
        lo ^= CLMUL(a9, b5);
        lo ^= CLMUL(a10, b4);
        lo ^= CLMUL(a11, b3);
        uint64_t hi = CLMULH(a7, b6);
        hi ^= CLMULH(a8, b5);
        hi ^= CLMULH(a9, b4);
        hi ^= CLMULH(a10, b3);
        hi ^= CLMULH(a11, b2);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b8);
        lo ^= CLMUL(a8, b7);
        lo ^= CLMUL(a9, b6);
        lo ^= CLMUL(a10, b5);
        lo ^= CLMUL(a11, b4);
        uint64_t hi = CLMULH(a7, b7);
        hi ^= CLMULH(a8, b6);
        hi ^= CLMULH(a9, b5);
        hi ^= CLMULH(a10, b4);
        hi ^= CLMULH(a11, b3);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b9);
        lo ^= CLMUL(a8, b8);
        lo ^= CLMUL(a9, b7);
        lo ^= CLMUL(a10, b6);
        lo ^= CLMUL(a11, b5);
        uint64_t hi = CLMULH(a7, b8);
        hi ^= CLMULH(a8, b7);
        hi ^= CLMULH(a9, b6);
        hi ^= CLMULH(a10, b5);
        hi ^= CLMULH(a11, b4);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b10);
        lo ^= CLMUL(a8, b9);
        lo ^= CLMUL(a9, b8);
        lo ^= CLMUL(a10, b7);
        lo ^= CLMUL(a11, b6);
        uint64_t hi = CLMULH(a7, b9);
        hi ^= CLMULH(a8, b8);
        hi ^= CLMULH(a9, b7);
        hi ^= CLMULH(a10, b6);
        hi ^= CLMULH(a11, b5);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a7, b11);
        lo ^= CLMUL(a8, b10);
        lo ^= CLMUL(a9, b9);
        lo ^= CLMUL(a10, b8);
        lo ^= CLMUL(a11, b7);
        uint64_t hi = CLMULH(a7, b10);
        hi ^= CLMULH(a8, b9);
        hi ^= CLMULH(a9, b8);
        hi ^= CLMULH(a10, b7);
        hi ^= CLMULH(a11, b6);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a8, b11);
        lo ^= CLMUL(a9, b10);
        lo ^= CLMUL(a10, b9);
        lo ^= CLMUL(a11, b8);
        uint64_t hi = CLMULH(a7, b11);
        hi ^= CLMULH(a8, b10);
        hi ^= CLMULH(a9, b9);
        hi ^= CLMULH(a10, b8);
        hi ^= CLMULH(a11, b7);
        r[19] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a9, b11);
        lo ^= CLMUL(a10, b10);
        lo ^= CLMUL(a11, b9);
        uint64_t hi = CLMULH(a8, b11);
        hi ^= CLMULH(a9, b10);
        hi ^= CLMULH(a10, b9);
        hi ^= CLMULH(a11, b8);
        r[20] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a10, b11);
        lo ^= CLMUL(a11, b10);
        uint64_t hi = CLMULH(a9, b11);
        hi ^= CLMULH(a10, b10);
        hi ^= CLMULH(a11, b9);
        r[21] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t lo = CLMUL(a11, b11);
        uint64_t hi = CLMULH(a10, b11);
        hi ^= CLMULH(a11, b10);
        r[22] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    {
        uint64_t hi = CLMULH(a11, b11);
        r[23] = hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11));
    }
}

/* n=13: 169 clmul + 169 clmulh, row blocks [(0, 6), (6, 12), (12, 13)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n13(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9], b10 = b[10], b11 = b[11], b12 = b[12];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b9);
        lo ^= CLMUL(a1, b8);
        lo ^= CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b10);
        lo ^= CLMUL(a1, b9);
        lo ^= CLMUL(a2, b8);
        lo ^= CLMUL(a3, b7);
        lo ^= CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        uint64_t hi = CLMULH(a0, b9);
        hi ^= CLMULH(a1, b8);
        hi ^= CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b11);
        lo ^= CLMUL(a1, b10);
        lo ^= CLMUL(a2, b9);
        lo ^= CLMUL(a3, b8);
        lo ^= CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        uint64_t hi = CLMULH(a0, b10);
        hi ^= CLMULH(a1, b9);
        hi ^= CLMULH(a2, b8);
        hi ^= CLMULH(a3, b7);
        hi ^= CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a0, b12);
        lo ^= CLMUL(a1, b11);
        lo ^= CLMUL(a2, b10);
        lo ^= CLMUL(a3, b9);
        lo ^= CLMUL(a4, b8);
        lo ^= CLMUL(a5, b7);
        uint64_t hi = CLMULH(a0, b11);
        hi ^= CLMULH(a1, b10);
        hi ^= CLMULH(a2, b9);
        hi ^= CLMULH(a3, b8);
        hi ^= CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a1, b12);
        lo ^= CLMUL(a2, b11);
        lo ^= CLMUL(a3, b10);
        lo ^= CLMUL(a4, b9);
        lo ^= CLMUL(a5, b8);
        uint64_t hi = CLMULH(a0, b12);
        hi ^= CLMULH(a1, b11);
        hi ^= CLMULH(a2, b10);
        hi ^= CLMULH(a3, b9);
        hi ^= CLMULH(a4, b8);
        hi ^= CLMULH(a5, b7);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a2, b12);
        lo ^= CLMUL(a3, b11);
        lo ^= CLMUL(a4, b10);
        lo ^= CLMUL(a5, b9);
        uint64_t hi = CLMULH(a1, b12);
        hi ^= CLMULH(a2, b11);
        hi ^= CLMULH(a3, b10);
        hi ^= CLMULH(a4, b9);
        hi ^= CLMULH(a5, b8);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a3, b12);
        lo ^= CLMUL(a4, b11);
        lo ^= CLMUL(a5, b10);
        uint64_t hi = CLMULH(a2, b12);
        hi ^= CLMULH(a3, b11);
        hi ^= CLMULH(a4, b10);
        hi ^= CLMULH(a5, b9);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a4, b12);
        lo ^= CLMUL(a5, b11);
        uint64_t hi = CLMULH(a3, b12);
        hi ^= CLMULH(a4, b11);
        hi ^= CLMULH(a5, b10);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a5, b12);
        uint64_t hi = CLMULH(a4, b12);
        hi ^= CLMULH(a5, b11);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t hi = CLMULH(a5, b12);
        r[18] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    }
    {
    uint64_t a6 = a[6], a7 = a[7], a8 = a[8], a9 = a[9], a10 = a[10], a11 = a[11];
    {
        uint64_t lo = CLMUL(a6, b0);
        r[6] ^= lo;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a6, b0);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        lo ^= CLMUL(a8, b0);
        uint64_t hi = CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        lo ^= CLMUL(a8, b1);
        lo ^= CLMUL(a9, b0);
        uint64_t hi = CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        hi ^= CLMULH(a8, b0);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        lo ^= CLMUL(a8, b2);
        lo ^= CLMUL(a9, b1);
        lo ^= CLMUL(a10, b0);
        uint64_t hi = CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        hi ^= CLMULH(a8, b1);
        hi ^= CLMULH(a9, b0);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        lo ^= CLMUL(a8, b3);
        lo ^= CLMUL(a9, b2);
        lo ^= CLMUL(a10, b1);
        lo ^= CLMUL(a11, b0);
        uint64_t hi = CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        hi ^= CLMULH(a8, b2);
        hi ^= CLMULH(a9, b1);
        hi ^= CLMULH(a10, b0);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        lo ^= CLMUL(a8, b4);
        lo ^= CLMUL(a9, b3);
        lo ^= CLMUL(a10, b2);
        lo ^= CLMUL(a11, b1);
        uint64_t hi = CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        hi ^= CLMULH(a8, b3);
        hi ^= CLMULH(a9, b2);
        hi ^= CLMULH(a10, b1);
        hi ^= CLMULH(a11, b0);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        lo ^= CLMUL(a8, b5);
        lo ^= CLMUL(a9, b4);
        lo ^= CLMUL(a10, b3);
        lo ^= CLMUL(a11, b2);
        uint64_t hi = CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        hi ^= CLMULH(a8, b4);
        hi ^= CLMULH(a9, b3);
        hi ^= CLMULH(a10, b2);
        hi ^= CLMULH(a11, b1);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b8);
        lo ^= CLMUL(a7, b7);
        lo ^= CLMUL(a8, b6);
        lo ^= CLMUL(a9, b5);
        lo ^= CLMUL(a10, b4);
        lo ^= CLMUL(a11, b3);
        uint64_t hi = CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        hi ^= CLMULH(a8, b5);
        hi ^= CLMULH(a9, b4);
        hi ^= CLMULH(a10, b3);
        hi ^= CLMULH(a11, b2);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b9);
        lo ^= CLMUL(a7, b8);
        lo ^= CLMUL(a8, b7);
        lo ^= CLMUL(a9, b6);
        lo ^= CLMUL(a10, b5);
        lo ^= CLMUL(a11, b4);
        uint64_t hi = CLMULH(a6, b8);
        hi ^= CLMULH(a7, b7);
        hi ^= CLMULH(a8, b6);
        hi ^= CLMULH(a9, b5);
        hi ^= CLMULH(a10, b4);
        hi ^= CLMULH(a11, b3);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b10);
        lo ^= CLMUL(a7, b9);
        lo ^= CLMUL(a8, b8);
        lo ^= CLMUL(a9, b7);
        lo ^= CLMUL(a10, b6);
        lo ^= CLMUL(a11, b5);
        uint64_t hi = CLMULH(a6, b9);
        hi ^= CLMULH(a7, b8);
        hi ^= CLMULH(a8, b7);
        hi ^= CLMULH(a9, b6);
        hi ^= CLMULH(a10, b5);
        hi ^= CLMULH(a11, b4);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b11);
        lo ^= CLMUL(a7, b10);
        lo ^= CLMUL(a8, b9);
        lo ^= CLMUL(a9, b8);
        lo ^= CLMUL(a10, b7);
        lo ^= CLMUL(a11, b6);
        uint64_t hi = CLMULH(a6, b10);
        hi ^= CLMULH(a7, b9);
        hi ^= CLMULH(a8, b8);
        hi ^= CLMULH(a9, b7);
        hi ^= CLMULH(a10, b6);
        hi ^= CLMULH(a11, b5);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a6, b12);
        lo ^= CLMUL(a7, b11);
        lo ^= CLMUL(a8, b10);
        lo ^= CLMUL(a9, b9);
        lo ^= CLMUL(a10, b8);
        lo ^= CLMUL(a11, b7);
        uint64_t hi = CLMULH(a6, b11);
        hi ^= CLMULH(a7, b10);
        hi ^= CLMULH(a8, b9);
        hi ^= CLMULH(a9, b8);
        hi ^= CLMULH(a10, b7);
        hi ^= CLMULH(a11, b6);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a7, b12);
        lo ^= CLMUL(a8, b11);
        lo ^= CLMUL(a9, b10);
        lo ^= CLMUL(a10, b9);
        lo ^= CLMUL(a11, b8);
        uint64_t hi = CLMULH(a6, b12);
        hi ^= CLMULH(a7, b11);
        hi ^= CLMULH(a8, b10);
        hi ^= CLMULH(a9, b9);
        hi ^= CLMULH(a10, b8);
        hi ^= CLMULH(a11, b7);
        r[19] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a8, b12);
        lo ^= CLMUL(a9, b11);
        lo ^= CLMUL(a10, b10);
        lo ^= CLMUL(a11, b9);
        uint64_t hi = CLMULH(a7, b12);
        hi ^= CLMULH(a8, b11);
        hi ^= CLMULH(a9, b10);
        hi ^= CLMULH(a10, b9);
        hi ^= CLMULH(a11, b8);
        r[20] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a9, b12);
        lo ^= CLMUL(a10, b11);
        lo ^= CLMUL(a11, b10);
        uint64_t hi = CLMULH(a8, b12);
        hi ^= CLMULH(a9, b11);
        hi ^= CLMULH(a10, b10);
        hi ^= CLMULH(a11, b9);
        r[21] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a10, b12);
        lo ^= CLMUL(a11, b11);
        uint64_t hi = CLMULH(a9, b12);
        hi ^= CLMULH(a10, b11);
        hi ^= CLMULH(a11, b10);
        r[22] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a11, b12);
        uint64_t hi = CLMULH(a10, b12);
        hi ^= CLMULH(a11, b11);
        r[23] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t hi = CLMULH(a11, b12);
        r[24] = hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8));
    COLUMN_BARRIER("+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    }
    {
    uint64_t a12 = a[12];
    {
        uint64_t lo = CLMUL(a12, b0);
        r[12] ^= lo;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b1);
        uint64_t hi = CLMULH(a12, b0);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b2);
        uint64_t hi = CLMULH(a12, b1);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b3);
        uint64_t hi = CLMULH(a12, b2);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b4);
        uint64_t hi = CLMULH(a12, b3);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b5);
        uint64_t hi = CLMULH(a12, b4);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b6);
        uint64_t hi = CLMULH(a12, b5);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b7);
        uint64_t hi = CLMULH(a12, b6);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b8);
        uint64_t hi = CLMULH(a12, b7);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b9);
        uint64_t hi = CLMULH(a12, b8);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b10);
        uint64_t hi = CLMULH(a12, b9);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b11);
        uint64_t hi = CLMULH(a12, b10);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t lo = CLMUL(a12, b12);
        uint64_t hi = CLMULH(a12, b11);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    {
        uint64_t hi = CLMULH(a12, b12);
        r[25] = hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    }
}

/* n=14: 196 clmul + 196 clmulh, row blocks [(0, 5), (5, 10), (10, 14)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n14(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9], b10 = b[10], b11 = b[11], b12 = b[12], b13 = b[13];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b9);
        lo ^= CLMUL(a1, b8);
        lo ^= CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b10);
        lo ^= CLMUL(a1, b9);
        lo ^= CLMUL(a2, b8);
        lo ^= CLMUL(a3, b7);
        lo ^= CLMUL(a4, b6);
        uint64_t hi = CLMULH(a0, b9);
        hi ^= CLMULH(a1, b8);
        hi ^= CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b11);
        lo ^= CLMUL(a1, b10);
        lo ^= CLMUL(a2, b9);
        lo ^= CLMUL(a3, b8);
        lo ^= CLMUL(a4, b7);
        uint64_t hi = CLMULH(a0, b10);
        hi ^= CLMULH(a1, b9);
        hi ^= CLMULH(a2, b8);
        hi ^= CLMULH(a3, b7);
        hi ^= CLMULH(a4, b6);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b12);
        lo ^= CLMUL(a1, b11);
        lo ^= CLMUL(a2, b10);
        lo ^= CLMUL(a3, b9);
        lo ^= CLMUL(a4, b8);
        uint64_t hi = CLMULH(a0, b11);
        hi ^= CLMULH(a1, b10);
        hi ^= CLMULH(a2, b9);
        hi ^= CLMULH(a3, b8);
        hi ^= CLMULH(a4, b7);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a0, b13);
        lo ^= CLMUL(a1, b12);
        lo ^= CLMUL(a2, b11);
        lo ^= CLMUL(a3, b10);
        lo ^= CLMUL(a4, b9);
        uint64_t hi = CLMULH(a0, b12);
        hi ^= CLMULH(a1, b11);
        hi ^= CLMULH(a2, b10);
        hi ^= CLMULH(a3, b9);
        hi ^= CLMULH(a4, b8);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a1, b13);
        lo ^= CLMUL(a2, b12);
        lo ^= CLMUL(a3, b11);
        lo ^= CLMUL(a4, b10);
        uint64_t hi = CLMULH(a0, b13);
        hi ^= CLMULH(a1, b12);
        hi ^= CLMULH(a2, b11);
        hi ^= CLMULH(a3, b10);
        hi ^= CLMULH(a4, b9);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a2, b13);
        lo ^= CLMUL(a3, b12);
        lo ^= CLMUL(a4, b11);
        uint64_t hi = CLMULH(a1, b13);
        hi ^= CLMULH(a2, b12);
        hi ^= CLMULH(a3, b11);
        hi ^= CLMULH(a4, b10);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a3, b13);
        lo ^= CLMUL(a4, b12);
        uint64_t hi = CLMULH(a2, b13);
        hi ^= CLMULH(a3, b12);
        hi ^= CLMULH(a4, b11);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a4, b13);
        uint64_t hi = CLMULH(a3, b13);
        hi ^= CLMULH(a4, b12);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t hi = CLMULH(a4, b13);
        r[18] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    }
    {
    uint64_t a5 = a[5], a6 = a[6], a7 = a[7], a8 = a[8], a9 = a[9];
    {
        uint64_t lo = CLMUL(a5, b0);
        r[5] ^= lo;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b1);
        lo ^= CLMUL(a6, b0);
        uint64_t hi = CLMULH(a5, b0);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b2);
        lo ^= CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a5, b1);
        hi ^= CLMULH(a6, b0);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b3);
        lo ^= CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        lo ^= CLMUL(a8, b0);
        uint64_t hi = CLMULH(a5, b2);
        hi ^= CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b4);
        lo ^= CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        lo ^= CLMUL(a8, b1);
        lo ^= CLMUL(a9, b0);
        uint64_t hi = CLMULH(a5, b3);
        hi ^= CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        hi ^= CLMULH(a8, b0);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b5);
        lo ^= CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        lo ^= CLMUL(a8, b2);
        lo ^= CLMUL(a9, b1);
        uint64_t hi = CLMULH(a5, b4);
        hi ^= CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        hi ^= CLMULH(a8, b1);
        hi ^= CLMULH(a9, b0);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b6);
        lo ^= CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        lo ^= CLMUL(a8, b3);
        lo ^= CLMUL(a9, b2);
        uint64_t hi = CLMULH(a5, b5);
        hi ^= CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        hi ^= CLMULH(a8, b2);
        hi ^= CLMULH(a9, b1);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b7);
        lo ^= CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        lo ^= CLMUL(a8, b4);
        lo ^= CLMUL(a9, b3);
        uint64_t hi = CLMULH(a5, b6);
        hi ^= CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        hi ^= CLMULH(a8, b3);
        hi ^= CLMULH(a9, b2);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b8);
        lo ^= CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        lo ^= CLMUL(a8, b5);
        lo ^= CLMUL(a9, b4);
        uint64_t hi = CLMULH(a5, b7);
        hi ^= CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        hi ^= CLMULH(a8, b4);
        hi ^= CLMULH(a9, b3);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b9);
        lo ^= CLMUL(a6, b8);
        lo ^= CLMUL(a7, b7);
        lo ^= CLMUL(a8, b6);
        lo ^= CLMUL(a9, b5);
        uint64_t hi = CLMULH(a5, b8);
        hi ^= CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        hi ^= CLMULH(a8, b5);
        hi ^= CLMULH(a9, b4);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b10);
        lo ^= CLMUL(a6, b9);
        lo ^= CLMUL(a7, b8);
        lo ^= CLMUL(a8, b7);
        lo ^= CLMUL(a9, b6);
        uint64_t hi = CLMULH(a5, b9);
        hi ^= CLMULH(a6, b8);
        hi ^= CLMULH(a7, b7);
        hi ^= CLMULH(a8, b6);
        hi ^= CLMULH(a9, b5);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b11);
        lo ^= CLMUL(a6, b10);
        lo ^= CLMUL(a7, b9);
        lo ^= CLMUL(a8, b8);
        lo ^= CLMUL(a9, b7);
        uint64_t hi = CLMULH(a5, b10);
        hi ^= CLMULH(a6, b9);
        hi ^= CLMULH(a7, b8);
        hi ^= CLMULH(a8, b7);
        hi ^= CLMULH(a9, b6);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b12);
        lo ^= CLMUL(a6, b11);
        lo ^= CLMUL(a7, b10);
        lo ^= CLMUL(a8, b9);
        lo ^= CLMUL(a9, b8);
        uint64_t hi = CLMULH(a5, b11);
        hi ^= CLMULH(a6, b10);
        hi ^= CLMULH(a7, b9);
        hi ^= CLMULH(a8, b8);
        hi ^= CLMULH(a9, b7);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a5, b13);
        lo ^= CLMUL(a6, b12);
        lo ^= CLMUL(a7, b11);
        lo ^= CLMUL(a8, b10);
        lo ^= CLMUL(a9, b9);
        uint64_t hi = CLMULH(a5, b12);
        hi ^= CLMULH(a6, b11);
        hi ^= CLMULH(a7, b10);
        hi ^= CLMULH(a8, b9);
        hi ^= CLMULH(a9, b8);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a6, b13);
        lo ^= CLMUL(a7, b12);
        lo ^= CLMUL(a8, b11);
        lo ^= CLMUL(a9, b10);
        uint64_t hi = CLMULH(a5, b13);
        hi ^= CLMULH(a6, b12);
        hi ^= CLMULH(a7, b11);
        hi ^= CLMULH(a8, b10);
        hi ^= CLMULH(a9, b9);
        r[19] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a7, b13);
        lo ^= CLMUL(a8, b12);
        lo ^= CLMUL(a9, b11);
        uint64_t hi = CLMULH(a6, b13);
        hi ^= CLMULH(a7, b12);
        hi ^= CLMULH(a8, b11);
        hi ^= CLMULH(a9, b10);
        r[20] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a8, b13);
        lo ^= CLMUL(a9, b12);
        uint64_t hi = CLMULH(a7, b13);
        hi ^= CLMULH(a8, b12);
        hi ^= CLMULH(a9, b11);
        r[21] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a9, b13);
        uint64_t hi = CLMULH(a8, b13);
        hi ^= CLMULH(a9, b12);
        r[22] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t hi = CLMULH(a9, b13);
        r[23] = hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(a6), "+r"(a7), "+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9));
    COLUMN_BARRIER("+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    }
    {
    uint64_t a10 = a[10], a11 = a[11], a12 = a[12], a13 = a[13];
    {
        uint64_t lo = CLMUL(a10, b0);
        r[10] ^= lo;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b1);
        lo ^= CLMUL(a11, b0);
        uint64_t hi = CLMULH(a10, b0);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b2);
        lo ^= CLMUL(a11, b1);
        lo ^= CLMUL(a12, b0);
        uint64_t hi = CLMULH(a10, b1);
        hi ^= CLMULH(a11, b0);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b3);
        lo ^= CLMUL(a11, b2);
        lo ^= CLMUL(a12, b1);
        lo ^= CLMUL(a13, b0);
        uint64_t hi = CLMULH(a10, b2);
        hi ^= CLMULH(a11, b1);
        hi ^= CLMULH(a12, b0);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b4);
        lo ^= CLMUL(a11, b3);
        lo ^= CLMUL(a12, b2);
        lo ^= CLMUL(a13, b1);
        uint64_t hi = CLMULH(a10, b3);
        hi ^= CLMULH(a11, b2);
        hi ^= CLMULH(a12, b1);
        hi ^= CLMULH(a13, b0);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b5);
        lo ^= CLMUL(a11, b4);
        lo ^= CLMUL(a12, b3);
        lo ^= CLMUL(a13, b2);
        uint64_t hi = CLMULH(a10, b4);
        hi ^= CLMULH(a11, b3);
        hi ^= CLMULH(a12, b2);
        hi ^= CLMULH(a13, b1);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b6);
        lo ^= CLMUL(a11, b5);
        lo ^= CLMUL(a12, b4);
        lo ^= CLMUL(a13, b3);
        uint64_t hi = CLMULH(a10, b5);
        hi ^= CLMULH(a11, b4);
        hi ^= CLMULH(a12, b3);
        hi ^= CLMULH(a13, b2);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b7);
        lo ^= CLMUL(a11, b6);
        lo ^= CLMUL(a12, b5);
        lo ^= CLMUL(a13, b4);
        uint64_t hi = CLMULH(a10, b6);
        hi ^= CLMULH(a11, b5);
        hi ^= CLMULH(a12, b4);
        hi ^= CLMULH(a13, b3);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b8);
        lo ^= CLMUL(a11, b7);
        lo ^= CLMUL(a12, b6);
        lo ^= CLMUL(a13, b5);
        uint64_t hi = CLMULH(a10, b7);
        hi ^= CLMULH(a11, b6);
        hi ^= CLMULH(a12, b5);
        hi ^= CLMULH(a13, b4);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b9);
        lo ^= CLMUL(a11, b8);
        lo ^= CLMUL(a12, b7);
        lo ^= CLMUL(a13, b6);
        uint64_t hi = CLMULH(a10, b8);
        hi ^= CLMULH(a11, b7);
        hi ^= CLMULH(a12, b6);
        hi ^= CLMULH(a13, b5);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b10);
        lo ^= CLMUL(a11, b9);
        lo ^= CLMUL(a12, b8);
        lo ^= CLMUL(a13, b7);
        uint64_t hi = CLMULH(a10, b9);
        hi ^= CLMULH(a11, b8);
        hi ^= CLMULH(a12, b7);
        hi ^= CLMULH(a13, b6);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b11);
        lo ^= CLMUL(a11, b10);
        lo ^= CLMUL(a12, b9);
        lo ^= CLMUL(a13, b8);
        uint64_t hi = CLMULH(a10, b10);
        hi ^= CLMULH(a11, b9);
        hi ^= CLMULH(a12, b8);
        hi ^= CLMULH(a13, b7);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b12);
        lo ^= CLMUL(a11, b11);
        lo ^= CLMUL(a12, b10);
        lo ^= CLMUL(a13, b9);
        uint64_t hi = CLMULH(a10, b11);
        hi ^= CLMULH(a11, b10);
        hi ^= CLMULH(a12, b9);
        hi ^= CLMULH(a13, b8);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a10, b13);
        lo ^= CLMUL(a11, b12);
        lo ^= CLMUL(a12, b11);
        lo ^= CLMUL(a13, b10);
        uint64_t hi = CLMULH(a10, b12);
        hi ^= CLMULH(a11, b11);
        hi ^= CLMULH(a12, b10);
        hi ^= CLMULH(a13, b9);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a11, b13);
        lo ^= CLMUL(a12, b12);
        lo ^= CLMUL(a13, b11);
        uint64_t hi = CLMULH(a10, b13);
        hi ^= CLMULH(a11, b12);
        hi ^= CLMULH(a12, b11);
        hi ^= CLMULH(a13, b10);
        r[24] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a12, b13);
        lo ^= CLMUL(a13, b12);
        uint64_t hi = CLMULH(a11, b13);
        hi ^= CLMULH(a12, b12);
        hi ^= CLMULH(a13, b11);
        r[25] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t lo = CLMUL(a13, b13);
        uint64_t hi = CLMULH(a12, b13);
        hi ^= CLMULH(a13, b12);
        r[26] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    {
        uint64_t hi = CLMULH(a13, b13);
        r[27] = hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13));
    }
}

/* n=15: 225 clmul + 225 clmulh, row blocks [(0, 4), (4, 8), (8, 12), (12, 15)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n15(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9], b10 = b[10], b11 = b[11], b12 = b[12], b13 = b[13], b14 = b[14];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b9);
        lo ^= CLMUL(a1, b8);
        lo ^= CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b10);
        lo ^= CLMUL(a1, b9);
        lo ^= CLMUL(a2, b8);
        lo ^= CLMUL(a3, b7);
        uint64_t hi = CLMULH(a0, b9);
        hi ^= CLMULH(a1, b8);
        hi ^= CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b11);
        lo ^= CLMUL(a1, b10);
        lo ^= CLMUL(a2, b9);
        lo ^= CLMUL(a3, b8);
        uint64_t hi = CLMULH(a0, b10);
        hi ^= CLMULH(a1, b9);
        hi ^= CLMULH(a2, b8);
        hi ^= CLMULH(a3, b7);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b12);
        lo ^= CLMUL(a1, b11);
        lo ^= CLMUL(a2, b10);
        lo ^= CLMUL(a3, b9);
        uint64_t hi = CLMULH(a0, b11);
        hi ^= CLMULH(a1, b10);
        hi ^= CLMULH(a2, b9);
        hi ^= CLMULH(a3, b8);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b13);
        lo ^= CLMUL(a1, b12);
        lo ^= CLMUL(a2, b11);
        lo ^= CLMUL(a3, b10);
        uint64_t hi = CLMULH(a0, b12);
        hi ^= CLMULH(a1, b11);
        hi ^= CLMULH(a2, b10);
        hi ^= CLMULH(a3, b9);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a0, b14);
        lo ^= CLMUL(a1, b13);
        lo ^= CLMUL(a2, b12);
        lo ^= CLMUL(a3, b11);
        uint64_t hi = CLMULH(a0, b13);
        hi ^= CLMULH(a1, b12);
        hi ^= CLMULH(a2, b11);
        hi ^= CLMULH(a3, b10);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a1, b14);
        lo ^= CLMUL(a2, b13);
        lo ^= CLMUL(a3, b12);
        uint64_t hi = CLMULH(a0, b14);
        hi ^= CLMULH(a1, b13);
        hi ^= CLMULH(a2, b12);
        hi ^= CLMULH(a3, b11);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a2, b14);
        lo ^= CLMUL(a3, b13);
        uint64_t hi = CLMULH(a1, b14);
        hi ^= CLMULH(a2, b13);
        hi ^= CLMULH(a3, b12);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a3, b14);
        uint64_t hi = CLMULH(a2, b14);
        hi ^= CLMULH(a3, b13);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t hi = CLMULH(a3, b14);
        r[18] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    }
    {
    uint64_t a4 = a[4], a5 = a[5], a6 = a[6], a7 = a[7];
    {
        uint64_t lo = CLMUL(a4, b0);
        r[4] ^= lo;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a4, b0);
        r[5] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        lo ^= CLMUL(a6, b0);
        uint64_t hi = CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        lo ^= CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        hi ^= CLMULH(a6, b0);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        lo ^= CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        uint64_t hi = CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        hi ^= CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        lo ^= CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        uint64_t hi = CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        hi ^= CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        lo ^= CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        uint64_t hi = CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        hi ^= CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        lo ^= CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        uint64_t hi = CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        hi ^= CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b8);
        lo ^= CLMUL(a5, b7);
        lo ^= CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        uint64_t hi = CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        hi ^= CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b9);
        lo ^= CLMUL(a5, b8);
        lo ^= CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        uint64_t hi = CLMULH(a4, b8);
        hi ^= CLMULH(a5, b7);
        hi ^= CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b10);
        lo ^= CLMUL(a5, b9);
        lo ^= CLMUL(a6, b8);
        lo ^= CLMUL(a7, b7);
        uint64_t hi = CLMULH(a4, b9);
        hi ^= CLMULH(a5, b8);
        hi ^= CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b11);
        lo ^= CLMUL(a5, b10);
        lo ^= CLMUL(a6, b9);
        lo ^= CLMUL(a7, b8);
        uint64_t hi = CLMULH(a4, b10);
        hi ^= CLMULH(a5, b9);
        hi ^= CLMULH(a6, b8);
        hi ^= CLMULH(a7, b7);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b12);
        lo ^= CLMUL(a5, b11);
        lo ^= CLMUL(a6, b10);
        lo ^= CLMUL(a7, b9);
        uint64_t hi = CLMULH(a4, b11);
        hi ^= CLMULH(a5, b10);
        hi ^= CLMULH(a6, b9);
        hi ^= CLMULH(a7, b8);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b13);
        lo ^= CLMUL(a5, b12);
        lo ^= CLMUL(a6, b11);
        lo ^= CLMUL(a7, b10);
        uint64_t hi = CLMULH(a4, b12);
        hi ^= CLMULH(a5, b11);
        hi ^= CLMULH(a6, b10);
        hi ^= CLMULH(a7, b9);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a4, b14);
        lo ^= CLMUL(a5, b13);
        lo ^= CLMUL(a6, b12);
        lo ^= CLMUL(a7, b11);
        uint64_t hi = CLMULH(a4, b13);
        hi ^= CLMULH(a5, b12);
        hi ^= CLMULH(a6, b11);
        hi ^= CLMULH(a7, b10);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a5, b14);
        lo ^= CLMUL(a6, b13);
        lo ^= CLMUL(a7, b12);
        uint64_t hi = CLMULH(a4, b14);
        hi ^= CLMULH(a5, b13);
        hi ^= CLMULH(a6, b12);
        hi ^= CLMULH(a7, b11);
        r[19] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a6, b14);
        lo ^= CLMUL(a7, b13);
        uint64_t hi = CLMULH(a5, b14);
        hi ^= CLMULH(a6, b13);
        hi ^= CLMULH(a7, b12);
        r[20] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a7, b14);
        uint64_t hi = CLMULH(a6, b14);
        hi ^= CLMULH(a7, b13);
        r[21] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t hi = CLMULH(a7, b14);
        r[22] = hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    }
    {
    uint64_t a8 = a[8], a9 = a[9], a10 = a[10], a11 = a[11];
    {
        uint64_t lo = CLMUL(a8, b0);
        r[8] ^= lo;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b1);
        lo ^= CLMUL(a9, b0);
        uint64_t hi = CLMULH(a8, b0);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b2);
        lo ^= CLMUL(a9, b1);
        lo ^= CLMUL(a10, b0);
        uint64_t hi = CLMULH(a8, b1);
        hi ^= CLMULH(a9, b0);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b3);
        lo ^= CLMUL(a9, b2);
        lo ^= CLMUL(a10, b1);
        lo ^= CLMUL(a11, b0);
        uint64_t hi = CLMULH(a8, b2);
        hi ^= CLMULH(a9, b1);
        hi ^= CLMULH(a10, b0);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b4);
        lo ^= CLMUL(a9, b3);
        lo ^= CLMUL(a10, b2);
        lo ^= CLMUL(a11, b1);
        uint64_t hi = CLMULH(a8, b3);
        hi ^= CLMULH(a9, b2);
        hi ^= CLMULH(a10, b1);
        hi ^= CLMULH(a11, b0);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b5);
        lo ^= CLMUL(a9, b4);
        lo ^= CLMUL(a10, b3);
        lo ^= CLMUL(a11, b2);
        uint64_t hi = CLMULH(a8, b4);
        hi ^= CLMULH(a9, b3);
        hi ^= CLMULH(a10, b2);
        hi ^= CLMULH(a11, b1);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b6);
        lo ^= CLMUL(a9, b5);
        lo ^= CLMUL(a10, b4);
        lo ^= CLMUL(a11, b3);
        uint64_t hi = CLMULH(a8, b5);
        hi ^= CLMULH(a9, b4);
        hi ^= CLMULH(a10, b3);
        hi ^= CLMULH(a11, b2);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b7);
        lo ^= CLMUL(a9, b6);
        lo ^= CLMUL(a10, b5);
        lo ^= CLMUL(a11, b4);
        uint64_t hi = CLMULH(a8, b6);
        hi ^= CLMULH(a9, b5);
        hi ^= CLMULH(a10, b4);
        hi ^= CLMULH(a11, b3);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b8);
        lo ^= CLMUL(a9, b7);
        lo ^= CLMUL(a10, b6);
        lo ^= CLMUL(a11, b5);
        uint64_t hi = CLMULH(a8, b7);
        hi ^= CLMULH(a9, b6);
        hi ^= CLMULH(a10, b5);
        hi ^= CLMULH(a11, b4);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b9);
        lo ^= CLMUL(a9, b8);
        lo ^= CLMUL(a10, b7);
        lo ^= CLMUL(a11, b6);
        uint64_t hi = CLMULH(a8, b8);
        hi ^= CLMULH(a9, b7);
        hi ^= CLMULH(a10, b6);
        hi ^= CLMULH(a11, b5);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b10);
        lo ^= CLMUL(a9, b9);
        lo ^= CLMUL(a10, b8);
        lo ^= CLMUL(a11, b7);
        uint64_t hi = CLMULH(a8, b9);
        hi ^= CLMULH(a9, b8);
        hi ^= CLMULH(a10, b7);
        hi ^= CLMULH(a11, b6);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b11);
        lo ^= CLMUL(a9, b10);
        lo ^= CLMUL(a10, b9);
        lo ^= CLMUL(a11, b8);
        uint64_t hi = CLMULH(a8, b10);
        hi ^= CLMULH(a9, b9);
        hi ^= CLMULH(a10, b8);
        hi ^= CLMULH(a11, b7);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b12);
        lo ^= CLMUL(a9, b11);
        lo ^= CLMUL(a10, b10);
        lo ^= CLMUL(a11, b9);
        uint64_t hi = CLMULH(a8, b11);
        hi ^= CLMULH(a9, b10);
        hi ^= CLMULH(a10, b9);
        hi ^= CLMULH(a11, b8);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b13);
        lo ^= CLMUL(a9, b12);
        lo ^= CLMUL(a10, b11);
        lo ^= CLMUL(a11, b10);
        uint64_t hi = CLMULH(a8, b12);
        hi ^= CLMULH(a9, b11);
        hi ^= CLMULH(a10, b10);
        hi ^= CLMULH(a11, b9);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a8, b14);
        lo ^= CLMUL(a9, b13);
        lo ^= CLMUL(a10, b12);
        lo ^= CLMUL(a11, b11);
        uint64_t hi = CLMULH(a8, b13);
        hi ^= CLMULH(a9, b12);
        hi ^= CLMULH(a10, b11);
        hi ^= CLMULH(a11, b10);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a9, b14);
        lo ^= CLMUL(a10, b13);
        lo ^= CLMUL(a11, b12);
        uint64_t hi = CLMULH(a8, b14);
        hi ^= CLMULH(a9, b13);
        hi ^= CLMULH(a10, b12);
        hi ^= CLMULH(a11, b11);
        r[23] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a10, b14);
        lo ^= CLMUL(a11, b13);
        uint64_t hi = CLMULH(a9, b14);
        hi ^= CLMULH(a10, b13);
        hi ^= CLMULH(a11, b12);
        r[24] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a11, b14);
        uint64_t hi = CLMULH(a10, b14);
        hi ^= CLMULH(a11, b13);
        r[25] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t hi = CLMULH(a11, b14);
        r[26] = hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10));
    COLUMN_BARRIER("+r"(b11), "+r"(b12), "+r"(b13), "+r"(b14));
    }
    {
    uint64_t a12 = a[12], a13 = a[13], a14 = a[14];
    {
        uint64_t lo = CLMUL(a12, b0);
        r[12] ^= lo;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b1);
        lo ^= CLMUL(a13, b0);
        uint64_t hi = CLMULH(a12, b0);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b2);
        lo ^= CLMUL(a13, b1);
        lo ^= CLMUL(a14, b0);
        uint64_t hi = CLMULH(a12, b1);
        hi ^= CLMULH(a13, b0);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b3);
        lo ^= CLMUL(a13, b2);
        lo ^= CLMUL(a14, b1);
        uint64_t hi = CLMULH(a12, b2);
        hi ^= CLMULH(a13, b1);
        hi ^= CLMULH(a14, b0);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b4);
        lo ^= CLMUL(a13, b3);
        lo ^= CLMUL(a14, b2);
        uint64_t hi = CLMULH(a12, b3);
        hi ^= CLMULH(a13, b2);
        hi ^= CLMULH(a14, b1);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b5);
        lo ^= CLMUL(a13, b4);
        lo ^= CLMUL(a14, b3);
        uint64_t hi = CLMULH(a12, b4);
        hi ^= CLMULH(a13, b3);
        hi ^= CLMULH(a14, b2);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b6);
        lo ^= CLMUL(a13, b5);
        lo ^= CLMUL(a14, b4);
        uint64_t hi = CLMULH(a12, b5);
        hi ^= CLMULH(a13, b4);
        hi ^= CLMULH(a14, b3);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b7);
        lo ^= CLMUL(a13, b6);
        lo ^= CLMUL(a14, b5);
        uint64_t hi = CLMULH(a12, b6);
        hi ^= CLMULH(a13, b5);
        hi ^= CLMULH(a14, b4);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b8);
        lo ^= CLMUL(a13, b7);
        lo ^= CLMUL(a14, b6);
        uint64_t hi = CLMULH(a12, b7);
        hi ^= CLMULH(a13, b6);
        hi ^= CLMULH(a14, b5);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b9);
        lo ^= CLMUL(a13, b8);
        lo ^= CLMUL(a14, b7);
        uint64_t hi = CLMULH(a12, b8);
        hi ^= CLMULH(a13, b7);
        hi ^= CLMULH(a14, b6);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b10);
        lo ^= CLMUL(a13, b9);
        lo ^= CLMUL(a14, b8);
        uint64_t hi = CLMULH(a12, b9);
        hi ^= CLMULH(a13, b8);
        hi ^= CLMULH(a14, b7);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b11);
        lo ^= CLMUL(a13, b10);
        lo ^= CLMUL(a14, b9);
        uint64_t hi = CLMULH(a12, b10);
        hi ^= CLMULH(a13, b9);
        hi ^= CLMULH(a14, b8);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b12);
        lo ^= CLMUL(a13, b11);
        lo ^= CLMUL(a14, b10);
        uint64_t hi = CLMULH(a12, b11);
        hi ^= CLMULH(a13, b10);
        hi ^= CLMULH(a14, b9);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b13);
        lo ^= CLMUL(a13, b12);
        lo ^= CLMUL(a14, b11);
        uint64_t hi = CLMULH(a12, b12);
        hi ^= CLMULH(a13, b11);
        hi ^= CLMULH(a14, b10);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a12, b14);
        lo ^= CLMUL(a13, b13);
        lo ^= CLMUL(a14, b12);
        uint64_t hi = CLMULH(a12, b13);
        hi ^= CLMULH(a13, b12);
        hi ^= CLMULH(a14, b11);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a13, b14);
        lo ^= CLMUL(a14, b13);
        uint64_t hi = CLMULH(a12, b14);
        hi ^= CLMULH(a13, b13);
        hi ^= CLMULH(a14, b12);
        r[27] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t lo = CLMUL(a14, b14);
        uint64_t hi = CLMULH(a13, b14);
        hi ^= CLMULH(a14, b13);
        r[28] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    {
        uint64_t hi = CLMULH(a14, b14);
        r[29] = hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14));
    }
}

/* n=16: 256 clmul + 256 clmulh, row blocks [(0, 3), (3, 6), (6, 9), (9, 12), (12, 15), (15, 16)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n16(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9], b10 = b[10], b11 = b[11], b12 = b[12], b13 = b[13], b14 = b[14], b15 = b[15];
    {
    uint64_t a0 = a[0], a1 = a[1], a2 = a[2];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        lo ^= CLMUL(a2, b0);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        lo ^= CLMUL(a2, b1);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        hi ^= CLMULH(a2, b0);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        lo ^= CLMUL(a2, b2);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        hi ^= CLMULH(a2, b1);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        lo ^= CLMUL(a2, b3);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        hi ^= CLMULH(a2, b2);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        lo ^= CLMUL(a2, b4);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        hi ^= CLMULH(a2, b3);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        lo ^= CLMUL(a2, b5);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        hi ^= CLMULH(a2, b4);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        lo ^= CLMUL(a2, b6);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        hi ^= CLMULH(a2, b5);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b9);
        lo ^= CLMUL(a1, b8);
        lo ^= CLMUL(a2, b7);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        hi ^= CLMULH(a2, b6);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b10);
        lo ^= CLMUL(a1, b9);
        lo ^= CLMUL(a2, b8);
        uint64_t hi = CLMULH(a0, b9);
        hi ^= CLMULH(a1, b8);
        hi ^= CLMULH(a2, b7);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b11);
        lo ^= CLMUL(a1, b10);
        lo ^= CLMUL(a2, b9);
        uint64_t hi = CLMULH(a0, b10);
        hi ^= CLMULH(a1, b9);
        hi ^= CLMULH(a2, b8);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b12);
        lo ^= CLMUL(a1, b11);
        lo ^= CLMUL(a2, b10);
        uint64_t hi = CLMULH(a0, b11);
        hi ^= CLMULH(a1, b10);
        hi ^= CLMULH(a2, b9);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b13);
        lo ^= CLMUL(a1, b12);
        lo ^= CLMUL(a2, b11);
        uint64_t hi = CLMULH(a0, b12);
        hi ^= CLMULH(a1, b11);
        hi ^= CLMULH(a2, b10);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b14);
        lo ^= CLMUL(a1, b13);
        lo ^= CLMUL(a2, b12);
        uint64_t hi = CLMULH(a0, b13);
        hi ^= CLMULH(a1, b12);
        hi ^= CLMULH(a2, b11);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a0, b15);
        lo ^= CLMUL(a1, b14);
        lo ^= CLMUL(a2, b13);
        uint64_t hi = CLMULH(a0, b14);
        hi ^= CLMULH(a1, b13);
        hi ^= CLMULH(a2, b12);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a1, b15);
        lo ^= CLMUL(a2, b14);
        uint64_t hi = CLMULH(a0, b15);
        hi ^= CLMULH(a1, b14);
        hi ^= CLMULH(a2, b13);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a2, b15);
        uint64_t hi = CLMULH(a1, b15);
        hi ^= CLMULH(a2, b14);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t hi = CLMULH(a2, b15);
        r[18] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    }
    {
    uint64_t a3 = a[3], a4 = a[4], a5 = a[5];
    {
        uint64_t lo = CLMUL(a3, b0);
        r[3] ^= lo;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b1);
        lo ^= CLMUL(a4, b0);
        uint64_t hi = CLMULH(a3, b0);
        r[4] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b2);
        lo ^= CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a3, b1);
        hi ^= CLMULH(a4, b0);
        r[5] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b3);
        lo ^= CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        uint64_t hi = CLMULH(a3, b2);
        hi ^= CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b4);
        lo ^= CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        uint64_t hi = CLMULH(a3, b3);
        hi ^= CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b5);
        lo ^= CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        uint64_t hi = CLMULH(a3, b4);
        hi ^= CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b6);
        lo ^= CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        uint64_t hi = CLMULH(a3, b5);
        hi ^= CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b7);
        lo ^= CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        uint64_t hi = CLMULH(a3, b6);
        hi ^= CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b8);
        lo ^= CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        uint64_t hi = CLMULH(a3, b7);
        hi ^= CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b9);
        lo ^= CLMUL(a4, b8);
        lo ^= CLMUL(a5, b7);
        uint64_t hi = CLMULH(a3, b8);
        hi ^= CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b10);
        lo ^= CLMUL(a4, b9);
        lo ^= CLMUL(a5, b8);
        uint64_t hi = CLMULH(a3, b9);
        hi ^= CLMULH(a4, b8);
        hi ^= CLMULH(a5, b7);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b11);
        lo ^= CLMUL(a4, b10);
        lo ^= CLMUL(a5, b9);
        uint64_t hi = CLMULH(a3, b10);
        hi ^= CLMULH(a4, b9);
        hi ^= CLMULH(a5, b8);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b12);
        lo ^= CLMUL(a4, b11);
        lo ^= CLMUL(a5, b10);
        uint64_t hi = CLMULH(a3, b11);
        hi ^= CLMULH(a4, b10);
        hi ^= CLMULH(a5, b9);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b13);
        lo ^= CLMUL(a4, b12);
        lo ^= CLMUL(a5, b11);
        uint64_t hi = CLMULH(a3, b12);
        hi ^= CLMULH(a4, b11);
        hi ^= CLMULH(a5, b10);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b14);
        lo ^= CLMUL(a4, b13);
        lo ^= CLMUL(a5, b12);
        uint64_t hi = CLMULH(a3, b13);
        hi ^= CLMULH(a4, b12);
        hi ^= CLMULH(a5, b11);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a3, b15);
        lo ^= CLMUL(a4, b14);
        lo ^= CLMUL(a5, b13);
        uint64_t hi = CLMULH(a3, b14);
        hi ^= CLMULH(a4, b13);
        hi ^= CLMULH(a5, b12);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a4, b15);
        lo ^= CLMUL(a5, b14);
        uint64_t hi = CLMULH(a3, b15);
        hi ^= CLMULH(a4, b14);
        hi ^= CLMULH(a5, b13);
        r[19] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a5, b15);
        uint64_t hi = CLMULH(a4, b15);
        hi ^= CLMULH(a5, b14);
        r[20] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t hi = CLMULH(a5, b15);
        r[21] = hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    }
    {
    uint64_t a6 = a[6], a7 = a[7], a8 = a[8];
    {
        uint64_t lo = CLMUL(a6, b0);
        r[6] ^= lo;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a6, b0);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        lo ^= CLMUL(a8, b0);
        uint64_t hi = CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        lo ^= CLMUL(a8, b1);
        uint64_t hi = CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        hi ^= CLMULH(a8, b0);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        lo ^= CLMUL(a8, b2);
        uint64_t hi = CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        hi ^= CLMULH(a8, b1);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        lo ^= CLMUL(a8, b3);
        uint64_t hi = CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        hi ^= CLMULH(a8, b2);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        lo ^= CLMUL(a8, b4);
        uint64_t hi = CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        hi ^= CLMULH(a8, b3);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        lo ^= CLMUL(a8, b5);
        uint64_t hi = CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        hi ^= CLMULH(a8, b4);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b8);
        lo ^= CLMUL(a7, b7);
        lo ^= CLMUL(a8, b6);
        uint64_t hi = CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        hi ^= CLMULH(a8, b5);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b9);
        lo ^= CLMUL(a7, b8);
        lo ^= CLMUL(a8, b7);
        uint64_t hi = CLMULH(a6, b8);
        hi ^= CLMULH(a7, b7);
        hi ^= CLMULH(a8, b6);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b10);
        lo ^= CLMUL(a7, b9);
        lo ^= CLMUL(a8, b8);
        uint64_t hi = CLMULH(a6, b9);
        hi ^= CLMULH(a7, b8);
        hi ^= CLMULH(a8, b7);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b11);
        lo ^= CLMUL(a7, b10);
        lo ^= CLMUL(a8, b9);
        uint64_t hi = CLMULH(a6, b10);
        hi ^= CLMULH(a7, b9);
        hi ^= CLMULH(a8, b8);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b12);
        lo ^= CLMUL(a7, b11);
        lo ^= CLMUL(a8, b10);
        uint64_t hi = CLMULH(a6, b11);
        hi ^= CLMULH(a7, b10);
        hi ^= CLMULH(a8, b9);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b13);
        lo ^= CLMUL(a7, b12);
        lo ^= CLMUL(a8, b11);
        uint64_t hi = CLMULH(a6, b12);
        hi ^= CLMULH(a7, b11);
        hi ^= CLMULH(a8, b10);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b14);
        lo ^= CLMUL(a7, b13);
        lo ^= CLMUL(a8, b12);
        uint64_t hi = CLMULH(a6, b13);
        hi ^= CLMULH(a7, b12);
        hi ^= CLMULH(a8, b11);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a6, b15);
        lo ^= CLMUL(a7, b14);
        lo ^= CLMUL(a8, b13);
        uint64_t hi = CLMULH(a6, b14);
        hi ^= CLMULH(a7, b13);
        hi ^= CLMULH(a8, b12);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a7, b15);
        lo ^= CLMUL(a8, b14);
        uint64_t hi = CLMULH(a6, b15);
        hi ^= CLMULH(a7, b14);
        hi ^= CLMULH(a8, b13);
        r[22] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a8, b15);
        uint64_t hi = CLMULH(a7, b15);
        hi ^= CLMULH(a8, b14);
        r[23] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t hi = CLMULH(a8, b15);
        r[24] = hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    }
    {
    uint64_t a9 = a[9], a10 = a[10], a11 = a[11];
    {
        uint64_t lo = CLMUL(a9, b0);
        r[9] ^= lo;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b1);
        lo ^= CLMUL(a10, b0);
        uint64_t hi = CLMULH(a9, b0);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b2);
        lo ^= CLMUL(a10, b1);
        lo ^= CLMUL(a11, b0);
        uint64_t hi = CLMULH(a9, b1);
        hi ^= CLMULH(a10, b0);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b3);
        lo ^= CLMUL(a10, b2);
        lo ^= CLMUL(a11, b1);
        uint64_t hi = CLMULH(a9, b2);
        hi ^= CLMULH(a10, b1);
        hi ^= CLMULH(a11, b0);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b4);
        lo ^= CLMUL(a10, b3);
        lo ^= CLMUL(a11, b2);
        uint64_t hi = CLMULH(a9, b3);
        hi ^= CLMULH(a10, b2);
        hi ^= CLMULH(a11, b1);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b5);
        lo ^= CLMUL(a10, b4);
        lo ^= CLMUL(a11, b3);
        uint64_t hi = CLMULH(a9, b4);
        hi ^= CLMULH(a10, b3);
        hi ^= CLMULH(a11, b2);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b6);
        lo ^= CLMUL(a10, b5);
        lo ^= CLMUL(a11, b4);
        uint64_t hi = CLMULH(a9, b5);
        hi ^= CLMULH(a10, b4);
        hi ^= CLMULH(a11, b3);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b7);
        lo ^= CLMUL(a10, b6);
        lo ^= CLMUL(a11, b5);
        uint64_t hi = CLMULH(a9, b6);
        hi ^= CLMULH(a10, b5);
        hi ^= CLMULH(a11, b4);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b8);
        lo ^= CLMUL(a10, b7);
        lo ^= CLMUL(a11, b6);
        uint64_t hi = CLMULH(a9, b7);
        hi ^= CLMULH(a10, b6);
        hi ^= CLMULH(a11, b5);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b9);
        lo ^= CLMUL(a10, b8);
        lo ^= CLMUL(a11, b7);
        uint64_t hi = CLMULH(a9, b8);
        hi ^= CLMULH(a10, b7);
        hi ^= CLMULH(a11, b6);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b10);
        lo ^= CLMUL(a10, b9);
        lo ^= CLMUL(a11, b8);
        uint64_t hi = CLMULH(a9, b9);
        hi ^= CLMULH(a10, b8);
        hi ^= CLMULH(a11, b7);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b11);
        lo ^= CLMUL(a10, b10);
        lo ^= CLMUL(a11, b9);
        uint64_t hi = CLMULH(a9, b10);
        hi ^= CLMULH(a10, b9);
        hi ^= CLMULH(a11, b8);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b12);
        lo ^= CLMUL(a10, b11);
        lo ^= CLMUL(a11, b10);
        uint64_t hi = CLMULH(a9, b11);
        hi ^= CLMULH(a10, b10);
        hi ^= CLMULH(a11, b9);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b13);
        lo ^= CLMUL(a10, b12);
        lo ^= CLMUL(a11, b11);
        uint64_t hi = CLMULH(a9, b12);
        hi ^= CLMULH(a10, b11);
        hi ^= CLMULH(a11, b10);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b14);
        lo ^= CLMUL(a10, b13);
        lo ^= CLMUL(a11, b12);
        uint64_t hi = CLMULH(a9, b13);
        hi ^= CLMULH(a10, b12);
        hi ^= CLMULH(a11, b11);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a9, b15);
        lo ^= CLMUL(a10, b14);
        lo ^= CLMUL(a11, b13);
        uint64_t hi = CLMULH(a9, b14);
        hi ^= CLMULH(a10, b13);
        hi ^= CLMULH(a11, b12);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a10, b15);
        lo ^= CLMUL(a11, b14);
        uint64_t hi = CLMULH(a9, b15);
        hi ^= CLMULH(a10, b14);
        hi ^= CLMULH(a11, b13);
        r[25] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a11, b15);
        uint64_t hi = CLMULH(a10, b15);
        hi ^= CLMULH(a11, b14);
        r[26] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t hi = CLMULH(a11, b15);
        r[27] = hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    }
    {
    uint64_t a12 = a[12], a13 = a[13], a14 = a[14];
    {
        uint64_t lo = CLMUL(a12, b0);
        r[12] ^= lo;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b1);
        lo ^= CLMUL(a13, b0);
        uint64_t hi = CLMULH(a12, b0);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b2);
        lo ^= CLMUL(a13, b1);
        lo ^= CLMUL(a14, b0);
        uint64_t hi = CLMULH(a12, b1);
        hi ^= CLMULH(a13, b0);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b3);
        lo ^= CLMUL(a13, b2);
        lo ^= CLMUL(a14, b1);
        uint64_t hi = CLMULH(a12, b2);
        hi ^= CLMULH(a13, b1);
        hi ^= CLMULH(a14, b0);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b4);
        lo ^= CLMUL(a13, b3);
        lo ^= CLMUL(a14, b2);
        uint64_t hi = CLMULH(a12, b3);
        hi ^= CLMULH(a13, b2);
        hi ^= CLMULH(a14, b1);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b5);
        lo ^= CLMUL(a13, b4);
        lo ^= CLMUL(a14, b3);
        uint64_t hi = CLMULH(a12, b4);
        hi ^= CLMULH(a13, b3);
        hi ^= CLMULH(a14, b2);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b6);
        lo ^= CLMUL(a13, b5);
        lo ^= CLMUL(a14, b4);
        uint64_t hi = CLMULH(a12, b5);
        hi ^= CLMULH(a13, b4);
        hi ^= CLMULH(a14, b3);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b7);
        lo ^= CLMUL(a13, b6);
        lo ^= CLMUL(a14, b5);
        uint64_t hi = CLMULH(a12, b6);
        hi ^= CLMULH(a13, b5);
        hi ^= CLMULH(a14, b4);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b8);
        lo ^= CLMUL(a13, b7);
        lo ^= CLMUL(a14, b6);
        uint64_t hi = CLMULH(a12, b7);
        hi ^= CLMULH(a13, b6);
        hi ^= CLMULH(a14, b5);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b9);
        lo ^= CLMUL(a13, b8);
        lo ^= CLMUL(a14, b7);
        uint64_t hi = CLMULH(a12, b8);
        hi ^= CLMULH(a13, b7);
        hi ^= CLMULH(a14, b6);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b10);
        lo ^= CLMUL(a13, b9);
        lo ^= CLMUL(a14, b8);
        uint64_t hi = CLMULH(a12, b9);
        hi ^= CLMULH(a13, b8);
        hi ^= CLMULH(a14, b7);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b11);
        lo ^= CLMUL(a13, b10);
        lo ^= CLMUL(a14, b9);
        uint64_t hi = CLMULH(a12, b10);
        hi ^= CLMULH(a13, b9);
        hi ^= CLMULH(a14, b8);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b12);
        lo ^= CLMUL(a13, b11);
        lo ^= CLMUL(a14, b10);
        uint64_t hi = CLMULH(a12, b11);
        hi ^= CLMULH(a13, b10);
        hi ^= CLMULH(a14, b9);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b13);
        lo ^= CLMUL(a13, b12);
        lo ^= CLMUL(a14, b11);
        uint64_t hi = CLMULH(a12, b12);
        hi ^= CLMULH(a13, b11);
        hi ^= CLMULH(a14, b10);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b14);
        lo ^= CLMUL(a13, b13);
        lo ^= CLMUL(a14, b12);
        uint64_t hi = CLMULH(a12, b13);
        hi ^= CLMULH(a13, b12);
        hi ^= CLMULH(a14, b11);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a12, b15);
        lo ^= CLMUL(a13, b14);
        lo ^= CLMUL(a14, b13);
        uint64_t hi = CLMULH(a12, b14);
        hi ^= CLMULH(a13, b13);
        hi ^= CLMULH(a14, b12);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a13, b15);
        lo ^= CLMUL(a14, b14);
        uint64_t hi = CLMULH(a12, b15);
        hi ^= CLMULH(a13, b14);
        hi ^= CLMULH(a14, b13);
        r[28] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a14, b15);
        uint64_t hi = CLMULH(a13, b15);
        hi ^= CLMULH(a14, b14);
        r[29] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    {
        uint64_t hi = CLMULH(a14, b15);
        r[30] = hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11));
    COLUMN_BARRIER("+r"(b12), "+r"(b13), "+r"(b14), "+r"(b15));
    }
    {
    uint64_t a15 = a[15];
    {
        uint64_t lo = CLMUL(a15, b0);
        r[15] ^= lo;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b1);
        uint64_t hi = CLMULH(a15, b0);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b2);
        uint64_t hi = CLMULH(a15, b1);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b3);
        uint64_t hi = CLMULH(a15, b2);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b4);
        uint64_t hi = CLMULH(a15, b3);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b5);
        uint64_t hi = CLMULH(a15, b4);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b6);
        uint64_t hi = CLMULH(a15, b5);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b7);
        uint64_t hi = CLMULH(a15, b6);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b8);
        uint64_t hi = CLMULH(a15, b7);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b9);
        uint64_t hi = CLMULH(a15, b8);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b10);
        uint64_t hi = CLMULH(a15, b9);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b11);
        uint64_t hi = CLMULH(a15, b10);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b12);
        uint64_t hi = CLMULH(a15, b11);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b13);
        uint64_t hi = CLMULH(a15, b12);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b14);
        uint64_t hi = CLMULH(a15, b13);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t lo = CLMUL(a15, b15);
        uint64_t hi = CLMULH(a15, b14);
        r[30] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    {
        uint64_t hi = CLMULH(a15, b15);
        r[31] = hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15));
    }
}

/* n=17: 289 clmul + 289 clmulh, row blocks [(0, 2), (2, 4), (4, 6), (6, 8), (8, 10), (10, 12), (12, 14), (14, 16), (16, 17)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n17(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9], b10 = b[10], b11 = b[11], b12 = b[12], b13 = b[13], b14 = b[14], b15 = b[15], b16 = b[16];
    {
    uint64_t a0 = a[0], a1 = a[1];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b1);
        lo ^= CLMUL(a1, b0);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b2);
        lo ^= CLMUL(a1, b1);
        uint64_t hi = CLMULH(a0, b1);
        hi ^= CLMULH(a1, b0);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b3);
        lo ^= CLMUL(a1, b2);
        uint64_t hi = CLMULH(a0, b2);
        hi ^= CLMULH(a1, b1);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b4);
        lo ^= CLMUL(a1, b3);
        uint64_t hi = CLMULH(a0, b3);
        hi ^= CLMULH(a1, b2);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b5);
        lo ^= CLMUL(a1, b4);
        uint64_t hi = CLMULH(a0, b4);
        hi ^= CLMULH(a1, b3);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b6);
        lo ^= CLMUL(a1, b5);
        uint64_t hi = CLMULH(a0, b5);
        hi ^= CLMULH(a1, b4);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b7);
        lo ^= CLMUL(a1, b6);
        uint64_t hi = CLMULH(a0, b6);
        hi ^= CLMULH(a1, b5);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b8);
        lo ^= CLMUL(a1, b7);
        uint64_t hi = CLMULH(a0, b7);
        hi ^= CLMULH(a1, b6);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b9);
        lo ^= CLMUL(a1, b8);
        uint64_t hi = CLMULH(a0, b8);
        hi ^= CLMULH(a1, b7);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b10);
        lo ^= CLMUL(a1, b9);
        uint64_t hi = CLMULH(a0, b9);
        hi ^= CLMULH(a1, b8);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b11);
        lo ^= CLMUL(a1, b10);
        uint64_t hi = CLMULH(a0, b10);
        hi ^= CLMULH(a1, b9);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b12);
        lo ^= CLMUL(a1, b11);
        uint64_t hi = CLMULH(a0, b11);
        hi ^= CLMULH(a1, b10);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b13);
        lo ^= CLMUL(a1, b12);
        uint64_t hi = CLMULH(a0, b12);
        hi ^= CLMULH(a1, b11);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b14);
        lo ^= CLMUL(a1, b13);
        uint64_t hi = CLMULH(a0, b13);
        hi ^= CLMULH(a1, b12);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b15);
        lo ^= CLMUL(a1, b14);
        uint64_t hi = CLMULH(a0, b14);
        hi ^= CLMULH(a1, b13);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a0, b16);
        lo ^= CLMUL(a1, b15);
        uint64_t hi = CLMULH(a0, b15);
        hi ^= CLMULH(a1, b14);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a1, b16);
        uint64_t hi = CLMULH(a0, b16);
        hi ^= CLMULH(a1, b15);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a1, b16);
        r[18] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    }
    {
    uint64_t a2 = a[2], a3 = a[3];
    {
        uint64_t lo = CLMUL(a2, b0);
        r[2] ^= lo;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b1);
        lo ^= CLMUL(a3, b0);
        uint64_t hi = CLMULH(a2, b0);
        r[3] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b2);
        lo ^= CLMUL(a3, b1);
        uint64_t hi = CLMULH(a2, b1);
        hi ^= CLMULH(a3, b0);
        r[4] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b3);
        lo ^= CLMUL(a3, b2);
        uint64_t hi = CLMULH(a2, b2);
        hi ^= CLMULH(a3, b1);
        r[5] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b4);
        lo ^= CLMUL(a3, b3);
        uint64_t hi = CLMULH(a2, b3);
        hi ^= CLMULH(a3, b2);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b5);
        lo ^= CLMUL(a3, b4);
        uint64_t hi = CLMULH(a2, b4);
        hi ^= CLMULH(a3, b3);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b6);
        lo ^= CLMUL(a3, b5);
        uint64_t hi = CLMULH(a2, b5);
        hi ^= CLMULH(a3, b4);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b7);
        lo ^= CLMUL(a3, b6);
        uint64_t hi = CLMULH(a2, b6);
        hi ^= CLMULH(a3, b5);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b8);
        lo ^= CLMUL(a3, b7);
        uint64_t hi = CLMULH(a2, b7);
        hi ^= CLMULH(a3, b6);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b9);
        lo ^= CLMUL(a3, b8);
        uint64_t hi = CLMULH(a2, b8);
        hi ^= CLMULH(a3, b7);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b10);
        lo ^= CLMUL(a3, b9);
        uint64_t hi = CLMULH(a2, b9);
        hi ^= CLMULH(a3, b8);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b11);
        lo ^= CLMUL(a3, b10);
        uint64_t hi = CLMULH(a2, b10);
        hi ^= CLMULH(a3, b9);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b12);
        lo ^= CLMUL(a3, b11);
        uint64_t hi = CLMULH(a2, b11);
        hi ^= CLMULH(a3, b10);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b13);
        lo ^= CLMUL(a3, b12);
        uint64_t hi = CLMULH(a2, b12);
        hi ^= CLMULH(a3, b11);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b14);
        lo ^= CLMUL(a3, b13);
        uint64_t hi = CLMULH(a2, b13);
        hi ^= CLMULH(a3, b12);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b15);
        lo ^= CLMUL(a3, b14);
        uint64_t hi = CLMULH(a2, b14);
        hi ^= CLMULH(a3, b13);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a2, b16);
        lo ^= CLMUL(a3, b15);
        uint64_t hi = CLMULH(a2, b15);
        hi ^= CLMULH(a3, b14);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a3, b16);
        uint64_t hi = CLMULH(a2, b16);
        hi ^= CLMULH(a3, b15);
        r[19] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a3, b16);
        r[20] = hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    }
    {
    uint64_t a4 = a[4], a5 = a[5];
    {
        uint64_t lo = CLMUL(a4, b0);
        r[4] ^= lo;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b1);
        lo ^= CLMUL(a5, b0);
        uint64_t hi = CLMULH(a4, b0);
        r[5] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b2);
        lo ^= CLMUL(a5, b1);
        uint64_t hi = CLMULH(a4, b1);
        hi ^= CLMULH(a5, b0);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b3);
        lo ^= CLMUL(a5, b2);
        uint64_t hi = CLMULH(a4, b2);
        hi ^= CLMULH(a5, b1);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b4);
        lo ^= CLMUL(a5, b3);
        uint64_t hi = CLMULH(a4, b3);
        hi ^= CLMULH(a5, b2);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b5);
        lo ^= CLMUL(a5, b4);
        uint64_t hi = CLMULH(a4, b4);
        hi ^= CLMULH(a5, b3);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b6);
        lo ^= CLMUL(a5, b5);
        uint64_t hi = CLMULH(a4, b5);
        hi ^= CLMULH(a5, b4);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b7);
        lo ^= CLMUL(a5, b6);
        uint64_t hi = CLMULH(a4, b6);
        hi ^= CLMULH(a5, b5);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b8);
        lo ^= CLMUL(a5, b7);
        uint64_t hi = CLMULH(a4, b7);
        hi ^= CLMULH(a5, b6);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b9);
        lo ^= CLMUL(a5, b8);
        uint64_t hi = CLMULH(a4, b8);
        hi ^= CLMULH(a5, b7);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b10);
        lo ^= CLMUL(a5, b9);
        uint64_t hi = CLMULH(a4, b9);
        hi ^= CLMULH(a5, b8);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b11);
        lo ^= CLMUL(a5, b10);
        uint64_t hi = CLMULH(a4, b10);
        hi ^= CLMULH(a5, b9);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b12);
        lo ^= CLMUL(a5, b11);
        uint64_t hi = CLMULH(a4, b11);
        hi ^= CLMULH(a5, b10);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b13);
        lo ^= CLMUL(a5, b12);
        uint64_t hi = CLMULH(a4, b12);
        hi ^= CLMULH(a5, b11);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b14);
        lo ^= CLMUL(a5, b13);
        uint64_t hi = CLMULH(a4, b13);
        hi ^= CLMULH(a5, b12);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b15);
        lo ^= CLMUL(a5, b14);
        uint64_t hi = CLMULH(a4, b14);
        hi ^= CLMULH(a5, b13);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a4, b16);
        lo ^= CLMUL(a5, b15);
        uint64_t hi = CLMULH(a4, b15);
        hi ^= CLMULH(a5, b14);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a5, b16);
        uint64_t hi = CLMULH(a4, b16);
        hi ^= CLMULH(a5, b15);
        r[21] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a5, b16);
        r[22] = hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    }
    {
    uint64_t a6 = a[6], a7 = a[7];
    {
        uint64_t lo = CLMUL(a6, b0);
        r[6] ^= lo;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b1);
        lo ^= CLMUL(a7, b0);
        uint64_t hi = CLMULH(a6, b0);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b2);
        lo ^= CLMUL(a7, b1);
        uint64_t hi = CLMULH(a6, b1);
        hi ^= CLMULH(a7, b0);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b3);
        lo ^= CLMUL(a7, b2);
        uint64_t hi = CLMULH(a6, b2);
        hi ^= CLMULH(a7, b1);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b4);
        lo ^= CLMUL(a7, b3);
        uint64_t hi = CLMULH(a6, b3);
        hi ^= CLMULH(a7, b2);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b5);
        lo ^= CLMUL(a7, b4);
        uint64_t hi = CLMULH(a6, b4);
        hi ^= CLMULH(a7, b3);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b6);
        lo ^= CLMUL(a7, b5);
        uint64_t hi = CLMULH(a6, b5);
        hi ^= CLMULH(a7, b4);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b7);
        lo ^= CLMUL(a7, b6);
        uint64_t hi = CLMULH(a6, b6);
        hi ^= CLMULH(a7, b5);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b8);
        lo ^= CLMUL(a7, b7);
        uint64_t hi = CLMULH(a6, b7);
        hi ^= CLMULH(a7, b6);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b9);
        lo ^= CLMUL(a7, b8);
        uint64_t hi = CLMULH(a6, b8);
        hi ^= CLMULH(a7, b7);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b10);
        lo ^= CLMUL(a7, b9);
        uint64_t hi = CLMULH(a6, b9);
        hi ^= CLMULH(a7, b8);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b11);
        lo ^= CLMUL(a7, b10);
        uint64_t hi = CLMULH(a6, b10);
        hi ^= CLMULH(a7, b9);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b12);
        lo ^= CLMUL(a7, b11);
        uint64_t hi = CLMULH(a6, b11);
        hi ^= CLMULH(a7, b10);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b13);
        lo ^= CLMUL(a7, b12);
        uint64_t hi = CLMULH(a6, b12);
        hi ^= CLMULH(a7, b11);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b14);
        lo ^= CLMUL(a7, b13);
        uint64_t hi = CLMULH(a6, b13);
        hi ^= CLMULH(a7, b12);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b15);
        lo ^= CLMUL(a7, b14);
        uint64_t hi = CLMULH(a6, b14);
        hi ^= CLMULH(a7, b13);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a6, b16);
        lo ^= CLMUL(a7, b15);
        uint64_t hi = CLMULH(a6, b15);
        hi ^= CLMULH(a7, b14);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a7, b16);
        uint64_t hi = CLMULH(a6, b16);
        hi ^= CLMULH(a7, b15);
        r[23] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a7, b16);
        r[24] = hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    }
    {
    uint64_t a8 = a[8], a9 = a[9];
    {
        uint64_t lo = CLMUL(a8, b0);
        r[8] ^= lo;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b1);
        lo ^= CLMUL(a9, b0);
        uint64_t hi = CLMULH(a8, b0);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b2);
        lo ^= CLMUL(a9, b1);
        uint64_t hi = CLMULH(a8, b1);
        hi ^= CLMULH(a9, b0);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b3);
        lo ^= CLMUL(a9, b2);
        uint64_t hi = CLMULH(a8, b2);
        hi ^= CLMULH(a9, b1);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b4);
        lo ^= CLMUL(a9, b3);
        uint64_t hi = CLMULH(a8, b3);
        hi ^= CLMULH(a9, b2);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b5);
        lo ^= CLMUL(a9, b4);
        uint64_t hi = CLMULH(a8, b4);
        hi ^= CLMULH(a9, b3);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b6);
        lo ^= CLMUL(a9, b5);
        uint64_t hi = CLMULH(a8, b5);
        hi ^= CLMULH(a9, b4);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b7);
        lo ^= CLMUL(a9, b6);
        uint64_t hi = CLMULH(a8, b6);
        hi ^= CLMULH(a9, b5);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b8);
        lo ^= CLMUL(a9, b7);
        uint64_t hi = CLMULH(a8, b7);
        hi ^= CLMULH(a9, b6);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b9);
        lo ^= CLMUL(a9, b8);
        uint64_t hi = CLMULH(a8, b8);
        hi ^= CLMULH(a9, b7);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b10);
        lo ^= CLMUL(a9, b9);
        uint64_t hi = CLMULH(a8, b9);
        hi ^= CLMULH(a9, b8);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b11);
        lo ^= CLMUL(a9, b10);
        uint64_t hi = CLMULH(a8, b10);
        hi ^= CLMULH(a9, b9);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b12);
        lo ^= CLMUL(a9, b11);
        uint64_t hi = CLMULH(a8, b11);
        hi ^= CLMULH(a9, b10);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b13);
        lo ^= CLMUL(a9, b12);
        uint64_t hi = CLMULH(a8, b12);
        hi ^= CLMULH(a9, b11);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b14);
        lo ^= CLMUL(a9, b13);
        uint64_t hi = CLMULH(a8, b13);
        hi ^= CLMULH(a9, b12);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b15);
        lo ^= CLMUL(a9, b14);
        uint64_t hi = CLMULH(a8, b14);
        hi ^= CLMULH(a9, b13);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a8, b16);
        lo ^= CLMUL(a9, b15);
        uint64_t hi = CLMULH(a8, b15);
        hi ^= CLMULH(a9, b14);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a9, b16);
        uint64_t hi = CLMULH(a8, b16);
        hi ^= CLMULH(a9, b15);
        r[25] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a9, b16);
        r[26] = hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    }
    {
    uint64_t a10 = a[10], a11 = a[11];
    {
        uint64_t lo = CLMUL(a10, b0);
        r[10] ^= lo;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b1);
        lo ^= CLMUL(a11, b0);
        uint64_t hi = CLMULH(a10, b0);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b2);
        lo ^= CLMUL(a11, b1);
        uint64_t hi = CLMULH(a10, b1);
        hi ^= CLMULH(a11, b0);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b3);
        lo ^= CLMUL(a11, b2);
        uint64_t hi = CLMULH(a10, b2);
        hi ^= CLMULH(a11, b1);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b4);
        lo ^= CLMUL(a11, b3);
        uint64_t hi = CLMULH(a10, b3);
        hi ^= CLMULH(a11, b2);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b5);
        lo ^= CLMUL(a11, b4);
        uint64_t hi = CLMULH(a10, b4);
        hi ^= CLMULH(a11, b3);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b6);
        lo ^= CLMUL(a11, b5);
        uint64_t hi = CLMULH(a10, b5);
        hi ^= CLMULH(a11, b4);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b7);
        lo ^= CLMUL(a11, b6);
        uint64_t hi = CLMULH(a10, b6);
        hi ^= CLMULH(a11, b5);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b8);
        lo ^= CLMUL(a11, b7);
        uint64_t hi = CLMULH(a10, b7);
        hi ^= CLMULH(a11, b6);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b9);
        lo ^= CLMUL(a11, b8);
        uint64_t hi = CLMULH(a10, b8);
        hi ^= CLMULH(a11, b7);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b10);
        lo ^= CLMUL(a11, b9);
        uint64_t hi = CLMULH(a10, b9);
        hi ^= CLMULH(a11, b8);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b11);
        lo ^= CLMUL(a11, b10);
        uint64_t hi = CLMULH(a10, b10);
        hi ^= CLMULH(a11, b9);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b12);
        lo ^= CLMUL(a11, b11);
        uint64_t hi = CLMULH(a10, b11);
        hi ^= CLMULH(a11, b10);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b13);
        lo ^= CLMUL(a11, b12);
        uint64_t hi = CLMULH(a10, b12);
        hi ^= CLMULH(a11, b11);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b14);
        lo ^= CLMUL(a11, b13);
        uint64_t hi = CLMULH(a10, b13);
        hi ^= CLMULH(a11, b12);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b15);
        lo ^= CLMUL(a11, b14);
        uint64_t hi = CLMULH(a10, b14);
        hi ^= CLMULH(a11, b13);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a10, b16);
        lo ^= CLMUL(a11, b15);
        uint64_t hi = CLMULH(a10, b15);
        hi ^= CLMULH(a11, b14);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a11, b16);
        uint64_t hi = CLMULH(a10, b16);
        hi ^= CLMULH(a11, b15);
        r[27] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a11, b16);
        r[28] = hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    }
    {
    uint64_t a12 = a[12], a13 = a[13];
    {
        uint64_t lo = CLMUL(a12, b0);
        r[12] ^= lo;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b1);
        lo ^= CLMUL(a13, b0);
        uint64_t hi = CLMULH(a12, b0);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b2);
        lo ^= CLMUL(a13, b1);
        uint64_t hi = CLMULH(a12, b1);
        hi ^= CLMULH(a13, b0);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b3);
        lo ^= CLMUL(a13, b2);
        uint64_t hi = CLMULH(a12, b2);
        hi ^= CLMULH(a13, b1);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b4);
        lo ^= CLMUL(a13, b3);
        uint64_t hi = CLMULH(a12, b3);
        hi ^= CLMULH(a13, b2);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b5);
        lo ^= CLMUL(a13, b4);
        uint64_t hi = CLMULH(a12, b4);
        hi ^= CLMULH(a13, b3);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b6);
        lo ^= CLMUL(a13, b5);
        uint64_t hi = CLMULH(a12, b5);
        hi ^= CLMULH(a13, b4);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b7);
        lo ^= CLMUL(a13, b6);
        uint64_t hi = CLMULH(a12, b6);
        hi ^= CLMULH(a13, b5);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b8);
        lo ^= CLMUL(a13, b7);
        uint64_t hi = CLMULH(a12, b7);
        hi ^= CLMULH(a13, b6);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b9);
        lo ^= CLMUL(a13, b8);
        uint64_t hi = CLMULH(a12, b8);
        hi ^= CLMULH(a13, b7);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b10);
        lo ^= CLMUL(a13, b9);
        uint64_t hi = CLMULH(a12, b9);
        hi ^= CLMULH(a13, b8);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b11);
        lo ^= CLMUL(a13, b10);
        uint64_t hi = CLMULH(a12, b10);
        hi ^= CLMULH(a13, b9);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b12);
        lo ^= CLMUL(a13, b11);
        uint64_t hi = CLMULH(a12, b11);
        hi ^= CLMULH(a13, b10);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b13);
        lo ^= CLMUL(a13, b12);
        uint64_t hi = CLMULH(a12, b12);
        hi ^= CLMULH(a13, b11);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b14);
        lo ^= CLMUL(a13, b13);
        uint64_t hi = CLMULH(a12, b13);
        hi ^= CLMULH(a13, b12);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b15);
        lo ^= CLMUL(a13, b14);
        uint64_t hi = CLMULH(a12, b14);
        hi ^= CLMULH(a13, b13);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a12, b16);
        lo ^= CLMUL(a13, b15);
        uint64_t hi = CLMULH(a12, b15);
        hi ^= CLMULH(a13, b14);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a13, b16);
        uint64_t hi = CLMULH(a12, b16);
        hi ^= CLMULH(a13, b15);
        r[29] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a13, b16);
        r[30] = hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    }
    {
    uint64_t a14 = a[14], a15 = a[15];
    {
        uint64_t lo = CLMUL(a14, b0);
        r[14] ^= lo;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b1);
        lo ^= CLMUL(a15, b0);
        uint64_t hi = CLMULH(a14, b0);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b2);
        lo ^= CLMUL(a15, b1);
        uint64_t hi = CLMULH(a14, b1);
        hi ^= CLMULH(a15, b0);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b3);
        lo ^= CLMUL(a15, b2);
        uint64_t hi = CLMULH(a14, b2);
        hi ^= CLMULH(a15, b1);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b4);
        lo ^= CLMUL(a15, b3);
        uint64_t hi = CLMULH(a14, b3);
        hi ^= CLMULH(a15, b2);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b5);
        lo ^= CLMUL(a15, b4);
        uint64_t hi = CLMULH(a14, b4);
        hi ^= CLMULH(a15, b3);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b6);
        lo ^= CLMUL(a15, b5);
        uint64_t hi = CLMULH(a14, b5);
        hi ^= CLMULH(a15, b4);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b7);
        lo ^= CLMUL(a15, b6);
        uint64_t hi = CLMULH(a14, b6);
        hi ^= CLMULH(a15, b5);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b8);
        lo ^= CLMUL(a15, b7);
        uint64_t hi = CLMULH(a14, b7);
        hi ^= CLMULH(a15, b6);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b9);
        lo ^= CLMUL(a15, b8);
        uint64_t hi = CLMULH(a14, b8);
        hi ^= CLMULH(a15, b7);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b10);
        lo ^= CLMUL(a15, b9);
        uint64_t hi = CLMULH(a14, b9);
        hi ^= CLMULH(a15, b8);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b11);
        lo ^= CLMUL(a15, b10);
        uint64_t hi = CLMULH(a14, b10);
        hi ^= CLMULH(a15, b9);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b12);
        lo ^= CLMUL(a15, b11);
        uint64_t hi = CLMULH(a14, b11);
        hi ^= CLMULH(a15, b10);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b13);
        lo ^= CLMUL(a15, b12);
        uint64_t hi = CLMULH(a14, b12);
        hi ^= CLMULH(a15, b11);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b14);
        lo ^= CLMUL(a15, b13);
        uint64_t hi = CLMULH(a14, b13);
        hi ^= CLMULH(a15, b12);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b15);
        lo ^= CLMUL(a15, b14);
        uint64_t hi = CLMULH(a14, b14);
        hi ^= CLMULH(a15, b13);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a14, b16);
        lo ^= CLMUL(a15, b15);
        uint64_t hi = CLMULH(a14, b15);
        hi ^= CLMULH(a15, b14);
        r[30] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a15, b16);
        uint64_t hi = CLMULH(a14, b16);
        hi ^= CLMULH(a15, b15);
        r[31] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a15, b16);
        r[32] = hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12));
    COLUMN_BARRIER("+r"(b13), "+r"(b14), "+r"(b15), "+r"(b16));
    }
    {
    uint64_t a16 = a[16];
    {
        uint64_t lo = CLMUL(a16, b0);
        r[16] ^= lo;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b1);
        uint64_t hi = CLMULH(a16, b0);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b2);
        uint64_t hi = CLMULH(a16, b1);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b3);
        uint64_t hi = CLMULH(a16, b2);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b4);
        uint64_t hi = CLMULH(a16, b3);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b5);
        uint64_t hi = CLMULH(a16, b4);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b6);
        uint64_t hi = CLMULH(a16, b5);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b7);
        uint64_t hi = CLMULH(a16, b6);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b8);
        uint64_t hi = CLMULH(a16, b7);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b9);
        uint64_t hi = CLMULH(a16, b8);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b10);
        uint64_t hi = CLMULH(a16, b9);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b11);
        uint64_t hi = CLMULH(a16, b10);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b12);
        uint64_t hi = CLMULH(a16, b11);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b13);
        uint64_t hi = CLMULH(a16, b12);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b14);
        uint64_t hi = CLMULH(a16, b13);
        r[30] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b15);
        uint64_t hi = CLMULH(a16, b14);
        r[31] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t lo = CLMUL(a16, b16);
        uint64_t hi = CLMULH(a16, b15);
        r[32] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    {
        uint64_t hi = CLMULH(a16, b16);
        r[33] = hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16));
    }
}

/* n=18: 324 clmul + 324 clmulh, row blocks [(0, 1), (1, 2), (2, 3), (3, 4), (4, 5), (5, 6), (6, 7), (7, 8), (8, 9), (9, 10), (10, 11), (11, 12), (12, 13), (13, 14), (14, 15), (15, 16), (16, 17), (17, 18)]. */
static LEAF_ATTR_BIG
void clmul_leaf_comba_n18(uint64_t * __restrict__ r,
                          const uint64_t * __restrict__ a,
                          const uint64_t * __restrict__ b)
{
    uint64_t b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7], b8 = b[8], b9 = b[9], b10 = b[10], b11 = b[11], b12 = b[12], b13 = b[13], b14 = b[14], b15 = b[15], b16 = b[16], b17 = b[17];
    {
    uint64_t a0 = a[0];
    {
        uint64_t lo = CLMUL(a0, b0);
        r[0] = lo;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b1);
        uint64_t hi = CLMULH(a0, b0);
        r[1] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b2);
        uint64_t hi = CLMULH(a0, b1);
        r[2] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b3);
        uint64_t hi = CLMULH(a0, b2);
        r[3] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b4);
        uint64_t hi = CLMULH(a0, b3);
        r[4] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b5);
        uint64_t hi = CLMULH(a0, b4);
        r[5] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b6);
        uint64_t hi = CLMULH(a0, b5);
        r[6] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b7);
        uint64_t hi = CLMULH(a0, b6);
        r[7] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b8);
        uint64_t hi = CLMULH(a0, b7);
        r[8] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b9);
        uint64_t hi = CLMULH(a0, b8);
        r[9] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b10);
        uint64_t hi = CLMULH(a0, b9);
        r[10] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b11);
        uint64_t hi = CLMULH(a0, b10);
        r[11] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b12);
        uint64_t hi = CLMULH(a0, b11);
        r[12] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b13);
        uint64_t hi = CLMULH(a0, b12);
        r[13] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b14);
        uint64_t hi = CLMULH(a0, b13);
        r[14] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b15);
        uint64_t hi = CLMULH(a0, b14);
        r[15] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b16);
        uint64_t hi = CLMULH(a0, b15);
        r[16] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a0, b17);
        uint64_t hi = CLMULH(a0, b16);
        r[17] = lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a0, b17);
        r[18] = hi;
    }
    COLUMN_BARRIER("+r"(a0), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a1 = a[1];
    {
        uint64_t lo = CLMUL(a1, b0);
        r[1] ^= lo;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b1);
        uint64_t hi = CLMULH(a1, b0);
        r[2] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b2);
        uint64_t hi = CLMULH(a1, b1);
        r[3] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b3);
        uint64_t hi = CLMULH(a1, b2);
        r[4] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b4);
        uint64_t hi = CLMULH(a1, b3);
        r[5] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b5);
        uint64_t hi = CLMULH(a1, b4);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b6);
        uint64_t hi = CLMULH(a1, b5);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b7);
        uint64_t hi = CLMULH(a1, b6);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b8);
        uint64_t hi = CLMULH(a1, b7);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b9);
        uint64_t hi = CLMULH(a1, b8);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b10);
        uint64_t hi = CLMULH(a1, b9);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b11);
        uint64_t hi = CLMULH(a1, b10);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b12);
        uint64_t hi = CLMULH(a1, b11);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b13);
        uint64_t hi = CLMULH(a1, b12);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b14);
        uint64_t hi = CLMULH(a1, b13);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b15);
        uint64_t hi = CLMULH(a1, b14);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b16);
        uint64_t hi = CLMULH(a1, b15);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a1, b17);
        uint64_t hi = CLMULH(a1, b16);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a1, b17);
        r[19] = hi;
    }
    COLUMN_BARRIER("+r"(a1), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a2 = a[2];
    {
        uint64_t lo = CLMUL(a2, b0);
        r[2] ^= lo;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b1);
        uint64_t hi = CLMULH(a2, b0);
        r[3] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b2);
        uint64_t hi = CLMULH(a2, b1);
        r[4] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b3);
        uint64_t hi = CLMULH(a2, b2);
        r[5] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b4);
        uint64_t hi = CLMULH(a2, b3);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b5);
        uint64_t hi = CLMULH(a2, b4);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b6);
        uint64_t hi = CLMULH(a2, b5);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b7);
        uint64_t hi = CLMULH(a2, b6);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b8);
        uint64_t hi = CLMULH(a2, b7);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b9);
        uint64_t hi = CLMULH(a2, b8);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b10);
        uint64_t hi = CLMULH(a2, b9);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b11);
        uint64_t hi = CLMULH(a2, b10);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b12);
        uint64_t hi = CLMULH(a2, b11);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b13);
        uint64_t hi = CLMULH(a2, b12);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b14);
        uint64_t hi = CLMULH(a2, b13);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b15);
        uint64_t hi = CLMULH(a2, b14);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b16);
        uint64_t hi = CLMULH(a2, b15);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a2, b17);
        uint64_t hi = CLMULH(a2, b16);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a2, b17);
        r[20] = hi;
    }
    COLUMN_BARRIER("+r"(a2), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a3 = a[3];
    {
        uint64_t lo = CLMUL(a3, b0);
        r[3] ^= lo;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b1);
        uint64_t hi = CLMULH(a3, b0);
        r[4] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b2);
        uint64_t hi = CLMULH(a3, b1);
        r[5] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b3);
        uint64_t hi = CLMULH(a3, b2);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b4);
        uint64_t hi = CLMULH(a3, b3);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b5);
        uint64_t hi = CLMULH(a3, b4);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b6);
        uint64_t hi = CLMULH(a3, b5);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b7);
        uint64_t hi = CLMULH(a3, b6);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b8);
        uint64_t hi = CLMULH(a3, b7);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b9);
        uint64_t hi = CLMULH(a3, b8);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b10);
        uint64_t hi = CLMULH(a3, b9);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b11);
        uint64_t hi = CLMULH(a3, b10);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b12);
        uint64_t hi = CLMULH(a3, b11);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b13);
        uint64_t hi = CLMULH(a3, b12);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b14);
        uint64_t hi = CLMULH(a3, b13);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b15);
        uint64_t hi = CLMULH(a3, b14);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b16);
        uint64_t hi = CLMULH(a3, b15);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a3, b17);
        uint64_t hi = CLMULH(a3, b16);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a3, b17);
        r[21] = hi;
    }
    COLUMN_BARRIER("+r"(a3), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a4 = a[4];
    {
        uint64_t lo = CLMUL(a4, b0);
        r[4] ^= lo;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b1);
        uint64_t hi = CLMULH(a4, b0);
        r[5] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b2);
        uint64_t hi = CLMULH(a4, b1);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b3);
        uint64_t hi = CLMULH(a4, b2);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b4);
        uint64_t hi = CLMULH(a4, b3);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b5);
        uint64_t hi = CLMULH(a4, b4);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b6);
        uint64_t hi = CLMULH(a4, b5);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b7);
        uint64_t hi = CLMULH(a4, b6);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b8);
        uint64_t hi = CLMULH(a4, b7);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b9);
        uint64_t hi = CLMULH(a4, b8);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b10);
        uint64_t hi = CLMULH(a4, b9);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b11);
        uint64_t hi = CLMULH(a4, b10);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b12);
        uint64_t hi = CLMULH(a4, b11);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b13);
        uint64_t hi = CLMULH(a4, b12);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b14);
        uint64_t hi = CLMULH(a4, b13);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b15);
        uint64_t hi = CLMULH(a4, b14);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b16);
        uint64_t hi = CLMULH(a4, b15);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a4, b17);
        uint64_t hi = CLMULH(a4, b16);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a4, b17);
        r[22] = hi;
    }
    COLUMN_BARRIER("+r"(a4), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a5 = a[5];
    {
        uint64_t lo = CLMUL(a5, b0);
        r[5] ^= lo;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b1);
        uint64_t hi = CLMULH(a5, b0);
        r[6] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b2);
        uint64_t hi = CLMULH(a5, b1);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b3);
        uint64_t hi = CLMULH(a5, b2);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b4);
        uint64_t hi = CLMULH(a5, b3);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b5);
        uint64_t hi = CLMULH(a5, b4);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b6);
        uint64_t hi = CLMULH(a5, b5);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b7);
        uint64_t hi = CLMULH(a5, b6);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b8);
        uint64_t hi = CLMULH(a5, b7);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b9);
        uint64_t hi = CLMULH(a5, b8);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b10);
        uint64_t hi = CLMULH(a5, b9);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b11);
        uint64_t hi = CLMULH(a5, b10);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b12);
        uint64_t hi = CLMULH(a5, b11);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b13);
        uint64_t hi = CLMULH(a5, b12);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b14);
        uint64_t hi = CLMULH(a5, b13);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b15);
        uint64_t hi = CLMULH(a5, b14);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b16);
        uint64_t hi = CLMULH(a5, b15);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a5, b17);
        uint64_t hi = CLMULH(a5, b16);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a5, b17);
        r[23] = hi;
    }
    COLUMN_BARRIER("+r"(a5), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a6 = a[6];
    {
        uint64_t lo = CLMUL(a6, b0);
        r[6] ^= lo;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b1);
        uint64_t hi = CLMULH(a6, b0);
        r[7] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b2);
        uint64_t hi = CLMULH(a6, b1);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b3);
        uint64_t hi = CLMULH(a6, b2);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b4);
        uint64_t hi = CLMULH(a6, b3);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b5);
        uint64_t hi = CLMULH(a6, b4);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b6);
        uint64_t hi = CLMULH(a6, b5);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b7);
        uint64_t hi = CLMULH(a6, b6);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b8);
        uint64_t hi = CLMULH(a6, b7);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b9);
        uint64_t hi = CLMULH(a6, b8);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b10);
        uint64_t hi = CLMULH(a6, b9);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b11);
        uint64_t hi = CLMULH(a6, b10);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b12);
        uint64_t hi = CLMULH(a6, b11);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b13);
        uint64_t hi = CLMULH(a6, b12);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b14);
        uint64_t hi = CLMULH(a6, b13);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b15);
        uint64_t hi = CLMULH(a6, b14);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b16);
        uint64_t hi = CLMULH(a6, b15);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a6, b17);
        uint64_t hi = CLMULH(a6, b16);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a6, b17);
        r[24] = hi;
    }
    COLUMN_BARRIER("+r"(a6), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a7 = a[7];
    {
        uint64_t lo = CLMUL(a7, b0);
        r[7] ^= lo;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b1);
        uint64_t hi = CLMULH(a7, b0);
        r[8] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b2);
        uint64_t hi = CLMULH(a7, b1);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b3);
        uint64_t hi = CLMULH(a7, b2);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b4);
        uint64_t hi = CLMULH(a7, b3);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b5);
        uint64_t hi = CLMULH(a7, b4);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b6);
        uint64_t hi = CLMULH(a7, b5);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b7);
        uint64_t hi = CLMULH(a7, b6);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b8);
        uint64_t hi = CLMULH(a7, b7);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b9);
        uint64_t hi = CLMULH(a7, b8);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b10);
        uint64_t hi = CLMULH(a7, b9);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b11);
        uint64_t hi = CLMULH(a7, b10);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b12);
        uint64_t hi = CLMULH(a7, b11);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b13);
        uint64_t hi = CLMULH(a7, b12);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b14);
        uint64_t hi = CLMULH(a7, b13);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b15);
        uint64_t hi = CLMULH(a7, b14);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b16);
        uint64_t hi = CLMULH(a7, b15);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a7, b17);
        uint64_t hi = CLMULH(a7, b16);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a7, b17);
        r[25] = hi;
    }
    COLUMN_BARRIER("+r"(a7), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a8 = a[8];
    {
        uint64_t lo = CLMUL(a8, b0);
        r[8] ^= lo;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b1);
        uint64_t hi = CLMULH(a8, b0);
        r[9] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b2);
        uint64_t hi = CLMULH(a8, b1);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b3);
        uint64_t hi = CLMULH(a8, b2);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b4);
        uint64_t hi = CLMULH(a8, b3);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b5);
        uint64_t hi = CLMULH(a8, b4);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b6);
        uint64_t hi = CLMULH(a8, b5);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b7);
        uint64_t hi = CLMULH(a8, b6);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b8);
        uint64_t hi = CLMULH(a8, b7);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b9);
        uint64_t hi = CLMULH(a8, b8);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b10);
        uint64_t hi = CLMULH(a8, b9);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b11);
        uint64_t hi = CLMULH(a8, b10);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b12);
        uint64_t hi = CLMULH(a8, b11);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b13);
        uint64_t hi = CLMULH(a8, b12);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b14);
        uint64_t hi = CLMULH(a8, b13);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b15);
        uint64_t hi = CLMULH(a8, b14);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b16);
        uint64_t hi = CLMULH(a8, b15);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a8, b17);
        uint64_t hi = CLMULH(a8, b16);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a8, b17);
        r[26] = hi;
    }
    COLUMN_BARRIER("+r"(a8), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a9 = a[9];
    {
        uint64_t lo = CLMUL(a9, b0);
        r[9] ^= lo;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b1);
        uint64_t hi = CLMULH(a9, b0);
        r[10] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b2);
        uint64_t hi = CLMULH(a9, b1);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b3);
        uint64_t hi = CLMULH(a9, b2);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b4);
        uint64_t hi = CLMULH(a9, b3);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b5);
        uint64_t hi = CLMULH(a9, b4);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b6);
        uint64_t hi = CLMULH(a9, b5);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b7);
        uint64_t hi = CLMULH(a9, b6);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b8);
        uint64_t hi = CLMULH(a9, b7);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b9);
        uint64_t hi = CLMULH(a9, b8);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b10);
        uint64_t hi = CLMULH(a9, b9);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b11);
        uint64_t hi = CLMULH(a9, b10);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b12);
        uint64_t hi = CLMULH(a9, b11);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b13);
        uint64_t hi = CLMULH(a9, b12);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b14);
        uint64_t hi = CLMULH(a9, b13);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b15);
        uint64_t hi = CLMULH(a9, b14);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b16);
        uint64_t hi = CLMULH(a9, b15);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a9, b17);
        uint64_t hi = CLMULH(a9, b16);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a9, b17);
        r[27] = hi;
    }
    COLUMN_BARRIER("+r"(a9), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a10 = a[10];
    {
        uint64_t lo = CLMUL(a10, b0);
        r[10] ^= lo;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b1);
        uint64_t hi = CLMULH(a10, b0);
        r[11] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b2);
        uint64_t hi = CLMULH(a10, b1);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b3);
        uint64_t hi = CLMULH(a10, b2);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b4);
        uint64_t hi = CLMULH(a10, b3);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b5);
        uint64_t hi = CLMULH(a10, b4);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b6);
        uint64_t hi = CLMULH(a10, b5);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b7);
        uint64_t hi = CLMULH(a10, b6);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b8);
        uint64_t hi = CLMULH(a10, b7);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b9);
        uint64_t hi = CLMULH(a10, b8);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b10);
        uint64_t hi = CLMULH(a10, b9);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b11);
        uint64_t hi = CLMULH(a10, b10);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b12);
        uint64_t hi = CLMULH(a10, b11);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b13);
        uint64_t hi = CLMULH(a10, b12);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b14);
        uint64_t hi = CLMULH(a10, b13);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b15);
        uint64_t hi = CLMULH(a10, b14);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b16);
        uint64_t hi = CLMULH(a10, b15);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a10, b17);
        uint64_t hi = CLMULH(a10, b16);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a10, b17);
        r[28] = hi;
    }
    COLUMN_BARRIER("+r"(a10), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a11 = a[11];
    {
        uint64_t lo = CLMUL(a11, b0);
        r[11] ^= lo;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b1);
        uint64_t hi = CLMULH(a11, b0);
        r[12] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b2);
        uint64_t hi = CLMULH(a11, b1);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b3);
        uint64_t hi = CLMULH(a11, b2);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b4);
        uint64_t hi = CLMULH(a11, b3);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b5);
        uint64_t hi = CLMULH(a11, b4);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b6);
        uint64_t hi = CLMULH(a11, b5);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b7);
        uint64_t hi = CLMULH(a11, b6);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b8);
        uint64_t hi = CLMULH(a11, b7);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b9);
        uint64_t hi = CLMULH(a11, b8);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b10);
        uint64_t hi = CLMULH(a11, b9);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b11);
        uint64_t hi = CLMULH(a11, b10);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b12);
        uint64_t hi = CLMULH(a11, b11);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b13);
        uint64_t hi = CLMULH(a11, b12);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b14);
        uint64_t hi = CLMULH(a11, b13);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b15);
        uint64_t hi = CLMULH(a11, b14);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b16);
        uint64_t hi = CLMULH(a11, b15);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a11, b17);
        uint64_t hi = CLMULH(a11, b16);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a11, b17);
        r[29] = hi;
    }
    COLUMN_BARRIER("+r"(a11), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a12 = a[12];
    {
        uint64_t lo = CLMUL(a12, b0);
        r[12] ^= lo;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b1);
        uint64_t hi = CLMULH(a12, b0);
        r[13] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b2);
        uint64_t hi = CLMULH(a12, b1);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b3);
        uint64_t hi = CLMULH(a12, b2);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b4);
        uint64_t hi = CLMULH(a12, b3);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b5);
        uint64_t hi = CLMULH(a12, b4);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b6);
        uint64_t hi = CLMULH(a12, b5);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b7);
        uint64_t hi = CLMULH(a12, b6);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b8);
        uint64_t hi = CLMULH(a12, b7);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b9);
        uint64_t hi = CLMULH(a12, b8);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b10);
        uint64_t hi = CLMULH(a12, b9);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b11);
        uint64_t hi = CLMULH(a12, b10);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b12);
        uint64_t hi = CLMULH(a12, b11);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b13);
        uint64_t hi = CLMULH(a12, b12);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b14);
        uint64_t hi = CLMULH(a12, b13);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b15);
        uint64_t hi = CLMULH(a12, b14);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b16);
        uint64_t hi = CLMULH(a12, b15);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a12, b17);
        uint64_t hi = CLMULH(a12, b16);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a12, b17);
        r[30] = hi;
    }
    COLUMN_BARRIER("+r"(a12), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a13 = a[13];
    {
        uint64_t lo = CLMUL(a13, b0);
        r[13] ^= lo;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b1);
        uint64_t hi = CLMULH(a13, b0);
        r[14] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b2);
        uint64_t hi = CLMULH(a13, b1);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b3);
        uint64_t hi = CLMULH(a13, b2);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b4);
        uint64_t hi = CLMULH(a13, b3);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b5);
        uint64_t hi = CLMULH(a13, b4);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b6);
        uint64_t hi = CLMULH(a13, b5);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b7);
        uint64_t hi = CLMULH(a13, b6);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b8);
        uint64_t hi = CLMULH(a13, b7);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b9);
        uint64_t hi = CLMULH(a13, b8);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b10);
        uint64_t hi = CLMULH(a13, b9);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b11);
        uint64_t hi = CLMULH(a13, b10);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b12);
        uint64_t hi = CLMULH(a13, b11);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b13);
        uint64_t hi = CLMULH(a13, b12);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b14);
        uint64_t hi = CLMULH(a13, b13);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b15);
        uint64_t hi = CLMULH(a13, b14);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b16);
        uint64_t hi = CLMULH(a13, b15);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a13, b17);
        uint64_t hi = CLMULH(a13, b16);
        r[30] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a13, b17);
        r[31] = hi;
    }
    COLUMN_BARRIER("+r"(a13), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a14 = a[14];
    {
        uint64_t lo = CLMUL(a14, b0);
        r[14] ^= lo;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b1);
        uint64_t hi = CLMULH(a14, b0);
        r[15] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b2);
        uint64_t hi = CLMULH(a14, b1);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b3);
        uint64_t hi = CLMULH(a14, b2);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b4);
        uint64_t hi = CLMULH(a14, b3);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b5);
        uint64_t hi = CLMULH(a14, b4);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b6);
        uint64_t hi = CLMULH(a14, b5);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b7);
        uint64_t hi = CLMULH(a14, b6);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b8);
        uint64_t hi = CLMULH(a14, b7);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b9);
        uint64_t hi = CLMULH(a14, b8);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b10);
        uint64_t hi = CLMULH(a14, b9);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b11);
        uint64_t hi = CLMULH(a14, b10);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b12);
        uint64_t hi = CLMULH(a14, b11);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b13);
        uint64_t hi = CLMULH(a14, b12);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b14);
        uint64_t hi = CLMULH(a14, b13);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b15);
        uint64_t hi = CLMULH(a14, b14);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b16);
        uint64_t hi = CLMULH(a14, b15);
        r[30] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a14, b17);
        uint64_t hi = CLMULH(a14, b16);
        r[31] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a14, b17);
        r[32] = hi;
    }
    COLUMN_BARRIER("+r"(a14), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a15 = a[15];
    {
        uint64_t lo = CLMUL(a15, b0);
        r[15] ^= lo;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b1);
        uint64_t hi = CLMULH(a15, b0);
        r[16] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b2);
        uint64_t hi = CLMULH(a15, b1);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b3);
        uint64_t hi = CLMULH(a15, b2);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b4);
        uint64_t hi = CLMULH(a15, b3);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b5);
        uint64_t hi = CLMULH(a15, b4);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b6);
        uint64_t hi = CLMULH(a15, b5);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b7);
        uint64_t hi = CLMULH(a15, b6);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b8);
        uint64_t hi = CLMULH(a15, b7);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b9);
        uint64_t hi = CLMULH(a15, b8);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b10);
        uint64_t hi = CLMULH(a15, b9);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b11);
        uint64_t hi = CLMULH(a15, b10);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b12);
        uint64_t hi = CLMULH(a15, b11);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b13);
        uint64_t hi = CLMULH(a15, b12);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b14);
        uint64_t hi = CLMULH(a15, b13);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b15);
        uint64_t hi = CLMULH(a15, b14);
        r[30] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b16);
        uint64_t hi = CLMULH(a15, b15);
        r[31] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a15, b17);
        uint64_t hi = CLMULH(a15, b16);
        r[32] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a15, b17);
        r[33] = hi;
    }
    COLUMN_BARRIER("+r"(a15), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a16 = a[16];
    {
        uint64_t lo = CLMUL(a16, b0);
        r[16] ^= lo;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b1);
        uint64_t hi = CLMULH(a16, b0);
        r[17] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b2);
        uint64_t hi = CLMULH(a16, b1);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b3);
        uint64_t hi = CLMULH(a16, b2);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b4);
        uint64_t hi = CLMULH(a16, b3);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b5);
        uint64_t hi = CLMULH(a16, b4);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b6);
        uint64_t hi = CLMULH(a16, b5);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b7);
        uint64_t hi = CLMULH(a16, b6);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b8);
        uint64_t hi = CLMULH(a16, b7);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b9);
        uint64_t hi = CLMULH(a16, b8);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b10);
        uint64_t hi = CLMULH(a16, b9);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b11);
        uint64_t hi = CLMULH(a16, b10);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b12);
        uint64_t hi = CLMULH(a16, b11);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b13);
        uint64_t hi = CLMULH(a16, b12);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b14);
        uint64_t hi = CLMULH(a16, b13);
        r[30] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b15);
        uint64_t hi = CLMULH(a16, b14);
        r[31] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b16);
        uint64_t hi = CLMULH(a16, b15);
        r[32] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a16, b17);
        uint64_t hi = CLMULH(a16, b16);
        r[33] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a16, b17);
        r[34] = hi;
    }
    COLUMN_BARRIER("+r"(a16), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
    {
    uint64_t a17 = a[17];
    {
        uint64_t lo = CLMUL(a17, b0);
        r[17] ^= lo;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b1);
        uint64_t hi = CLMULH(a17, b0);
        r[18] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b2);
        uint64_t hi = CLMULH(a17, b1);
        r[19] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b3);
        uint64_t hi = CLMULH(a17, b2);
        r[20] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b4);
        uint64_t hi = CLMULH(a17, b3);
        r[21] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b5);
        uint64_t hi = CLMULH(a17, b4);
        r[22] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b6);
        uint64_t hi = CLMULH(a17, b5);
        r[23] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b7);
        uint64_t hi = CLMULH(a17, b6);
        r[24] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b8);
        uint64_t hi = CLMULH(a17, b7);
        r[25] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b9);
        uint64_t hi = CLMULH(a17, b8);
        r[26] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b10);
        uint64_t hi = CLMULH(a17, b9);
        r[27] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b11);
        uint64_t hi = CLMULH(a17, b10);
        r[28] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b12);
        uint64_t hi = CLMULH(a17, b11);
        r[29] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b13);
        uint64_t hi = CLMULH(a17, b12);
        r[30] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b14);
        uint64_t hi = CLMULH(a17, b13);
        r[31] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b15);
        uint64_t hi = CLMULH(a17, b14);
        r[32] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b16);
        uint64_t hi = CLMULH(a17, b15);
        r[33] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t lo = CLMUL(a17, b17);
        uint64_t hi = CLMULH(a17, b16);
        r[34] ^= lo ^ hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    {
        uint64_t hi = CLMULH(a17, b17);
        r[35] = hi;
    }
    COLUMN_BARRIER("+r"(a17), "+r"(b0), "+r"(b1), "+r"(b2), "+r"(b3), "+r"(b4), "+r"(b5), "+r"(b6), "+r"(b7), "+r"(b8), "+r"(b9), "+r"(b10), "+r"(b11), "+r"(b12), "+r"(b13));
    COLUMN_BARRIER("+r"(b14), "+r"(b15), "+r"(b16), "+r"(b17));
    }
}

#if REGLEAF
#define LEAF_2(r, a, b) clmul_leaf_comba_n2((r), (a), (b))
#define LEAF_3(r, a, b) clmul_leaf_comba_n3((r), (a), (b))
#define LEAF_4(r, a, b) clmul_leaf_comba_n4((r), (a), (b))
#define LEAF_5(r, a, b) clmul_leaf_comba_n5((r), (a), (b))
#define LEAF_6(r, a, b) clmul_leaf_comba_n6((r), (a), (b))
#define LEAF_7(r, a, b) clmul_leaf_comba_n7((r), (a), (b))
#define LEAF_8(r, a, b) clmul_leaf_comba_n8((r), (a), (b))
#define LEAF_9(r, a, b) clmul_leaf_comba_n9((r), (a), (b))
#define LEAF_10(r, a, b) clmul_leaf_comba_n10((r), (a), (b))
#define LEAF_11(r, a, b) clmul_leaf_comba_n11((r), (a), (b))
#define LEAF_12(r, a, b) clmul_leaf_comba_n12((r), (a), (b))
#define LEAF_13(r, a, b) clmul_leaf_comba_n13((r), (a), (b))
#define LEAF_14(r, a, b) clmul_leaf_comba_n14((r), (a), (b))
#define LEAF_15(r, a, b) clmul_leaf_comba_n15((r), (a), (b))
#define LEAF_16(r, a, b) clmul_leaf_comba_n16((r), (a), (b))
#define LEAF_17(r, a, b) clmul_leaf_comba_n17((r), (a), (b))
#define LEAF_18(r, a, b) clmul_leaf_comba_n18((r), (a), (b))
#else
#define LEAF_2(r, a, b) clmul_leaf_rw((r), (a), (b), 2u)
#define LEAF_3(r, a, b) clmul_leaf_rw((r), (a), (b), 3u)
#define LEAF_4(r, a, b) clmul_leaf_rw((r), (a), (b), 4u)
#define LEAF_5(r, a, b) clmul_leaf_rw((r), (a), (b), 5u)
#define LEAF_6(r, a, b) clmul_leaf_rw((r), (a), (b), 6u)
#define LEAF_7(r, a, b) clmul_leaf_rw((r), (a), (b), 7u)
#define LEAF_8(r, a, b) clmul_leaf_n8((r), (a), (b))
#define LEAF_9(r, a, b) clmul_leaf_n9((r), (a), (b))
#define LEAF_10(r, a, b) clmul_leaf_rw((r), (a), (b), 10u)
#define LEAF_11(r, a, b) clmul_leaf_rw((r), (a), (b), 11u)
#define LEAF_12(r, a, b) clmul_leaf_rw((r), (a), (b), 12u)
#define LEAF_13(r, a, b) clmul_leaf_rw((r), (a), (b), 13u)
#define LEAF_14(r, a, b) clmul_leaf_n14((r), (a), (b))
#define LEAF_15(r, a, b) clmul_leaf_n15((r), (a), (b))
#define LEAF_16(r, a, b) clmul_leaf_rw((r), (a), (b), 16u)
#define LEAF_17(r, a, b) clmul_leaf_rw((r), (a), (b), 17u)
#define LEAF_18(r, a, b) clmul_leaf_rw((r), (a), (b), 18u)
#endif

#endif
