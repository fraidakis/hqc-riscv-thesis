# build_spec.sh — EXP-rm-rvv-batch builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-rm-rvv-batch/build_spec.sh ["TAGS"] ["LEVELS"]
# Tags are <tier>_<cfg>: T1 = scalar_zb (reference only), T2 = vector_rvv (DECODE=rvv),
# T3 = vector_zvk (DECODE=zvbc).
#   SHIPPED  T1: src/ as-is. T2/T3: the per-codeword RVV RM decoder (pre-promotion snapshot;
#            src/ holds RMB since 2026-12-11)
#   RMB      T2/T3: batched RVV RM decoder (reed_muller_rvv_batch.c, RM_BATCH=1); plain
#            Makefile.hw builds of the promoted tree give the same code
# The RM source is swapped in both the KEM chain and the decode bench via command-line
# overrides (Makefile.hw unchanged); the variant's own flags (-fno-tree-vectorize,
# -DHQC_POLYMUL_ZVBC=1) are repeated next to the cfg macros, as EXP-rs-msg-only does.
E=experiments/EXP-rm-rvv-batch
SPEC_OUT_ROOT=${BUILD_ROOT:-build-rmb}
SPEC_TAGS="T1_SHIPPED T2_SHIPPED T2_RMB T3_SHIPPED T3_RMB"
SPEC_KINDS="decode kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  local T=$1 C=${1#*_} RS X DX="" defs="" RM=experiments/dropped/snapshots/reed_muller_rvv_pre_batch/reed_muller_rvv.c
  case $T in
    T1_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb); return ;;
    T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv); RS=src/decode/reed_solomon_rvv.c
          X=-fno-tree-vectorize; DX=-fno-tree-vectorize ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc); RS=src/decode/reed_solomon_zvbc.c
          X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize"; DX=-fno-tree-vectorize ;;
  esac
  [[ $C == RMB ]] && { RM=$E/reed_muller_rvv_batch.c; defs="-DRM_BATCH=1"; }
  MK+=("KEM_DECODE_SOURCES=$RM $RS"
       "DECODE_SOURCES=tests/bench/bench_decode.c vendor/hqc-ref/src/common/crypto_memset.c src/common/gf.c $RM $RS"
       "EXTRA_CFLAGS=$X $defs"
       "DECODE_EXTRA_CFLAGS=$DX $defs")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: native eqcheck of the batched RM decoder vs the shipped one
  local T=$1 L=$2 O=$3 P
  [[ $T != *_RMB ]] && { echo "built $T L$L"; return; }
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  gcc -O3 -march=rv64gcv_zbc_zba -fno-tree-vectorize -DSECURITY_LEVEL=$L -DHQC_$L \
    -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P \
    -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common \
    $E/eqcheck.c -o $O/eq_rm_$L
  echo "built $T L$L rm: $(./$O/eq_rm_$L | tail -1)"
}
