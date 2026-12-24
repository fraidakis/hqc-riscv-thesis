#!/usr/bin/env bash
# check.sh "TAGS" ["LEVELS"] — on cloudv, from the repo-copy root: native KAT, Zkt/Zvkt
# instruction check on that KAT binary, and the stack residue test. Off the timing cores.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
source experiments/EXP-ct-hardening/cfg.sh
R=${BUILD_ROOT:-build-cthard}/check; mkdir -p "$R"
taskset -pc "$(exp_build_cpus)" $$ >/dev/null
one() {
  local T=$1 L=$2 O=$R/$1 k z line
  mkdir -p "$O"; cfg_make "$T"
  make -B -s -f Makefile.hw SUITE=kat LEVEL="$L" CC=gcc OUTDIR="$O" "${MK[@]}" run >"$O/kat_$L.log" 2>&1 && k=PASS || k=FAIL
  # A Linux binary fails the audit through libc, so keep the findings and diff them below.
  python3 scripts/ci/check_zvkt.py --objdump objdump --scalar "$O/kat_hw_hqc${L}_$POLY" >"$O/zvkt_$L.log" 2>&1; z=$(grep -c . "$O/zvkt_$L.log")
  line=$(make -B -n -s -f Makefile.hw SUITE=bench LEVEL="$L" CC=gcc OUTDIR="$O" "${MK[@]}" kem | grep '^gcc ' | head -1)
  line=${line/tests\/bench\/bench_kem.c/$E/residue.c}
  eval "${line% -o *} -pthread -o $O/residue_$L" >"$O/residue_build_$L.log" 2>&1
  { echo "== $T L$L: KAT $k"; "$O/residue_$L" 2>&1 || echo "  residue rc=$?"; } >"$O/report_$L.txt"
}
for T in $1; do for L in ${2:-128 192 256}; do
  while (( $(jobs -rp | wc -l) >= 6 )); do wait -n; done
  one "$T" "$L" &
done; done; wait
for T in $1; do for L in ${2:-128 192 256}; do cat "$R/$T/report_$L.txt"; done; done
