# build_spec.sh — EXP-rs-ibm builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-rs-ibm/build_spec.sh ["TAGS"] ["LEVELS"]
# Tags are <tier>_<cfg>: T1 = scalar_zb (DECODE=scalar_zb), T2 = vector_rvv (DECODE=rvv),
# T3 = vector_zvk (DECODE=zvbc).
#   SHIPPED  the RS decoder before the promotion (experiments/dropped/snapshots/
#            reed_solomon_pre_ibm/), via the same overrides; since the promotion a
#            plain Makefile.hw build is IBM2
#   IBM1     T3: inversion-free Zvbc BM (RS_IBM=1)
#   IBM2     inversion-free BM with Zbc clmul and lazy reduction (RS_IBM=2,
#            compute_elp_zbc in src/rs_elp_zbc.h), every tier
# IBM tags swap the RS file for experiments/EXP-rs-ibm/src/reed_solomon_<track>.c in both
# the KEM chain and the decode bench (RM file unchanged), via command-line overrides
# (Makefile.hw unchanged). The RS_IBM macro goes to EXTRA_CFLAGS / DECODE_EXTRA_CFLAGS next
# to each variant's own flags, which a command-line override would otherwise drop.
E=experiments/EXP-rs-ibm
SPEC_OUT_ROOT=${BUILD_ROOT:-build-rsibm}
SPEC_TAGS="T1_SHIPPED T1_IBM2 T2_SHIPPED T2_IBM2 T3_SHIPPED T3_IBM1 T3_IBM2"
SPEC_KINDS="decode kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  local T=$1 C=${1#*_} RM F X DX=""
  case $T in
    T1_*) MK=(POLYMUL=scalar_zb DECODE=scalar_zb); RM=src/decode/reed_muller_scalar.c; F=scalar
          X=-fno-tree-vectorize ;;
    T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv); RM=src/decode/reed_muller_rvv.c; F=rvv
          X=-fno-tree-vectorize; DX=-fno-tree-vectorize ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc); RM=src/decode/reed_muller_rvv.c; F=zvbc
          X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize"; DX=-fno-tree-vectorize ;;
  esac
  local RS=experiments/dropped/snapshots/reed_solomon_pre_ibm/reed_solomon_$F.c defs=""
  [[ $C == SHIPPED ]] || { RS=$E/src/reed_solomon_$F.c; defs="-DRS_IBM=${C#IBM}"; }
  MK+=("KEM_DECODE_SOURCES=$RM $RS"
       "DECODE_SOURCES=tests/bench/bench_decode.c vendor/hqc-ref/src/common/crypto_memset.c src/common/gf.c $RM $RS"
       "EXTRA_CFLAGS=$X $defs"
       "DECODE_EXTRA_CFLAGS=$DX $defs")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: native eqcheck of the tag's RS decoder against src/decode (track march)
  local T=$1 L=$2 O=$3 C=${1#*_} F
  [[ $C == SHIPPED ]] && { echo "built $T L$L"; return; }
  case $T in T1_*) F=scalar ;; T2_*) F=rvv ;; T3_*) F=zvbc ;; esac
  echo "built $T L$L rs: $(OUT=$O/eq EQ_N=200 CFG=-DRS_IBM=${C#IBM} $E/run_eqcheck.sh $F "$L" 2>&1 | tail -1)"
}
