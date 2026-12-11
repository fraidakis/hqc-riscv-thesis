#!/usr/bin/env bash
# k3_run_promo.sh ROUNDS ["TAGS"] ["KINDS"] [OUT] — on cloudv, from the repo-copy root.
# Times the build_spec_promo.sh tags (OLD, VPIPE) from build-t2promo/.
# Interleaved rounds, shuffled tag order, core 7 (exp_k3_time in scripts/experiments/lib_exp.sh).
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() { ls build-t2promo/$1/bench_hw_${2}_hqc${3}_* 2>/dev/null | head -1; }
exp_k3_time "${1:-5}" "${2:-OLD VPIPE}" "${3:-mul kem}" "${4:-data-t2promo}"
