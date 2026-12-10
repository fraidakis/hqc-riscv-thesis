#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, pinned to core 7
# (exp_k3_time in scripts/experiments/lib_exp.sh). Binaries from build_spec.sh.
# Screen with 1-2 rounds of mul; 5 rounds + kem only for the finalists.
set -uo pipefail
cd "$(dirname "$0")/../../.."
source scripts/experiments/lib_exp.sh
exp_bin() { echo "${BUILD_ROOT:-build-kway}/$1/bench_hw_${2}_hqc${3}_scalar_zb"; }
exp_k3_time "${1:-2}" "${2:-SHIPPED K3L K3M K5 K3LM}" "${3:-mul}" "${4:-data-kway}"
