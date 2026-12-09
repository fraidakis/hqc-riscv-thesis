#!/usr/bin/env bash
# Differential test: experiment vect_mul vs vendor reference vect_mul at all
# levels (2000 random + edge-case inputs per level; test_diff.c from
# EXP-zvbc-leaf-regacc). Run natively on a Zvbc board (VLEN 256) from the repo
# root:
#   bash experiments/EXP-zvbc-fused-node/run_diff.sh                 # gf2x_fused.c
#   SRC=experiments/EXP-zvbc-dual-unit/gf2x_dual.c DEFS="-DDUAL_VARIANT=1" \
#       bash experiments/EXP-zvbc-fused-node/run_diff.sh             # P1
set -euo pipefail
cd "$(dirname "$0")/../.."

V=vendor/hqc-ref
SRC=${SRC:-experiments/EXP-zvbc-fused-node/gf2x_fused.c}
DEFS=${DEFS:-}
TAG=${TAG:-$(basename "$SRC" .c)}
OUT=build-hw-exp/diff_$TAG
mkdir -p "$OUT"
CC=${CC:-gcc}
MARCH=rv64gcv_zbc_zbb_zba_zbs_zvbc

declare -A DIR=([128]=hqc-1 [192]=hqc-3 [256]=hqc-5)
rc=0
for L in 128 192 256; do
    INC="-I$V/src/common/${DIR[$L]} -I$V/src/common -I$V/src/ref/${DIR[$L]} -I$V/src/ref"
    DEF="-DSECURITY_LEVEL=$L -DHQC_$L"
    $CC -O2 -march=$MARCH $INC $DEF -Dvect_mul=vect_mul_ref -c "$V/src/ref/gf2x.c" -o "$OUT/ref_$L.o"
    $CC -O3 -march=$MARCH -fno-tree-vectorize $INC $DEF -DHQC_POLYMUL_ZVBC=1 $DEFS \
        -Dvect_mul=vect_mul_exp -c "$SRC" -o "$OUT/exp_$L.o"
    $CC -O2 -march=$MARCH $INC $DEF experiments/EXP-zvbc-leaf-regacc/test_diff.c \
        "$OUT/ref_$L.o" "$OUT/exp_$L.o" -o "$OUT/test_diff_$L"
    printf '%s L%s: ' "$TAG" "$L"
    "./$OUT/test_diff_$L" || rc=1
done
exit $rc
