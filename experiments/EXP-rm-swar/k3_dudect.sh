#!/usr/bin/env bash
# k3_dudect.sh "TAG:LEVELS ..." [MODE] — on cloudv: dudect on crypto_kem_dec
# (Makefile.hw SUITE=dudect TARGET=kem), scalar_zb with the tag's RM decoder.
# Builds every binary first (CPUs 0-6), then runs them one at a time on core 7.
# Example: k3_dudect.sh "RMSP:128,192,256 SHIPPED:128,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-rm-swar; source $E/cfg.sh
O=${OUT:-data-rm-dudect}; B=${BUILD_ROOT:-build-rm-dudect}; MODE=${2:-dev}; mkdir -p "$O"
jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j
  a=(SUITE=dudect TARGET=kem LEVEL=$2 POLYMUL=scalar_zb DECODE=scalar_zb MODE=$MODE OUTDIR=$B/$1 CC=gcc)
  [[ $1 == SHIPPED ]] || a+=("KEM_DECODE_SOURCES=$E/reed_muller_swar.c src/decode/reed_solomon_scalar.c vendor/hqc-ref/src/common/fft.c"
                             "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$1]}")
  taskset -c 0-6 make -B -s -f Makefile.hw "${a[@]}" >/dev/null
  echo "built $1 L$2"
done
for j in "${jobs[@]}"; do
  set -- $j
  mkdir -p "$O/$1"
  taskset -c 7 "./$B/$1/dudect_kem_hqc$2_scalar_zb" --outdir "$O/$1" >"$O/dudect_kem_$1_$2.txt" 2>&1 || true
  echo "$1 L$2: $(grep RESULT "$O/dudect_kem_$1_$2.txt")"
done
