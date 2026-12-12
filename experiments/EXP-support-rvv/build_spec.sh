# build_spec.sh — EXP-support-rvv builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-support-rvv/build_spec.sh ["TAGS"] ["LEVELS"]
# Tags are <tier>_<cfg>: T2 = vector_rvv (DECODE=rvv), T3 = vector_zvk (DECODE=zvbc).
#   SHIPPED  the support write before the promotion (experiments/dropped/snapshots/
#            vector_pre_support_sc/vector.c), via the same overrides
#   PROM     the promoted build: plain Makefile.hw (src/vector.c = SC2 since 2026-12-12)
#   A2       experiments/EXP-support-rvv/src/vector.c, SUPPORT_MODE=2 (m8, two accumulators)
#   SC<L>    same file, SUPPORT_MODE=1 (shared lane compare) at LMUL <L>, SUP_G strips per
#            pass: SC8 = m8 x 2, SC4 = m4 x 6, SC2 = m2 x 12 (the most without a reload in
#            the entry loop under GCC 15.2; m2 x 14 reloads one group per entry)
# The file swap is a command-line KEM_CHAIN override (as in EXP-sample-scalar) with literal
# $(...) references that make expands, so the rest of the chain is what Makefile.hw selects.
# The mode defines go through EXTRA_CFLAGS, which replaces the variant's own value, so it is
# repeated here (T2 -fno-tree-vectorize; T3 also -DHQC_POLYMUL_ZVBC=1).
# spec_post builds, from the tag's KEM gcc line with bench_kem.c swapped:
#   eq_hqc<L>             eqcheck.c (run natively here; "MISMATCH" aborts k3_screen)
#   support_probe_hqc<L>  EXP-t1t2-support/support_probe.c (kind "probe" in k3_run.sh)
E=experiments/EXP-support-rvv
SPEC_OUT_ROOT=${BUILD_ROOT:-build-supportrvv}
SPEC_TAGS="T2_SHIPPED T2_A2 T2_SC8 T2_SC4 T2_SC2 T2_PROM T3_SHIPPED T3_A2 T3_SC8 T3_SC4 T3_SC2 T3_PROM"
SPEC_KINDS="kem"
SPEC_N_ITER=100; SPEC_N_WARMUP=10

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  local X defs F=$E/src/vector.c
  case $1 in
    T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv); X=-fno-tree-vectorize ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc); X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize" ;;
  esac
  case ${1#*_} in
    PROM) return ;;
    SHIPPED) F=experiments/dropped/snapshots/vector_pre_support_sc/vector.c ;;
    A2)  defs="-DSUPPORT_MODE=2" ;;
    SC8) defs="-DSUPPORT_MODE=1 -DSUP_LMUL=8 -DSUP_G=2" ;;
    SC4) defs="-DSUPPORT_MODE=1 -DSUP_LMUL=4 -DSUP_G=6" ;;
    SC2) defs="-DSUPPORT_MODE=1 -DSUP_LMUL=2 -DSUP_G=12" ;;
  esac
  # shellcheck disable=SC2016  # $(...) is for make, not the shell
  MK+=('KEM_CHAIN=$(CORE_SOURCES) $(SRC)/hqc.c $(VENDOR)/src/common/code.c $(VENDOR)/src/common/symmetric.c '"$F"' $(SRC)/common/randombytes.c $(POLYMUL_SRC) $(KEM_KECCAK_SOURCES) $(KEM_DECODE_SOURCES)'
       "EXTRA_CFLAGS=$X $defs")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O
  local T=$1 L=$2 O=$3 base
  spec_make "$T"
  base=$(make -B -n -s -f Makefile.hw SUITE=bench LEVEL="$L" N_ITER="$N_ITER" N_WARMUP="$N_WARMUP" \
           OUTDIR="$O" CC=gcc "${MK[@]}" kem | sed -e ':a' -e '/\\$/N; s/\\\n//; ta' | grep -E '^gcc ' | head -1)
  [[ -n $base ]] || { echo "built $T L$L FAIL (no gcc line)"; return; }
  base=$(sed -E "s# -o [^ ]+##" <<<"$base")
  eval "${base/tests\/bench\/bench_kem.c/$E/eqcheck.c} -o $O/eq_hqc$L" || { echo "built $T L$L FAIL (eqcheck build)"; return; }
  eval "${base/tests\/bench\/bench_kem.c/experiments/EXP-t1t2-support/support_probe.c} -o $O/support_probe_hqc$L -DSPLIT_TAG=\\\"$T\\\"" \
    || { echo "built $T L$L FAIL (probe build)"; return; }
  echo "built $T L$L $("$O/eq_hqc$L" 2>&1 | tail -1)"
}
