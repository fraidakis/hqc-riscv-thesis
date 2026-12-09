#!/usr/bin/env bash
# gem5_build.sh TAG LEVEL   (run on kronos from the synced repo root)
#   Static Linux binaries for gem5 SE, riscv64-linux-gnu-gcc (16.1), -O3,
#   -fno-tree-vectorize, no Zvbb in -march (gem5 does not implement it):
#     out/<TAG>_L<L>_split  kem_split (SPLIT_GEM5, --wrap; m5 dump per component region)
#     out/<TAG>_L<L>_plain  kem_split without --wrap (one region per KEM op)
#     out/<TAG>_L<L>_node   node_probe (NODE_GEM5)
#   HQC_BENCH_MODE=1 (same fixed-pattern randombytes as the K3 bench).
#   gem5_scalar_str.c replaces glibc's vle*ff string functions (gem5 issue #3847:
#   stale fault-only-first state makes them spin with vl = 0); see that file.
set -euo pipefail
cd "$(dirname "$0")/../.."
D=experiments/EXP-t3t2-attrib
TAG=$1; L=$2
CC=${CC:-riscv64-linux-gnu-gcc}
OBJDUMP=${OBJDUMP:-riscv64-linux-gnu-objdump}
case $L in 128) VD=hqc-1;; 192) VD=hqc-3;; 256) VD=hqc-5;; esac
R=vendor/hqc-ref
V_M=rv64gcv_zbc_zbb_zba_zbs
Z_M=rv64gcv_zbc_zbb_zba_zbs_zvbc
LEAF="-DHAS_SCALAR_LEAF=1"
case $TAG in
  T2)    M=$V_M; P=src/mult/karatsuba_rvv/gf2x_clmul.c; X=""; DEC=rvv ;;
  Hdec)  M=$Z_M; P=src/mult/karatsuba_rvv/gf2x_clmul.c; X=""; DEC=zvbc ;;
  T2ns)  M=$V_M; P=experiments/EXP-zvbc-fused-node/t2_nosched.c; X=""; DEC=rvv ;;
  Hdecns) M=$Z_M; P=experiments/EXP-zvbc-fused-node/t2_nosched.c; X=""; DEC=zvbc ;;
  T3par) M=$Z_M; P=src/mult/karatsuba_zvbc/gf2x_vclmul.c; X="-DHQC_POLYMUL_ZVBC=1"; DEC=zvbc; LEAF="-DHAS_VCLMUL_LEAF=1" ;;
  T3C)   M=$Z_M; P=experiments/EXP-zvbc-leaf-regacc/gf2x_vclmul.c; X="-DHQC_POLYMUL_ZVBC=1 -DREGACC_MODE=3"; DEC=zvbc; LEAF="-DHAS_VCLMUL_LEAF=1" ;;
  *)     line=$(grep -E "^$TAG\|" "${XCFG:-$D/xcfg.txt}" | head -1)
         [[ -n $line ]] || { echo "unknown tag $TAG" >&2; exit 1; }
         IFS='|' read -r _ P xf LEAF DEC <<<"$line"
         M=$Z_M; X="-DHQC_POLYMUL_ZVBC=1 $xf" ;;
esac
case $DEC in
  rvv)  DS="src/decode/reed_muller_rvv.c src/decode/reed_solomon_rvv.c $R/src/common/fft.c" ;;
  zvbc) DS="src/decode/reed_muller_rvv.c src/decode/reed_solomon_zvbc.c src/decode/fft_zvbc.c" ;;
esac
INC="-I$R/src/common/$VD -I$R/src/common -I$R/src/ref/$VD -I$R/src/ref -I$R/lib/fips202 -Isrc/common -Iinclude -I$D"
CF="-O3 -static -march=$M -mabi=lp64d -fno-tree-vectorize -DSECURITY_LEVEL=$L -DHQC_$L -DHQC_PLATFORM_HW=1 -DHQC_BENCH_MODE=1 $X"
KEM="$R/src/common/kem.c $R/src/common/crypto_memset.c $R/src/ref/parsing.c src/common/gf.c src/hqc.c \
$R/src/common/code.c $R/src/common/symmetric.c src/vector.c src/common/randombytes.c $R/lib/fips202/fips202.c $P $DS"
WRAP="vect_mul reed_muller_decode reed_solomon_decode fft fft_retrieve_error_poly code_encode \
xof_init xof_get_bytes hash_g hash_h hash_i hash_j vect_sample_fixed_weight1 vect_sample_fixed_weight2 vect_set_random"
WRAPF=""; for s in $WRAP; do WRAPF+=" -Wl,--wrap=$s"; done
mkdir -p out
O=out/${TAG}_L${L}
STR=out/gem5_scalar_str.o
$CC -O2 -march=$M -mabi=lp64d -fno-builtin -fno-tree-loop-distribute-patterns -fno-tree-vectorize \
    -c $D/gem5_scalar_str.c -o $STR
KEM="$KEM $STR"
$CC $CF $INC -DSPLIT_GEM5=1 -DSPLIT_TAG=\"$TAG\" $D/kem_split.c $KEM $WRAPF -o ${O}_split
# plain: same driver, wrappers compiled but not linked in (no --wrap) -> __wrap_* unused
$CC $CF $INC -DSPLIT_GEM5=1 -DSPLIT_TAG=\"$TAG\" $D/kem_split.c $KEM -o ${O}_plain \
    -Wl,--defsym=__real_vect_mul=vect_mul -Wl,--defsym=__real_reed_muller_decode=reed_muller_decode \
    -Wl,--defsym=__real_reed_solomon_decode=reed_solomon_decode -Wl,--defsym=__real_fft=fft \
    -Wl,--defsym=__real_fft_retrieve_error_poly=fft_retrieve_error_poly -Wl,--defsym=__real_code_encode=code_encode \
    -Wl,--defsym=__real_xof_init=xof_init -Wl,--defsym=__real_xof_get_bytes=xof_get_bytes \
    -Wl,--defsym=__real_hash_g=hash_g -Wl,--defsym=__real_hash_h=hash_h -Wl,--defsym=__real_hash_i=hash_i \
    -Wl,--defsym=__real_hash_j=hash_j -Wl,--defsym=__real_vect_sample_fixed_weight1=vect_sample_fixed_weight1 \
    -Wl,--defsym=__real_vect_sample_fixed_weight2=vect_sample_fixed_weight2 \
    -Wl,--defsym=__real_vect_set_random=vect_set_random
$CC $CF $INC -DNODE_GEM5=1 $LEAF -DPOLY_SRC=\"$PWD/$P\" -DNODE_TAG=\"$TAG\" $D/node_probe.c $STR -o ${O}_node
for b in ${O}_split ${O}_plain ${O}_node; do
    nzvbb=$($OBJDUMP -d $b | grep -cE '\s(vandn|vbrev|vrev8|vclz|vctz|vcpop\.v|vrol|vror|vwsll)' || true)
    printf '%s  vclmul=%s clmul=%s zvbb=%s\n' "$b" "$($OBJDUMP -d $b | grep -c vclmul || true)" \
        "$($OBJDUMP -d $b | grep -cwE 'clmul|clmulh' || true)" "$nzvbb"
    [[ $nzvbb == 0 ]] || { echo "ERROR: Zvbb instructions in $b" >&2; exit 1; }
    # glibc's vle*ff users must not be linked in (gem5 issue #3847)
    if ${READELF:-riscv64-linux-gnu-readelf} -s $b | grep -qE ' __(str(len|n?cmp|r?chr|cpy)|memchr)_vector$'; then
        echo "ERROR: glibc vector string function (vle*ff) linked into $b" >&2; exit 1
    fi
done
