#!/usr/bin/env bash
# run_sim.sh [TAG] [LEVELS] — Spike checks of the experiment vector.c (TAG S / B<K> / P<K>, +n / +s, as in
# build_spec.sh; default P20) on scalar_zb (override with VARIANTS="..."; scalar_ref also
# compiles this scalar branch), on a scratch copy of the tree (the real tree is never
# modified): src/vector.c becomes a stub that sets SUPPORT_MODE / SUP_K and #includes
# experiments/EXP-support-scalar/src/vector.c. Per variant and level: KAT, check_zvkt.py
# --scalar on the KAT ELF, polymul + keypair/encaps/decaps instret (exp_spike_run), and
# with CT=1 (default) scripts/test/run_ct_trace.sh. TAG PROM measures src/ as is (P20s since the
# promotion); TAG SHIPPED overlays the pre-promotion snapshot
# experiments/dropped/snapshots/vector_pre_support_prefix/vector.c.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-support-scalar
source "$REPO/scripts/experiments/lib_exp.sh"
TAG=${1:-P20}; LEVELS=${2:-"128 192 256"}
VARIANTS=${VARIANTS:-"scalar_zb"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-support-scalar}"
mkdir -p "$WORK"
TREE=$(exp_sim_tree "$TAG")
declare -A DEC=([scalar_zb]=ref [scalar_ref]=ref [vector_rvv]=rvv [vector_zvk]=zvbc)
c=$TAG; defs=""
[[ $c == *n ]] && { c=${c%n}; defs="SUP_NOINLINE=1 "; }
[[ $c == *s ]] && { c=${c%s}; defs="SUP_NOSCHED=1 "; }
src=$E/src/vector.c
case $c in
  PROM)    defs="" ;;
  SHIPPED) defs=""; src=experiments/dropped/snapshots/vector_pre_support_prefix/vector.c ;;
  S)       defs+="SUPPORT_MODE=0" ;;
  B[0-9]*) defs+="SUPPORT_MODE=1 SUP_K=${c#B}" ;;
  P[0-9]*) defs+="SUPPORT_MODE=2 SUP_K=${c#P}" ;;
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
