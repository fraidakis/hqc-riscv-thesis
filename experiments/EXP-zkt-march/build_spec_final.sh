# build_spec_final.sh: EXP-zkt-march re-measure on the final designs (2026-12-18).
# The original T<n>B tags (build_spec.sh) rebuild the pre-change decoder sources, which are
# no longer the shipped ones. These tags keep today's sources and change only the build:
#   T<n>F  the pre-Zkt build of today's sources: _zbb_zbs (+ _zba on the vector tracks) in
#          every -march, decode-bench marches likewise, and vector_zvk without
#          -fno-tree-vectorize (its Makefile.hw EXTRA_CFLAGS minus that flag). Keccak stays
#          on src/common/fips202_zbb.c (KECCAK_ZBB=1), so the word-wise absorb/squeeze
#          (EXP-keccak-scalar-opt) is in both builds and only the march differs.
#   T<n>N  Makefile.hw as shipped (the Zkt-safe marches), as in build_spec.sh.
# Tier 1 = scalar_zb, Tier 2 = vector_rvv, Tier 3 = vector_zvk.
# Build: scripts/bench/hw_build_fast.sh experiments/EXP-zkt-march/build_spec_final.sh
# Time:  experiments/EXP-zkt-march/k3_run.sh 5 "T1F T1N T2F T2N T3F T3N" "mul kem" OUT
SPEC_OUT_ROOT=${BUILD_ROOT:-build-zkt}
SPEC_TAGS="T1N T1F T2N T2F T3N T3F"
SPEC_KINDS="mul kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ $1 =~ ^T[123][NF]$ ]]; }
spec_make() {
  case $1 in
    T1N) MK=(POLYMUL=scalar_zb DECODE=scalar_zb) ;;
    T2N) MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    T3N) MK=(POLYMUL=vector_zvk DECODE=zvbc) ;;
    T1F) MK=(POLYMUL=scalar_zb DECODE=scalar_zb MARCH=rv64gc_zbc_zbb_zbs
             DECODE_MARCH=rv64gc_zbc_zbb_zbs) ;;
    T2F) MK=(POLYMUL=vector_rvv DECODE=rvv MARCH=rv64gcv_zbc_zbb_zba_zbs
             DECODE_MARCH=rv64gcv_zbc_zbb_zba_zbs) ;;
    T3F) MK=(POLYMUL=vector_zvk DECODE=zvbc MARCH=rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb
             EXTRA_CFLAGS=-DHQC_POLYMUL_ZVBC=1
             DECODE_MARCH=rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb DECODE_EXTRA_CFLAGS=) ;;
  esac
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
