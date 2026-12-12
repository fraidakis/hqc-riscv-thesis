# build_spec.sh — EXP-zvbc-comba builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-zvbc-comba/build_spec.sh ["TAGS"] ["LEVELS"]
#   scripts/experiments/k3_screen.sh experiments/EXP-zvbc-comba/build_spec.sh "TAGS" mul
# Tags:
#   T3_SHIPPED  vector_zvk (DECODE=zvbc) with the pre-promotion polymul
#               (experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/), the base of the T3_* tags
#   T2_SHIPPED  plain Makefile.hw vector_rvv (DECODE=rvv), reference only
#   T3_PROM     plain Makefile.hw vector_zvk: src/ since the promotion (= T3_FC)
#   T2_PROM     plain Makefile.hw vector_rvv after the promotion (shared RVV combine header)
#   T3_R        gf2x_t3.c T3_MODE=1: shipped vclmul leaf + T2 tree (refined combine)
#   T3_CR       gf2x_t3.c T3_MODE=2: mode C leaf + T2 tree
#   T3_FC       gf2x_t3.c T3_MODE=3: fused Zvbc/Comba bottom nodes + T2 tree
# EXTRA_CFLAGS replaces the variant's own value, so -DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize
# is repeated. spec_post builds eq_<L> (eqcheck.c: the tag's vect_mul vs shipped scalar_zb,
# 1000 trials) and runs it natively; "MISMATCH" aborts k3_screen.
E=experiments/EXP-zvbc-comba
SPEC_OUT_ROOT=${BUILD_ROOT:-build-zvbccomba}
SPEC_TAGS="T3_SHIPPED T2_SHIPPED T3_R T3_CR T3_FC T3_PROM T2_PROM"
SPEC_KINDS="mul kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

declare -A T3MODE=([T3_R]=1 [T3_CR]=2 [T3_FC]=3)
spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  case $1 in
    T3_SHIPPED) MK=(POLYMUL=vector_zvk DECODE=zvbc
                    POLYMUL_SRC=experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/gf2x_vclmul.c) ;;
    T3_PROM)    MK=(POLYMUL=vector_zvk DECODE=zvbc) ;;
    T2_SHIPPED|T2_PROM) MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    *)          MK=(POLYMUL=vector_zvk DECODE=zvbc POLYMUL_SRC=$E/gf2x_t3.c
                    "EXTRA_CFLAGS=-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize -DT3_MODE=${T3MODE[$1]}") ;;
  esac
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O
  local T=$1 L=$2 O=$3 P
  [[ -v T3MODE[$T] ]] || { echo "built $T L$L"; return; }
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  local F="-O3 -Wno-stringop-overflow -DSECURITY_LEVEL=$L -DHQC_$L
    -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P
    -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common -Iinclude"
  gcc $F -march=rv64gcv_zbc_zba_zvbc_zvbb -fno-tree-vectorize -DHQC_POLYMUL_ZVBC=1 -DT3_MODE=${T3MODE[$T]} \
      -Dvect_mul=vm_x -c $E/gf2x_t3.c -o $O/x_$L.o || { echo "built $T L$L FAIL (eq x)"; return; }
  gcc $F -march=rv64gc_zbc -Dvect_mul=vm_ref -c src/mult/karatsuba_zbc/gf2x_clmul.c -o $O/r_$L.o \
      || { echo "built $T L$L FAIL (eq ref)"; return; }
  gcc $F -march=rv64gcv_zbc_zba_zvbc_zvbb $E/eqcheck.c $O/x_$L.o $O/r_$L.o -o $O/eq_$L \
      || { echo "built $T L$L FAIL (eq link)"; return; }
  echo "built $T L$L eq: $(./$O/eq_$L)"
}
