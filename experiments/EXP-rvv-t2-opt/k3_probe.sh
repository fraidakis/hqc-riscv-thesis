#!/usr/bin/env bash
# k3_probe.sh "TAGS" [OUT] — on cloudv, from the repo-copy root: build + run t2probe per TAG/level (core 7).
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-rvv-t2-opt; source $E/cfg.sh
O=${2:-data-t2opt-probe}; mkdir -p $O build-t2opt/probe
declare -A PM=([128]=1 [192]=3 [256]=5)
for T in $1; do for L in ${LEVELS:-128 192 256}; do
  P=${PM[$L]}
  gcc -O3 -march=rv64gcv_zbc_zbb_zba_zbs -fno-tree-vectorize -Wno-stringop-overflow -DSECURITY_LEVEL=$L -DHQC_$L \
      -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref \
      -Isrc/common -Iinclude ${CFG[$T]} -DPROBE_TAG=\"$T\" $E/t2probe.c -o build-t2opt/probe/${T}_$L
  taskset -c 7 ./build-t2opt/probe/${T}_$L > $O/${T}_L$L.csv
done; done
