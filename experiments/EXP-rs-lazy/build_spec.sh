# build_spec.sh — EXP-rs-lazy builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-rs-lazy/build_spec.sh ["TAGS"] ["LEVELS"]
# Tier 1 only (scalar_zb, DECODE=scalar_zb):
#   T1_SHIPPED  the decoder before the promotion (experiments/dropped/snapshots/reed_solomon_pre_lazy/,
#               the EXP-rs-ibm state); since the promotion a plain Makefile.hw build is LZ7
#   T1_LZ<m>    experiments/EXP-rs-lazy/src/reed_solomon_scalar.c with RS_LAZY=<m>
#               (bit mask: 1 syndromes, 2 msg evals, 4 z poly; LZ7 = all three)
# The RS file is swapped in both the KEM chain and the decode bench through command-line
# overrides (Makefile.hw unchanged). The decode bench gets -flto, as the scalar KEM is
# built (Makefile.hw LTO=1 for scalar): without it gf_mul stays out of line and the
# bench overstates Tier 1's RS by 11-25% (EXP-rs-ibm). Every tag, SHIPPED included, so
# its decode numbers are not comparable to a plain `make SUITE=bench run_decode`.
E=experiments/EXP-rs-lazy
SPEC_OUT_ROOT=${BUILD_ROOT:-build-rslazy}
SPEC_TAGS="T1_SHIPPED T1_LZ1 T1_LZ2 T1_LZ4 T1_LZ7"
SPEC_KINDS="decode kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  local T=$1 C=${1#*_} RM=src/decode/reed_muller_scalar.c RS=experiments/dropped/snapshots/reed_solomon_pre_lazy/reed_solomon_scalar.c defs=""
  [[ $C == SHIPPED ]] || { RS=$E/src/reed_solomon_scalar.c; defs="-DRS_LAZY=${C#LZ}"; }
  MK=(POLYMUL=scalar_zb DECODE=scalar_zb
      "KEM_DECODE_SOURCES=$RM $RS"
      "DECODE_SOURCES=tests/bench/bench_decode.c vendor/hqc-ref/src/common/crypto_memset.c src/common/gf.c $RM $RS"
      "EXTRA_CFLAGS=-fno-tree-vectorize $defs"
      "DECODE_EXTRA_CFLAGS=-flto $defs")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: native eqcheck of the tag's RS decoder against the snapshot
  local T=$1 L=$2 O=$3 C=${1#*_}
  [[ $C == SHIPPED ]] && { echo "built $T L$L"; return; }
  echo "built $T L$L rs: $(OUT=$O/eq EQ_N=200 CFG=-DRS_LAZY=${C#LZ} $E/run_eqcheck.sh "$L" 2>&1 | tail -1)"
}
