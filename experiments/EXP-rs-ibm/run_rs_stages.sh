#!/usr/bin/env bash
# experiments/EXP-rs-ibm/run_rs_stages.sh — on the K3 (cloudv), from the repo-copy root:
# builds time_rs_stages.c per level and track on CPUs 0-2,4-6 (off the timing cores 3, 7) (GCC, the Makefile.hw decode
# marches and flags), then times ROUNDS interleaved rounds on core 7, with the
# (level, track) order shuffled per round. Aborts if the host is busy (FORCE=1 overrides).
#   Env: ROUNDS (default 3), OUT (default build-rs-stages), LEVELS, TRACKS (scalar rvv zvbc),
#        VARS (space-separated NAME=DIR: decoder variants, each DIR holding reed_solomon_<track>.c;
#        default "ship=experiments/dropped/snapshots/reed_solomon_pre_ibm" (the decoder before the
#        promotion; src/decode holds RS_IBM=2 since then); all variants are interleaved in the same rounds, and the
#        track column reads <track>@<NAME>), CFG_<NAME> (extra flags for that variant),
#        EXTRA (extra compiler flags, e.g. -flto as in the scalar Makefile.hw KEM build;
#        -DPROBE_NOINV=1 times the decoder with gf_inverse a no-op, output check skipped)
# Output: $OUT/split.csv (round,level,track,stage,median_cycles,min_cycles,median_instret)
set -euo pipefail
E=experiments/EXP-rs-ibm
O=${OUT:-build-rs-stages}
ROUNDS=${ROUNDS:-3}
LEVELS=${LEVELS:-"128 192 256"}
TRACKS=${TRACKS:-"scalar rvv zvbc"}
VARS=${VARS:-"ship=experiments/dropped/snapshots/reed_solomon_pre_ibm"}
check_busy() {  # abort if anyone runs a timing / probe / dudect / perf / build job
  local busy
  busy=$(pgrep -af "k3_run|k3_campaign|k3_probe|k3_dudect|k3_screen|run_cfg|dudect|perf_attr|perf (stat|record)|gem5|hw_build_fast|run_split" \
         | grep -v -e pgrep -e run_rs_stages || true)
  [[ -n $busy && -z ${FORCE:-} ]] && { echo "host busy ($(TZ=Europe/Athens date +%T) Athens):"; echo "$busy"; exit 1; }
  return 0
}
check_busy
mkdir -p "$O"
for L in $LEVELS; do
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; esac
  INC="-DSECURITY_LEVEL=$L -DHQC_$L -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common -Itests/bench"
  for v in $VARS; do
  V=${v%%=*}; SRCDIR=${v#*=}; CV=CFG_$V
  for t in $TRACKS; do
    case $t in
      scalar) n=0; M="rv64gc_zbc"; X="" ;;
      rvv)    n=1; M="rv64gcv_zbc_zba"; X="-fno-tree-vectorize" ;;
      zvbc)   n=2; M="rv64gcv_zbc_zba_zvbc_zvbb"; X="-fno-tree-vectorize" ;;
    esac
    taskset -c 0-2,4-6 gcc -O3 -static -march=$M -mabi=lp64d $X ${EXTRA:-} $INC -Wno-unused-function \
      -DRS_TRACK=$n "-DRS_SRC=\"$PWD/$SRCDIR/reed_solomon_$t.c\"" "-DVAR_NAME=\"$V\"" ${!CV:-} \
      $E/time_rs_stages.c src/common/gf.c vendor/hqc-ref/src/common/crypto_memset.c \
      -o "$O/rs_${V}_${t}_$L" &
  done
  done
done
wait
echo "round,level,track,stage,median_cycles,min_cycles,median_instret" > "$O/split.csv"
for rnd in $(seq 1 "$ROUNDS"); do
  check_busy
  for job in $(for v in $VARS; do for L in $LEVELS; do for t in $TRACKS; do echo "${v%%=*}_${t}_$L"; done; done; done | shuf); do
    taskset -c 7 "./$O/rs_$job" | tee -a "$O/log.txt" | grep -v '^#' | sed "s/^/$rnd,/" >> "$O/split.csv"
    [[ ${EXTRA:-} == *PROBE_NOINV=1* ]] || grep -q "staged_ok=1 full_ok=1" <(tail -n 8 "$O/log.txt") || { echo "check failed: $job"; exit 1; }
  done
done
echo "done: $O/split.csv"
