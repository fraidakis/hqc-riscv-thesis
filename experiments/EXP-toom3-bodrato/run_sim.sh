#!/usr/bin/env bash
# EXP-toom3-bodrato: KAT + Spike instret for the Toom-3 polymul experiment.
#
# The CMake source path for each variant is hardcoded, so this script copies
# the working tree to a scratch dir, overlays the experiment file over the
# champion source (scalar_zb or vector_zvk), and runs the normal pipeline
# there. The real tree is never modified. Tree copy and the KAT/instret loop
# come from scripts/experiments/lib_exp.sh.
#
# Usage (repo root):
#   bash experiments/EXP-toom3-bodrato/run_sim.sh [--variant scalar_zb|vector_zvk]
#        [--threshold 16|8] [--control] [--level 128|192|256|all] [--no-kat] [--kem]
#        [--work DIR]
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
EXP="$REPO/experiments/EXP-toom3-bodrato"
source "$REPO/scripts/experiments/lib_exp.sh"

VARIANT=scalar_zb THRESH=16 LEVELS="128 192 256" KEM=0 CTL=0
EXP_KAT=1
WORK="${TMPDIR:-/tmp}/exp-toom3-bodrato"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --variant)   VARIANT="$2"; shift 2 ;;
        --threshold) THRESH="$2"; shift 2 ;;
        --level)     [[ "$2" == all ]] && LEVELS="128 192 256" || LEVELS="$2"; shift 2 ;;
        --control)   CTL=1; shift ;;   # scalar_zb only: champion trees at T=8, no Toom
        --no-kat)    EXP_KAT=0; shift ;;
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
[[ $CTL == 1 && $VARIANT != scalar_zb ]] && { echo "--control is scalar_zb only" >&2; exit 2; }

TAG="t${THRESH}"; [[ $CTL == 1 ]] && TAG="ctl_t8"
TREE=$(exp_sim_tree "${VARIANT}_${TAG}")

# Overlay: the experiment file and its headers next to the champion source.
cp "$EXP/$SRC" "$TREE/$DST"
cp "$EXP"/tc3_bodrato.h "$EXP"/karatsuba_tc3_*_gen.h "$(dirname "$TREE/$DST")/"
[[ "$THRESH" == 8 ]] && sed -i '1i #define TC3_THRESHOLD 8' "$TREE/$DST"
if [[ $CTL == 1 ]]; then
    cp "$EXP"/karatsuba_ctl_zbc_t8_gen.h "$(dirname "$TREE/$DST")/"
    sed -i '1i #define TC3_CONTROL 1' "$TREE/$DST"
fi

EXP_KAT=$EXP_KAT exp_spike_run "$TREE" "$DEC" "$VARIANT" "${VARIANT}_${TAG}" "$LEVELS" "$KEM"
