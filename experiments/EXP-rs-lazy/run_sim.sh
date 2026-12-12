#!/usr/bin/env bash
# run_sim.sh [RS_LAZY] [LEVELS] — Spike checks of the experiment RS decoder (default
# RS_LAZY=7) on scalar_zb, on a scratch copy of the tree (the real tree is never
# modified): src/decode/reed_solomon_scalar.c becomes a stub that sets RS_LAZY and
# #includes experiments/EXP-rs-lazy/src/reed_solomon_scalar.c. Per level: KAT,
# check_zvkt.py --scalar on the KAT ELF, KEM instret (exp_spike_run), decode-bench
# instret, and with CT=1 (default) scripts/test/run_ct_trace.sh. RS_LAZY=0 = src/ as is,
# which since the promotion is the promoted decoder (= RS_LAZY=7).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-rs-lazy
source "$REPO/scripts/experiments/lib_exp.sh"
LZ=${1:-7}; LEVELS=${2:-"128 192 256"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-rs-lazy}"
mkdir -p "$WORK"
NAME=LZ$LZ
TREE=$(exp_sim_tree "$NAME")
if [[ $LZ != 0 ]]; then
  { echo "#define RS_LAZY $LZ"
    echo "#include \"../../$E/src/reed_solomon_scalar.c\""; } >"$TREE/src/decode/reed_solomon_scalar.c"
fi
rc=0
exp_spike_run "$TREE" ref scalar_zb "$NAME scalar_zb" "$LEVELS" 1 || rc=1
(
  cd "$TREE"; source toolchain/toolchain.env >/dev/null
  for L in $LEVELS; do
    t=bench_decode_hqc$L
    cmake --build build/spike_dref --target "$t" >/dev/null
    sim/spike/run.sh --clean "build/spike_dref/$t.elf" 2>&1 |
      awk -F, -v p="$NAME scalar_zb L$L:" '/^decode,/{printf "%s decode instret %s\n", p, $6}'
  done
  if [[ ${CT:-1} == 1 ]]; then
    for L in $LEVELS; do
      log="$WORK/ct_${NAME}_$L.log"
      scripts/test/run_ct_trace.sh --variant scalar_zb --level "$L" >"$log" 2>&1 \
        && echo "$NAME scalar_zb L$L: CT trace PASS" || { echo "$NAME scalar_zb L$L: CT trace FAIL ($log)"; exit 1; }
    done
  fi
) || rc=1
exit $rc
