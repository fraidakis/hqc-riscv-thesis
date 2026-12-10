#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, pinned to core 7
# (exp_k3_time in scripts/experiments/lib_exp.sh). Binaries from build_spec.sh.
# Tags: T1_/T2_ (Makefile.hw LTO defaults) and the LTO probes T1L0_/T2L1_.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {
  local v
  case $1 in T1*) v=scalar_zb ;; T2*) v=vector_rvv ;; T3*) v=vector_zvk ;; esac
  if [[ $2 == keccak ]]; then
    echo "${BUILD_ROOT:-build-keccak}/$1/bench_hw_keccak_hqc$3"
  else
    echo "${BUILD_ROOT:-build-keccak}/$1/bench_hw_${2}_hqc${3}_$v"
  fi
}
exp_k3_time "${1:-5}" "${2:-T1_SHIPPED T1_KW T1_KA T1_KU T1_KWA T1_KWU T2_SHIPPED T2_KW T2_KWA T2_KWU}" \
  "${3:-keccak kem}" "${4:-data-keccak}"
