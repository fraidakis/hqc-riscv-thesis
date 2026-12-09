#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — Spike KAT + vect_mul instret for one cfg.sh TAG (Tier 2 track).
# Copies the tree to a scratch dir and replaces src/mult/karatsuba_rvv/gf2x_clmul.c
# with a stub that sets the TAG's macros and #includes gf2x_rvv_t2opt.c.
# The real tree is never modified. Local toolchain is clang (toolchain.env).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-rvv-t2-opt
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-rvv-t2-opt}"
TREE="$WORK/tree_$TAG"; mkdir -p "$TREE"
rsync -a --delete --exclude '/build*' --exclude '/docs' --exclude '/results' --exclude '.git' "$REPO/" "$TREE/"
D=src/mult/karatsuba_rvv
{ for d in ${CFG[$TAG]}; do d=${d#-D}; echo "#define ${d%%=*} ${d#*=}"; done
  echo "#include \"../../../$E/gf2x_rvv_t2opt.c\""; } >"$TREE/$D/gf2x_clmul.c"
cd "$TREE"; source toolchain/toolchain.env >/dev/null
B="$TREE/build/spike"
cmake -S . -B "$B" -DCMAKE_TOOLCHAIN_FILE=toolchain/riscv-gcc.cmake -DHQC_SIM=spike -DBENCH_N_ITER=1 -DHQC_DECODE_IMPL=rvv >/dev/null
rc=0
for L in $LEVELS; do
  scripts/test/run_kat.sh --variant vector_rvv --level "$L" >"$WORK/kat_${TAG}_$L.log" 2>&1 \
    && k=PASS || { k="FAIL ($WORK/kat_${TAG}_$L.log)"; rc=1; }
  t="bench_polymul_hqc${L}_vector_rvv"
  cmake --build "$B" --target "$t" >/dev/null 2>&1
  ins=$(sim/spike/run.sh --clean "$B/$t.elf" 2>&1 | awk -F, '/^vect_mul,/{print $6}')
  echo "$TAG L$L: KAT $k, vect_mul instret $ins"
done
exit $rc
