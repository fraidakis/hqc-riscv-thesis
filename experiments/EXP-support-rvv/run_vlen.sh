#!/usr/bin/env bash
# run_vlen.sh TREE ["VLENS"] ["LEVELS"] — Spike KATs of the KAT ELFs that run_sim.sh built in
# its scratch tree (TREE = $WORK/tree_<TAG>), at other VLENs than sim/spike/run.sh's 256:
# spike --isa=rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb_zvl<VLEN>b, output checked with
# tests/kat/kat_check.py against tests/kat/PQCkemKAT_<L>.rsp. VLENS default "128 512".
# Both vector tracks (vector_rvv, vector_zvk). Exit 1 if any KAT fails.
set -uo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
TREE=${1:?TREE}; VLENS=${2:-"128 512"}; LEVELS=${3:-"128 192 256"}
source "$REPO/toolchain/toolchain.env" >/dev/null 2>&1
SPIKE=${SPIKE:-$RISCV/bin/spike}
declare -A DEC=([vector_rvv]=rvv [vector_zvk]=zvbc)
rc=0
for v in vector_rvv vector_zvk; do
  for L in $LEVELS; do
    elf=$TREE/build/spike/kat_kopt_d${DEC[$v]}/hqc${L}_$v.elf
    [[ -f $elf ]] || { echo "$v L$L: no ELF ($elf)"; rc=1; continue; }
    for V in $VLENS; do
      log=$(mktemp "${TMPDIR:-/tmp}/kat_vlen${V}_${v}_${L}_XXXXXX.log")
      "$SPIKE" --isa="rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb_zvl${V}b" "$elf" >"$log" 2>&1
      if python3 "$REPO/tests/kat/kat_check.py" --actual "$log" --rsp "$REPO/tests/kat/PQCkemKAT_$L.rsp" \
           --level "$L" >/dev/null 2>&1; then
        echo "$v L$L VLEN=$V: KAT PASS"
      else
        echo "$v L$L VLEN=$V: KAT FAIL ($log)"; rc=1; continue
      fi
      rm -f "$log"
    done
  done
done
exit $rc
