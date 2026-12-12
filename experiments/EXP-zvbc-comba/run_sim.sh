#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — Spike checks of one T3 tag (T3_R, T3_CR, T3_FC as in
# build_spec.sh; T3_SHIPPED = src/ as is) on a scratch copy of the tree (the real tree is
# never modified): src/mult/karatsuba_zvbc/gf2x_vclmul.c becomes a stub that sets T3_MODE
# and #includes experiments/EXP-zvbc-comba/gf2x_t3.c. Per level: KAT, check_zvkt.py
# --scalar on the KAT ELF, vect_mul + keypair/encaps/decaps instret (exp_spike_run), and
# with CT=1 (default) scripts/test/run_ct_trace.sh. The local toolchain is clang
# (toolchain.env): KAT checks correctness; instret is clang codegen (the sched1 and
# reassoc pragmas are GCC-only), not the K3 GCC build.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-zvbc-comba
source "$REPO/scripts/experiments/lib_exp.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-zvbc-comba}"
mkdir -p "$WORK"
case $TAG in
  T3_SHIPPED) M="" ;;
  T3_R) M=1 ;; T3_CR) M=2 ;; T3_FC) M=3 ;;
  *) echo "unknown TAG $TAG" >&2; exit 2 ;;
esac
TREE=$(exp_sim_tree "$TAG")
if [[ -n $M ]]; then
  { echo "#define T3_MODE $M"
    echo "#include \"../../../$E/gf2x_t3.c\""; } >"$TREE/src/mult/karatsuba_zvbc/gf2x_vclmul.c"
fi
rc=0
exp_spike_run "$TREE" zvbc vector_zvk "$TAG" "$LEVELS" 1 || rc=1
if [[ ${CT:-1} == 1 ]]; then
  (
    cd "$TREE"; source toolchain/toolchain.env >/dev/null
    for L in $LEVELS; do
      log="$WORK/ct_${TAG}_$L.log"
      scripts/test/run_ct_trace.sh --variant vector_zvk --level "$L" >"$log" 2>&1 \
        && echo "$TAG L$L: CT trace PASS" || { echo "$TAG L$L: CT trace FAIL ($log)"; exit 1; }
    done
  ) || rc=1
fi
exit $rc
