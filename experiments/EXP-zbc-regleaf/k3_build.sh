#!/usr/bin/env bash
# k3_build.sh "TAGS" "LEVELS" — on cloudv, from the repo-copy root.
# Builds Makefile.hw bench binaries (mul + kem) per TAG/level into
# build-opt/<TAG>/ via command-line overrides (no tracked file edits), and
# runs eqcheck (vs shipped scalar_zb) for every experiment TAG.
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-zbc-regleaf
source $E/cfg.sh
TAGS=${1:-"${!CFG[@]}"}; LEVELS=${2:-"128 192 256"}
INC="-Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common -Iinclude"
for T in $TAGS; do
  O=build-opt/$T; mkdir -p $O
  for L in $LEVELS; do
    case $T in
      SHIPPED) MK=(POLYMUL=scalar_zb DECODE=ref) ;;
      T2)      MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
      AC)      MK=(POLYMUL=scalar_zb DECODE=ref POLYMUL_SRC=src/mult/karatsuba_zbc/ablation/gf2x_clmul_ablation.c
                   "EXTRA_CFLAGS=-fno-tree-vectorize -DABLATION_WORDLEVEL=1 -DABLATION_NOINIT=0 -DABLATION_AP2=1") ;;
      ACB)     MK=(POLYMUL=scalar_zb DECODE=ref POLYMUL_SRC=src/mult/karatsuba_zbc/ablation/gf2x_clmul_ablation.c
                   "EXTRA_CFLAGS=-fno-tree-vectorize -DABLATION_WORDLEVEL=1 -DABLATION_NOINIT=1 -DABLATION_AP2=1") ;;
      ACBL)    MK=(POLYMUL=scalar_zb DECODE=ref POLYMUL_SRC=src/mult/karatsuba_zbc/ablation/gf2x_clmul_ablation.c
                   "EXTRA_CFLAGS=-fno-tree-vectorize -DABLATION_WORDLEVEL=1 -DABLATION_NOINIT=1 -DABLATION_AP2=1 -DABLATION_REGLEAF=1") ;;
      T2*)     MK=(POLYMUL=vector_rvv DECODE=rvv POLYMUL_SRC=$E/gf2x_rvv_regleaf.c
                   "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$T]}") ;;
      *)       MK=(POLYMUL=scalar_zb DECODE=ref POLYMUL_SRC=$E/gf2x_clmul_regleaf.c
                   "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$T]}") ;;
    esac
    make -B -s -f Makefile.hw SUITE=bench LEVEL=$L "${MK[@]}" N_ITER=${N_ITER:-1000} N_WARMUP=${N_WARMUP:-50} \
         OUTDIR=$O CC=gcc mul kem >$O/build_$L.log 2>&1 || { tail -20 $O/build_$L.log; exit 1; }
    eq=""
    if [[ $T != SHIPPED && $T != T2 && $T != AC && $T != ACB && $T != ACBL ]]; then
      declare -A PM=([128]=1 [192]=3 [256]=5); P=${PM[$L]}; LV="-Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P"
      F="-O2 -march=rv64gc_zbc_zbb_zbs -Wno-stringop-overflow -DSECURITY_LEVEL=$L -DHQC_$L $LV $INC"
      if [[ $T == T2* ]]; then
        gcc ${F/rv64gc_/rv64gcv_} -fno-tree-vectorize ${CFG[$T]} -Dvect_mul=vm_x -c $E/gf2x_rvv_regleaf.c -o $O/x_$L.o
      else
        gcc $F ${CFG[$T]} -Dvect_mul=vm_x -c $E/gf2x_clmul_regleaf.c -o $O/x_$L.o
      fi
      gcc $F -Dvect_mul=vm_ref -c src/mult/karatsuba_zbc/gf2x_clmul.c -o $O/r_$L.o
      gcc ${F/rv64gc_/rv64gcv_} $E/eqcheck.c $O/x_$L.o $O/r_$L.o -o $O/eq_$L
      eq="eq: $(./$O/eq_$L)"
    fi
    echo "built $T L$L $eq"
  done
done
