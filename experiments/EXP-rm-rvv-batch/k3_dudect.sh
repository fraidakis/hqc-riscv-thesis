#!/usr/bin/env bash
# k3_dudect.sh "TAG:LEVELS ..." [MODE] — on cloudv, from the repo-copy root: dudect for the
# batched RM decoder. Tags as in build_spec.sh (T2_SHIPPED T2_RMB T3_SHIPPED T3_RMB).
#   TGT=rm (default): reed_muller_decode alone, through the unchanged polymul harness and
#          dudect_rm_shim.c (fixed vs random received word). Logs dudect_rm_<TAG>_<L>.txt.
#   TGT=kemfsk: crypto_kem_dec with a fixed sk (-DDUDECT_KEM_FIXED_SK=1: class B re-encapsulates
#          to the fixed pk), the tag's decoder in the KEM. Logs dudect_kemfsk_<TAG>_<L>.txt.
# SHIPPED = the per-codeword RVV RM decoder (pre-promotion snapshot; src/ holds RMB since
# 2026-12-11). Aborts if another timing/dudect/build job runs on the host. Builds every binary
# first (CPUs 0-6), then runs them one at a time on core 7.
# Example: TGT=rm k3_dudect.sh "T2_SHIPPED:128 T2_RMB:128,192,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-rm-rvv-batch
SHIPPED_RM=${RM_SHIPPED_FILE:-experiments/dropped/snapshots/reed_muller_rvv_pre_batch/reed_muller_rvv.c}
TGT=${TGT:-rm}; MODE=${2:-dev}
[[ $TGT == rm || $TGT == kemfsk ]] || { echo "TGT must be rm or kemfsk" >&2; exit 2; }
O=${OUT:-data-rmb-dudect}; B=${BUILD_ROOT:-build-rmb-dudect-$TGT}; mkdir -p "$O"

busy=$(pgrep -af "k3_run|k3_campaign|k3_probe|k3_dudect|run_cfg|dudect_|perf_attr|hw_build_fast" |
       grep -v -e pgrep -e " $$ " | awk -v me=$$ '$1 != me' | grep -v "EXP-rm-rvv-batch/k3_dudect.sh" || true)
[[ -z $busy ]] || { echo "host busy, not starting:"; echo "$busy"; exit 3; }

tag_cfg() {  # TAG -> sets P D X RMSRC RSSRC DEFS
  case $1 in
    T2_*) P=vector_rvv D=rvv X=-fno-tree-vectorize RSSRC=src/decode/reed_solomon_rvv.c ;;
    T3_*) P=vector_zvk D=zvbc X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize" RSSRC=src/decode/reed_solomon_zvbc.c ;;
    *) echo "bad tag $1" >&2; exit 2 ;;
  esac
  case ${1#*_} in
    SHIPPED) RMSRC=$SHIPPED_RM DEFS="" ;;
    RMB)     RMSRC=$E/reed_muller_rvv_batch.c DEFS="-DRM_BATCH=1" ;;
    *) echo "bad cfg $1" >&2; exit 2 ;;
  esac
}

jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j; tag_cfg "$1"
  if [[ $TGT == rm ]]; then
    a=(SUITE=dudect TARGET=polymul LEVEL=$2 POLYMUL=$P MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "DUDECT_POLYMUL_SOURCES=tests/ct/dudect/dudect_polymul.c $E/dudect_rm_shim.c $RMSRC"
       "EXTRA_CFLAGS=$X -Dvect_mul=rm_dudect_target $DEFS")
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
  bin=$B/$1/dudect_$([[ $TGT == rm ]] && echo polymul || echo kem)_hqc$2_$P
  mkdir -p "$O/$1"
  f=$O/dudect_${TGT}_$1_$2.txt
  { echo "# $(TZ=Europe/Athens date '+%F %T %Z') core=7 load=$(cut -d' ' -f1 /proc/loadavg) bin=$bin"
    taskset -c 7 "./$bin" --outdir "$O/$1"; } >"$f" 2>&1 || true
  echo "$TGT $1 L$2: $(grep RESULT "$f" || echo 'no RESULT line')"
done
