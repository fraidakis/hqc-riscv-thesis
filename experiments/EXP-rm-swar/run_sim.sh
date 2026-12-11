#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — Spike KAT + instret (decode bench, KEM) for one cfg.sh TAG.
# Copies the tree to a scratch dir. Unless TAG=SHIPPED, the shipped
# src/decode/reed_muller_scalar.c is kept as reed_muller_scalar_orig.c and
# replaced by a stub that sets the TAG's macros and #includes
# reed_muller_swar.c. The real tree is never modified.
# CT=1 also runs scripts/test/run_ct_trace.sh (scalar_zb) on the scratch tree.
# Since the promotion (2026-12-11) src/decode/reed_muller_scalar.c is RMSP, and the
# overlay needs the pre-promotion file (with expand_and_sum/hadamard/find_peaks). Run
# non-SHIPPED tags from a worktree of the commit before the promotion with this
# experiment copied in (see EXP-rs-msg-only/run_sim.sh). SHIPPED runs on any tree.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-rm-swar
source "$REPO/scripts/experiments/lib_exp.sh"
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
[[ -v CFG[$TAG] ]] || { echo "unknown tag $TAG" >&2; exit 2; }
if [[ $TAG != SHIPPED ]] && ! grep -q "^int32_t find_peaks(" "$REPO/src/decode/reed_muller_scalar.c"; then
  echo "run_sim.sh $TAG: this tree has the promoted RM decoder; see the header for the pre-promotion worktree" >&2
  exit 2
fi
WORK="${WORK:-${TMPDIR:-/tmp}/exp-rm-swar}"
TREE=$(exp_sim_tree "$TAG")
D=$TREE/src/decode
if [[ $TAG != SHIPPED ]]; then
  cp "$D/reed_muller_scalar.c" "$D/reed_muller_scalar_orig.c"
  { echo '#define RM_SHIPPED_SRC "../../src/decode/reed_muller_scalar_orig.c"'
    exp_cfg_defines "$TAG"
    echo "#include \"../../$E/reed_muller_swar.c\""; } >"$D/reed_muller_scalar.c"
fi
rc=0
exp_spike_run "$TREE" ref scalar_zb "$TAG" "$LEVELS" 1 || rc=1
(
  cd "$TREE"; source toolchain/toolchain.env >/dev/null
  for L in $LEVELS; do
    t=bench_decode_hqc$L
    cmake --build build/spike_dref --target "$t" >/dev/null
    sim/spike/run.sh --clean "build/spike_dref/$t.elf" 2>&1 |
      awk -F, -v p="$TAG L$L:" '/^decode,/{printf "%s decode instret %s\n", p, $6}'
  done
  if [[ ${CT:-0} == 1 ]]; then
    for L in $LEVELS; do
      scripts/test/run_ct_trace.sh --variant scalar_zb --level "$L" >"$WORK/ct_${TAG}_$L.log" 2>&1 \
        && echo "$TAG L$L: CT trace PASS" || { echo "$TAG L$L: CT trace FAIL ($WORK/ct_${TAG}_$L.log)"; exit 1; }
    done
  fi
) || rc=1
exit $rc
