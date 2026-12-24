/* The shipped vect_mul, then clear the stack it used (see src/mul_clear.h). */
#define vect_mul vect_mul_inner
#include "../../../src/mult/karatsuba_zvbc/gf2x_vclmul.c"
#undef vect_mul
#include "../src/mul_clear.h"
