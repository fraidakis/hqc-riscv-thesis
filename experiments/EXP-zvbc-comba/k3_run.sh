#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, on the timing cores
# (exp_k3_time in scripts/experiments/lib_exp.sh). Binaries from build_spec.sh. Summary:
#   scripts/experiments/summarize_k3.py OUT --base T3_SHIPPED --base T2_SHIPPED --verdict 1
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {  # TAG KIND LEVEL
  local P=vector_zvk
  [[ $1 == T2_* ]] && P=vector_rvv
  echo "${BUILD_ROOT:-build-zvbccomba}/$1/bench_hw_${2}_hqc${3}_$P"
}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_k3_time "${1:-5}" "${2:-T3_SHIPPED T2_SHIPPED T3_FC}" "${3:-mul kem}" "${4:-data-zvbccomba}"
