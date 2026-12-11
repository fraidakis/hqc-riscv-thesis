/* src/common/fips202_zbb.c
 *
 * The vendor Keccak (vendor/hqc-ref/lib/fips202/fips202.c, unmodified) with
 * Zbb added to the -march of the including build for the permutation only.
 *
 * Why: the optimized tracks build everything else without Zbb and Zbs, so the
 * compiler can only pick bit-manipulation instructions on the Zkt
 * data-independent-latency list (clmul/clmulh from Zbc). With Zbb/Zbs enabled
 * globally, GCC put sext.h, max, minu, bexti, bext, binvi, ... (not on the Zkt
 * list) on secret data in the decoders, the samplers and Keccak. The K3 X100
 * declares Zkt but not Zbkb, so -march=..._zbkb (the Zkt subset of Zbb) is not
 * an option. Keccak needs Zbb only for its rotations and chi step, both in
 * KeccakF1600_StatePermute, where GCC emits rori and andn (on the Zkt list).
 * The other functions stay without Zbb: given Zbb, GCC turns their min() of
 * lengths into minu (not on the Zkt list) at -O2.
 * scripts/ci/check_zvkt.py --scalar verifies the whole binary.
 *
 * How: a target attribute on a prior declaration applies to the definition,
 * so the permutation is declared here with target("arch=+zbb") before the
 * file is included. GCC does not inline a Zbb function into a caller compiled
 * without Zbb (also under LTO); the permutation is large and called from
 * several places, so it is out of line anyway. GCC rejects
 * `#pragma GCC target` on RISC-V, hence the declaration. The declaration
 * matches fips202.c at hqc-ref f46e542 and fails to compile if its signature
 * changes.
 */

#include <stddef.h>
#include <stdint.h>

#include "fips202.h"

__attribute__((target("arch=+zbb"))) static void KeccakF1600_StatePermute(uint64_t *state);

#include "fips202.c"
