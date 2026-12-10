# cfg.sh — configuration table for EXP-rm-swar (sourced by run_sim.sh / build_spec.sh).
# TAG -> -D flags for reed_muller_swar.c. SHIPPED = src/ as-is (scalar_zb, scalar RM/RS);
# RM00 = the wrapper with both changes off (must equal SHIPPED).
declare -A CFG=(
  [SHIPPED]=""
  [RM00]="-DRM_SWAR=0 -DRM_KEYPEAKS=0"
  [RMP]="-DRM_SWAR=0 -DRM_KEYPEAKS=1"
  [RMS]="-DRM_SWAR=1 -DRM_KEYPEAKS=0"
  [RMSP]="-DRM_SWAR=1 -DRM_KEYPEAKS=1"
)
