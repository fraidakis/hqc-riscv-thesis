# build_spec.sh — EXP-support-scalar builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-support-scalar/build_spec.sh ["TAGS"] ["LEVELS"]
# Tier 1 only (T1 = scalar_zb, DECODE=ref, LTO on as Makefile.hw ships it):
#   SHIPPED  the support write before the promotion (experiments/dropped/snapshots/
#            vector_pre_support_prefix/vector.c = src/vector.c at 98a2f5a0), same overrides
#   PROM     the promoted build: plain Makefile.hw (src/vector.c = P20s since 2026-12-12)
#   B<K>     experiments/EXP-support-scalar/src/vector.c, SUPPORT_MODE=1: K words per pass,
#            equality test on the pass offset (immediates instead of constant registers)
#   P<K>     same file, SUPPORT_MODE=2: K words per pass, XOR prefix (sltiu + sll + xor);
#            P20 is the largest block GCC 15.2 keeps in registers in the entry loop
#   S        same file, SUPPORT_MODE=0 (the SHIPPED loop)
#   <cfg>n   + SUP_NOINLINE=1: the write is not inlined (under LTO GCC inlines it into
#            vect_sample_fixed_weight1/2 and keeps acc[] in memory for K >= 16)
#   <cfg>s   + SUP_NOSCHED=1: no pre-RA scheduling for the write (the K3 GCC's sched1 is what
#            spills acc[] at K >= 16, inlined or not)
# The file swap is a command-line KEM_CHAIN override (as in EXP-support-rvv) with literal
# $(...) references that make expands. EXTRA_CFLAGS replaces the variant's own value, so
# -fno-tree-vectorize is repeated.
# spec_post builds, from the tag's KEM gcc line with bench_kem.c swapped:
#   eq_hqc<L>             eqcheck.c (run natively here; "MISMATCH" aborts k3_screen)
#   support_probe_hqc<L>  EXP-t1t2-support/support_probe.c with -fno-lto added (kind "probe"
#                         in k3_run.sh): under LTO GCC specializes the probe's copy of the
#                         scalar write into a different loop (EXP-t1t2-support notes)
E=experiments/EXP-support-scalar
SPEC_OUT_ROOT=${BUILD_ROOT:-build-supportscalar}
SPEC_TAGS="T1_SHIPPED T1_PROM T1_B20 T1_P8 T1_P12 T1_P16 T1_P20 T1_P24 T1_Sn T1_P8n T1_P12n T1_P16n T1_P20n T1_P8s T1_P12s T1_P16s T1_P20s T1_P24s"
SPEC_KINDS="kem"
SPEC_N_ITER=100; SPEC_N_WARMUP=10

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  local defs c=${1#T1_} F=$E/src/vector.c
  MK=(POLYMUL=scalar_zb DECODE=ref)
  [[ $c == PROM ]] && return
  [[ $c == SHIPPED ]] && F=experiments/dropped/snapshots/vector_pre_support_prefix/vector.c
  if [[ $c == *n ]]; then c=${c%n}; defs="-DSUP_NOINLINE=1 "; fi
  if [[ $c == *s ]]; then c=${c%s}; defs="-DSUP_NOSCHED=1 "; fi
  case $c in
    S)  defs+="-DSUPPORT_MODE=0" ;;
    B*) defs+="-DSUPPORT_MODE=1 -DSUP_K=${c#B}" ;;
    P*) defs+="-DSUPPORT_MODE=2 -DSUP_K=${c#P}" ;;
  esac
  # shellcheck disable=SC2016  # $(...) is for make, not the shell
  MK+=('KEM_CHAIN=$(CORE_SOURCES) $(SRC)/hqc.c $(VENDOR)/src/common/code.c $(VENDOR)/src/common/symmetric.c '"$F"' $(SRC)/common/randombytes.c $(POLYMUL_SRC) $(KEM_KECCAK_SOURCES) $(KEM_DECODE_SOURCES)'
       "EXTRA_CFLAGS=-fno-tree-vectorize $defs")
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
  eval "${base/tests\/bench\/bench_kem.c/experiments/EXP-t1t2-support/support_probe.c} -fno-lto -o $O/support_probe_hqc$L -DSPLIT_TAG=\\\"$T\\\"" \
    || { echo "built $T L$L FAIL (probe build)"; return; }
  echo "built $T L$L $("$O/eq_hqc$L" 2>&1 | tail -1)"
}
