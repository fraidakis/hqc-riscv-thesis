#!/usr/bin/env bash
# EXP-toom3-bodrato: KAT + Spike instret for the Toom-3 polymul experiment.
#
# The CMake source path for each variant is hardcoded, so this script copies
# the working tree to a scratch dir, overlays the experiment file over the
# champion source (scalar_zb or vector_zvk), and runs the normal pipeline
# there. The real tree is never modified.
#
# Usage (repo root):
#   bash experiments/EXP-toom3-bodrato/run_sim.sh [--variant scalar_zb|vector_zvk]
#        [--threshold 16|8] [--control] [--level 128|192|256|all] [--no-kat] [--kem]
#        [--work DIR]
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
EXP="$REPO/experiments/EXP-toom3-bodrato"

VARIANT=scalar_zb THRESH=16 LEVELS="128 192 256" KAT=1 KEM=0 CTL=0
WORK="${TMPDIR:-/tmp}/exp-toom3-bodrato"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --variant)   VARIANT="$2"; shift 2 ;;
        --threshold) THRESH="$2"; shift 2 ;;
        --level)     [[ "$2" == all ]] && LEVELS="128 192 256" || LEVELS="$2"; shift 2 ;;
        --control)   CTL=1; shift ;;   # scalar_zb only: champion trees at T=8, no Toom
        --no-kat)    KAT=0; shift ;;
        --kem)       KEM=1; shift ;;
        --work)      WORK="$2"; shift 2 ;;
        *) echo "unknown arg: $1" >&2; exit 2 ;;
    esac
done

case "$VARIANT" in
    scalar_zb)  DST=src/mult/karatsuba_zbc/gf2x_clmul.c;   SRC=gf2x_clmul_tc3_zbc.c;   DEC=ref ;;
    vector_zvk) DST=src/mult/karatsuba_zvbc/gf2x_vclmul.c; SRC=gf2x_vclmul_tc3_zvbc.c; DEC=zvbc ;;
    *) echo "variant must be scalar_zb or vector_zvk" >&2; exit 2 ;;
esac

TAG="t${THRESH}"; [[ $CTL == 1 ]] && TAG="ctl_t8"
TREE="$WORK/tree_${VARIANT}_${TAG}"
mkdir -p "$TREE"
rsync -a --delete \
    --exclude '/build*' --exclude '/docs' --exclude '/results' --exclude '.git' \
    "$REPO/" "$TREE/"

# Overlay: the experiment file and its headers next to the champion source.
cp "$EXP/$SRC" "$TREE/$DST"
cp "$EXP"/tc3_bodrato.h "$EXP"/karatsuba_tc3_*_gen.h "$(dirname "$TREE/$DST")/"
if [[ "$THRESH" == 8 ]]; then
    sed -i '1i #define TC3_THRESHOLD 8' "$TREE/$DST"
fi
if [[ $CTL == 1 ]]; then
    [[ $VARIANT == scalar_zb ]] || { echo "--control is scalar_zb only" >&2; exit 2; }
    cp "$EXP"/karatsuba_ctl_zbc_t8_gen.h "$(dirname "$TREE/$DST")/"
    sed -i '1i #define TC3_CONTROL 1' "$TREE/$DST"
fi

cd "$TREE"
source toolchain/toolchain.env >/dev/null
BUILD="$TREE/build/spike_d$DEC"
cmake -S . -B "$BUILD" -DCMAKE_TOOLCHAIN_FILE=toolchain/riscv-gcc.cmake \
      -DHQC_SIM=spike -DBENCH_N_ITER=1 -DHQC_DECODE_IMPL="$DEC" >/dev/null

rc=0
for L in $LEVELS; do
    if [[ $KAT == 1 ]]; then
        scripts/test/run_kat.sh --variant "$VARIANT" --level "$L" >"$WORK/kat_${VARIANT}_${TAG}_$L.log" 2>&1 \
            && echo "KAT  $VARIANT $TAG L$L: PASS" \
            || { echo "KAT  $VARIANT $TAG L$L: FAIL (see $WORK/kat_${VARIANT}_${TAG}_$L.log)"; rc=1; }
    fi
    t="bench_polymul_hqc${L}_${VARIANT}"
    cmake --build "$BUILD" --target "$t" >/dev/null
    ins=$(sim/spike/run.sh --clean "$BUILD/$t.elf" 2>&1 | awk -F, '/^vect_mul,/{print $6}')
    echo "MUL  $VARIANT $TAG L$L: vect_mul instret = $ins"
    if [[ $KEM == 1 ]]; then
        t="bench_hqc${L}_${VARIANT}"
        cmake --build "$BUILD" --target "$t" >/dev/null
        sim/spike/run.sh --clean "$BUILD/$t.elf" 2>&1 | awk -F, -v p="KEM  $VARIANT $TAG L$L:" \
            '/^(keypair|encaps|decaps),/{printf "%s %s=%s\n", p, $1, $3}'
    fi
done
exit $rc
