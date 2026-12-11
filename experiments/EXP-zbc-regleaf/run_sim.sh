#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — KAT + Spike vect_mul instret for one cfg.sh TAG.
# Copies the tree to a scratch dir and replaces the scalar_zb polymul source
# with a stub that sets the TAG's macros and #includes gf2x_clmul_regleaf.c.
# The real tree is never modified. Local toolchain is clang (toolchain.env):
# KAT checks correctness; instret is clang codegen, not the K3 GCC build.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-zbc-regleaf
source "$REPO/scripts/experiments/lib_exp.sh"
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-zbc-regleaf}"
TREE=$(exp_sim_tree "$TAG")
if [[ $TAG == T2 || $TAG == T2S* ]]; then   # shipped Tier 2 (T2LRv) from src/, CFG macros on top
  VAR=vector_rvv DEC=rvv D=src/mult/karatsuba_rvv
  cp "$TREE/$D/gf2x_clmul.c" "$TREE/$D/gf2x_clmul_src.c"
  { exp_cfg_defines "$TAG"; echo '#include "gf2x_clmul_src.c"'; } >"$TREE/$D/gf2x_clmul.c"
else
  if [[ $TAG == T2* ]]; then   # Tier 2 through the wrapper (pre-T2LRv snapshot, see gf2x_rvv_regleaf.c)
    VAR=vector_rvv DEC=rvv D=src/mult/karatsuba_rvv SRCF=gf2x_rvv_regleaf.c
  else
    VAR=scalar_zb DEC=ref D=src/mult/karatsuba_zbc SRCF=gf2x_clmul_regleaf.c
  fi
  { exp_cfg_defines "$TAG"
    echo "#include \"../../../$E/$SRCF\""; } >"$TREE/$D/gf2x_clmul.c"
fi
exp_spike_run "$TREE" "$DEC" "$VAR" "$TAG" "$LEVELS"
