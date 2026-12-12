#!/usr/bin/env bash
# gem5_build.sh TAG LEVEL  (on kronos, from the root of a snapshot of this tree)
#   EXP-t3t2-attrib/gem5_build_head.sh adapted to the current tree: Tiers 2/3 build the
#   RVV RM + the Tier 1 RS (reed_solomon_scalar.c, EXP-rs-lazy-vec), Zkt-safe marches,
#   fips202_zbb.c, no FFT. No Zvbb (gem5 lacks it). Links EXP-t3t2-attrib/gem5_scalar_str.c
#   (gem5 #3847: no glibc vle*ff string functions) and uses its kem_split.c harness.
#   Tags: T2     vector_rvv as shipped
#         T3     vector_zvk as shipped, minus _zvbb
#         T3FC   gf2x_t3.c T3_MODE=3 (fused Zvbc rows + Comba columns, sched1 off)
#         T3FCs0 the same with T3_SCHED=0 (GCC's sched1 on)
#   Builds out/<TAG>_L<L>_plain (and _split, per-region attribution). Then
#   EXP-t3t2-attrib/gem5_run.sh <TAG>_L<L>_plain ... and gem5_summarize.py.
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-zvbc-comba
D=experiments/EXP-t3t2-attrib
TAG=$1; L=$2
CC=${CC:-riscv64-linux-gnu-gcc}; OBJDUMP=${OBJDUMP:-riscv64-linux-gnu-objdump}
case $L in 128) VD=hqc-1;; 192) VD=hqc-3;; 256) VD=hqc-5;; esac
R=vendor/hqc-ref
DS="src/decode/reed_muller_rvv.c src/decode/reed_solomon_scalar.c"
case $TAG in
  T2)     M=rv64gcv_zbc_zba;      P=src/mult/karatsuba_rvv/gf2x_clmul.c;     X="" ;;
  T3)     M=rv64gcv_zbc_zba_zvbc; P=src/mult/karatsuba_zvbc/gf2x_vclmul.c;  X="-DHQC_POLYMUL_ZVBC=1" ;;
  T3FC)   M=rv64gcv_zbc_zba_zvbc; P=$E/gf2x_t3.c; X="-DHQC_POLYMUL_ZVBC=1 -DT3_MODE=3" ;;
  T3FCs0) M=rv64gcv_zbc_zba_zvbc; P=$E/gf2x_t3.c; X="-DHQC_POLYMUL_ZVBC=1 -DT3_MODE=3 -DT3_SCHED=0" ;;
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
