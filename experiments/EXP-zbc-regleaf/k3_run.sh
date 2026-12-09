#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" "KINDS" [OUT] — on cloudv, from the repo-copy root.
# Interleaved rounds, TAG order shuffled per round and level, pinned to core 7
# (same protocol as the Tier 1 ablation, hw_mul_scalar-zb-ablation_latest.csv).
set -uo pipefail
cd "$(dirname "$0")/../.."
R=${1:-5}; TAGS=$2; KINDS=${3:-"mul kem"}; O=${4:-data-opt}; mkdir -p $O
for r in $(seq 1 $R); do
  for k in $KINDS; do
    for L in 128 192 256; do
      for T in $(echo $TAGS | tr ' ' '\n' | shuf); do
        V=scalar_zb; [[ $T == T2* ]] && V=vector_rvv
        f=$O/${T}_L${L}_r${r}_$k.csv
        { echo "# $(date '+%F %T') core=7 load=$(cut -d' ' -f1 /proc/loadavg)"
          taskset -c 7 ./build-opt/$T/bench_hw_${k}_hqc${L}_$V; } >"$f" 2>&1
      done
    done
  done
  echo "round $r done $(date '+%T')"
done
