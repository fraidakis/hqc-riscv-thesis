#!/usr/bin/env bash
# gem5_tiers_build.sh TAG LEVEL  (from the root of a HEAD snapshot)
#   Shipped Tier 1/2/3 at HEAD, kem_split harness (EXP-t3t2-attrib), no Zvbb.
#   T1    scalar_zb  : karatsuba_zbc + scalar RM/RS, rv64gc_zbc (no LTO: --wrap needs it)
#   T1lto scalar_zb  : same, -flto (historical: LTO left Makefile.hw on 2026-12-14, EXP-lto); _plain only
#   T2    vector_rvv : karatsuba_rvv + RVV RM + scalar RS, rv64gcv_zbc_zba
#   T3    vector_zvk : karatsuba_zvbc (fused Zvbc/Comba) + RVV RM + scalar RS, rv64gcv_zbc_zba_zvbc
#   T3RW  the row-wise Zvbc leaf (vector_zvk before EXP-zvbc-comba, the first Zvbc design;
#         experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/) + RVV RM + scalar RS,
#         rv64gcv_zbc_zba_zvbc, for the paper's row-wise vs RVV-step comparison
#   REF   scalar_ref : vendor sources only, rv64gc, -falign-loops=32 (= Makefile.hw scalar_ref);
#                      FFT wrapped in the split
#
#   ZVBC_VLEN=128|512 (T3/T3RW only): fused leaf shapes for that VLEN (-DHQC_ZVBC_VLEN),
#         output out/T3v<VLEN>_L<L>_*; run it with VLEN=<VLEN> gem5_run.sh. T2 is VLA,
#         so one T2 binary serves every VLEN. Default: 256, the K3's VLEN.
#
#   Compiler: build on cloudv with the K3's native GCC 15.2
#   (CC=gcc OBJDUMP=objdump READELF=readelf), whose default -mtune is spacemit-x100,
#   then copy out/ to kronos. The static glibc binaries run under gem5 SE, and gem5 and
#   the K3 then execute the same machine code. The kronos cross-GCC 16.1 has no
#   spacemit-x100 tune and defaults to rocket. With sched1 on (the Tier 2 n >= 10 Comba
#   leaves, HQC_RVV_LEAF_SCHED=3), rocket tuning adds ~350 mv per leaf: n14/n15 grow
#   from 927/1052 to 1319/1466 instructions, and the HQC-256 Tier 2 polymul from 4.94M to
#   6.68M instructions per KEM (GCC 15.2 with -mtune=rocket gives the same bloat, so
#   it is the tuning, not the GCC version). The script refuses any other default
#   tune unless MTUNE=<cpu> is given explicitly.
set -euo pipefail
cd "$(dirname "$0")/../.."
D=experiments/EXP-t3t2-attrib
TAG=$1; L=$2
CC=${CC:-riscv64-linux-gnu-gcc}; OBJDUMP=${OBJDUMP:-riscv64-linux-gnu-objdump}
DEF_TUNE=$($CC -Q --help=target 2>/dev/null | awk '$1 == "-mtune=PROCESSOR" {print $2}')
if [[ -n ${MTUNE:-} ]]; then TUNEF="-mtune=$MTUNE"
elif [[ $DEF_TUNE == spacemit-x100 ]]; then TUNEF=""
else echo "ERROR: $CC defaults to -mtune='${DEF_TUNE:-?}', not spacemit-x100 (the K3 build)." \
          "Build with the K3's GCC on cloudv, or set MTUNE explicitly." >&2; exit 1
fi
case $L in 128) VD=hqc-1;; 192) VD=hqc-3;; 256) VD=hqc-5;; esac
R=vendor/hqc-ref
DV="src/decode/reed_muller_rvv.c src/decode/reed_solomon_scalar.c"
DSC="src/decode/reed_muller_scalar.c src/decode/reed_solomon_scalar.c"
GF=src/common/gf.c; PKE=src/hqc.c; VEC=src/vector.c
LTO=""; ONLY_PLAIN=0; KEC=src/common/fips202_zbb.c; NOFFT=-DSPLIT_NO_FFT=1; XW=""
case $TAG in
  T1)    M=rv64gc_zbc;           P=src/mult/karatsuba_zbc/gf2x_clmul.c;   X=""; DS=$DSC ;;
  T1lto) M=rv64gc_zbc;           P=src/mult/karatsuba_zbc/gf2x_clmul.c;   X=""; DS=$DSC; LTO=-flto; ONLY_PLAIN=1 ;;
  T2)    M=rv64gcv_zbc_zba;      P=src/mult/karatsuba_rvv/gf2x_clmul.c;   X=""; DS=$DV ;;
  T3)    M=rv64gcv_zbc_zba_zvbc; P=src/mult/karatsuba_zvbc/gf2x_vclmul.c; X="-DHQC_POLYMUL_ZVBC=1"; DS=$DV ;;
  T3RW)  M=rv64gcv_zbc_zba_zvbc; P=experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/gf2x_vclmul.c
         X="-DHQC_POLYMUL_ZVBC=1"; DS=$DV ;;
  REF)   M=rv64gc;               P=$R/src/ref/gf2x.c;                    X="-falign-loops=32"
         GF=$R/src/ref/gf.c; PKE=$R/src/ref/hqc.c; VEC=$R/src/ref/vector.c
         DS="$R/src/ref/reed_muller.c $R/src/ref/reed_solomon.c $R/src/common/fft.c"
         KEC=$R/lib/fips202/fips202.c; NOFFT=""; XW="fft fft_retrieve_error_poly" ;;
  *) echo "unknown tag $TAG" >&2; exit 1 ;;
esac
OTAG=$TAG
if [[ -n ${ZVBC_VLEN:-} && $ZVBC_VLEN != 256 ]]; then
  [[ $TAG == T3 || $TAG == T3RW ]] || { echo "ZVBC_VLEN applies to T3/T3RW only" >&2; exit 1; }
  X+=" -DHQC_ZVBC_VLEN=$ZVBC_VLEN"; OTAG=${TAG}v$ZVBC_VLEN
fi
INC="-I$R/src/common/$VD -I$R/src/common -I$R/src/ref/$VD -I$R/src/ref -I$R/lib/fips202 -Isrc/common -Iinclude -I$D"
CF="-O3 $TUNEF -static -march=$M -mabi=lp64d -fno-tree-vectorize -DSECURITY_LEVEL=$L -DHQC_$L -DHQC_PLATFORM_HW=1 -DHQC_BENCH_MODE=1 $NOFFT $X"
KEM="$R/src/common/kem.c $R/src/common/crypto_memset.c $R/src/ref/parsing.c $GF $PKE \
$R/src/common/code.c $R/src/common/symmetric.c $VEC src/common/randombytes.c $KEC $P $DS"
WRAP="vect_mul reed_muller_decode reed_solomon_decode code_encode xof_init xof_get_bytes hash_g hash_h hash_i hash_j \
vect_sample_fixed_weight1 vect_sample_fixed_weight2 vect_set_random $XW"
WRAPF=""; DEFS=""; for s in $WRAP; do WRAPF+=" -Wl,--wrap=$s"; DEFS+=" -Wl,--defsym=__real_$s=$s"; done
mkdir -p out; O=out/${OTAG}_L${L}; STR=out/gem5_scalar_str_${OTAG}_${L}.o
$CC -O2 -march=$M -mabi=lp64d -fno-builtin -fno-tree-loop-distribute-patterns -fno-tree-vectorize -c $D/gem5_scalar_str.c -o $STR
BINS=${O}_plain
[[ $ONLY_PLAIN == 1 ]] || { $CC $CF $INC -DSPLIT_GEM5=1 -DSPLIT_TAG=\"$TAG\" $D/kem_split.c $KEM $STR $WRAPF -o ${O}_split; BINS="${O}_split $BINS"; }
$CC $CF $LTO $INC -DSPLIT_GEM5=1 -DSPLIT_TAG=\"$TAG\" $D/kem_split.c $KEM $STR -o ${O}_plain $DEFS
for b in $BINS; do
  nzvbb=$($OBJDUMP -d $b | grep -cE '\s(vandn|vbrev|vrev8|vclz|vctz|vcpop\.v|vrol|vror|vwsll)' || true)
  printf '%s vclmul=%s clmul=%s zvbb=%s\n' $b "$($OBJDUMP -d $b | grep -c vclmul || true)" "$($OBJDUMP -d $b | grep -cwE 'clmul|clmulh' || true)" $nzvbb
  [[ $nzvbb == 0 ]] || { echo "ERROR: Zvbb in $b" >&2; exit 1; }
  if ${READELF:-riscv64-linux-gnu-readelf} -s $b | grep -qE ' __(str(len|n?cmp|r?chr|cpy)|memchr)_vector$'; then
    echo "ERROR: glibc vle*ff string function in $b" >&2; exit 1; fi
done
