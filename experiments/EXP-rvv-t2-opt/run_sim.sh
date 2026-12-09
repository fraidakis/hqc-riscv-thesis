#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — Spike KAT + vect_mul instret for one cfg.sh TAG (Tier 2 track).
# Copies the tree to a scratch dir and replaces src/mult/karatsuba_rvv/gf2x_clmul.c
# with a stub that sets the TAG's macros and #includes gf2x_rvv_t2opt.c.
# The real tree is never modified. Local toolchain is clang (toolchain.env).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-rvv-t2-opt
source "$REPO/scripts/experiments/lib_exp.sh"
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-rvv-t2-opt}"
TREE=$(exp_sim_tree "$TAG")
{ exp_cfg_defines "$TAG"
  echo "#include \"../../../$E/gf2x_rvv_t2opt.c\""; } >"$TREE/src/mult/karatsuba_rvv/gf2x_clmul.c"
exp_spike_run "$TREE" rvv vector_rvv "$TAG" "$LEVELS"
