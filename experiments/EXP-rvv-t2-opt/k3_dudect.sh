#!/usr/bin/env bash
# k3_dudect.sh "TAGS" [LEVELS] [MODE] — on cloudv: dudect polymul (Makefile.hw SUITE=dudect) per TAG, core 7.
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-rvv-t2-opt; source $E/cfg.sh
O=${OUT:-data-t2opt-dudect}; mkdir -p $O
for T in $1; do for L in ${2:-128 256}; do
  make -B -s -f Makefile.hw SUITE=dudect TARGET=polymul LEVEL=$L POLYMUL=vector_rvv \
       POLYMUL_SRC=$E/gf2x_rvv_t2opt.c "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$T]}" \
       MODE=${3:-dev} OUTDIR=build-t2opt/$T CC=gcc >/dev/null 2>&1
  taskset -c 7 ./build-t2opt/$T/dudect_polymul_hqc${L}_vector_rvv > $O/dudect_${T}_$L.txt 2>&1 || true
  echo "$T L$L: $(grep RESULT $O/dudect_${T}_$L.txt)"
done; done
