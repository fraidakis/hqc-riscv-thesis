# build_spec.sh — EXP-ct-hardening builds for scripts/bench/hw_build_fast.sh (cloudv K3).
# Tags: see cfg.sh.
source experiments/EXP-ct-hardening/cfg.sh 2>/dev/null || source "$(dirname "${BASH_SOURCE[0]}")/cfg.sh"
SPEC_OUT_ROOT=${BUILD_ROOT:-build-cthard}
SPEC_TAGS=$(for t in T1 T2 T3; do for c in SHIPPED OFF BAR CLR BOTH ALL; do printf '%s_%s ' $t $c; done; done)
SPEC_KINDS="kem decode mul"
SPEC_N_ITER=100; SPEC_N_WARMUP=10
spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() { cfg_make "$1"; }
spec_outdir() { echo "$SPEC_OUT_ROOT/$1"; }
