#!/usr/bin/env bash
# k3_dudect.sh "TAG:LEVELS ..." [MODE] — on cloudv, from the repo-copy root: dudect for the
# RS change. Tags as in build_spec.sh (T1_SHIPPED T1_MO T1_MORMSP T2_SHIPPED T2_MOV T3_SHIPPED T3_MOV).
#   TGT=rs (default): reed_solomon_decode alone, through the unchanged polymul harness and
#          dudect_rs_shim.c (fixed vs random error pattern on a fixed codeword, ~delta/2
#          errors). Logs dudect_rs_<TAG>_<L>.txt.
#   TGT=kemfsk: crypto_kem_dec with a fixed sk (-DDUDECT_KEM_FIXED_SK=1: class B re-encapsulates
#          to the fixed pk), the tag's full decoder in the KEM. Logs dudect_kemfsk_<TAG>_<L>.txt.
# Aborts if another timing/dudect/build job runs on the host. Builds every binary first
# (CPUs 0-6), then runs them one at a time on core 7.
# Example: TGT=rs k3_dudect.sh "T1_SHIPPED:128,192,256 T1_MO:128,192,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-rs-msg-only; RME=experiments/EXP-rm-swar
# Pre-promotion decoder sources (src/decode/ holds MORMSP/MOV since 2026-12-11), so the
# tags keep their meaning: SHIPPED = the decoder before the promotion.
SS=experiments/dropped/snapshots/reed_solomon_pre_msgonly
SR=experiments/dropped/snapshots/reed_muller_scalar_pre_swar
RMSP_FLAGS=$(source $RME/cfg.sh; echo "${CFG[RMSP]}")
TGT=${TGT:-rs}; MODE=${2:-dev}
[[ $TGT == rs || $TGT == kemfsk ]] || { echo "TGT must be rs or kemfsk" >&2; exit 2; }
O=${OUT:-data-rsmo-dudect}; B=${BUILD_ROOT:-build-rsmo-dudect-$TGT}; mkdir -p "$O"

busy=$(pgrep -af "k3_run|k3_campaign|k3_probe|k3_dudect|run_cfg|dudect_|perf_attr|hw_build_fast" |
       grep -v -e pgrep -e " $$ " | awk -v me=$$ '$1 != me' | grep -v "EXP-rs-msg-only/k3_dudect.sh" || true)
[[ -z $busy ]] || { echo "host busy, not starting:"; echo "$busy"; exit 3; }

tag_cfg() {  # TAG -> sets P D X RMSRC RSSRC DEFS
  local C=${1#*_} TR MOV=1
  case $1 in
    T1_*) P=scalar_zb D=scalar_zb X=-fno-tree-vectorize TR=0
          RMSRC=$SR/reed_muller_scalar.c
          RSSRC="$SS/reed_solomon_scalar.c vendor/hqc-ref/src/common/fft.c" ;;
    T2_*) P=vector_rvv D=rvv X=-fno-tree-vectorize TR=1 MOV=2
          RMSRC=src/decode/reed_muller_rvv.c
          RSSRC="$SS/reed_solomon_rvv.c vendor/hqc-ref/src/common/fft.c" ;;
    T3_*) P=vector_zvk D=zvbc X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize" TR=2 MOV=2
          RMSRC=src/decode/reed_muller_rvv.c
          RSSRC="$SS/reed_solomon_zvbc.c $SS/fft_zvbc.c" ;;
    *) echo "bad tag $1" >&2; exit 2 ;;
  esac
  DEFS=""
  case $C in
    SHIPPED) ;;
    MO|MOV) RSSRC=$E/reed_solomon_msgonly.c
            DEFS="-DRS_TRACK=$TR -DRS_MSGONLY=$([[ $C == MO ]] && echo 1 || echo $MOV) -DRS_KEEP_SHIPPED=0" ;;
    MORMSP) RMSRC=$RME/reed_muller_swar.c; RSSRC=$E/reed_solomon_msgonly.c
            DEFS="$RMSP_FLAGS -DRS_TRACK=0 -DRS_MSGONLY=1 -DRS_KEEP_SHIPPED=0" ;;
    *) echo "bad cfg $C" >&2; exit 2 ;;
  esac
}

jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j; tag_cfg "$1"
  if [[ $TGT == rs ]]; then
    a=(SUITE=dudect TARGET=polymul LEVEL=$2 POLYMUL=$P MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "DUDECT_POLYMUL_SOURCES=tests/ct/dudect/dudect_polymul.c $E/dudect_rs_shim.c $RSSRC src/common/gf.c vendor/hqc-ref/src/common/crypto_memset.c"
       "EXTRA_CFLAGS=$X -Dvect_mul=rs_dudect_target $DEFS")
  else
    a=(SUITE=dudect TARGET=kem LEVEL=$2 POLYMUL=$P DECODE=$D MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "KEM_DECODE_SOURCES=$RMSRC $RSSRC"
       "EXTRA_CFLAGS=$X $DEFS -DDUDECT_KEM_FIXED_SK=1")
  fi
  mkdir -p "$B/$1"
  taskset -c 0-6 make -B -s -f Makefile.hw "${a[@]}" >/dev/null
  echo "built $TGT $1 L$2"
done
for j in "${jobs[@]}"; do
  set -- $j; tag_cfg "$1"
  bin=$B/$1/dudect_$([[ $TGT == rs ]] && echo polymul || echo kem)_hqc$2_$P
  mkdir -p "$O/$1"
  f=$O/dudect_${TGT}_$1_$2.txt
  { echo "# $(TZ=Europe/Athens date '+%F %T %Z') core=7 load=$(cut -d' ' -f1 /proc/loadavg) bin=$bin"
    taskset -c 7 "./$bin" --outdir "$O/$1"; } >"$f" 2>&1 || true
  echo "$TGT $1 L$2: $(grep RESULT "$f" || echo 'no RESULT line')"
done
