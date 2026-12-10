#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, pinned to core 7
# (exp_k3_time in scripts/experiments/lib_exp.sh). Binaries from build_spec.sh.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() { echo "${BUILD_ROOT:-build-rm}/$1/bench_hw_${2}_hqc${3}_scalar_zb"; }
exp_k3_time "${1:-5}" "${2:-SHIPPED RM00 RMP RMS RMSP}" "${3:-decode kem}" "${4:-data-rm}"
