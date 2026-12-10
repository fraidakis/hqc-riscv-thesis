# build_spec.sh: EXP-zkt-march builds for scripts/bench/hw_build_fast.sh.
# Before/after the Zkt-safe -march change, per tier:
#   T<n>B  the previous configuration, rebuilt through Makefile.hw overrides:
#          _zbb_zbs (+ _zba on the vector tracks) in every -march, vendor
#          fips202.c at that march, vector_zvk without -fno-tree-vectorize,
#          the old decode-bench marches, and the decoder sources from before
#          the change (*_pre.c: find_peaks without its barrier, RS with
#          (i + k) % PARAM_DELTA). Tier 3's decoder sources did not change.
#   T<n>N  Makefile.hw as it is now (no Zbb/Zbs, Keccak via fips202_zbb.c).
# Tier 1 = scalar_zb, Tier 2 = vector_rvv, Tier 3 = vector_zvk.
E=experiments/EXP-zkt-march
SPEC_OUT_ROOT=${BUILD_ROOT:-build-zkt}
SPEC_TAGS="T1B T1N T2B T2N T3B T3N"
SPEC_KINDS="mul kem keccak decode"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

ZKT_VENDOR=vendor/hqc-ref
T1B_RM="$E/reed_muller_scalar_pre.c $E/reed_solomon_scalar_pre.c $ZKT_VENDOR/src/common/fft.c"
T2B_RM="src/decode/reed_muller_rvv.c $E/reed_solomon_rvv_pre.c $ZKT_VENDOR/src/common/fft.c"
DEC_BENCH="tests/bench/bench_decode.c $ZKT_VENDOR/src/common/crypto_memset.c src/common/gf.c"

spec_tag_ok() { [[ $1 =~ ^T[123][BN]$ ]]; }
spec_make() {
  case $1 in
    T1N) MK=(POLYMUL=scalar_zb DECODE=scalar_zb) ;;
    T2N) MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    T3N) MK=(POLYMUL=vector_zvk DECODE=zvbc) ;;
    T1B) MK=(POLYMUL=scalar_zb DECODE=scalar_zb MARCH=rv64gc_zbc_zbb_zbs KECCAK_ZBB=0
             DECODE_MARCH=rv64gc_zbc_zbb_zbs
             "KEM_DECODE_SOURCES=$T1B_RM"
             "DECODE_SOURCES=$DEC_BENCH $T1B_RM") ;;
    T2B) MK=(POLYMUL=vector_rvv DECODE=rvv MARCH=rv64gcv_zbc_zbb_zba_zbs KECCAK_ZBB=0
             DECODE_MARCH=rv64gcv_zbc_zbb_zbs DECODE_EXTRA_CFLAGS=
             "KEM_DECODE_SOURCES=$T2B_RM" "DECODE_SOURCES=$DEC_BENCH $T2B_RM") ;;
    T3B) MK=(POLYMUL=vector_zvk DECODE=zvbc MARCH=rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb KECCAK_ZBB=0
             EXTRA_CFLAGS=-DHQC_POLYMUL_ZVBC=1
             DECODE_MARCH=rv64gcv_zbc_zbb_zbs_zvbc DECODE_EXTRA_CFLAGS=) ;;
  esac
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
