#!/usr/bin/env bash
# experiments/EXP-rm-rvv-batch/run_split.sh — on the K3, from the repo root:
# builds (CPUs 0-6) the eqcheck and the split-timing harness per level and
# track, runs the eqcheck, then times on core 7. Aborts if the host is busy.
set -euo pipefail
E=experiments/EXP-rm-rvv-batch
O=${OUT:-build-rmb}
busy=$(pgrep -af "k3_run|k3_campaign|k3_probe|k3_dudect|run_cfg|dudect|perf_attr|gem5|hw_build_fast" | grep -v -e pgrep -e run_split || true)
[[ -n $busy && -z ${FORCE:-} ]] && { echo "host busy:"; echo "$busy"; exit 1; }
mkdir -p $O
for L in 128 192 256; do
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  INC="-DSECURITY_LEVEL=$L -DHQC_$L -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common -Itests/bench"
  taskset -c 0-6 gcc -O3 -march=rv64gcv_zbc_zba -fno-tree-vectorize $INC $E/eqcheck.c -o $O/eq_$L &
  taskset -c 0-6 gcc -O3 -static -march=rv64gcv_zbc_zba -fno-tree-vectorize $INC $E/time_split.c \
    src/decode/reed_solomon_rvv.c src/common/gf.c vendor/hqc-ref/src/common/crypto_memset.c -o $O/split_rvv_$L &
  taskset -c 0-6 gcc -O3 -static -march=rv64gcv_zbc_zba_zvbc_zvbb -fno-tree-vectorize $INC $E/time_split.c \
    src/decode/reed_solomon_zvbc.c src/common/gf.c vendor/hqc-ref/src/common/crypto_memset.c -o $O/split_zvbc_$L &
done
wait
for L in 128 192 256; do echo "eq L$L: $(taskset -c 0-6 ./$O/eq_$L)"; done
echo "level,what,median_cycles,min_cycles,median_instret"
for rnd in 1 2 3; do
  for L in 128 192 256; do for t in rvv zvbc; do echo "# round $rnd track $t"; taskset -c 7 ./$O/split_${t}_$L; done; done
done
