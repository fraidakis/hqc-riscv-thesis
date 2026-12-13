#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, on the timing cores
# (exp_k3_time in scripts/experiments/lib_exp.sh). Binaries from build_spec.sh.
# Summary: scripts/experiments/summarize_k3.py OUT --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {  # TAG KIND LEVEL
  local P
  case $1 in
    T1_*) P=scalar_zb ;;
    T2_*) P=vector_rvv ;;
    T3_*) P=vector_zvk ;;
    REF_*) P=scalar_ref ;;
  esac
  echo "${BUILD_ROOT:-build-sampleswar}/$1/bench_hw_${2}_hqc${3}_$P"
}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_k3_time "${1:-5}" "${2:-T1_SHIPPED T1_SWAR T2_SHIPPED T2_SWAR T3_SHIPPED T3_SWAR}" "${3:-kem}" "${4:-data-sampleswar}"
