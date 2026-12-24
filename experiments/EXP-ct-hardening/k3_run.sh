#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root. Interleaved,
# shuffled rounds on the timing cores (exp_k3_time). Binaries from build_spec.sh.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
source experiments/EXP-ct-hardening/cfg.sh
exp_bin() {  # TAG KIND LEVEL
  cfg_make "$1"
  local d=${BUILD_ROOT:-build-cthard}/$1
  if [[ $2 == decode ]]; then ls "$d"/bench_hw_decode_hqc"$3"_* 2>/dev/null | head -1
  else echo "$d/bench_hw_${2}_hqc${3}_$POLY"; fi
}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_k3_time "${1:?}" "${2:?}" "${3:-kem}" "${4:-data-cthard}"
