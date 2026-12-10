#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT]: on cloudv, from the repo-copy root.
# Interleaved rounds, tag order shuffled per round and level, pinned to core 7
# (exp_k3_time in scripts/experiments/lib_exp.sh). Binaries in build-zkt/<TAG>/.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {
  local v d
  case $1 in
    T1*) v=scalar_zb;  d=scalar_zb ;;
    T2*) v=vector_rvv; d=rvv ;;
    T3*) v=vector_zvk; d=zvbc ;;
  esac
  case $2 in
    keccak) echo "build-zkt/$1/bench_hw_keccak_hqc${3}" ;;
    decode) echo "build-zkt/$1/bench_hw_decode_hqc${3}_$d" ;;
    *)      echo "build-zkt/$1/bench_hw_$2_hqc${3}_$v" ;;
  esac
}
exp_k3_time "${1:-5}" "${2:-T1B T1N T2B T2N T3B T3N}" "${3:-mul kem keccak decode}" "${4:-data-zkt}"
