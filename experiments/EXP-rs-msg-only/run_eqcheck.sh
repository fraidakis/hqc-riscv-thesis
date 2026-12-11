#!/usr/bin/env bash
# run_eqcheck.sh ["TAGS"] ["LEVELS"] — native eqcheck: reed_solomon_msgonly.c over
# the track's shipped decoder, against that shipped decoder in the same binary.
# The shipped decoder is the pre-promotion copy in experiments/dropped/snapshots/
# reed_solomon_pre_msgonly/ (src/decode/ is message-only since the promotion).
#   TRACK=0 (default) scalar  (reed_solomon_scalar.c + vendor fft.c); runs on x86 or the K3
#   TRACK=1 rvv               (reed_solomon_rvv.c + vendor fft.c);    K3 only (needs RVV)
#   TRACK=2 zvbc              (reed_solomon_zvbc.c + fft_zvbc.c);     K3 only (RVV + Zvbc)
#   MARCH=<-march>  default: none on x86; on riscv64 rv64gc_zbc / rv64gcv_zbc_zba /
#                   rv64gcv_zbc_zba_zvbc_zvbb by track (the Makefile.hw marches)
#   EQ_N=<cases per error count> (default 400), OUT=<dir for binaries>
# MOV needs TRACK 1 or 2. Exits non-zero on any within-capacity mismatch.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
E=$REPO/experiments/EXP-rs-msg-only
source "$E/cfg.sh"
TAGS=${1:-"MO00 MO"}; LEVELS=${2:-"128 192 256"}
TRACK=${TRACK:-0}
OUT=${OUT:-"${WORK:-${TMPDIR:-/tmp}/exp-rs-msg-only}/eq"}
mkdir -p "$OUT"
V=$REPO/vendor/hqc-ref/src
S=$REPO/experiments/dropped/snapshots/reed_solomon_pre_msgonly
declare -A VAR=([128]=hqc-1 [192]=hqc-3 [256]=hqc-5)
case $TRACK in
  0) RS=$S/reed_solomon_scalar.c; FFT=$V/common/fft.c; M=rv64gc_zbc ;;
  1) RS=$S/reed_solomon_rvv.c;    FFT=$V/common/fft.c; M=rv64gcv_zbc_zba ;;
  2) RS=$S/reed_solomon_zvbc.c;   FFT=$S/fft_zvbc.c; M=rv64gcv_zbc_zba_zvbc_zvbb ;;
  *) echo "bad TRACK=$TRACK" >&2; exit 2 ;;
esac
ARCH=()
if [[ -n ${MARCH:-} ]]; then ARCH=(-march="$MARCH" -mabi=lp64d)
elif [[ $(uname -m) == riscv64 ]]; then ARCH=(-march="$M" -mabi=lp64d)
elif [[ $TRACK != 0 ]]; then echo "TRACK=$TRACK needs a riscv64 host" >&2; exit 2
fi
rc=0
for T in $TAGS; do
  [[ $T == MOV && $TRACK == 0 ]] && { echo "$T: needs TRACK=1 or 2"; continue; }
  for L in $LEVELS; do
    bin=$OUT/eq_${T}_t${TRACK}_$L
    gcc -O2 -Wall -Wno-unused-function -fno-tree-vectorize "${ARCH[@]}" \
      -DSECURITY_LEVEL=$L -DHQC_$L -DEQ_N=${EQ_N:-400} \
      -I"$V/common/${VAR[$L]}" -I"$V/ref/${VAR[$L]}" -I"$V/ref" -I"$V/common" -I"$REPO/src/common" \
      -DRS_TRACK=$TRACK "-DRS_SHIPPED_SRC=\"$RS\"" ${CFG[$T]} \
      "$E/eqcheck.c" "$E/reed_solomon_msgonly.c" "$REPO/src/common/gf.c" \
      "$FFT" "$V/common/crypto_memset.c" -o "$bin"
    echo -n "$T track $TRACK: "; "$bin" || rc=1
  done
done
exit $rc
