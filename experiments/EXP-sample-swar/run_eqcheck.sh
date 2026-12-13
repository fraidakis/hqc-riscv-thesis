#!/usr/bin/env bash
# run_eqcheck.sh [TRIALS] [LEVELS] — host (or K3) equivalence check of the experiment
# vector.c (= src/vector.c since the 2026-12-13 promotion) against the pre-promotion code
# (experiments/dropped/snapshots/vector_pre_sample_swar/vector.c): eqcheck.c linked
# against each, outputs must match.
# CC defaults to cc; the scalar path is the one compiled off RISC-V, on the K3 (CC=gcc,
# EXTRA="-march=rv64gcv_zbc_zba") the vector marches' path.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$REPO"
E=experiments/EXP-sample-swar
TRIALS=${1:-2000}; LEVELS=${2:-"128 192 256"}
OUT=${OUT:-${TMPDIR:-/tmp}/exp-sample-swar-eq}; mkdir -p "$OUT"
declare -A D=([128]=hqc-1 [192]=hqc-3 [256]=hqc-5)
rc=0
for L in $LEVELS; do
  INC=(-Ivendor/hqc-ref/src/ref -Ivendor/hqc-ref/src/ref/${D[$L]} -Ivendor/hqc-ref/src/common
       -Ivendor/hqc-ref/src/common/${D[$L]} -Ivendor/hqc-ref/lib/fips202 -Isrc/common -Iinclude)
  for which in ship exp; do
    src=experiments/dropped/snapshots/vector_pre_sample_swar/vector.c; [[ $which == exp ]] && src=$E/src/vector.c
    ${CC:-cc} -O2 -Wall -Wextra -Werror ${EXTRA:-} "${INC[@]}" $E/eqcheck.c "$src" -o "$OUT/eq_${which}_$L"
    "$OUT/eq_${which}_$L" "$TRIALS" >"$OUT/eq_${which}_$L.txt" || rc=1
  done
  if cmp -s "$OUT/eq_ship_$L.txt" "$OUT/eq_exp_$L.txt"; then
    echo "L$L MATCH: $(cat "$OUT/eq_exp_$L.txt")"
  else
    echo "L$L MISMATCH"; diff "$OUT/eq_ship_$L.txt" "$OUT/eq_exp_$L.txt" || true; rc=1
  fi
done
exit $rc
