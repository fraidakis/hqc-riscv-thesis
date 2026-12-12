#!/usr/bin/env bash
# k3_dudect.sh "TAG:LEVELS ..." [MODE] — on cloudv, from the repo-copy root: dudect for the
# RS change. Tags as in build_spec.sh (T1_SHIPPED T1_IBM2 T2_SHIPPED T2_IBM2 T3_SHIPPED T3_IBM2 ...).
#   TGT=rs (default): reed_solomon_decode alone, through the unchanged polymul harness and
#          EXP-rs-msg-only's dudect_rs_shim.c (fixed vs random error pattern on a fixed
#          codeword, ~delta/2 errors). Logs dudect_rs_<TAG>_<L>.txt.
#   TGT=kemfsk: crypto_kem_dec with a fixed sk (-DDUDECT_KEM_FIXED_SK=1: class B re-encapsulates
#          to the fixed pk), the tag's decoder in the KEM. Logs dudect_kemfsk_<TAG>_<L>.txt.
# Aborts if another timing/dudect/build job runs on the host. Builds every binary first
# (off the timing cores), then runs them on the timing cores (exp_par_cores, CORES).
# Example: TGT=rs k3_dudect.sh "T1_IBM2:128,192,256 T2_IBM2:128,192,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
E=experiments/EXP-rs-ibm
SHIM=experiments/EXP-rs-msg-only/dudect_rs_shim.c
TGT=${TGT:-rs}; MODE=${2:-dev}
[[ $TGT == rs || $TGT == kemfsk ]] || { echo "TGT must be rs or kemfsk" >&2; exit 2; }
O=${OUT:-data-rsibm-dudect}; B=${BUILD_ROOT:-build-rsibm-dudect-$TGT}; mkdir -p "$O"
busy=$(exp_busy); [[ -z $busy ]] || { echo "host busy, not starting:"; echo "$busy"; exit 3; }
BC=$(exp_build_cpus)

tag_cfg() {  # TAG -> sets P D X RMSRC RSSRC DEFS
  local C=${1#*_} F
  case $1 in
    T1_*) P=scalar_zb D=scalar_zb X=-fno-tree-vectorize F=scalar RMSRC=src/decode/reed_muller_scalar.c ;;
    T2_*) P=vector_rvv D=rvv X=-fno-tree-vectorize F=rvv RMSRC=src/decode/reed_muller_rvv.c ;;
    T3_*) P=vector_zvk D=zvbc X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize" F=zvbc RMSRC=src/decode/reed_muller_rvv.c ;;
    *) echo "bad tag $1" >&2; exit 2 ;;
  esac
  case $C in
    SHIPPED) RSSRC=experiments/dropped/snapshots/reed_solomon_pre_ibm/reed_solomon_$F.c; DEFS="" ;;   # pre-promotion
    IBM[0-9]) RSSRC=$E/src/reed_solomon_$F.c; DEFS="-DRS_IBM=${C#IBM}" ;;
    *) echo "bad cfg $C" >&2; exit 2 ;;
  esac
}

jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j; tag_cfg "$1"
  if [[ $TGT == rs ]]; then
    a=(SUITE=dudect TARGET=polymul LEVEL=$2 POLYMUL=$P MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "DUDECT_POLYMUL_SOURCES=tests/ct/dudect/dudect_polymul.c $SHIM $RSSRC src/common/gf.c vendor/hqc-ref/src/common/crypto_memset.c"
       "EXTRA_CFLAGS=$X -Dvect_mul=rs_dudect_target $DEFS")
  else
    a=(SUITE=dudect TARGET=kem LEVEL=$2 POLYMUL=$P DECODE=$D MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "KEM_DECODE_SOURCES=$RMSRC $RSSRC"
       "EXTRA_CFLAGS=$X $DEFS -DDUDECT_KEM_FIXED_SK=1")
  fi
  mkdir -p "$B/$1"
  taskset -c "$BC" make -B -s -f Makefile.hw "${a[@]}" >/dev/null
  echo "built $TGT $1 L$2"
done

run_one() {  # CORE "TAG L"
  local core=$1 T L bin f
  read -r T L <<<"$2"; tag_cfg "$T"
  bin=$B/$T/dudect_$([[ $TGT == rs ]] && echo polymul || echo kem)_hqc${L}_$P
  mkdir -p "$O/$T.$L"
  f=$O/dudect_${TGT}_${T}_$L.txt
  { echo "# $(TZ=Europe/Athens date '+%F %T %Z') core=$core load=$(cut -d' ' -f1 /proc/loadavg) bin=$bin"
    taskset -c "$core" "./$bin" --outdir "$O/$T.$L"; } >"$f" 2>&1 || true
  echo "$TGT $T L$L (core $core): $(grep RESULT "$f" || echo 'no RESULT line')"
}
exp_par_cores run_one "${jobs[@]}"
