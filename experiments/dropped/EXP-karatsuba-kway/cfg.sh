# cfg.sh — configuration table for EXP-karatsuba-kway (sourced by the scripts).
# TAG -> -D flags for gf2x_kway.c. SHIPPED = src/ scalar_zb as-is; K2 = the
# wrapper with the all-2-way plan (must equal SHIPPED). Plans: gen_kway.py PLANS.
declare -A CFG=(
  [SHIPPED]=""
  [K2]="-DKW_PLAN=0"
  [K3L]="-DKW_PLAN=1"
  [K3M]="-DKW_PLAN=2"
  [K5]="-DKW_PLAN=3"
  [K3LM]="-DKW_PLAN=4"
)
