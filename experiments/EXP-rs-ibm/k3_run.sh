#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, on the timing cores
# (exp_k3_time in scripts/experiments/lib_exp.sh). Binaries from build_spec.sh.
# Summary: scripts/experiments/summarize_k3.py OUT --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {  # TAG KIND LEVEL
  local P D
  case $1 in
    T1_*) P=scalar_zb D=scalar_zb ;;
    T2_*) P=vector_rvv D=rvv ;;
    T3_*) P=vector_zvk D=zvbc ;;
  esac
  if [[ $2 == decode ]]; then echo "${BUILD_ROOT:-build-rsibm}/$1/bench_hw_decode_hqc${3}_$D"
  else echo "${BUILD_ROOT:-build-rsibm}/$1/bench_hw_${2}_hqc${3}_$P"; fi
}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_k3_time "${1:-5}" "${2:-T1_SHIPPED T1_IBM2 T2_SHIPPED T2_IBM2 T3_SHIPPED T3_IBM1 T3_IBM2}" \
  "${3:-decode kem}" "${4:-data-rsibm}"
