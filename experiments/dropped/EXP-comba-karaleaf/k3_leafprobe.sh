#!/usr/bin/env bash
# k3_leafprobe.sh [OUT] — on cloudv, from the repo-copy root: build leafprobe (sched1 on / off), run on core 7.
set -euo pipefail
cd "$(dirname "$0")/../../.."
E=experiments/dropped/EXP-comba-karaleaf; O=${1:-data-karaleaf-probe}; mkdir -p $O build-karaleaf
if pgrep -af "k3_run|k3_campaign|k3_probe|k3_dudect|run_cfg|dudect|perf_attr|hw_build" | grep -v pgrep; then echo "host busy, abort"; exit 1; fi
for S in on off; do
  F=; [[ $S == off ]] && F=-fno-schedule-insns
  taskset -c 0-6 gcc -O3 -march=rv64gc_zbc -fno-tree-vectorize $F -DPROBE_TAG=\"sched_$S\" $E/leafprobe.c -o build-karaleaf/leafprobe_$S
done
for r in 1 2 3; do for S in on off; do taskset -c 7 ./build-karaleaf/leafprobe_$S > $O/leafprobe_${S}_r$r.csv; done; done
echo done
