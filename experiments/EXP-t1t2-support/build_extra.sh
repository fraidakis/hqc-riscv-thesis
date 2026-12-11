#!/usr/bin/env bash
# build_extra.sh TAG LEVEL OUTDIR   (from the repo root; called by build_spec.sh's spec_post)
#   Builds next to the tag's KEM bench, from the same `make -n` gcc line:
#     support_probe_hqc<L>  bench_kem.c -> support_probe.c (all tags)
#     kem_split_hqc<L>      bench_kem.c -> EXP-t3t2-attrib/kem_split.c, -DSPLIT_SUPPORT,
#                           -Wl,--wrap on the component entry points (not for T1:
#                           under LTO the wraps do not attribute; use T1nl)
set -euo pipefail
cd "$(dirname "$0")/../.."
D=experiments/EXP-t1t2-support
source $D/cfg.sh
T=$1; L=$2; O=$3
t1t2s_cfg "$T"
MKA=(-f Makefile.hw SUITE=bench LEVEL=$L N_ITER=${N_ITER:-100} N_WARMUP=${N_WARMUP:-10} OUTDIR=$O CC=gcc "${MK[@]}")
base=$(make -B -n -s "${MKA[@]}" kem | sed -e ':a' -e '/\\$/N; s/\\\n//; ta' | grep -E '^gcc ' | head -1)
[[ -n $base ]] || { echo "no gcc line for $T L$L" >&2; exit 1; }
base=$(sed -E "s# -o [^ ]+##" <<<"$base")

cmd="${base/tests\/bench\/bench_kem.c/$D/support_probe.c} -o $O/support_probe_hqc$L -DSPLIT_TAG=\\\"$T\\\""
echo "$cmd" >"$O/build_probe.cmd"
eval "$cmd"

out="built $T L$L probe"
if [[ $T != T1 ]]; then
    WRAP="vect_mul reed_muller_decode reed_solomon_decode code_encode \
xof_init xof_get_bytes hash_g hash_h hash_i hash_j vect_sample_fixed_weight1 vect_sample_fixed_weight2 vect_set_random"
    # The message-only RS decoders (src/decode/) link no fft.c: no FFT wraps then.
    if [[ $base == *fft.c* ]]; then WRAP+=" fft fft_retrieve_error_poly"; NOFFT=""; else NOFFT=-DSPLIT_NO_FFT; fi
    WRAPF=""; for s in $WRAP; do WRAPF+=" -Wl,--wrap=$s"; done
    cmd="${base/tests\/bench\/bench_kem.c/experiments/EXP-t3t2-attrib/kem_split.c} -o $O/kem_split_hqc$L \
-DSPLIT_SUPPORT=1 -DSPLIT_TAG=\\\"$T\\\" $NOFFT $WRAPF"
    echo "$cmd" >"$O/build_split.cmd"
    eval "$cmd"
    out+=" split"
fi
echo "$out"
