# build_spec.sh — EXP-t3t2-attrib builds for scripts/bench/hw_build_fast.sh.
# Same Makefile.hw binaries and paths as build_cfg.sh (build-t3t2/<TAG>/L<L>/). The
# kem_split / node_probe builds are delegated to build_cfg.sh (T3_EXTRA, default
# "split node"; T3_EXTRA= to skip). Then: SKIP_BUILD=1 ./k3_campaign.sh ...
D=experiments/EXP-t3t2-attrib
source $D/cfg.sh
SPEC_OUT_ROOT=${BUILD_ROOT:-build-t3t2}
SPEC_TAGS="REF T1 T2 T2ns T2av Hdec Hdecns T3 T3par T3C $(grep -oE '^[A-Za-z0-9_]+\|' ${XCFG:-$D/xcfg.txt} | tr -d '|' | paste -sd' ')"
SPEC_KINDS="kem mul decode keccak"
SPEC_N_ITER=100; SPEC_N_WARMUP=10

spec_tag_ok() { cfg_set "$1" 2>/dev/null; }
spec_make()   { cfg_set "$1"; }            # sets MK=(...)
spec_outdir() { echo $SPEC_OUT_ROOT/$1/L$2; }
spec_post() {
  local x=${T3_EXTRA-split node}
  if [[ -n $x ]]; then bash $D/build_cfg.sh "$1" "$2" $x | tail -1; else echo "built $1 L$2"; fi
}
