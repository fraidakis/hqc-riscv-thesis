#!/usr/bin/env bash
# experiments/EXP-rs-lazy-vec/run_eqcheck.sh ["TRACKS"] ["LEVELS"] — from the repo root:
# the experiment Tier 2/3 RS decoder (experiments/EXP-rs-lazy-vec/src/reed_solomon_<track>.c,
# CFG flags, default RS_LAZY=7) against SHIP (default the pre-promotion snapshot
# experiments/dropped/snapshots/reed_solomon_pre_lazy_vec), stage by stage and the
# full decode, see eqcheck.c. rvv/zvbc need a riscv64 host with RVV (+ Zvbc): the K3.
#   Env: CFG, EQ_N (default 2000), OUT, SHIP, WERROR=1 (-Wall -Wextra -Werror, experiment TU),
#        PROM=1 (check src/decode/reed_solomon_scalar.c, the promoted decoder, in place of the
#        experiment file, built with each track's march)
set -euo pipefail
TRACKS=${1:-"rvv zvbc"}; LEVELS=${2:-"128 192 256"}
E=experiments/EXP-rs-lazy-vec
SHIP=${SHIP:-experiments/dropped/snapshots/reed_solomon_pre_lazy_vec}
OUT=${OUT:-${TMPDIR:-/tmp}/exp-rs-lazy-vec-eq}
mkdir -p "$OUT"
[[ $(uname -m) == riscv64 ]] || { echo "needs a riscv64 host (RVV)"; exit 2; }
W=(); [[ ${WERROR:-0} == 1 ]] && W=(-Wall -Wextra -Werror)
rc=0
for t in $TRACKS; do
  case $t in
    rvv)  M=rv64gcv_zbc_zba ;;
    zvbc) M=rv64gcv_zbc_zba_zvbc_zvbb ;;
    *) echo "unknown track $t"; exit 2 ;;
  esac
  for L in $LEVELS; do
    case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
    F=(-O2 -march=$M -mabi=lp64d -fno-tree-vectorize -Wno-unused-function -DSECURITY_LEVEL=$L -DHQC_$L
       -DEQ_N=${EQ_N:-2000} -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P
       -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common)
    gcc "${F[@]}" -c $E/eq_tu.c -o "$OUT/ship_${t}_$L.o" "-DRS_FILE=\"$PWD/$SHIP/reed_solomon_$t.c\"" -DPFX=ship \
      -Dreed_solomon_decode=rsd_ship -Dreed_solomon_encode=rse_ship -Dcompute_generator_poly=cgp_ship
    NF=$PWD/$E/src/reed_solomon_$t.c; X=()
    [[ ${PROM:-0} == 1 ]] && { NF=$PWD/src/decode/reed_solomon_scalar.c; X=(-DEQ_SCALAR); }
    gcc "${F[@]}" "${W[@]}" "${X[@]}" ${CFG:-} -c $E/eq_tu.c -o "$OUT/new_${t}_$L.o" "-DRS_FILE=\"$NF\"" \
      -DPFX=new -Dreed_solomon_decode=rsd_new -Dreed_solomon_encode=rse_new -Dcompute_generator_poly=cgp_new
    gcc "${F[@]}" $E/eqcheck.c "$OUT/ship_${t}_$L.o" "$OUT/new_${t}_$L.o" src/common/gf.c \
      vendor/hqc-ref/src/common/crypto_memset.c -o "$OUT/eq_${t}_$L"
    echo -n "$t: "; "$OUT/eq_${t}_$L" || rc=1
  done
done
exit $rc
