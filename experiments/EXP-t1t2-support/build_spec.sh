# build_spec.sh — EXP-t1t2-support builds for scripts/bench/hw_build_fast.sh.
#   bash scripts/bench/hw_build_fast.sh experiments/EXP-t1t2-support/build_spec.sh
# KEM benches via Makefile.hw (kind kem); spec_post adds support_probe and kem_split
# (build_extra.sh) into the same build-t1t2s/<TAG>/L<L>/ directory.
D=experiments/EXP-t1t2-support
source $D/cfg.sh
SPEC_OUT_ROOT=${BUILD_ROOT:-build-t1t2s}
SPEC_TAGS=$T1T2S_TAGS
SPEC_KINDS="kem"
SPEC_N_ITER=100; SPEC_N_WARMUP=10

spec_tag_ok() { t1t2s_cfg "$1" 2>/dev/null; }
spec_make()   { t1t2s_cfg "$1"; }
spec_outdir() { echo $SPEC_OUT_ROOT/$1/L$2; }
spec_post()   { bash $D/build_extra.sh "$1" "$2" "$3" | tail -1; }
