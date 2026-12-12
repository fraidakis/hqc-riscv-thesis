#!/usr/bin/env bash
# experiments/EXP-rs-lazy/run_eqcheck.sh ["LEVELS"] — from the repo root: the experiment
# scalar RS decoder (experiments/EXP-rs-lazy/src/reed_solomon_scalar.c, CFG flags, default
# RS_LAZY=7) against the decoder before the promotion (SHIP), see eqcheck.c. Runs on x86 (software
# clmul fallback of rs_elp_zbc.h) or natively on the K3 (Zbc). Exit 1 on any mismatch.
#   Env: CFG, NEW (experiment source directory, default $E/src), EQ_N (default 2000), OUT, SHIP (reference directory, default
#        experiments/dropped/snapshots/reed_solomon_pre_lazy; SHIP=src/decode checks the promoted file),
#        WERROR=1 (-Wall -Wextra -Werror on the experiment TU)
set -euo pipefail
LEVELS=${1:-"128 192 256"}
E=experiments/EXP-rs-lazy
SHIP=${SHIP:-experiments/dropped/snapshots/reed_solomon_pre_lazy}
NEW=${NEW:-$E/src}
OUT=${OUT:-${TMPDIR:-/tmp}/exp-rs-lazy-eq}
mkdir -p "$OUT"
ARCH=(); [[ $(uname -m) == riscv64 ]] && ARCH=(-march=rv64gc_zbc -mabi=lp64d)
W=(); [[ ${WERROR:-0} == 1 ]] && W=(-Wall -Wextra -Werror)
rc=0
for L in $LEVELS; do
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  F=(-O2 "${ARCH[@]}" -Wno-unused-function -DSECURITY_LEVEL=$L -DHQC_$L -DEQ_N=${EQ_N:-2000}
     -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P -Ivendor/hqc-ref/src/common
     -Ivendor/hqc-ref/src/ref -Isrc/common)
  gcc "${F[@]}" -c $E/eq_tu.c -o "$OUT/ship_$L.o" "-DRS_FILE=\"$(realpath "$SHIP")/reed_solomon_scalar.c\"" -DPFX=ship \
    -Dreed_solomon_decode=rsd_ship -Dreed_solomon_encode=rse_ship -Dcompute_generator_poly=cgp_ship \
    -Dcompute_syndromes=cs_ship
  gcc "${F[@]}" "${W[@]}" ${CFG:-} -c $E/eq_tu.c -o "$OUT/new_$L.o" "-DRS_FILE=\"$(realpath "$NEW")/reed_solomon_scalar.c\"" \
    -DPFX=new -Dreed_solomon_decode=rsd_new -Dreed_solomon_encode=rse_new -Dcompute_generator_poly=cgp_new \
    -Dcompute_syndromes=cs_new
  gcc "${F[@]}" $E/eqcheck.c "$OUT/ship_$L.o" "$OUT/new_$L.o" src/common/gf.c \
    vendor/hqc-ref/src/common/crypto_memset.c -o "$OUT/eq_$L"
  "$OUT/eq_$L" || rc=1
done
exit $rc
