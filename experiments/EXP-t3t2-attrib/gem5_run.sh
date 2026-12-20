#!/usr/bin/env bash
# gem5_run.sh BIN [BIN...]  (on kronos, from the synced repo root)
#   Runs each out/<BIN> under gem5 SE with the fixed thesis config
#   (O3 4-wide, 1.5 GHz, VLEN 256, ../../hqc_se.py) in parallel; results in g5/<BIN>/.
#   VLEN=<bits> runs at another VLEN instead; results then go to g5/<BIN>_vlen<bits>/.
#   T3 binaries must be built for that VLEN (ZVBC_VLEN in gem5_tiers_build.sh).
#   Each run is capped at GEM5_TIMEOUT seconds (default 2 h; a normal run takes
#   under a few minutes), so a guest that spins cannot run for days (gem5 issue
#   #3847 once kept a run alive for 41 h). A timed-out run is logged as exit=124.
set -uo pipefail
cd "$(dirname "$0")/../.."
GEM5=${GEM5:-/opt/gem5/build/RISCV/gem5.opt}
TO=${GEM5_TIMEOUT:-7200}
SE=${SE:-$HOME/hqc-gem5-test/hqc_se.py}
VLEN=${VLEN:-256}
SFX=""; [[ $VLEN == 256 ]] || SFX=_vlen$VLEN
mkdir -p g5
for b in "$@"; do
    ( timeout $TO $GEM5 --outdir=g5/$b$SFX $SE --core o3_4w --vlen $VLEN out/$b >g5/$b$SFX.log 2>&1; echo "$b$SFX exit=$?" >>g5/done.txt ) &
done
wait
