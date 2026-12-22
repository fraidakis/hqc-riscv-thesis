#!/usr/bin/env bash
# k3_final.sh OUT: full K3 run of the Reference (scalar_ref), on cloudv from the repo-copy root.
#   core 7: publish KEM HQC-256 (N=10000)
#   core 3: EXP-t3t2-attrib rounds (REF T1 T2 T3, 5 rounds, kem mul split; attribution),
#           then publish mul 128/192/256 and publish KEM 128/192
# The levels are split over the two timing cores (docs/hardware/K3_TIMING_CORES.md): one core would
# take 40 min. Binaries: build-t3t2/ (hw_build_fast.sh, T3_EXTRA=split) and build-publish/
# (Makefile.hw POLYMUL=scalar_ref MODE=publish EXTENDED=0, as run_bench.sh builds them).
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
OUT=${1:?OUT}; mkdir -p "$OUT/publish"
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
exp_status_file "$OUT/.status-k3_final" || exit 1
ts() { TZ=Europe/Athens date '+%F %T'; }
pub() {  # CORE KIND LEVEL
  local f=$OUT/publish/$2_$3.csv
  echo "# $(ts) Athens core=$1 load=$(cut -d' ' -f1 /proc/loadavg)" >"$f.head"
  taskset -c "$1" build-publish/bench_hw_${2}_hqc${3}_scalar_ref >"$f" 2>"$f.err" || echo "FAIL $2 $3"
  echo "$(ts) publish $2 $3 done (core $1)"
}
echo "start $(ts)"
pub 7 kem 256 & P7=$!
(
  for r in 1 2 3 4 5; do for L in 128 192 256; do for T in $(shuf -e REF T1 T2 T3); do
    CORE=3 bash experiments/EXP-t3t2-attrib/run_cfg.sh refofficial "$r" "$L" "$T" kem mul split
  done; done; echo "$(ts) round $r done"; done
  for L in 128 192 256; do pub 3 mul $L; done
  for L in 128 192; do pub 3 kem $L; done
) & P3=$!
rc=0; wait $P7 || rc=1; wait $P3 || rc=1
echo "end $(ts)"; exit $rc
