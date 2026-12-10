# build_spec.sh — EXP-keccak-scalar-opt builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-keccak-scalar-opt/build_spec.sh ["TAGS"] ["LEVELS"]
# Tags are <tier>_<cfg>: T1 = scalar_zb (scalar RM/RS decoder), T2 = vector_rvv
# (rvv decoder), T3 = vector_zvk (zvbc decoder); <cfg> is a cfg.sh tag. Non-SHIPPED tags swap the vendor
# fips202.c for fips202_opt.c in the KEM chain and in the Keccak bench
# (command-line overrides, so Makefile.hw is unchanged); the cfg macros go to
# EXTRA_CFLAGS next to the variant's own -fno-tree-vectorize.
# The keccak bench sources do not depend on the tier, but -march and LTO do.
# LTO probes: T1L0_<cfg> = T1 with LTO=0, T2L1_<cfg> = T2 with LTO=1 (Makefile.hw
# defaults: LTO on for scalar variants, off for vector ones), to separate the
# -march and LTO effects on the T1/T2 difference.
E=experiments/EXP-keccak-scalar-opt
source $E/cfg.sh
SPEC_OUT_ROOT=${BUILD_ROOT:-build-keccak}
SPEC_TAGS="T1_SHIPPED T1_KW T1_KA T1_KU T1_KWA T1_KWU T2_SHIPPED T2_KW T2_KWA T2_KWU"
SPEC_KINDS="keccak kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ $1 =~ ^(T1|T2|T3|T1L0|T2L1)_(.+)$ && -v CFG[${BASH_REMATCH[2]}] ]]; }
spec_make() {
  local C=${1#*_}
  case $1 in
    T1_*)   MK=(POLYMUL=scalar_zb DECODE=scalar_zb) ;;
    T2_*)   MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    T3_*)   MK=(POLYMUL=vector_zvk DECODE=zvbc) ;;
    T1L0_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb LTO=0) ;;
    T2L1_*) MK=(POLYMUL=vector_rvv DECODE=rvv LTO=1) ;;
  esac
  [[ $C == SHIPPED ]] && return
  local X=-fno-tree-vectorize  # the variant's own EXTRA_CFLAGS (Makefile.hw)
  [[ $1 == T3_* ]] && X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize"
  MK+=("KEM_KECCAK_SOURCES=$E/fips202_opt.c"
       "KECCAK_SOURCES=tests/bench/bench_keccak.c vendor/hqc-ref/src/common/symmetric.c src/vector.c src/common/randombytes.c $E/fips202_opt.c"
       "EXTRA_CFLAGS=$X ${CFG[$C]}")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: native eqcheck of the tag's fips202_opt.c vs vendor (once, at L128)
  local T=$1 L=$2 O=$3 C=${1#*_}
  if [[ $C == SHIPPED || $L != 128 || $T != T1_* ]]; then echo "built $T L$L"; return; fi
  echo "built $T L$L eq: $(OUT=$O/eq $E/run_eqcheck.sh "$C" | tail -1)"
}
