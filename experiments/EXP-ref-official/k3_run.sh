#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT]: on cloudv, from the repo-copy root.
# Interleaved, shuffled rounds on the timing cores (exp_k3_time). Binaries from build_spec.sh.
# Summary: scripts/experiments/summarize_k3.py OUT --base REF_SHIPPED
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {  # TAG KIND LEVEL
  local P=scalar_ref
  case $1 in T1_*) P=scalar_zb ;; T3_*) P=vector_zvk ;; esac
  echo "${BUILD_ROOT:-build-refofficial}/$1/bench_hw_${2}_hqc${3}_$P"
}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_k3_time "${1:-4}" "${2:-REF_SHIPPED REF_SRC REF_OFFICIAL T1_SHIPPED T3_SHIPPED}" "${3:-mul kem}" "${4:-data-refofficial}"
