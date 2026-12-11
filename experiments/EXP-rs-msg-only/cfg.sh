# cfg.sh — configuration table for EXP-rs-msg-only (sourced by run_sim.sh / run_eqcheck.sh).
# TAG -> -D flags for reed_solomon_msgonly.c. SHIPPED = src/ as-is;
# MO00 = the wrapper with decode = shipped (must equal SHIPPED).
# MO = message-only, scalar gf_mul evaluation (all tracks);
# MOV = message-only, RVV bit-sliced evaluation (vector_rvv / vector_zvk only).
declare -A CFG=(
  [SHIPPED]=""
  [MO00]="-DRS_MSGONLY=0"
  [MO]="-DRS_MSGONLY=1"
  [MOV]="-DRS_MSGONLY=2"
)
# Variants each tag applies to (MOV needs RVV).
declare -A CFG_VARIANTS=(
  [SHIPPED]="scalar_zb vector_rvv vector_zvk"
  [MO00]="scalar_zb vector_rvv vector_zvk"
  [MO]="scalar_zb vector_rvv vector_zvk"
  [MOV]="vector_rvv vector_zvk"
)
