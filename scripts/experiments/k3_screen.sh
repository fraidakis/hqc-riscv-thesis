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
#   3. busy check again, then ROUNDS interleaved shuffled rounds through the experiment's
#      own k3_run.sh (ROUNDS "TAGS" KIND OUT, LEVELS env), split across the timing cores
#      (CORES, default "3 7": each core times every tag, SHIPPED included, and the
#      ratios are taken within a core; see scripts/experiments/lib_exp.sh)
#   4. scripts/experiments/summarize_k3.py OUT --base ... --verdict NOISE
#
# Env:
#   ROUNDS      timing rounds in total (default 2 per timing core: 4 on "3 7", in the
#               wall time of 2 rounds on one core)
#   BASE        reference tags (default: every tag in TAGS whose name contains SHIPPED);
#               added to TAGS when missing, so the baseline is always interleaved
#   NOISE       verdict threshold in percent (default 1.0)
#   K3RUN       timing script (default: k3_run.sh next to SPEC)
#   OUT         data dir (default data-screen-<YYYYmmdd-HHMM>)
#   SKIP_BUILD=1  reuse the binaries already built
#   BUILD_ROOT  where most specs build (their SPEC_OUT_ROOT); the screen overwrites the
#               TAGS' KIND binaries there, so give a scratch one when testing
#   CORES       timing cores (default "3 7"; CORES=7 for the old single-core run)
#   FORCE=1     run even though the busy check finds a job
#
# Status: OUT/.status-k3_screen holds "running PID" during the run and "done RC" after any
# exit (abort included). Started under nohup, wait for it from the dev machine with
#   scripts/experiments/wait_remote.sh cloudv <abs OUT>/.status-k3_screen [--tail LOG]
# (set OUT yourself so you know the path; the log's first lines also print it).
#
# Stage 1 of the experiment gate (screen, confirm, promotion checks): the Spike KAT at one
# level (`CT=0 run_sim.sh TAG 128`, which also runs check_zvkt.py --scalar) comes first,
# locally. Stop after this screen and report; stage 2 (5 rounds + kem) only for a clear win.
set -uo pipefail
[[ $# -ge 3 && -f $1 ]] || { sed -n '2,36p' "$0"; exit 2; }
SPEC=$1; TAGS=$2; KIND=$3; LEVELS=${4:-"128 192 256"}
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
[[ $KIND =~ ^(mul|decode|keccak|kem)$ ]] || { echo "unknown KIND $KIND" >&2; exit 2; }
K3RUN=${K3RUN:-$(dirname "$SPEC")/k3_run.sh}
[[ -f $K3RUN ]] || { echo "no timing script $K3RUN (set K3RUN)" >&2; exit 2; }

if [[ -z ${BASE:-} ]]; then
  BASE=$(printf '%s\n' $TAGS | grep SHIPPED | paste -sd' ')
  [[ -n $BASE ]] || { echo "no SHIPPED tag in TAGS: set BASE" >&2; exit 2; }
fi
for b in $BASE; do [[ " $TAGS " == *" $b "* ]] || TAGS+=" $b"; done
OUT=${OUT:-data-screen-$(date +%Y%m%d-%H%M)}
NC=$(wc -w <<<"$(exp_cores)"); ROUNDS=${ROUNDS:-$((2 * NC))}

check_host() {
  local b; b=$(exp_busy)
  [[ -z $b ]] && return 0
  echo "host busy ($1):"; echo "$b"
  [[ ${FORCE:-0} == 1 ]] && { echo "FORCE=1: going on"; return 0; }
  exit 1
}

exp_status_file "$OUT/.status-k3_screen" || exit 1
echo "# k3_screen: $SPEC | tags [$TAGS] | base [$BASE] | $KIND | levels [$LEVELS] | $ROUNDS rounds on cores [$(exp_cores)] | $(TZ=Europe/Athens date '+%F %T') Athens | load $(cut -d' ' -f1 /proc/loadavg)"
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
LEVELS=$LEVELS bash "$K3RUN" "$ROUNDS" "$TAGS" "$KIND" "$OUT" || { echo "timing failed"; exit 1; }

bargs=(); for b in $BASE; do bargs+=(--base "$b"); done
python3 scripts/experiments/summarize_k3.py "$OUT" "${bargs[@]}" --verdict "${NOISE:-1.0}" | tee "$OUT/screen.md"
echo "# screen done $(TZ=Europe/Athens date '+%F %T') Athens -> $OUT/screen.md"
