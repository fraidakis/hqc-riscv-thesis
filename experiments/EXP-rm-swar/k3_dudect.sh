#!/usr/bin/env bash
# k3_dudect.sh "TAG:LEVELS ..." [MODE] — on cloudv: dudect, scalar_zb with the tag's RM decoder.
#   TGT=kem (default): crypto_kem_dec (Makefile.hw SUITE=dudect TARGET=kem).
#   TGT=rm: reed_muller_decode alone, through the polymul harness and dudect_rm_shim.c
#           (fixed vs random received word).
#   FIXSK=1 (with TGT=kem): build the KEM harness with -DDUDECT_KEM_FIXED_SK=1 (class B keeps
#           the fixed sk and only re-encapsulates), logs dudect_kemfsk_*.
# Aborts if another timing/dudect/build job runs on the host. Builds every binary first (off the
# timing cores), then runs them in parallel, one per timing core (CORES, default "3 7"; CORES=7
# runs them one at a time on core 7): exp_par_cores in scripts/experiments/lib_exp.sh.
# Example: k3_dudect.sh "RMSP:128,192,256 SHIPPED:128,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-rm-swar; source $E/cfg.sh
source scripts/experiments/lib_exp.sh
busy=$(exp_busy); [[ -z $busy ]] || { echo "host busy, not starting:"; echo "$busy"; exit 3; }
# Pre-promotion RM/RS sources (src/decode/ holds RMSP + message-only RS since 2026-12-11).
SNAP=experiments/dropped/snapshots
TGT=${TGT:-kem}; FIXSK=${FIXSK:-0}; LBL=$TGT; [[ $TGT == kem && $FIXSK == 1 ]] && LBL=kemfsk
O=${OUT:-data-rm-dudect}; B=${BUILD_ROOT:-build-rm-dudect-$LBL}; MODE=${2:-dev}; mkdir -p "$O"
jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j
  RM=$E/reed_muller_swar.c; [[ $1 == SHIPPED ]] && RM=$SNAP/reed_muller_scalar_pre_swar/reed_muller_scalar.c
  if [[ $TGT == rm ]]; then
    a=(SUITE=dudect TARGET=polymul LEVEL=$2 POLYMUL=scalar_zb MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "DUDECT_POLYMUL_SOURCES=tests/ct/dudect/dudect_polymul.c $E/dudect_rm_shim.c $RM"
       "EXTRA_CFLAGS=-fno-tree-vectorize -Dvect_mul=rm_dudect_target ${CFG[$1]}")
  else
    X=""; [[ $FIXSK == 1 ]] && X=-DDUDECT_KEM_FIXED_SK=1
    a=(SUITE=dudect TARGET=kem LEVEL=$2 POLYMUL=scalar_zb DECODE=scalar_zb MODE=$MODE OUTDIR=$B/$1 CC=gcc
       "KEM_DECODE_SOURCES=$RM $SNAP/reed_solomon_pre_msgonly/reed_solomon_scalar.c vendor/hqc-ref/src/common/fft.c"
       "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$1]} $X")
  fi
  taskset -c "$(exp_build_cpus)" make -B -s -f Makefile.hw "${a[@]}" >/dev/null
  echo "built $1 L$2"
done
run_one() {  # CORE "TAG L"
  local c=$1 T L bin f; read -r T L <<<"$2"
  mkdir -p "$O/$T"
  bin=dudect_kem_hqc${L}_scalar_zb; [[ $TGT == rm ]] && bin=dudect_polymul_hqc${L}_scalar_zb
  f=$O/dudect_${LBL}_${T}_$L.txt
  { echo "# $(TZ=Europe/Athens date '+%F %T %Z') core=$c load=$(cut -d' ' -f1 /proc/loadavg) bin=$B/$T/$bin"
    taskset -c "$c" "./$B/$T/$bin" --outdir "$O/$T"; } >"$f" 2>&1 || true
  echo "$LBL $T L$L (core $c): $(grep RESULT "$f")"
}
exp_par_cores run_one "${jobs[@]}"
