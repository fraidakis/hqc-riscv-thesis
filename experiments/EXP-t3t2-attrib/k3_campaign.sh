#!/usr/bin/env bash
# k3_campaign.sh SESSION "LEVELS" "TAGS" [ROUNDS] [KINDS]   (on the K3, inside tmux)
#   1. builds every TAG x LEVEL (build_cfg.sh, make -B, explicit DECODE)
#   2. ROUNDS interleaved rounds: for r, for L, for TAG: run_cfg.sh (core 7)
#   3. perf stat (user-only generic + cache events) on each mul / kem binary
#   Everything lands in data/SESSION/; a log in data/SESSION/campaign.log.
set -uo pipefail
cd "$(dirname "$0")/../.."
D=experiments/EXP-t3t2-attrib
S=$1; LEVELS=$2; TAGS=$3; ROUNDS=${4:-3}; KINDS=${5:-kem mul decode keccak split node}
mkdir -p data/$S
LOG=data/$S/campaign.log
echo "# start $(date '+%F %T') levels=[$LEVELS] tags=[$TAGS] rounds=$ROUNDS kinds=[$KINDS] gcc=$(gcc -dumpfullversion)" | tee -a $LOG
if [[ ${SKIP_BUILD:-0} != 1 ]]; then
  for L in $LEVELS; do for T in $TAGS; do
    bash $D/build_cfg.sh $T $L ${BUILD_TARGETS:-} >>$LOG 2>&1 || echo "BUILD FAIL $T $L" | tee -a $LOG
  done; done
fi
for r in $(seq 1 $ROUNDS); do
  for L in $LEVELS; do for T in $TAGS; do
    echo "$(date '+%T') round $r L$L $T load=$(cut -d' ' -f1 /proc/loadavg)" >>$LOG
    bash $D/run_cfg.sh $S $r $L $T $KINDS
  done; done
done
if [[ ${SKIP_PERF:-0} != 1 ]]; then
  EV=cycles:u,instructions:u,branch-misses:u,L1-dcache-loads:u,L1-dcache-load-misses:u,L1-dcache-stores:u,L1-dcache-store-misses:u
  for L in $LEVELS; do for T in $TAGS; do
    for k in mul kem; do
      bin=$(ls build-t3t2/$T/L$L/bench_hw_${k}_hqc${L}_* | head -1)
      perf stat -x, -e $EV -o data/$S/${T}_L${L}_perfstat_$k.csv -- taskset -c 7 ./$bin >/dev/null 2>&1
    done
  done; done
fi
echo "# done $(date '+%F %T')" | tee -a $LOG
