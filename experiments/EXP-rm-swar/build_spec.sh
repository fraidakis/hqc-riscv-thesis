# build_spec.sh — EXP-rm-swar builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-rm-swar/build_spec.sh ["TAGS"] ["LEVELS"]
# All tags are scalar_zb with the scalar RM/RS decoder (DECODE=scalar_zb: the same
# KEM sources as DECODE=ref, plus the decode micro-bench with Zbc gf_mul). Non-SHIPPED
# tags swap src/decode/reed_muller_scalar.c for reed_muller_swar.c in both source
# lists (command-line overrides, so Makefile.hw is unchanged); the cfg macros go
# to EXTRA_CFLAGS (KEM) and DECODE_EXTRA_CFLAGS (decode bench).
E=experiments/EXP-rm-swar
source $E/cfg.sh
# Since the promotion (2026-12-11) src/decode/ holds RMSP + message-only RS, so all tags,
# SHIPPED included, take the pre-promotion RM/RS sources from experiments/dropped/snapshots/.
SNAP=experiments/dropped/snapshots
SPEC_OUT_ROOT=${BUILD_ROOT:-build-rm}
SPEC_TAGS="SHIPPED RM00 RMP RMS RMSP"
SPEC_KINDS="decode kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ -v CFG[$1] ]]; }
spec_make() {
  MK=(POLYMUL=scalar_zb DECODE=scalar_zb)
  local V=vendor/hqc-ref RS="$SNAP/reed_solomon_pre_msgonly/reed_solomon_scalar.c vendor/hqc-ref/src/common/fft.c"
  local RM=$E/reed_muller_swar.c
  [[ $1 == SHIPPED ]] && RM=$SNAP/reed_muller_scalar_pre_swar/reed_muller_scalar.c
  MK+=("KEM_DECODE_SOURCES=$RM $RS"
       "DECODE_SOURCES=tests/bench/bench_decode.c $V/src/common/crypto_memset.c src/common/gf.c $RM $RS"
       "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$1]}"
       "DECODE_EXTRA_CFLAGS=${CFG[$1]}")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: native eqcheck of the tag's decoder vs the shipped one
  local T=$1 L=$2 O=$3 P
  [[ $T == SHIPPED ]] && { echo "built $T L$L"; return; }
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  gcc -O3 -march=rv64gc_zbc_zbb_zbs -DSECURITY_LEVEL=$L -DHQC_$L \
    -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P \
    -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common \
    ${CFG[$T]} $E/eqcheck.c -o $O/eq_$L
  echo "built $T L$L eq: $(./$O/eq_$L)"
}
