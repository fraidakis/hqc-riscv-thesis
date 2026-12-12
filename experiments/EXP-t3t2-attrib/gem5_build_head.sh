#!/usr/bin/env bash
# gem5_build_head.sh TAG LEVEL  (on kronos, from a HEAD snapshot root)
#   gem5_build.sh adapted to the current tree: Zkt-safe marches, fips202_zbb.c,
#   message-only RS (no FFT, -DSPLIT_NO_FFT). No Zvbb (gem5 lacks it).
#   Tags: T2 = vector_rvv as shipped; T3 = vector_zvk as shipped minus _zvbb;
#         T3C = T3 with the EXP-zvbc-leaf-regacc mode C leaf.
#   Builds out/<TAG>_L<L>_split and _plain (no node probes). Run from the repo root
#   of a HEAD snapshot on kronos, then gem5_run.sh and gem5_summarize.py.
#   The RS paths are those of 9588b23 (the snapshot used); since 5c0014f2 (EXP-rs-lazy-vec)
#   Tiers 2/3 build src/decode/reed_solomon_scalar.c, the old files are in
#   experiments/dropped/snapshots/reed_solomon_pre_lazy_vec/.
set -euo pipefail
cd "$(dirname "$0")/../.."
D=experiments/EXP-t3t2-attrib
TAG=$1; L=$2
CC=${CC:-riscv64-linux-gnu-gcc}; OBJDUMP=${OBJDUMP:-riscv64-linux-gnu-objdump}
case $L in 128) VD=hqc-1;; 192) VD=hqc-3;; 256) VD=hqc-5;; esac
R=vendor/hqc-ref
case $TAG in
  T2)  M=rv64gcv_zbc_zba;       P=src/mult/karatsuba_rvv/gf2x_clmul.c; X=""; DS="src/decode/reed_muller_rvv.c src/decode/reed_solomon_rvv.c" ;;
  T3)  M=rv64gcv_zbc_zba_zvbc;  P=src/mult/karatsuba_zvbc/gf2x_vclmul.c; X="-DHQC_POLYMUL_ZVBC=1"; DS="src/decode/reed_muller_rvv.c src/decode/reed_solomon_zvbc.c" ;;
  T3C) M=rv64gcv_zbc_zba_zvbc;  P=experiments/EXP-zvbc-leaf-regacc/gf2x_vclmul.c; X="-DHQC_POLYMUL_ZVBC=1 -DREGACC_MODE=3"; DS="src/decode/reed_muller_rvv.c src/decode/reed_solomon_zvbc.c" ;;
  *) echo "unknown tag $TAG" >&2; exit 1 ;;
esac
INC="-I$R/src/common/$VD -I$R/src/common -I$R/src/ref/$VD -I$R/src/ref -I$R/lib/fips202 -Isrc/common -Iinclude -I$D"
CF="-O3 -static -march=$M -mabi=lp64d -fno-tree-vectorize -DSECURITY_LEVEL=$L -DHQC_$L -DHQC_PLATFORM_HW=1 -DHQC_BENCH_MODE=1 -DSPLIT_NO_FFT=1 $X"
KEM="$R/src/common/kem.c $R/src/common/crypto_memset.c $R/src/ref/parsing.c src/common/gf.c src/hqc.c \
$R/src/common/code.c $R/src/common/symmetric.c src/vector.c src/common/randombytes.c src/common/fips202_zbb.c $P $DS"
WRAP="vect_mul reed_muller_decode reed_solomon_decode code_encode xof_init xof_get_bytes hash_g hash_h hash_i hash_j \
vect_sample_fixed_weight1 vect_sample_fixed_weight2 vect_set_random"
WRAPF=""; DEFS=""; for s in $WRAP; do WRAPF+=" -Wl,--wrap=$s"; DEFS+=" -Wl,--defsym=__real_$s=$s"; done
mkdir -p out; O=out/${TAG}_L${L}; STR=out/gem5_scalar_str_${TAG}_${L}.o
$CC -O2 -march=$M -mabi=lp64d -fno-builtin -fno-tree-loop-distribute-patterns -fno-tree-vectorize -c $D/gem5_scalar_str.c -o $STR
$CC $CF $INC -DSPLIT_GEM5=1 -DSPLIT_TAG=\"$TAG\" $D/kem_split.c $KEM $STR $WRAPF -o ${O}_split
$CC $CF $INC -DSPLIT_GEM5=1 -DSPLIT_TAG=\"$TAG\" $D/kem_split.c $KEM $STR -o ${O}_plain $DEFS
for b in ${O}_split ${O}_plain; do
  nzvbb=$($OBJDUMP -d $b | grep -cE '\s(vandn|vbrev|vrev8|vclz|vctz|vcpop\.v|vrol|vror|vwsll)' || true)
  printf '%s vclmul=%s clmul=%s zvbb=%s\n' $b "$($OBJDUMP -d $b | grep -c vclmul || true)" "$($OBJDUMP -d $b | grep -cwE 'clmul|clmulh' || true)" $nzvbb
  [[ $nzvbb == 0 ]] || { echo "ERROR: Zvbb in $b" >&2; exit 1; }
  if ${READELF:-riscv64-linux-gnu-readelf} -s $b | grep -qE ' __(str(len|n?cmp|r?chr|cpy)|memchr)_vector$'; then
    echo "ERROR: glibc vle*ff string function in $b" >&2; exit 1; fi
done
