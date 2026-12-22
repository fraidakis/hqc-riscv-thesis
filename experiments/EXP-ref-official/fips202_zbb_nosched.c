/* The vendor fips202.c with the shipped permutation settings (Zbb and no first scheduling pass),
 * but the vendor's byte-wise absorb/squeeze: separates the compiler setting from the word-wise step
 * (tag REFKZN of k3_keccak.sh). */
#include <stddef.h>
#include <stdint.h>

#include "fips202.h"

__attribute__((target("arch=+zbb"), optimize("no-schedule-insns"))) static void
KeccakF1600_StatePermute(uint64_t *state);

#include "fips202.c"
