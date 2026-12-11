#!/usr/bin/env bash
# k3_screen.sh SPEC "TAGS" KIND ["LEVELS"] — stage-1 performance screen on cloudv (K3).
#   Run from the repo-copy root (~/hqc-tier1-opt). SPEC is the experiment's build_spec.sh.
#   KIND is the component bench the change targets: mul | decode | keccak (kem works too,
#   but the screen is meant to time the component only). LEVELS default "128 192 256":
#   one round of a component bench at all three levels takes a minute or two, and wins
#   that depend on the operand size (tree shape, Toom, leaf thresholds) need all three.
#   Narrow it to one level only when the change cannot depend on the size.
#
# Steps, aborting at the first failure:
#   1. host busy check (any timing / dudect / perf / build / gem5 job of anyone)
#   2. build KIND only, for TAGS x LEVELS, with scripts/bench/hw_build_fast.sh
#      (VERIFY=none); the spec's spec_post eqcheck runs natively, any MISMATCH aborts
#   3. busy check again, then ROUNDS interleaved shuffled rounds on core 7 through the
#      experiment's own k3_run.sh (ROUNDS "TAGS" KIND OUT, LEVELS env)
#   4. scripts/experiments/summarize_k3.py OUT --base ... --verdict NOISE
#
# Env:
#   ROUNDS      timing rounds (default 2)
#   BASE        reference tags (default: every tag in TAGS whose name contains SHIPPED);
#               added to TAGS when missing, so the baseline is always interleaved
#   NOISE       verdict threshold in percent (default 1.0)
#   K3RUN       timing script (default: k3_run.sh next to SPEC)
#   OUT         data dir (default data-screen-<YYYYmmdd-HHMM>)
#   SKIP_BUILD=1  reuse the binaries already built
#   FORCE=1     run even though the busy check finds a job
#
# Stage 1 of the experiment gate (screen, confirm, promotion checks): the Spike KAT at one
# level (`CT=0 run_sim.sh TAG 128`, which also runs check_zvkt.py --scalar) comes first,
# locally. Stop after this screen and report; stage 2 (5 rounds + kem) only for a clear win.
set -uo pipefail
[[ $# -ge 3 && -f $1 ]] || { sed -n '2,31p' "$0"; exit 2; }
SPEC=$1; TAGS=$2; KIND=$3; LEVELS=${4:-"128 192 256"}
cd "$(dirname "$0")/../.."
[[ $KIND =~ ^(mul|decode|keccak|kem)$ ]] || { echo "unknown KIND $KIND" >&2; exit 2; }
K3RUN=${K3RUN:-$(dirname "$SPEC")/k3_run.sh}
[[ -f $K3RUN ]] || { echo "no timing script $K3RUN (set K3RUN)" >&2; exit 2; }
BUSY_RE=${BUSY_RE:-"k3_run|k3_campaign|k3_probe|k3_dudect|k3_screen|run_cfg|dudect|perf_attr|perf (stat|record)|gem5|hw_build_fast"}

if [[ -z ${BASE:-} ]]; then
  BASE=$(printf '%s\n' $TAGS | grep SHIPPED | paste -sd' ')
  [[ -n $BASE ]] || { echo "no SHIPPED tag in TAGS: set BASE" >&2; exit 2; }
fi
for b in $BASE; do [[ " $TAGS " == *" $b "* ]] || TAGS+=" $b"; done
OUT=${OUT:-data-screen-$(date +%Y%m%d-%H%M)}

busy_jobs() {  # other people's jobs matching BUSY_RE (my own process tree excluded)
  local q p mine
  for q in $(pgrep -f "$BUSY_RE"); do
    mine=0; p=$q
    while (( p > 1 )); do
      [[ $p == "$$" ]] && { mine=1; break; }
      p=$(awk '{print $4}' /proc/$p/stat 2>/dev/null) || break
    done
    p=$$  # ...and my ancestors (the ssh/bash -c that started me)
    while (( mine == 0 && p > 1 )); do
      [[ $p == "$q" ]] && mine=1
      p=$(awk '{print $4}' /proc/$p/stat 2>/dev/null) || break
    done
    (( mine )) || echo "  $q $(tr '\0' ' ' </proc/$q/cmdline 2>/dev/null | cut -c1-90)"
  done
}
check_host() {
  local b; b=$(busy_jobs)
  [[ -z $b ]] && return 0
  echo "host busy ($1):"; echo "$b"
  [[ ${FORCE:-0} == 1 ]] && { echo "FORCE=1: going on"; return 0; }
  exit 1
}

echo "# k3_screen: $SPEC | tags [$TAGS] | base [$BASE] | $KIND | levels [$LEVELS] | ${ROUNDS:-2} rounds | $(TZ=Europe/Athens date '+%F %T') Athens | load $(cut -d' ' -f1 /proc/loadavg)"
check_host "before build"

if [[ ${SKIP_BUILD:-0} != 1 ]]; then
  mkdir -p "$OUT"
  KINDS=$KIND VERIFY=none bash scripts/bench/hw_build_fast.sh "$SPEC" "$TAGS" "$LEVELS" 2>&1 |
    tee "$OUT/build.log" | grep -E '^(built|FAILED|  |# done)'
  rc=${PIPESTATUS[0]}
  (( rc == 0 )) || { echo "build failed (rc=$rc), see $OUT/build.log"; exit 1; }
  if grep -E '^built .*(MISMATCH|FAIL)' "$OUT/build.log"; then
    echo "eqcheck failed: not timing a wrong result"; exit 1
  fi
fi

check_host "before timing"
LEVELS=$LEVELS bash "$K3RUN" "${ROUNDS:-2}" "$TAGS" "$KIND" "$OUT" || { echo "timing failed"; exit 1; }

bargs=(); for b in $BASE; do bargs+=(--base "$b"); done
python3 scripts/experiments/summarize_k3.py "$OUT" "${bargs[@]}" --verdict "${NOISE:-1.0}" | tee "$OUT/screen.md"
echo "# screen done $(TZ=Europe/Athens date '+%F %T') Athens -> $OUT/screen.md"
