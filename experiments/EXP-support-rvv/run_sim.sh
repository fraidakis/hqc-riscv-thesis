#!/usr/bin/env bash
# run_sim.sh [TAG] [LEVELS] — Spike checks of the experiment vector.c (TAG A2, SC8, SC4,
# SC2 as in build_spec.sh; default SC4) on vector_rvv and vector_zvk (override with
# VARIANTS="..."), on a scratch copy of the tree (the real tree is never modified):
# src/vector.c becomes a stub that sets the tag's SUPPORT_MODE / SUP_LMUL / SUP_G and
# #includes experiments/EXP-support-rvv/src/vector.c. Per variant and level: KAT,
# check_zvkt.py --scalar on the KAT ELF, polymul + keypair/encaps/decaps instret
# (exp_spike_run), and with CT=1 (default) scripts/test/run_ct_trace.sh.
# TAG PROM measures src/ as is (no overlay; SC2 since the promotion); TAG SHIPPED overlays the
# pre-promotion snapshot experiments/dropped/snapshots/vector_pre_support_sc/vector.c.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-support-rvv
source "$REPO/scripts/experiments/lib_exp.sh"
TAG=${1:-SC4}; LEVELS=${2:-"128 192 256"}
VARIANTS=${VARIANTS:-"vector_rvv vector_zvk"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-support-rvv}"
mkdir -p "$WORK"
TREE=$(exp_sim_tree "$TAG")
declare -A DEC=([scalar_zb]=ref [vector_rvv]=rvv [vector_zvk]=zvbc)
src="$E/src/vector.c"
case $TAG in
  PROM) defs="" ;;
  SHIPPED) defs=""; src=experiments/dropped/snapshots/vector_pre_support_sc/vector.c ;;
  A2)  defs="SUPPORT_MODE=2" ;;
  SC8) defs="SUPPORT_MODE=1 SUP_LMUL=8 SUP_G=2" ;;
  SC4) defs="SUPPORT_MODE=1 SUP_LMUL=4 SUP_G=6" ;;
  SC2) defs="SUPPORT_MODE=1 SUP_LMUL=2 SUP_G=12" ;;
  *) echo "unknown TAG $TAG" >&2; exit 2 ;;
esac
if [[ $TAG != PROM ]]; then
  { for d in $defs; do echo "#define ${d%%=*} ${d#*=}"; done
    echo "#include \"../$src\""; } >"$TREE/src/vector.c"
fi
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
