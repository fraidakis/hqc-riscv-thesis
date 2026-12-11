# build_spec_promo.sh — promotion check of T2VPIPE + T2RED on the shipped vector_rvv
# (2026-12-11, not promoted; see notes.md "Promotion check"), for scripts/bench/hw_build_fast.sh.
#   OLD    src/mult/karatsuba_rvv as shipped (T2LRv, HQC_RVV_LEAF_SCHED=3)
#   VPIPE  promo/karatsuba_rvv: the shipped file with the software-pipelined RVV combine
#          and the RVV reduction (HQC_RVV_VPIPE=1), same tree (hybrid threshold 29)
E=experiments/EXP-rvv-t2-opt
SPEC_OUT_ROOT=${BUILD_ROOT:-build-t2promo}
SPEC_TAGS="OLD VPIPE"
SPEC_KINDS="mul kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

declare -A PROMO_SRC=(
  [OLD]=src/mult/karatsuba_rvv/gf2x_clmul.c
  [VPIPE]=$E/promo/karatsuba_rvv/gf2x_clmul.c
)
spec_tag_ok() { [[ -v PROMO_SRC[$1] ]]; }
spec_make()   { MK=(POLYMUL=vector_rvv DECODE=rvv POLYMUL_SRC=${PROMO_SRC[$1]}); }
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }

_eqf() {  # L -> eqcheck compile flags (as build_spec.sh)
  local P; case $1 in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  echo "-O2 -Wno-stringop-overflow -DSECURITY_LEVEL=$1 -DHQC_$1 -Ivendor/hqc-ref/src/common/hqc-$P" \
       "-Ivendor/hqc-ref/src/ref/hqc-$P -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common -Iinclude"
}
spec_pre() {  # shared scalar_zb reference object for eqcheck
  [[ -f $SPEC_OUT_ROOT/r_$1.o ]] || gcc $(_eqf $1) -march=rv64gc_zbc_zbb_zbs -Dvect_mul=vm_ref \
      -c src/mult/karatsuba_zbc/gf2x_clmul.c -o $SPEC_OUT_ROOT/r_$1.o
}
spec_post() {  # T L O: eqcheck vs shipped scalar_zb
  local T=$1 L=$2 O=$3
  gcc $(_eqf $L) -march=rv64gcv_zbc_zba -fno-tree-vectorize -Dvect_mul=vm_x \
      -c ${PROMO_SRC[$T]} -o $O/x_$L.o
  gcc $(_eqf $L) -march=rv64gcv_zbc_zbb_zba_zbs experiments/EXP-zbc-regleaf/eqcheck.c \
      $O/x_$L.o $SPEC_OUT_ROOT/r_$L.o -o $O/eq_$L
  echo "built $T L$L eq: $(./$O/eq_$L)"
}
