# cfg.sh — tag -> Makefile.hw overrides (build_spec.sh, check.sh). Sets MK and POLY.
# Tags are <tier>_<cfg>: T1 = scalar_zb, T2 = vector_rvv, T3 = vector_zvk.
#   SHIPPED  plain Makefile.hw build
#   OFF      the experiment's file copies, both switches off: must equal SHIPPED (noise control)
#   BAR      value barriers on the secret masks (barrett_reduce, swar_set, z poly, ELP)
#   CLR      secret stack buffers of the samplers and the RS decoder cleared
#   BOTH     BAR + CLR
#   ALL      BOTH + the stack frame of vect_mul cleared after every multiplication
E=experiments/EXP-ct-hardening
cfg_make() {
  local C=${1#*_} H RM M
  case $1 in
    T1_*) POLY=scalar_zb;  MK=(POLYMUL=scalar_zb DECODE=scalar_zb); RM=src/decode/reed_muller_scalar.c; M=zbc ;;
    T2_*) POLY=vector_rvv; MK=(POLYMUL=vector_rvv DECODE=rvv);      RM=src/decode/reed_muller_rvv.c;    M=rvv ;;
    T3_*) POLY=vector_zvk; MK=(POLYMUL=vector_zvk DECODE=zvbc);     RM=src/decode/reed_muller_rvv.c;    M=zvbc ;;
  esac
  [[ $C == SHIPPED ]] && return
  H=$C; [[ $C == ALL ]] && H=BOTH
  MK+=("VECTOR_SRC=$E/tu/vector_$H.c" "KEM_DECODE_SOURCES=$RM $E/tu/rs_$H.c"
       "DECODE_SOURCES=tests/bench/bench_decode.c vendor/hqc-ref/src/common/crypto_memset.c src/common/gf.c $RM $E/tu/rs_$H.c")
  [[ $C == ALL ]] && MK+=("POLYMUL_SRC=$E/tu/mul_$M.c"
    "MUL_SOURCES=tests/bench/bench_mul.c $E/tu/mul_$M.c vendor/hqc-ref/src/common/crypto_memset.c")
  return 0
}
