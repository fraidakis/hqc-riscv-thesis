#!/usr/bin/env bash
# run_sim.sh [RS_IBM] [LEVELS] — Spike checks of the experiment RS decoder (default RS_IBM=2)
# on scalar_zb, vector_rvv and vector_zvk (override with VARIANTS="..."), on a scratch copy
# of the tree (the real tree is never modified): src/decode/reed_solomon_<track>.c becomes a
# stub that sets RS_IBM and #includes experiments/EXP-rs-ibm/src/reed_solomon_<track>.c.
# Per variant and level: KAT, check_zvkt.py --scalar on the KAT ELF, polymul/KEM instret
# (exp_spike_run), decode-bench instret, and with CT=1 (default) scripts/test/run_ct_trace.sh.
# RS_IBM=0 measures src/ as is (no overlay): since the promotion that is the promoted
# decoder (= RS_IBM=2), and the pre-promotion one is in experiments/dropped/snapshots/
# reed_solomon_pre_ibm/.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-rs-ibm
source "$REPO/scripts/experiments/lib_exp.sh"
IBM=${1:-2}; LEVELS=${2:-"128 192 256"}
VARIANTS=${VARIANTS:-"scalar_zb vector_rvv vector_zvk"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-rs-ibm}"
mkdir -p "$WORK"
NAME=IBM$IBM
TREE=$(exp_sim_tree "$NAME")
declare -A DEC=([scalar_zb]=ref [vector_rvv]=rvv [vector_zvk]=zvbc)
declare -A FILE=([scalar_zb]=scalar [vector_rvv]=rvv [vector_zvk]=zvbc)
if [[ $IBM != 0 ]]; then
  for v in $VARIANTS; do
    f=${FILE[$v]}
    { echo "#define RS_IBM $IBM"
      echo "#include \"../../$E/src/reed_solomon_$f.c\""; } >"$TREE/src/decode/reed_solomon_$f.c"
  done
fi
rc=0
for v in $VARIANTS; do
  dec=${DEC[$v]}
  exp_spike_run "$TREE" "$dec" "$v" "$NAME $v" "$LEVELS" 1 || rc=1
  (
    cd "$TREE"; source toolchain/toolchain.env >/dev/null
    for L in $LEVELS; do
      t=bench_decode_hqc$L
      cmake --build "build/spike_d$dec" --target "$t" >/dev/null
      sim/spike/run.sh --clean "build/spike_d$dec/$t.elf" 2>&1 |
        awk -F, -v p="$NAME $v L$L:" '/^decode,/{printf "%s decode instret %s\n", p, $6}'
    done
    if [[ ${CT:-1} == 1 ]]; then
      for L in $LEVELS; do
        log="$WORK/ct_${NAME}_${v}_$L.log"
        scripts/test/run_ct_trace.sh --variant "$v" --level "$L" >"$log" 2>&1 \
          && echo "$NAME $v L$L: CT trace PASS" || { echo "$NAME $v L$L: CT trace FAIL ($log)"; exit 1; }
      done
    fi
  ) || rc=1
done
exit $rc
