#!/usr/bin/env bash
# experiments/dropped/EXP-keccak-rvv-x100/k3_probe.sh — build and run keccak_probe on the K3 (cloudv).
#
# Runs from the local repo. Copies the probe plus its three includes (ctr.h, the
# shipped fips202_zbb.c, the vendor fips202.h) into a self-contained directory on
# the host, builds two binaries with the host GCC (Tier 2 march, and Tier 3 march
# with -DT3), and runs ROUNDS rounds pinned to core 7, both tiers per round, the
# order alternating (each round also rotates the kernel order). CSVs come back to
# data/k3/raw-probe-<session>/<tier>/.
#
#   SESSION=p1 ROUNDS=3 ./k3_probe.sh
set -euo pipefail

HOST=${HOST:-cloudv}
ROUNDS=${ROUNDS:-3}
SESSION=${SESSION:-p1}
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(git -C "$HERE" rev-parse --show-toplevel)
REL=${HERE#"$REPO"/}
RDIR=hqc-tier1-opt/experiments/EXP-keccak-rvv-x100
OUT="$HERE/data/k3/raw-probe-$SESSION"

busy=$(ssh "$HOST" 'pgrep -af "k3_run|k3_campaign|k3_probe|k3_dudect|run_cfg|dudect|perf_attr|gem5" | grep -v -e pgrep -e "k3_probe.sh" || true')
if [[ -n "$busy" && -z "${FORCE:-}" ]]; then
    echo "k3_probe: host busy, not starting:"; echo "$busy"; exit 1
fi

python3 "$HERE/gen_rounds.py" > "$HERE/keccak_rounds_gen.h"
tar -C "$REPO" -cf - \
    "$REL/keccak_probe.c" \
    "$REL/keccak_rounds_gen.h" \
    experiments/EXP-t3t2-attrib/ctr.h \
    src/common/fips202_zbb.c \
    vendor/hqc-ref/lib/fips202/fips202.h |
    ssh "$HOST" "mkdir -p $RDIR/inc && tar -C $RDIR/inc -xf - && \
        mv $RDIR/inc/$REL/keccak_probe.c $RDIR/inc/$REL/keccak_rounds_gen.h $RDIR/"

INC="-Iinc/src/common -Iinc/vendor/hqc-ref/lib/fips202 -Iinc/experiments/EXP-t3t2-attrib"
ssh "$HOST" "cd $RDIR && \
    taskset -c 0-6 gcc -O3 -march=rv64gcv_zbc_zba $INC keccak_probe.c -o keccak_probe_t2 && \
    taskset -c 0-6 gcc -O3 -march=rv64gcv_zbc_zba_zvbc_zvbb -DT3 $INC keccak_probe.c -o keccak_probe_t3 && \
    objdump -d keccak_probe_t2 > keccak_probe_t2.dis && objdump -d keccak_probe_t3 > keccak_probe_t3.dis"

TIERS=(t2 t3)
for t in "${TIERS[@]}"; do mkdir -p "$OUT/$t"; done
for r in $(seq 0 $((ROUNDS - 1))); do
    if (( r % 2 )); then order=(t3 t2); else order=(t2 t3); fi
    for t in "${order[@]}"; do
        ssh "$HOST" "cd $RDIR && TZ=Europe/Athens date '+# start %F %T %Z' && taskset -c 7 ./keccak_probe_$t $r" \
            > "$OUT/$t/probe_r$r.csv"
        echo "round $r $t done: $(head -1 "$OUT/$t/probe_r$r.csv")"
    done
done
for t in "${TIERS[@]}"; do
    scp -q "$HOST:$RDIR/keccak_probe_$t.dis" "$OUT/$t/"
    echo "### $t"; python3 "$HERE/summarize_probe.py" "$OUT/$t"
done
