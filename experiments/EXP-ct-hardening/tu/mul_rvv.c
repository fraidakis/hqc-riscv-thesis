/* The shipped vect_mul, then clear the stack it used (see src/mul_clear.h). */
#define vect_mul vect_mul_inner
#include "../../../src/mult/karatsuba_rvv/gf2x_clmul.c"
#undef vect_mul
#include "../src/mul_clear.h"
