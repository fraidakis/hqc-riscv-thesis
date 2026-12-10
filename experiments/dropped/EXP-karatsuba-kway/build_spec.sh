# build_spec.sh — EXP-karatsuba-kway builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/dropped/EXP-karatsuba-kway/build_spec.sh ["TAGS"] ["LEVELS"]
# All tags are scalar_zb (scalar RM/RS decoder). Non-SHIPPED tags swap the
# polymul source for gf2x_kway.c (POLYMUL_SRC override, Makefile.hw unchanged)
# with the plan macro in EXTRA_CFLAGS next to the variant's -fno-tree-vectorize.
# K2 must come out as the same binary as SHIPPED (same tree, same leaves).
E=experiments/dropped/EXP-karatsuba-kway
source $E/cfg.sh
SPEC_OUT_ROOT=${BUILD_ROOT:-build-kway}
SPEC_TAGS="SHIPPED K2 K3L K3M K5 K3LM"
SPEC_KINDS="mul kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ -v CFG[$1] ]]; }
spec_make() {
  MK=(POLYMUL=scalar_zb DECODE=scalar_zb)
  [[ $1 == SHIPPED ]] && return
  MK+=("POLYMUL_SRC=$E/gf2x_kway.c" "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$1]}")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: eqcheck of the plan's vect_mul vs shipped scalar_zb (1000 inputs)
  local T=$1 L=$2 O=$3 P
  [[ $T == SHIPPED ]] && { echo "built $T L$L"; return; }
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  local F="-O2 -march=rv64gc_zbc_zbb_zbs -Wno-stringop-overflow -DSECURITY_LEVEL=$L -DHQC_$L
    -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P
    -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common -Iinclude"
  gcc $F ${CFG[$T]} -Dvect_mul=vm_x -c $E/gf2x_kway.c -o $O/x_$L.o
  gcc $F -Dvect_mul=vm_ref -c src/mult/karatsuba_zbc/gf2x_clmul.c -o $O/r_$L.o
  gcc $F $E/eqcheck.c $O/x_$L.o $O/r_$L.o -o $O/eq_$L
  echo "built $T L$L eq: $(./$O/eq_$L)"
}
