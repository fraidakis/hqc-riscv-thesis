# build_spec.sh — EXP-sample-swar builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-sample-swar/build_spec.sh ["TAGS"] ["LEVELS"]
# Tags are <tier>_<cfg>: T1 = scalar_zb (DECODE=scalar_zb), T2 = vector_rvv (DECODE=rvv),
# T3 = vector_zvk (DECODE=zvbc).
# REF = scalar_ref (vendor baseline, -DHQC_REF_SUPPORT_WRITE; checks that it stays as it was).
#   SHIPPED  the code before the promotion: experiments/dropped/snapshots/vector_pre_sample_swar/
#            vector.c (= src/vector.c at 3de879d8), same KEM_CHAIN override
#   SWAR     experiments/EXP-sample-swar/src/vector.c (SAMPLE_SWAR=1): the duplicate checks
#            of both samplers on a packed 16-bit copy of the support, 4 entries per word
#   PROM     plain Makefile.hw build (src/vector.c = SWAR since 2026-12-13)
# The file swap is a command-line KEM_CHAIN override with literal $(...) references that
# make expands (as in EXP-sample-scalar). Only the kem kind depends on it.
# spec_post (SWAR tags): run_eqcheck.sh natively with the tier's -march, shipped vs
# experiment vector.c over stubbed XOF streams; "MISMATCH" aborts k3_screen.
E=experiments/EXP-sample-swar
SPEC_OUT_ROOT=${BUILD_ROOT:-build-sampleswar}
SPEC_TAGS="T1_SHIPPED T1_SWAR T1_PROM T2_SHIPPED T2_SWAR T2_PROM T3_SHIPPED T3_SWAR T3_PROM REF_SHIPPED REF_PROM"
SPEC_KINDS="kem"
SPEC_N_ITER=100; SPEC_N_WARMUP=10

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  case $1 in
    T1_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb) ;;
    T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc) ;;
    REF_*) MK=(POLYMUL=scalar_ref DECODE=ref) ;;
  esac
  local F
  case ${1#*_} in
    PROM) return ;;
    SHIPPED) F=experiments/dropped/snapshots/vector_pre_sample_swar/vector.c ;;
    SWAR) F=$E/src/vector.c ;;
  esac
  # shellcheck disable=SC2016  # $(...) is for make, not the shell
  MK+=('KEM_CHAIN=$(CORE_SOURCES) $(SRC)/hqc.c $(VENDOR)/src/common/code.c $(VENDOR)/src/common/symmetric.c '"$F"' $(SRC)/common/randombytes.c $(POLYMUL_SRC) $(KEM_KECCAK_SOURCES) $(KEM_DECODE_SOURCES)')
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O
  local T=$1 L=$2 O=$3 march
  [[ ${T#*_} == SWAR ]] || { echo "built $T L$L"; return; }
  case $T in
    T1_*) march=rv64gc_zbc ;;
    T2_*) march=rv64gcv_zbc_zba ;;
    T3_*) march=rv64gcv_zbc_zba_zvbc_zvbb ;;
  esac
  echo "built $T L$L eqcheck $(CC=gcc EXTRA="-O3 -march=$march" OUT="$O/eq" \
       bash $E/run_eqcheck.sh "${EQ_TRIALS:-200}" "$L" 2>&1 | tail -1)"
}
