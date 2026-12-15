# build_spec.sh — EXP-lto builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-lto/build_spec.sh ["TAGS"] ["LEVELS"]
# Does LTO pay on the K3? Makefile.hw turns -flto on for scalar variants only (Tier 1) and
# off for vector ones. Same sources in every tag; only the LTO switch flips.
#   T1_SHIPPED  scalar_zb  (DECODE=scalar_zb), LTO=1 (Makefile.hw default)
#   T1_NOLTO    scalar_zb, LTO=0
#   T2_SHIPPED  vector_rvv (DECODE=rvv),  LTO=0 (default)    T2_LTO  LTO=1
#   T3_SHIPPED  vector_zvk (DECODE=zvbc), LTO=0 (default)    T3_LTO  LTO=1
# No eqcheck: no source changes (bench_kem checks the shared secrets itself).
SPEC_OUT_ROOT=${BUILD_ROOT:-build-lto}
SPEC_TAGS="T1_SHIPPED T1_NOLTO T2_SHIPPED T2_LTO T3_SHIPPED T3_LTO"
SPEC_KINDS="kem"
SPEC_N_ITER=100; SPEC_N_WARMUP=10

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  case $1 in
    T1_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb) ;;
    T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc) ;;
  esac
  case $1 in
    T1_NOLTO) MK+=(LTO=0) ;;
    T2_LTO|T3_LTO) MK+=(LTO=1) ;;
  esac
  return 0
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
