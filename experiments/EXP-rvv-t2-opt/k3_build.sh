#!/usr/bin/env bash
# k3_build.sh "TAGS" ["LEVELS"] — on cloudv, from the repo-copy root.
# Builds Makefile.hw mul+kem bench binaries per TAG/level into build-t2opt/<TAG>/
# (command-line overrides only) and runs eqcheck vs shipped scalar_zb.
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-rvv-t2-opt
source $E/cfg.sh
TAGS=${1:-"${!CFG[@]}"}; LEVELS=${2:-"128 192 256"}
INC="-Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common -Iinclude"
declare -A PM=([128]=1 [192]=3 [256]=5)
for T in $TAGS; do
  O=build-t2opt/$T; mkdir -p $O
  for L in $LEVELS; do
    make -B -s -f Makefile.hw SUITE=bench LEVEL=$L POLYMUL=vector_rvv DECODE=rvv \
         POLYMUL_SRC=$E/gf2x_rvv_t2opt.c "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$T]}" \
         N_ITER=${N_ITER:-1000} N_WARMUP=${N_WARMUP:-50} OUTDIR=$O CC=gcc ${KINDS:-mul kem} \
         >$O/build_$L.log 2>&1 || { tail -30 $O/build_$L.log; exit 1; }
    P=${PM[$L]}; LV="-Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P"
    F="-O2 -Wno-stringop-overflow -DSECURITY_LEVEL=$L -DHQC_$L $LV $INC"
    gcc $F -march=rv64gcv_zbc_zbb_zba_zbs -fno-tree-vectorize ${CFG[$T]} -Dvect_mul=vm_x \
        -c $E/gf2x_rvv_t2opt.c -o $O/x_$L.o
    [[ -f build-t2opt/r_$L.o ]] || gcc $F -march=rv64gc_zbc_zbb_zbs -Dvect_mul=vm_ref \
        -c src/mult/karatsuba_zbc/gf2x_clmul.c -o build-t2opt/r_$L.o
    gcc $F -march=rv64gcv_zbc_zbb_zba_zbs experiments/EXP-zbc-regleaf/eqcheck.c $O/x_$L.o build-t2opt/r_$L.o -o $O/eq_$L
    echo "built $T L$L eq: $(./$O/eq_$L)"
  done
done
