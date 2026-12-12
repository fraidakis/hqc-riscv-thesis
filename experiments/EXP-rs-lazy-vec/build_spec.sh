# build_spec.sh — EXP-rs-lazy-vec builds for scripts/bench/hw_build_fast.sh (cloudv K3).
#   scripts/bench/hw_build_fast.sh experiments/EXP-rs-lazy-vec/build_spec.sh ["TAGS"] ["LEVELS"]
# Tags are <tier>_<cfg>: T2 = vector_rvv (DECODE=rvv), T3 = vector_zvk (DECODE=zvbc).
#   SHIPPED  the vector RS decoder before the promotion (experiments/dropped/snapshots/
#            reed_solomon_pre_lazy_vec/reed_solomon_<track>.c), via the same overrides
#   PROM     the promoted build: src/decode/reed_solomon_scalar.c (= a plain Makefile.hw build)
#   LZ<m>    experiments/EXP-rs-lazy-vec/src/reed_solomon_<track>.c with RS_LAZY=<m>
#            (bit mask: 1 syndromes, 2 msg evals, 4 z poly; LZ7 = all three Tier 1 stages)
# The RS file is swapped in both the KEM chain and the decode bench through command-line
# overrides (Makefile.hw unchanged); RM file unchanged. No LTO: the vector KEMs and their
# decode benches are both built without it, so the decode bench matches the KEM build.
E=experiments/EXP-rs-lazy-vec
SPEC_OUT_ROOT=${BUILD_ROOT:-build-rslazyvec}
SPEC_TAGS="T2_SHIPPED T2_LZ1 T2_LZ2 T2_LZ4 T2_LZ7 T2_PROM T3_SHIPPED T3_LZ1 T3_LZ2 T3_LZ4 T3_LZ7 T3_PROM"
SPEC_KINDS="decode kem"
SPEC_N_ITER=1000; SPEC_N_WARMUP=50

spec_tag_ok() { [[ " $SPEC_TAGS " == *" $1 "* ]]; }
spec_make() {
  local T=$1 C=${1#*_} RM=src/decode/reed_muller_rvv.c F X DX=-fno-tree-vectorize
  case $T in
    T2_*) MK=(POLYMUL=vector_rvv DECODE=rvv); F=rvv; X=-fno-tree-vectorize ;;
    T3_*) MK=(POLYMUL=vector_zvk DECODE=zvbc); F=zvbc; X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize" ;;
  esac
  local RS=experiments/dropped/snapshots/reed_solomon_pre_lazy_vec/reed_solomon_$F.c defs=""
  case $C in
    PROM) RS=src/decode/reed_solomon_scalar.c ;;
    LZ*)  RS=$E/src/reed_solomon_$F.c; defs="-DRS_LAZY=${C#LZ}" ;;
  esac
  MK+=("KEM_DECODE_SOURCES=$RM $RS"
       "DECODE_SOURCES=tests/bench/bench_decode.c vendor/hqc-ref/src/common/crypto_memset.c src/common/gf.c $RM $RS"
       "EXTRA_CFLAGS=$X $defs"
       "DECODE_EXTRA_CFLAGS=$DX $defs")
}
spec_outdir() { echo $SPEC_OUT_ROOT/$1; }
spec_post() {  # T L O: native eqcheck of the tag's RS decoder against the snapshot (track march)
  local T=$1 L=$2 O=$3 C=${1#*_} F
  [[ $C == LZ* ]] || { echo "built $T L$L"; return; }
  case $T in T2_*) F=rvv ;; T3_*) F=zvbc ;; esac
  echo "built $T L$L rs: $(OUT=$O/eq EQ_N=200 CFG=-DRS_LAZY=${C#LZ} $E/run_eqcheck.sh $F "$L" 2>&1 | tail -1)"
}
