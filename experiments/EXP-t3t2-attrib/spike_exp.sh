#!/usr/bin/env bash
# spike_exp.sh NAME POLYMUL_C "DEFINES" [steps]
#   Spike KAT + instret for an experimental Tier 3 polymul without touching the
#   tracked tree (same method as EXP-zvbc-leaf-regacc): copies the repo to a
#   scratch dir, puts POLYMUL_C (plus its experiment-local headers) in place of
#   src/mult/karatsuba_zvbc/gf2x_vclmul.c, prepends "#define" lines from
#   DEFINES ("A=1 B=2"), fixes the experiment-relative includes, and runs
#     kat   scripts/test/run_kat.sh --variant vector_zvk --level all
#     mul   scripts/bench/run_bench.sh --platform sim --mode mul --variant vector_zvk --level all
#     kem   scripts/bench/run_bench.sh --platform sim --mode kem --variant vector_zvk --level all
#   steps default: "kat mul kem". Logs: $SCRATCH/spike-NAME/*.log
set -euo pipefail
REPO=$(cd "$(dirname "$0")/../.." && pwd)
NAME=$1; SRC=$2; DEFS=${3:-}; STEPS=${4:-kat mul kem}
SCRATCH=${SCRATCH:-${TMPDIR:-/tmp}/hqc-scratch}
W=$SCRATCH/spike-$NAME
mkdir -p "$W"
rsync -a --delete --exclude='.git' --exclude='/build' --exclude='/build-*' --exclude='/docs' \
    --exclude='/results/hardware' --exclude='.tmp' "$REPO/" "$W/"
DST=$W/src/mult/karatsuba_zvbc/gf2x_vclmul.c
SDIR=$(dirname "$REPO/$SRC")
{
    echo "/* spike_exp.sh: experiment copy of $SRC, defines: $DEFS */"
    for d in $DEFS; do echo "#define ${d%%=*} ${d#*=}"; done
    sed -e 's#"\.\./\.\./src/mult/karatsuba_zbc/#"../karatsuba_zbc/#' \
        -e 's#"\.\./\.\./src/mult/karatsuba_zvbc/#"#' "$REPO/$SRC"
} >"$DST"
cp "$SDIR"/*_gen.h "$W/src/mult/karatsuba_zvbc/" 2>/dev/null || true
cd "$W"
source toolchain/toolchain.env >/dev/null 2>&1 || true
for s in $STEPS; do
    case $s in
    kat) scripts/test/run_kat.sh --variant vector_zvk --level all >kat.log 2>&1; tail -5 kat.log ;;
    mul|kem) scripts/bench/run_bench.sh --platform sim --mode $s --variant vector_zvk --level all >bench_$s.log 2>&1
             tail -3 bench_$s.log ;;
    esac
done
echo "results: $(ls -d $W/results/simulation 2>/dev/null)"
