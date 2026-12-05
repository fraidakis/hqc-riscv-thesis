#!/usr/bin/env bash
# Build and run the differential test (experiment vs vendor reference vect_mul)
# for all levels and both REGACC_MODEs. Run natively on a Zvbc board from the
# repo root:   bash experiments/EXP-zvbc-leaf-regacc/run_diff.sh
set -euo pipefail
cd "$(dirname "$0")/../.."

V=vendor/hqc-ref
EXP=experiments/EXP-zvbc-leaf-regacc
OUT=build-hw-exp/regacc_diff
mkdir -p "$OUT"
CC=${CC:-gcc}
MARCH=rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb

declare -A DIR=([128]=hqc-1 [192]=hqc-3 [256]=hqc-5)
rc=0
for mode in ${MODES:-1 2 3}; do
    for L in 128 192 256; do
        INC="-I$V/src/common/${DIR[$L]} -I$V/src/common -I$V/src/ref/${DIR[$L]} -I$V/src/ref"
        DEF="-DSECURITY_LEVEL=$L -DHQC_$L"
        $CC -O2 -march=$MARCH $INC $DEF -Dvect_mul=vect_mul_ref -c "$V/src/ref/gf2x.c" -o "$OUT/ref_$L.o"
        $CC -O3 -march=$MARCH $INC $DEF -DHQC_POLYMUL_ZVBC=1 -DREGACC_MODE=$mode \
            -Dvect_mul=vect_mul_exp -c "$EXP/gf2x_vclmul.c" -o "$OUT/exp_${L}_m$mode.o"
        $CC -O2 -march=$MARCH $INC $DEF "$EXP/test_diff.c" "$OUT/ref_$L.o" "$OUT/exp_${L}_m$mode.o" \
            -o "$OUT/test_diff_${L}_m$mode"
        printf 'mode %s: ' "$mode"
        "./$OUT/test_diff_${L}_m$mode" || rc=1
    done
done
exit $rc
