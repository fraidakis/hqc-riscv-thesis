#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Kinds: kem (bench_kem), probe (EXP-t1t2-support/support_probe.c, built without LTO: the
# support write alone, per call at omega and omega_r, and per KEM). Interleaved rounds, TAG
# order shuffled per round and level, on the timing cores (exp_k3_time in
# scripts/experiments/lib_exp.sh). Binaries from build_spec.sh. Summary:
#   scripts/experiments/summarize_k3.py OUT --base T1_SHIPPED --verdict 1
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {  # TAG KIND LEVEL
  local d=${BUILD_ROOT:-build-supportscalar}/$1
  case $2 in
    probe) echo "$d/support_probe_hqc$3" ;;
    *)     echo "$d/bench_hw_${2}_hqc${3}_scalar_zb" ;;
  esac
}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_k3_time "${1:-5}" "${2:-T1_SHIPPED T1_P20}" "${3:-kem}" "${4:-data-supportscalar}"
