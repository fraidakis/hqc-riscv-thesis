#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" ["KINDS"] [OUT] — on cloudv, from the repo-copy root.
# Same protocol as EXP-zbc-regleaf: interleaved rounds, tag order shuffled per
# round and level, pinned to core 7. A TAG is looked up in build-t2opt/ first,
# then in build-opt/ (EXP-zbc-regleaf reference builds: T2, T2LRv_x, TC3LR16x, ...).
# LEVELS env narrows the levels. The loop is exp_k3_time in scripts/experiments/lib_exp.sh.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() { ls build-t2opt/$1/bench_hw_${2}_hqc${3}_* build-opt/$1/bench_hw_${2}_hqc${3}_* 2>/dev/null | head -1; }
exp_k3_time "${1:-5}" "$2" "${3:-mul kem}" "${4:-data-t2opt}"
