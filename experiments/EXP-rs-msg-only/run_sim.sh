#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — Spike KAT + instret (decode bench, KEM) for one cfg.sh TAG,
# on every variant in CFG_VARIANTS[TAG] (override with VARIANTS="...").
# Copies the tree to a scratch dir. Unless TAG=SHIPPED, each affected track's
# src/decode/reed_solomon_<track>.c is kept as reed_solomon_<track>_orig.c and
# replaced by a stub that sets RS_TRACK, the TAG's macros, and #includes
# reed_solomon_msgonly.c. The real tree is never modified.
#   CT=1  also runs scripts/test/run_ct_trace.sh per variant and level.
#   EQ=1  finally overlays tests/bench/bench_decode.c with eqcheck.c (shipped vs
#         TAG decoder in one ELF) and runs it on Spike per variant and level.
#   RM_TAG=<tag>  also applies EXP-rm-swar's RM overlay with that tag (scalar_zb), so
#         both decoder changes are measured together; output labels read TAG+RM_TAG.
# Since the promotion (2026-12-11) src/decode/ holds MORMSP/MOV, and the overlays
# below need the pre-promotion src/decode files and CMake FFT wiring. Run non-SHIPPED
# tags from a worktree of the commit before the promotion with this experiment and
# EXP-rm-swar copied in, e.g.:
#   git worktree add /tmp/pre-rsmo <promotion-commit>^ && cp -r experiments/EXP-rs-msg-only experiments/EXP-rm-swar /tmp/pre-rsmo/experiments/
# SHIPPED (no RM_TAG) runs on any tree and measures its src/ as is.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-rs-msg-only
source "$REPO/scripts/experiments/lib_exp.sh"
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
if [[ ($TAG != SHIPPED || -n ${RM_TAG:-}) && ! -e $REPO/src/decode/fft_zvbc.c ]]; then
  echo "run_sim.sh $TAG${RM_TAG:++$RM_TAG}: this tree has the promoted decoder; see the header for the pre-promotion worktree" >&2
  exit 2
fi
[[ -v CFG[$TAG] ]] || { echo "unknown tag $TAG" >&2; exit 2; }
VARIANTS=${VARIANTS:-${CFG_VARIANTS[$TAG]}}
WORK="${WORK:-${TMPDIR:-/tmp}/exp-rs-msg-only}"
mkdir -p "$WORK"
# RM_TAG=<EXP-rm-swar cfg tag> also overlays the scalar RM decoder with
# EXP-rm-swar's reed_muller_swar.c (scalar_zb only), to measure both together.
RM_TAG=${RM_TAG:-}
NAME=$TAG${RM_TAG:++$RM_TAG}
TREE=$(exp_sim_tree "$NAME")
D=$TREE/src/decode
if [[ -n $RM_TAG ]]; then
  RM_E=experiments/EXP-rm-swar
  rm_defs=$(source "$REPO/$RM_E/cfg.sh"; [[ -v CFG[$RM_TAG] ]] || exit 2; exp_cfg_defines "$RM_TAG") \
    || { echo "unknown EXP-rm-swar tag $RM_TAG" >&2; exit 2; }
  cp "$D/reed_muller_scalar.c" "$D/reed_muller_scalar_orig.c"
  { echo '#define RM_SHIPPED_SRC "../../src/decode/reed_muller_scalar_orig.c"'
    echo "$rm_defs"
    echo "#include \"../../$RM_E/reed_muller_swar.c\""; } >"$D/reed_muller_scalar.c"
fi
declare -A DEC=([scalar_zb]=ref [vector_rvv]=rvv [vector_zvk]=zvbc)
declare -A FILE=([scalar_zb]=scalar [vector_rvv]=rvv [vector_zvk]=zvbc)
declare -A TRACK=([scalar_zb]=0 [vector_rvv]=1 [vector_zvk]=2)
if [[ $TAG != SHIPPED ]]; then
  for v in $VARIANTS; do
    f=${FILE[$v]}
    cp "$D/reed_solomon_$f.c" "$D/reed_solomon_${f}_orig.c"
    { echo "#define RS_SHIPPED_SRC \"../../src/decode/reed_solomon_${f}_orig.c\""
      echo "#define RS_TRACK ${TRACK[$v]}"
      exp_cfg_defines "$TAG"
      echo "#include \"../../$E/reed_solomon_msgonly.c\""; } >"$D/reed_solomon_$f.c"
  done
fi
rc=0
for v in $VARIANTS; do
  dec=${DEC[$v]}
  exp_spike_run "$TREE" "$dec" "$v" "$NAME $v" "$LEVELS" 1 || rc=1
  (
    cd "$TREE"; source toolchain/toolchain.env >/dev/null
    for L in $LEVELS; do
      t=bench_decode_hqc$L
      cmake --build "build/spike_d$dec" --target "$t" >/dev/null
      sim/spike/run.sh --clean "build/spike_d$dec/$t.elf" 2>&1 |
        awk -F, -v p="$NAME $v L$L:" '/^decode,/{printf "%s decode instret %s\n", p, $6}'
    done
    if [[ ${CT:-0} == 1 ]]; then
      for L in $LEVELS; do
        log="$WORK/ct_${NAME}_${v}_$L.log"
        scripts/test/run_ct_trace.sh --variant "$v" --level "$L" >"$log" 2>&1 \
          && echo "$NAME $v L$L: CT trace PASS" || { echo "$NAME $v L$L: CT trace FAIL ($log)"; exit 1; }
      done
    fi
  ) || rc=1
done
if [[ ${EQ:-0} == 1 && $TAG != SHIPPED ]]; then
  B=$TREE/tests/bench/bench_decode.c
  cp "$B" "$TREE/tests/bench/bench_decode_orig.c"
  { echo "#define EQ_BAREMETAL 1"; echo "#include \"../../$E/eqcheck.c\""; } >"$B"
  for v in $VARIANTS; do
    dec=${DEC[$v]}
    (
      cd "$TREE"; source toolchain/toolchain.env >/dev/null
      for L in $LEVELS; do
        t=bench_decode_hqc$L
        cmake --build "build/spike_d$dec" --target "$t" >/dev/null
        out=$(sim/spike/run.sh --clean "build/spike_d$dec/$t.elf" 2>&1 | grep '^EQ' || true)
        echo "$NAME $v: ${out:-EQ L$L FAIL (no output)}"
        [[ $out == *" OK "* ]] || exit 1
      done
    ) || rc=1
  done
  cp "$TREE/tests/bench/bench_decode_orig.c" "$B"
fi
exit $rc
