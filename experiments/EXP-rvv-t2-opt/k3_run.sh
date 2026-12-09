#!/usr/bin/env bash
# k3_run.sh ROUNDS "TAGS" ["KINDS"] [OUT] — on cloudv, from the repo-copy root.
# Same protocol as EXP-zbc-regleaf: interleaved rounds, tag order shuffled per
# round and level, pinned to core 7. A TAG is looked up in build-t2opt/ first,
# then in build-opt/ (EXP-zbc-regleaf reference builds: T2, T2LRv_x, TC3LR16x, ...).
set -uo pipefail
cd "$(dirname "$0")/../.."
R=${1:-5}; TAGS=$2; KINDS=${3:-"mul kem"}; O=${4:-data-t2opt}; LEVELS=${LEVELS:-"128 192 256"}; mkdir -p $O
for r in $(seq 1 $R); do
  for k in $KINDS; do
    for L in $LEVELS; do
      for T in $(echo $TAGS | tr ' ' '\n' | shuf); do
        B=$(ls build-t2opt/$T/bench_hw_${k}_hqc${L}_* build-opt/$T/bench_hw_${k}_hqc${L}_* 2>/dev/null | head -1)
        [[ -n $B ]] || { echo "missing $T $k L$L" >&2; continue; }
        f=$O/${T}_L${L}_r${r}_$k.csv
        { echo "# $(date '+%F %T') core=7 load=$(cut -d' ' -f1 /proc/loadavg)"
          taskset -c 7 ./$B; } >"$f" 2>&1
      done
    done
  done
  echo "round $r done $(date '+%T')"
done
