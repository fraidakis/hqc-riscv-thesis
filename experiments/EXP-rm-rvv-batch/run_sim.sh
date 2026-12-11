#!/usr/bin/env bash
# run_sim.sh TAG [LEVELS] — Spike checks for one cfg.sh TAG on vector_rvv and vector_zvk
# (the two tracks that link src/decode/reed_muller_rvv.c): KAT, polymul + KEM instret,
# decode-bench instret, the CT trace check and check_zvkt.py --scalar on the KAT ELFs.
# Copies the tree to a scratch dir. SHIPPED replaces src/decode/reed_muller_rvv.c with the
# pre-promotion snapshot (src/ holds RMB since 2026-12-11); other tags replace it with a stub
# that sets the TAG's macros and #includes reed_muller_rvv_batch.c (whose "shipped" decoder
# is that snapshot). The real tree is never modified. CT=0 skips the CT trace. VARIANTS="vector_rvv" restricts the tracks.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=experiments/EXP-rm-rvv-batch
source "$REPO/scripts/experiments/lib_exp.sh"
source "$REPO/$E/cfg.sh"
TAG=$1; LEVELS=${2:-"128 192 256"}
[[ -v CFG[$TAG] ]] || { echo "unknown tag $TAG" >&2; exit 2; }
WORK="${WORK:-${TMPDIR:-/tmp}/exp-rm-rvv-batch}"
TREE=$(exp_sim_tree "$TAG")
D=$TREE/src/decode
if [[ $TAG == SHIPPED ]]; then
  cp "$TREE/experiments/dropped/snapshots/reed_muller_rvv_pre_batch/reed_muller_rvv.c" "$D/reed_muller_rvv.c"
else
  { exp_cfg_defines "$TAG"
    echo "#include \"../../$E/reed_muller_rvv_batch.c\""; } >"$D/reed_muller_rvv.c"
fi
rc=0
for V in ${VARIANTS:-vector_rvv vector_zvk}; do
  case $V in vector_rvv) DEC=rvv ;; vector_zvk) DEC=zvbc ;; *) echo "bad variant $V" >&2; exit 2 ;; esac
  exp_spike_run "$TREE" $DEC $V "${TAG}_$V" "$LEVELS" 1 || rc=1
  (
    cd "$TREE"; source toolchain/toolchain.env >/dev/null
    for L in $LEVELS; do
      t=bench_decode_hqc$L
      cmake --build build/spike_d$DEC --target "$t" >/dev/null
      sim/spike/run.sh --clean "build/spike_d$DEC/$t.elf" 2>&1 |
        awk -F, -v p="$TAG/$V L$L:" '/^decode,/{printf "%s decode instret %s\n", p, $6}'
    done
    elfs=()
    for L in $LEVELS; do elfs+=($(ls build/spike/kat_*/hqc${L}_$V.elf 2>/dev/null | head -1)); done
    python3 scripts/ci/check_zvkt.py --objdump riscv64-unknown-elf-objdump --scalar --quiet "${elfs[@]}" \
      >"$WORK/zvkt_${TAG}_$V.log" 2>&1 && echo "$TAG/$V: check_zvkt --scalar PASS (${#elfs[@]} ELFs)" \
      || { echo "$TAG/$V: check_zvkt FAIL ($WORK/zvkt_${TAG}_$V.log)"; exit 1; }
    if [[ ${CT:-1} == 1 ]]; then
      for L in $LEVELS; do
        scripts/test/run_ct_trace.sh --variant $V --level "$L" >"$WORK/ct_${TAG}_${V}_$L.log" 2>&1 \
          && echo "$TAG/$V L$L: CT trace PASS" || { echo "$TAG/$V L$L: CT trace FAIL ($WORK/ct_${TAG}_${V}_$L.log)"; exit 1; }
      done
    fi
  ) || rc=1
done
exit $rc
