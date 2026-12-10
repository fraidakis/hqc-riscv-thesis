#!/usr/bin/env bash
# k3_dudect.sh "TIER_TAG:LEVELS ..." [MODE] — on cloudv, from the repo-copy root.
#   TIER_TAG = T1_<cfg> (scalar_zb flags) or T2_<cfg> (vector_rvv flags); <cfg> from cfg.sh.
#   TGT=keccak (default): SHAKE256 alone (dudect_keccak_shim.c through the polymul
#             harness, -Dvect_mul=keccak_dudect_target): fixed vs random secret input.
#   TGT=kemfsk: crypto_kem_dec with -DDUDECT_KEM_FIXED_SK=1 (fixed sk, fixed vs fresh
#             ciphertext). The stock KEM harness (fresh keys) is not used: it flags the
#             shipped code too, through the key-dependent rejection count of the sk
#             re-expansion (EXP-rm-swar notes), which Keccak does not affect.
# Builds every binary first (CPUs 0-6), then runs them one at a time on core 7.
# Example: TGT=keccak k3_dudect.sh "T1_SHIPPED:128,192,256 T1_KWS:128,192,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-keccak-scalar-opt; source $E/cfg.sh
# refuse to start next to another timing/dudect/build job (not counting this script itself)
anc=" "; p=$$; while [[ $p -gt 1 ]]; do anc+="$p "; p=$(ps -o ppid= -p "$p" | tr -d ' '); done
mypg=$(ps -o pgid= -p $$ | tr -d ' ')
busy=$(ps -eo pid=,pgid=,args= | awk -v pg="$mypg" -v anc="$anc" \
  '$2 != pg && index(anc, " " $1 " ") == 0 && !/awk/ &&
   /k3_run|k3_campaign|k3_probe|k3_dudect|run_cfg|dudect_|perf_attr|gem5|hw_build_fast/')
if [[ -n $busy && ${FORCE:-0} != 1 ]]; then echo "host busy, aborting:"; echo "$busy"; exit 1; fi
TGT=${TGT:-keccak}; MODE=${2:-dev}
O=${OUT:-data-keccak-dudect}; B=${BUILD_ROOT:-build-keccak-dudect-$TGT}; mkdir -p "$O"
jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j
  T=$1 C=${1#*_}
  case $T in T1_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb) ;; T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    *) echo "bad tag $T"; exit 1 ;; esac
  F=vendor/hqc-ref/lib/fips202/fips202.c; [[ $C != SHIPPED ]] && F=$E/fips202_opt.c
  if [[ $TGT == keccak ]]; then
    a=(SUITE=dudect TARGET=polymul LEVEL=$2 "${MK[@]}" MODE=$MODE OUTDIR=$B/$T CC=gcc
       "DUDECT_POLYMUL_SOURCES=tests/ct/dudect/dudect_polymul.c $E/dudect_keccak_shim.c $F"
       "EXTRA_CFLAGS=-fno-tree-vectorize -Dvect_mul=keccak_dudect_target ${CFG[$C]}")
  else
    a=(SUITE=dudect TARGET=kem LEVEL=$2 "${MK[@]}" MODE=$MODE OUTDIR=$B/$T CC=gcc
       "KEM_KECCAK_SOURCES=$F"
       "EXTRA_CFLAGS=-fno-tree-vectorize ${CFG[$C]} -DDUDECT_KEM_FIXED_SK=1")
  fi
  taskset -c 0-6 make -B -s -f Makefile.hw "${a[@]}" >/dev/null
  echo "built $TGT $T L$2"
done
for j in "${jobs[@]}"; do
  set -- $j
  T=$1; v=scalar_zb; [[ $T == T2_* ]] && v=vector_rvv
  bin=dudect_polymul_hqc$2_$v; [[ $TGT == kemfsk ]] && bin=dudect_kem_hqc$2_$v
  mkdir -p "$O/$T"
  taskset -c 7 "./$B/$T/$bin" --outdir "$O/$T" >"$O/dudect_${TGT}_${T}_$2.txt" 2>&1 || true
  echo "$TGT $T L$2: $(grep RESULT "$O/dudect_${TGT}_${T}_$2.txt")"
done
