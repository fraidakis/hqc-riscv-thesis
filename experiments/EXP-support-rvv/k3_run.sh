#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Kinds: kem (bench_kem), probe (EXP-t1t2-support/support_probe.c: the support write alone,
# per call at omega and omega_r, and per KEM). Interleaved rounds, TAG order shuffled per
# round and level, on the timing cores (exp_k3_time in scripts/experiments/lib_exp.sh).
# Binaries from build_spec.sh. Summary:
#   scripts/experiments/summarize_k3.py OUT --base T2_SHIPPED [--base T3_SHIPPED] --verdict 1
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {  # TAG KIND LEVEL
  local P d=${BUILD_ROOT:-build-supportrvv}/$1
  case $1 in
    T2_*) P=vector_rvv ;;
    T3_*) P=vector_zvk ;;
  esac
  case $2 in
    probe) echo "$d/support_probe_hqc$3" ;;
    *)     echo "$d/bench_hw_${2}_hqc${3}_$P" ;;
  esac
}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_k3_time "${1:-5}" "${2:-T2_SHIPPED T2_SC4}" "${3:-kem}" "${4:-data-supportrvv}"
