#!/usr/bin/env bash
# experiments/EXP-rs-ibm/run_eqcheck.sh ["TRACKS"] ["LEVELS"] — from the repo root:
# experiment RS decoder (experiments/EXP-rs-ibm/src/reed_solomon_<track>.c, CFG flags)
# against the shipped one (src/decode/), see eqcheck.c. Scalar runs on x86 or the K3;
# rvv and zvbc need a riscv64 host with RVV (+ Zvbc). Exit 1 on any mismatch.
#   Env: CFG (flags for the experiment TU, default empty = RS_IBM=1), EQ_N, OUT,
#        SHIP (directory of the reference decoder, default the pre-promotion copy in
#        experiments/dropped/snapshots/reed_solomon_pre_ibm/; src/decode holds RS_IBM=2
#        since the promotion, and SHIP=src/decode checks the promoted files instead)
set -euo pipefail
TRACKS=${1:-scalar}; LEVELS=${2:-"128 192 256"}
E=experiments/EXP-rs-ibm
SHIP=${SHIP:-experiments/dropped/snapshots/reed_solomon_pre_ibm}
OUT=${OUT:-${TMPDIR:-/tmp}/exp-rs-ibm-eq}
mkdir -p "$OUT"
rv=0; [[ $(uname -m) == riscv64 ]] && rv=1
rc=0
for t in $TRACKS; do
  case $t in
    scalar) n=0; M=rv64gc_zbc ;;
    rvv)    n=1; M=rv64gcv_zbc_zba ;;
    zvbc)   n=2; M=rv64gcv_zbc_zba_zvbc_zvbb ;;
  esac
  ARCH=(); [[ $rv == 1 ]] && ARCH=(-march=$M -mabi=lp64d -fno-tree-vectorize)
  [[ $rv == 0 && $n != 0 ]] && { echo "$t: needs a riscv64 host"; continue; }
  for L in $LEVELS; do
    case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
    F=(-O2 "${ARCH[@]}" -Wno-unused-function -DSECURITY_LEVEL=$L -DHQC_$L -DRS_TRACK=$n -DEQ_N=${EQ_N:-2000}
       -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P -Ivendor/hqc-ref/src/common
       -Ivendor/hqc-ref/src/ref -Isrc/common)
    gcc "${F[@]}" -c $E/eq_tu.c -o "$OUT/ship_${t}_$L.o" "-DRS_FILE=\"$PWD/$SHIP/reed_solomon_$t.c\"" -DPFX=ship \
      -Dreed_solomon_decode=rsd_ship -Dreed_solomon_encode=rse_ship -Dcompute_generator_poly=cgp_ship
    gcc "${F[@]}" ${CFG:-} -c $E/eq_tu.c -o "$OUT/new_${t}_$L.o" "-DRS_FILE=\"$PWD/$E/src/reed_solomon_$t.c\"" -DPFX=new \
      -Dreed_solomon_decode=rsd_new -Dreed_solomon_encode=rse_new -Dcompute_generator_poly=cgp_new
    gcc "${F[@]}" $E/eqcheck.c "$OUT/ship_${t}_$L.o" "$OUT/new_${t}_$L.o" src/common/gf.c \
      vendor/hqc-ref/src/common/crypto_memset.c -o "$OUT/eq_${t}_$L"
    echo -n "$t: "; "$OUT/eq_${t}_$L" || rc=1
  done
done
exit $rc
