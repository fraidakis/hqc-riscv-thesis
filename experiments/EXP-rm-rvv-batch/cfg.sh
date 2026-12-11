# cfg.sh — configuration table for EXP-rm-rvv-batch (sourced by run_sim.sh / build_spec.sh).
# TAG -> -D flags for reed_muller_rvv_batch.c. SHIPPED = src/ as-is; RMB00 = the wrapper
# calling the shipped decoder (must equal SHIPPED); RMB = batched decoder.
declare -A CFG=(
  [SHIPPED]=""
  [RMB00]="-DRM_BATCH=0"
  [RMB]="-DRM_BATCH=1"
)
