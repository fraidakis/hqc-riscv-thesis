#!/usr/bin/env bash
# build_cfg.sh TAG LEVEL [targets...]
#   Builds, from the repo root, into build-t3t2/<TAG>/L<LEVEL>/:
#     Makefile.hw bench binaries (kem mul decode keccak; make -B, explicit DECODE)
#     kem_split   (same compile line as the kem bench, bench_kem.c -> kem_split.c,
#                  plus -Wl,--wrap on the component entry points)
#     node_probe  (same flags as the mul bench, polymul TU #included)
#   targets default: "kem mul decode keccak split node"
set -euo pipefail
cd "$(dirname "$0")/../.."
D=experiments/EXP-t3t2-attrib
source $D/cfg.sh

TAG=$1; L=$2; shift 2
TARGETS=${*:-kem mul decode keccak split node}
cfg_set "$TAG"
OUT=build-t3t2/$TAG/L$L
mkdir -p "$OUT"
MKA=(-f Makefile.hw SUITE=bench LEVEL=$L N_ITER=${N_ITER:-100} N_WARMUP=${N_WARMUP:-10} OUTDIR=$OUT CC=${CC:-gcc} "${MK[@]}")

WRAP="vect_mul reed_muller_decode reed_solomon_decode fft fft_retrieve_error_poly code_encode \
xof_init xof_get_bytes hash_g hash_h hash_i hash_j vect_sample_fixed_weight1 vect_sample_fixed_weight2 vect_set_random"
WRAPF=""; for s in $WRAP; do WRAPF+=" -Wl,--wrap=$s"; done

for t in $TARGETS; do
    case $t in
    kem|mul|decode|keccak)
        make -B -s "${MKA[@]}" $t >"$OUT/build_$t.log" 2>&1 || { cat "$OUT/build_$t.log"; exit 1; } ;;
    split)
        cmd=$(make -B -n "${MKA[@]}" kem | grep -E "^${CC:-gcc} " | head -1)
        cmd=${cmd/tests\/bench\/bench_kem.c/$D/kem_split.c}
        # message-only RS decoders (src/decode/) link no fft.c: don't wrap fft there
        [[ $cmd == *fft.c* ]] || cmd+=" -DSPLIT_NO_FFT=1"
        cmd=$(sed -E "s# -o [^ ]+# -o $OUT/kem_split_hqc$L#" <<<"$cmd")
        echo "$cmd $WRAPF -DSPLIT_TAG=\\\"$TAG\\\"" >"$OUT/build_split.cmd"
        eval "$cmd $WRAPF -DSPLIT_TAG=\\\"$TAG\\\"" ;;
    node)
        cmd=$(make -B -n "${MKA[@]}" mul | grep -E "^${CC:-gcc} " | head -1)
        cmd=${cmd/tests\/bench\/bench_mul.c/}
        cmd=${cmd/ $PSRC/ }
        cmd=$(sed -E "s# -o [^ ]+# -o $OUT/node_probe_hqc$L#" <<<"$cmd")
        full="$cmd $D/node_probe.c -I$D $LEAF -DPOLY_SRC=\\\"$PWD/$PSRC\\\" -DNODE_TAG=\\\"$TAG\\\""
        echo "$full" >"$OUT/build_node.cmd"
        eval "$full" ;;
    *) echo "unknown target $t" >&2; exit 1 ;;
    esac
done
echo "built $TAG L$L: $(ls $OUT | grep -v '\.log\|\.cmd' | tr '\n' ' ')"
