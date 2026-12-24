#!/usr/bin/env bash
# k3_session.sh OUT — on cloudv: time the prebuilt binaries, then run check.sh.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
OUT=$1; R=${ROUNDS:-20}; X=experiments/EXP-ct-hardening
exp_status_file "$OUT/.status-k3_session" || exit 1
b=$(exp_busy); [[ -z $b ]] || { echo "host busy: $b"; exit 3; }
all=""; dec=""; mul=""
for t in T1 T2 T3; do
  all+=" ${t}_SHIPPED ${t}_OFF ${t}_BAR ${t}_CLR ${t}_BOTH ${t}_ALL"
  dec+=" ${t}_SHIPPED ${t}_OFF ${t}_BAR ${t}_CLR ${t}_BOTH"; mul+=" ${t}_SHIPPED ${t}_ALL"
done
bash $X/k3_run.sh "$R" "$all" kem "$OUT" >"$OUT/kem.log" 2>&1 || exit 1
bash $X/k3_run.sh "$R" "$dec" decode "$OUT" >"$OUT/decode.log" 2>&1 || exit 1
bash $X/k3_run.sh "$R" "$mul" mul "$OUT" >"$OUT/mul.log" 2>&1 || exit 1
python3 scripts/experiments/summarize_k3.py "$OUT" --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED --verdict 0.5 >"$OUT/summary.md"
echo "timing done $(TZ=Europe/Athens date +%T) Athens"
bash $X/check.sh "$(for t in T1 T2 T3; do echo ${t}_SHIPPED ${t}_BOTH ${t}_ALL; done)" >"$OUT/check.txt" 2>&1
echo "checks done $(TZ=Europe/Athens date +%T) Athens"
