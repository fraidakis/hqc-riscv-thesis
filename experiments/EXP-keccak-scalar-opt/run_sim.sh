#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — Spike KAT + instret for one cfg.sh TAG, on
# scalar_zb (Tier 1, ref decoder track) and vector_rvv (Tier 2, rvv track):
# KEM keypair/encaps/decaps and the Keccak decaps-pattern bench (bench_keccak).
# Copies the tree to a scratch dir. Unless TAG=SHIPPED, the copy's
# vendor/hqc-ref/lib/fips202/fips202.c becomes a stub that sets the TAG's
# macros and #includes fips202_opt.c, so every target (KAT, benches) uses it.
# The real tree is never modified.
# Env: VARIANTS (default "scalar_zb vector_rvv"); CT=1 also runs
# scripts/test/run_ct_trace.sh for each variant; EXP_KAT=0 skips the KATs.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-keccak-scalar-opt
source "$REPO/scripts/experiments/lib_exp.sh"
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
[[ -v CFG[$TAG] ]] || { echo "unknown tag $TAG" >&2; exit 2; }
WORK="${WORK:-${TMPDIR:-/tmp}/exp-keccak-scalar-opt}"
TREE=$(exp_sim_tree "$TAG")
if [[ $TAG != SHIPPED ]]; then
  { exp_cfg_defines "$TAG"
    echo "#include \"../../../../$E/fips202_opt.c\""; } >"$TREE/vendor/hqc-ref/lib/fips202/fips202.c"
fi
declare -A DEC=([scalar_zb]=ref [vector_rvv]=rvv [vector_zvk]=zvbc)
rc=0
for V in ${VARIANTS:-scalar_zb vector_rvv}; do
  exp_spike_run "$TREE" "${DEC[$V]}" "$V" "$TAG $V" "$LEVELS" 1 | sed 's/, vect_mul instret.*//' || rc=1
  (
    cd "$TREE"; source toolchain/toolchain.env >/dev/null
    for L in $LEVELS; do
      t=bench_keccak_hqc$L
      cmake --build "build/spike_d${DEC[$V]}" --target "$t" >/dev/null
      sim/spike/run.sh --clean "build/spike_d${DEC[$V]}/$t.elf" 2>&1 |
        awk -F, -v p="$TAG $V L$L:" '/^keccak,/{printf "%s keccak-bench instret %s\n", p, $6}'
    done
    if [[ ${CT:-0} == 1 ]]; then
      for L in $LEVELS; do
        scripts/test/run_ct_trace.sh --variant "$V" --level "$L" >"$WORK/ct_${TAG}_${V}_$L.log" 2>&1 \
          && echo "$TAG $V L$L: CT trace PASS" || { echo "$TAG $V L$L: CT trace FAIL ($WORK/ct_${TAG}_${V}_$L.log)"; exit 1; }
      done
    fi
  ) || rc=1
done
exit $rc
