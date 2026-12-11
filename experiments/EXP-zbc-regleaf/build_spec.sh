# build_spec.sh — EXP-zbc-regleaf builds for scripts/bench/hw_build_fast.sh.
# Same binaries, outputs and eqcheck as k3_build.sh (which stays as the serial reference).
E=experiments/EXP-zbc-regleaf
source $E/cfg.sh
SPEC_OUT_ROOT=${BUILD_ROOT:-build-opt}
SPEC_TAGS="${!CFG[*]}"
SPEC_KINDS="mul kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ -v CFG[$1] ]]; }
spec_make() {
  case $1 in
    SHIPPED) MK=(POLYMUL=scalar_zb DECODE=ref) ;;
    T2)      MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    AC)      MK=(POLYMUL=scalar_zb DECODE=ref POLYMUL_SRC=src/mult/karatsuba_zbc/ablation/gf2x_clmul_ablation.c
                 "EXTRA_CFLAGS=-fno-tree-vectorize -DABLATION_WORDLEVEL=1 -DABLATION_NOINIT=0 -DABLATION_AP2=1") ;;
    ACB)     MK=(POLYMUL=scalar_zb DECODE=ref POLYMUL_SRC=src/mult/karatsuba_zbc/ablation/gf2x_clmul_ablation.c
                 "EXTRA_CFLAGS=-fno-tree-vectorize -DABLATION_WORDLEVEL=1 -DABLATION_NOINIT=1 -DABLATION_AP2=1") ;;
    ACBL)    MK=(POLYMUL=scalar_zb DECODE=ref POLYMUL_SRC=src/mult/karatsuba_zbc/ablation/gf2x_clmul_ablation.c
                 "EXTRA_CFLAGS=-fno-tree-vectorize -DABLATION_WORDLEVEL=1 -DABLATION_NOINIT=1 -DABLATION_AP2=1 -DABLATION_REGLEAF=1") ;;
    T2S*)    MK=(POLYMUL=vector_rvv DECODE=rvv "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$1]}") ;;
    T2*)     MK=(POLYMUL=vector_rvv DECODE=rvv POLYMUL_SRC=$E/gf2x_rvv_regleaf.c
                 "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$1]}") ;;
    *)       MK=(POLYMUL=scalar_zb DECODE=ref POLYMUL_SRC=$E/gf2x_clmul_regleaf.c
                 "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$1]}") ;;
  esac
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: eqcheck vs shipped scalar_zb (not for the SHIPPED / T2 / AC / ACB / ACBL references)
  local T=$1 L=$2 O=$3 P
  if [[ $T == SHIPPED || $T == T2 || $T == AC || $T == ACB || $T == ACBL ]]; then echo "built $T L$L"; return; fi
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  local F="-O2 -march=rv64gc_zbc_zbb_zbs -Wno-stringop-overflow -DSECURITY_LEVEL=$L -DHQC_$L
    -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P
    -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common -Iinclude"
  if [[ $T == T2S* ]]; then
    gcc ${F/rv64gc_/rv64gcv_} -fno-tree-vectorize ${CFG[$T]} -Dvect_mul=vm_x -c src/mult/karatsuba_rvv/gf2x_clmul.c -o $O/x_$L.o
  elif [[ $T == T2* ]]; then
    gcc ${F/rv64gc_/rv64gcv_} -fno-tree-vectorize ${CFG[$T]} -Dvect_mul=vm_x -c $E/gf2x_rvv_regleaf.c -o $O/x_$L.o
  else
    gcc $F ${CFG[$T]} -Dvect_mul=vm_x -c $E/gf2x_clmul_regleaf.c -o $O/x_$L.o
  fi
  gcc $F -Dvect_mul=vm_ref -c src/mult/karatsuba_zbc/gf2x_clmul.c -o $O/r_$L.o
  gcc ${F/rv64gc_/rv64gcv_} $E/eqcheck.c $O/x_$L.o $O/r_$L.o -o $O/eq_$L
  echo "built $T L$L eq: $(./$O/eq_$L)"
}
