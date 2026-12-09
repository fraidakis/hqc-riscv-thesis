#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, pinned to core 7
# (same protocol as the Tier 1 ablation, hw_mul_scalar-zb-ablation_latest.csv).
# T2* tags are vector_rvv builds, the rest scalar_zb; all live in build-opt/.
# The loop itself is exp_k3_time in scripts/experiments/lib_exp.sh.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() { local v=scalar_zb; [[ $1 == T2* ]] && v=vector_rvv; echo "build-opt/$1/bench_hw_${2}_hqc${3}_$v"; }
exp_k3_time "${1:-5}" "$2" "${3:-mul kem}" "${4:-data-opt}"
