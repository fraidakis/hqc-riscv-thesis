# build_spec.sh — EXP-sample-scalar builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-sample-scalar/build_spec.sh ["TAGS"] ["LEVELS"]
# Tags are <tier>_<cfg>: T1 = scalar_zb (DECODE=scalar_zb), T2 = vector_rvv (DECODE=rvv),
# T3 = vector_zvk (DECODE=zvbc). T1 runs the scalar loop either way; SCAL only changes its
# accumulator to size_t (codegen check for the promotion).
#   SHIPPED  plain Makefile.hw build (RVV support_contains_value in src/vector.c)
#   SCAL     experiments/EXP-sample-scalar/src/vector.c: the scalar duplicate check
#            (Tier 1's path) in rejection sampling; everything else as in src/vector.c
# The file swap is a command-line KEM_CHAIN override (Makefile.hw unchanged). It is passed
# with literal $(...) references, which make expands when it parses KEM_SOURCES, so the
# rest of the chain stays whatever Makefile.hw selects for the variant. Only the kem kind
# depends on the swap (sampling has no component bench).
E=experiments/EXP-sample-scalar
SPEC_OUT_ROOT=${BUILD_ROOT:-build-samplescal}
SPEC_TAGS="T1_SHIPPED T1_SCAL T2_SHIPPED T2_SCAL T3_SHIPPED T3_SCAL"
SPEC_KINDS="kem"
SPEC_N_ITER=100; SPEC_N_WARMUP=10

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  case $1 in
    T1_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb) ;;
    T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc) ;;
  esac
  [[ ${1#*_} == SHIPPED ]] && return
  # shellcheck disable=SC2016  # $(...) is for make, not the shell
  MK+=('KEM_CHAIN=$(CORE_SOURCES) $(SRC)/hqc.c $(VENDOR)/src/common/code.c $(VENDOR)/src/common/symmetric.c '"$E"'/src/vector.c $(SRC)/common/randombytes.c $(POLYMUL_SRC) $(KEM_KECCAK_SOURCES) $(KEM_DECODE_SOURCES)')
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
