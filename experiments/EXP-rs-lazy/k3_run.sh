#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, on the timing cores
# (exp_k3_time in scripts/experiments/lib_exp.sh). Binaries from build_spec.sh.
# Summary: scripts/experiments/summarize_k3.py OUT --base T1_SHIPPED
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {  # TAG KIND LEVEL
  if [[ $2 == decode ]]; then echo "${BUILD_ROOT:-build-rslazy}/$1/bench_hw_decode_hqc${3}_scalar_zb"
  else echo "${BUILD_ROOT:-build-rslazy}/$1/bench_hw_${2}_hqc${3}_scalar_zb"; fi
}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_k3_time "${1:-5}" "${2:-T1_SHIPPED T1_LZ7}" "${3:-decode kem}" "${4:-data-rslazy}"
