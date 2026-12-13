#!/usr/bin/env bash
# run_sim.sh [TAG] [LEVELS] — Spike checks of the experiment vector.c (TAG SWAR, the only
# one) on scalar_zb, vector_rvv and vector_zvk (override with VARIANTS="..."), on a scratch copy of
# the tree (the real tree is never modified): src/vector.c becomes a stub that #includes
# experiments/EXP-sample-swar/src/vector.c. Per variant and level: KAT,
# check_zvkt.py --scalar on the KAT ELF, polymul + keypair/encaps/decaps instret
# (exp_spike_run), and with CT=1 (default) scripts/test/run_ct_trace.sh.
# TAG PROM measures src/ as is (no overlay); SHIPPED the pre-promotion snapshot
# (experiments/dropped/snapshots/vector_pre_sample_swar/vector.c).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-sample-swar
source "$REPO/scripts/experiments/lib_exp.sh"
TAG=${1:-SWAR}; LEVELS=${2:-"128 192 256"}
VARIANTS=${VARIANTS:-"scalar_zb vector_rvv vector_zvk"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-sample-swar}"
mkdir -p "$WORK"
TREE=$(exp_sim_tree "$TAG")
declare -A DEC=([scalar_ref]=ref [scalar_zb]=ref [vector_rvv]=rvv [vector_zvk]=zvbc)
case $TAG in
  PROM) ;;                                  # src/ as is (the promoted code)
  SHIPPED) cp "$REPO"/experiments/dropped/snapshots/vector_pre_sample_swar/vector.c "$TREE/src/vector.c" ;;
  *) echo "#include \"../$E/src/vector.c\"" >"$TREE/src/vector.c" ;;
esac
rc=0
for v in $VARIANTS; do
  exp_spike_run "$TREE" "${DEC[$v]}" "$v" "$TAG $v" "$LEVELS" 1 || rc=1
  if [[ ${CT:-1} == 1 ]]; then
    (
      cd "$TREE"; source toolchain/toolchain.env >/dev/null
      for L in $LEVELS; do
        log="$WORK/ct_${TAG}_${v}_$L.log"
        scripts/test/run_ct_trace.sh --variant "$v" --level "$L" >"$log" 2>&1 \
          && echo "$TAG $v L$L: CT trace PASS" || { echo "$TAG $v L$L: CT trace FAIL ($log)"; exit 1; }
      done
    ) || rc=1
  fi
done
exit $rc
