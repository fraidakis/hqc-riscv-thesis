#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — KAT + Spike vect_mul instret for one cfg.sh TAG.
# Copies the tree to a scratch dir and replaces the scalar_zb polymul source
# with a stub that sets the TAG's macros and #includes gf2x_clmul_regleaf.c.
# The real tree is never modified. Local toolchain is clang (toolchain.env):
# KAT checks correctness; instret is clang codegen, not the K3 GCC build.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-zbc-regleaf
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-zbc-regleaf}"
TREE="$WORK/tree_$TAG"; mkdir -p "$TREE"
rsync -a --delete --exclude '/build*' --exclude '/docs' --exclude '/results' --exclude '.git' "$REPO/" "$TREE/"
if [[ $TAG == T2* ]]; then   # Tier 2 through the wrapper; shipped source kept as a renamed copy
  VAR=vector_rvv DEC=rvv D=src/mult/karatsuba_rvv
  cp "$TREE/$D/gf2x_clmul.c" "$TREE/$D/gf2x_clmul_orig.c"
  SRCF=gf2x_rvv_regleaf.c; PRE='#define TIER2_SRC "../../src/mult/karatsuba_rvv/gf2x_clmul_orig.c"'
else
  VAR=scalar_zb DEC=ref D=src/mult/karatsuba_zbc; SRCF=gf2x_clmul_regleaf.c; PRE=""
fi
DST="$TREE/$D/gf2x_clmul.c"
{ echo "$PRE"; for d in ${CFG[$TAG]}; do d=${d#-D}; echo "#define ${d%%=*} ${d#*=}"; done
  echo "#include \"../../../$E/$SRCF\""; } >"$DST"
cd "$TREE"; source toolchain/toolchain.env >/dev/null
B="$TREE/build/spike"
cmake -S . -B "$B" -DCMAKE_TOOLCHAIN_FILE=toolchain/riscv-gcc.cmake -DHQC_SIM=spike -DBENCH_N_ITER=1 -DHQC_DECODE_IMPL=$DEC >/dev/null
rc=0
for L in $LEVELS; do
  scripts/test/run_kat.sh --variant $VAR --level "$L" >"$WORK/kat_${TAG}_$L.log" 2>&1 \
    && k=PASS || { k="FAIL ($WORK/kat_${TAG}_$L.log)"; rc=1; }
  t="bench_polymul_hqc${L}_$VAR"
  cmake --build "$B" --target "$t" >/dev/null
  ins=$(sim/spike/run.sh --clean "$B/$t.elf" 2>&1 | awk -F, '/^vect_mul,/{print $6}')
  echo "$TAG L$L: KAT $k, vect_mul instret $ins"
done
exit $rc
