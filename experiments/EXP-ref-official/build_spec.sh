# build_spec.sh: EXP-ref-official builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-ref-official/build_spec.sh ["TAGS"] ["LEVELS"]
#   REF_SHIPPED   scalar_ref as shipped: our src/vector.c (-DHQC_REF_SUPPORT_WRITE), src/common/gf.c
#                 (clmul) and src/hqc.c, -march=rv64gc_zbc_zbb_zbs
#   REF_SRC       the three files from vendor/hqc-ref/src/ref instead, same march
#   REF_OFFICIAL  REF_SRC at -march=rv64gc
#   T1_SHIPPED / T3_SHIPPED  scalar_zb / vector_zvk, for the speedups in the same rounds
# randombytes.c and the bench harness stay ours in every tag.
SPEC_OUT_ROOT=${BUILD_ROOT:-build-refofficial}
SPEC_TAGS="REF_SHIPPED REF_SRC REF_OFFICIAL T1_SHIPPED T3_SHIPPED"
SPEC_KINDS="mul kem"
SPEC_N_ITER=100; SPEC_N_WARMUP=10

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  case $1 in
    T1_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb); return ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc); return ;;
    *) MK=(POLYMUL=scalar_ref DECODE=ref) ;;
  esac
  [[ $1 == REF_SHIPPED ]] && return
  # shellcheck disable=SC2016  # $(...) is for make, not the shell
  MK+=('KEM_CHAIN=$(VENDOR)/src/common/kem.c $(VENDOR)/src/common/crypto_memset.c $(VENDOR)/src/ref/parsing.c $(VENDOR)/src/ref/gf.c $(VENDOR)/src/ref/hqc.c $(VENDOR)/src/common/code.c $(VENDOR)/src/common/symmetric.c $(VENDOR)/src/ref/vector.c $(SRC)/common/randombytes.c $(POLYMUL_SRC) $(KEM_KECCAK_SOURCES) $(KEM_DECODE_SOURCES)')
  if [[ $1 == REF_OFFICIAL ]]; then MK+=(MARCH=rv64gc); fi
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
