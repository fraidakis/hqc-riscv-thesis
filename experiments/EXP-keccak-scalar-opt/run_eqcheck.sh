#!/usr/bin/env bash
# run_eqcheck.sh ["TAGS"] — native eqcheck of fips202_opt.c vs vendor fips202.c.
# On x86 the asm tags are skipped; on the K3 (cloudv, from the repo-copy root)
# all tags run. Env: CC (default gcc), CFLAGS_EQ (default -O2; on the K3
# -O2 -march=rv64gc_zbc, the shipped Tier 1 march: fips202_opt.c adds Zbb per
# function and the asm with .option arch), OUT (default build-keccak/eq).
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-keccak-scalar-opt
source $E/cfg.sh
CC=${CC:-gcc}
OUT=${OUT:-build-keccak/eq}
mkdir -p "$OUT"
ARCH=$(uname -m)
if [[ $ARCH == riscv64 ]]; then CFLAGS_EQ=${CFLAGS_EQ:--O2 -march=rv64gc_zbc}; else CFLAGS_EQ=${CFLAGS_EQ:--O2}; fi
INC="-Ivendor/hqc-ref/lib/fips202 -I$E"
# shellcheck disable=SC2086
$CC $CFLAGS_EQ $INC -include $E/ref_rename.h -c vendor/hqc-ref/lib/fips202/fips202.c -o "$OUT/ref.o"
rc=0
for T in ${1:-K00 KW KA KU KWA KWU}; do
  [[ $T == SHIPPED ]] && continue
  if [[ $ARCH != riscv64 && " $ASM_TAGS " == *" $T "* ]]; then echo "$T: skipped (asm, needs riscv64)"; continue; fi
  # shellcheck disable=SC2086
  $CC $CFLAGS_EQ $INC ${CFG[$T]} $E/eqcheck.c $E/fips202_opt.c "$OUT/ref.o" -o "$OUT/eq_$T"
  if r=$("$OUT/eq_$T"); then echo "$T: $r"; else echo "$T: $r"; rc=1; fi
done
exit $rc
