#!/usr/bin/env bash
# k3_dudect.sh "TAG:LEVELS ..." [MODE] — on cloudv: dudect, scalar_zb with the tag's RM decoder.
#   TGT=kem (default): crypto_kem_dec (Makefile.hw SUITE=dudect TARGET=kem).
#   TGT=rm: reed_muller_decode alone, through the polymul harness and dudect_rm_shim.c
#           (fixed vs random received word).
#   FIXSK=1 (with TGT=kem): build the KEM harness with -DDUDECT_KEM_FIXED_SK=1 (class B keeps
#           the fixed sk and only re-encapsulates), logs dudect_kemfsk_*.
# Builds every binary first (CPUs 0-6), then runs them one at a time on core 7.
# Example: k3_dudect.sh "RMSP:128,192,256 SHIPPED:128,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-rm-swar; source $E/cfg.sh
# Pre-promotion RM/RS sources (src/decode/ holds RMSP + message-only RS since 2026-12-11).
SNAP=experiments/dropped/snapshots
TGT=${TGT:-kem}; FIXSK=${FIXSK:-0}; LBL=$TGT; [[ $TGT == kem && $FIXSK == 1 ]] && LBL=kemfsk
O=${OUT:-data-rm-dudect}; B=${BUILD_ROOT:-build-rm-dudect-$LBL}; MODE=${2:-dev}; mkdir -p "$O"
jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j
  RM=$E/reed_muller_swar.c; [[ $1 == SHIPPED ]] && RM=$SNAP/reed_muller_scalar_pre_swar/reed_muller_scalar.c
  if [[ $TGT == rm ]]; then
    a=(SUITE=dudect TARGET=polymul LEVEL=$2 POLYMUL=scalar_zb MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "DUDECT_POLYMUL_SOURCES=tests/ct/dudect/dudect_polymul.c $E/dudect_rm_shim.c $RM"
       "EXTRA_CFLAGS=-fno-tree-vectorize -Dvect_mul=rm_dudect_target ${CFG[$1]}")
  else
    X=""; [[ $FIXSK == 1 ]] && X=-DDUDECT_KEM_FIXED_SK=1
    a=(SUITE=dudect TARGET=kem LEVEL=$2 POLYMUL=scalar_zb DECODE=scalar_zb MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "KEM_DECODE_SOURCES=$RM $SNAP/reed_solomon_pre_msgonly/reed_solomon_scalar.c vendor/hqc-ref/src/common/fft.c"
       "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$1]} $X")
  fi
  taskset -c 0-6 make -B -s -f Makefile.hw "${a[@]}" >/dev/null
  echo "built $1 L$2"
done
for j in "${jobs[@]}"; do
  set -- $j
  mkdir -p "$O/$1"
  bin=dudect_kem_hqc$2_scalar_zb; [[ $TGT == rm ]] && bin=dudect_polymul_hqc$2_scalar_zb
  taskset -c 7 "./$B/$1/$bin" --outdir "$O/$1" >"$O/dudect_${LBL}_$1_$2.txt" 2>&1 || true
  echo "$LBL $1 L$2: $(grep RESULT "$O/dudect_${LBL}_$1_$2.txt")"
done
