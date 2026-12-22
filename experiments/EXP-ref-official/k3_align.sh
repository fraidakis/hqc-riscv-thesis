#!/usr/bin/env bash
# [LEVEL=128] [MS="SRC OFFICIAL"] [AS="def ..."] k3_align.sh [OUT]: is the Reference's cycle count a property of the ISA or of code placement?
# Official sources at both marches x six alignment settings, HQC-${LEVEL:-128}, mul + kem, 2 rounds
# (one per timing core). Prints median cycles and retired instructions per build.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
source experiments/EXP-ref-official/build_spec.sh
LEVEL=${LEVEL:-128}; OUT=${1:-data-align}; R=build-refalign
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
declare -A AL=([def]="" [f32]="-falign-functions=32" [f64]="-falign-functions=64"
               [l16]="-falign-loops=16" [l32]="-falign-loops=32" [l64]="-falign-loops=64")
TAGS=""; jobs=()
for m in ${MS:-SRC OFFICIAL}; do
  for a in ${AS:-def f32 f64 l16 l32 l64}; do
    T=${m}_$a; TAGS+=" $T"; mkdir -p $R/$T
    for k in mul kem; do jobs+=("$m|$a|$k"); done
  done
done
build() {
  IFS='|' read -r m a k <<<"$1"
  spec_make REF_$m $LEVEL
  make -B -f Makefile.hw SUITE=bench LEVEL=$LEVEL N_ITER=30 N_WARMUP=3 OUTDIR=$R/${m}_$a \
    "OPT=O3 ${AL[$a]}" "${MK[@]}" $k >$R/${m}_$a/$k.log 2>&1 || echo "FAILED $1"
}
n=0
for j in "${jobs[@]}"; do
  ( taskset -pc "$(exp_build_cpus)" $BASHPID >/dev/null; build "$j" ) &
  (( ++n % 6 == 0 )) && wait
done; wait
exp_bin() { echo "$R/$1/bench_hw_${2}_hqc${3}_scalar_ref"; }
LEVELS=$LEVEL exp_k3_time 2 "$TAGS" "mul kem" "$OUT"
