# build_spec.sh — EXP-rs-msg-only builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-rs-msg-only/build_spec.sh ["TAGS"] ["LEVELS"]
# Tags are <tier>_<cfg>: T1 = scalar_zb (DECODE=scalar_zb), T2 = vector_rvv (DECODE=rvv),
# T3 = vector_zvk (DECODE=zvbc).
#   SHIPPED  src/ as-is
#   RMSP     T1: EXP-rm-swar RMSP (reed_muller_swar.c) only, built as EXP-rm-swar builds it
#   MO       T1: message-only RS, scalar evaluation (RS_MSGONLY=1)
#   MORMSP   T1: RMSP + MO
#   MOV      T2/T3: message-only RS, RVV evaluation (RS_MSGONLY=2)
# The decoder sources are swapped in both the KEM chain and the decode bench via
# command-line overrides (Makefile.hw unchanged). The cfg macros go to EXTRA_CFLAGS
# and DECODE_EXTRA_CFLAGS next to each variant's own flags (-fno-tree-vectorize,
# -DHQC_POLYMUL_ZVBC=1), which a command-line override would otherwise drop.
# MO/MOV are built with RS_KEEP_SHIPPED=0: the shipped RS decoder and its FFT are
# compiled out and the FFT source is not linked, the layout a promotion would ship.
# Since the promotion (2026-12-11) src/decode/ holds MORMSP (T1) / MOV (T2, T3), so
# every tag, SHIPPED included, takes the pre-promotion decoder sources from
# experiments/dropped/snapshots/ (SHIPPED = the decoder these sessions measured).
# Plain Makefile.hw (no overrides) now builds the promoted code.
E=experiments/EXP-rs-msg-only
RME=experiments/EXP-rm-swar
SS=experiments/dropped/snapshots/reed_solomon_pre_msgonly
SR=experiments/dropped/snapshots/reed_muller_scalar_pre_swar
RMSP_FLAGS=$(source $RME/cfg.sh; echo "${CFG[RMSP]}")
SPEC_OUT_ROOT=${BUILD_ROOT:-build-rsmo}
SPEC_TAGS="T1_SHIPPED T1_RMSP T1_MO T1_MORMSP T2_SHIPPED T2_MOV T3_SHIPPED T3_MOV"
SPEC_KINDS="decode kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_track() {  # TAG -> "TRACK RM_SHIPPED RS_SHIPPED FFT X DX MOFLAG"
  case $1 in
    T1_*) echo "0 $SR/reed_muller_scalar.c $SS/reed_solomon_scalar.c vendor/hqc-ref/src/common/fft.c" ;;
    T2_*) echo "1 src/decode/reed_muller_rvv.c $SS/reed_solomon_rvv.c vendor/hqc-ref/src/common/fft.c" ;;
    T3_*) echo "2 src/decode/reed_muller_rvv.c $SS/reed_solomon_zvbc.c $SS/fft_zvbc.c" ;;
  esac
}
spec_make() {
  local T=$1 C=${1#*_} TR RM RS FFT X DX="" defs RSRC
  read -r TR RM RS FFT < <(spec_track "$T")
  case $T in
    T1_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb); X=-fno-tree-vectorize ;;
    T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv); X=-fno-tree-vectorize; DX=-fno-tree-vectorize ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc); X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize"; DX=-fno-tree-vectorize ;;
  esac
  local MO="$E/reed_solomon_msgonly.c"
  case $C in
    SHIPPED) RSRC="$RS $FFT"; defs="" ;;
    RMSP)   RM=$RME/reed_muller_swar.c; RSRC="$RS $FFT"; defs=$RMSP_FLAGS ;;
    MO)     RSRC=$MO; defs="-DRS_TRACK=$TR -DRS_MSGONLY=1 -DRS_KEEP_SHIPPED=0" ;;
    MORMSP) RM=$RME/reed_muller_swar.c; RSRC=$MO
            defs="$RMSP_FLAGS -DRS_TRACK=$TR -DRS_MSGONLY=1 -DRS_KEEP_SHIPPED=0" ;;
    MOV)    RSRC=$MO; defs="-DRS_TRACK=$TR -DRS_MSGONLY=2 -DRS_KEEP_SHIPPED=0" ;;
  esac
  MK+=("KEM_DECODE_SOURCES=$RM $RSRC"
       "DECODE_SOURCES=tests/bench/bench_decode.c vendor/hqc-ref/src/common/crypto_memset.c src/common/gf.c $RM $RSRC"
       "EXTRA_CFLAGS=$X $defs"
       "DECODE_EXTRA_CFLAGS=$DX $defs")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: native eqchecks on the K3 (RS: run_eqcheck.sh at the track's march; RM: EXP-rm-swar's)
  local T=$1 L=$2 O=$3 C=${1#*_} TR P rep=""
  [[ $C == SHIPPED ]] && { echo "built $T L$L"; return; }
  TR=$(spec_track "$T" | cut -d' ' -f1)
  case $C in MO|MORMSP) rep+=" rs: $(TRACK=$TR OUT=$O/eq EQ_N=200 $E/run_eqcheck.sh MO "$L" 2>&1 | tail -1)" ;;
             MOV)       rep+=" rs: $(TRACK=$TR OUT=$O/eq EQ_N=200 $E/run_eqcheck.sh MOV "$L" 2>&1 | tail -1)" ;; esac
  if [[ $C == RMSP || $C == MORMSP ]]; then
    case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
    gcc -O3 -march=rv64gc_zbc -DSECURITY_LEVEL=$L -DHQC_$L \
      -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P \
      -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common \
      $RMSP_FLAGS $RME/eqcheck.c -o $O/eq_rm_$L
    rep+=" rm: $(./$O/eq_rm_$L | tail -1)"
  fi
  echo "built $T L$L$rep"
}
