#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — Spike KAT + vect_mul instret (+ KEM instret with KEM=1)
# for one cfg.sh TAG on scalar_zb. Copies the tree to a scratch dir; unless
# TAG=SHIPPED, the copy's src/mult/karatsuba_zbc/gf2x_clmul.c is kept as
# gf2x_clmul_orig.c and replaced by a stub that sets the TAG's macros and
# #includes gf2x_kway.c. The real tree is never modified.
# Spike instret ranks tree shapes poorly (EXP-zbc-regleaf: a smaller T was -9%
# instret but +32% K3 cycles), so this is a correctness and leaf-work check;
# the K3 timing (build_spec.sh, k3_run.sh) decides.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../../.." && pwd)"
E=experiments/dropped/EXP-karatsuba-kway
source "$REPO/scripts/experiments/lib_exp.sh"
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
[[ -v CFG[$TAG] ]] || { echo "unknown tag $TAG" >&2; exit 2; }
WORK="${WORK:-${TMPDIR:-/tmp}/exp-karatsuba-kway}"
TREE=$(exp_sim_tree "$TAG")
D=$TREE/src/mult/karatsuba_zbc
if [[ $TAG != SHIPPED ]]; then
  cp "$D/gf2x_clmul.c" "$D/gf2x_clmul_orig.c"
  { echo '#define KW_SHIPPED_SRC "../../../src/mult/karatsuba_zbc/gf2x_clmul_orig.c"'
    exp_cfg_defines "$TAG"
    echo "#include \"../../../$E/gf2x_kway.c\""; } >"$D/gf2x_clmul.c"
fi
exp_spike_run "$TREE" ref scalar_zb "$TAG" "$LEVELS" "${KEM:-0}"
