#!/usr/bin/env bash
# run_cfg.sh SESSION ROUND LEVEL TAG [kinds...]   (on the K3, from the repo root)
#   Runs the binaries built by build_cfg.sh pinned to core 7 and writes
#   data/<SESSION>/<TAG>_L<LEVEL>_r<ROUND>_<kind>.csv
#   kinds default: "kem mul decode keccak split node"
set -uo pipefail
cd "$(dirname "$0")/../.."
S=$1; R=$2; L=$3; TAG=$4; shift 4
KINDS=${*:-kem mul decode keccak split node}
B=build-t3t2/$TAG/L$L
O=data/$S; mkdir -p "$O"
CORE=${CORE:-7}
for k in $KINDS; do
    case $k in
    kem)    bin=$(ls $B/bench_hw_kem_hqc${L}_* | head -1) ;;
    mul)    bin=$(ls $B/bench_hw_mul_hqc${L}_* | head -1) ;;
    decode) bin=$(ls $B/bench_hw_decode_hqc${L}_* | head -1) ;;
    keccak) bin=$B/bench_hw_keccak_hqc${L} ;;
    split)  bin=$B/kem_split_hqc${L} ;;
    node)   bin=$B/node_probe_hqc${L} ;;
    esac
    f=$O/${TAG}_L${L}_r${R}_$k.csv
    { echo "# $(date '+%F %T') host=$(hostname) core=$CORE bin=$bin load=$(cut -d' ' -f1 /proc/loadavg)"
      taskset -c $CORE ./$bin; } >"$f" 2>&1
done
