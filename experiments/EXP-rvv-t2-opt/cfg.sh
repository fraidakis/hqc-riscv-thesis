# cfg.sh — EXP-rvv-t2-opt configuration table (sourced by k3_build.sh / k3_run.sh).
# TAG -> extra -D flags for gf2x_rvv_t2opt.c (Tier 2: POLYMUL=vector_rvv, DECODE=rvv).
# Suffix x = leaves out of line + sched1 off in them; ni = leaves out of line.
# Reference tags (T2, T2LRv_x, T2LRv_ni, TC3LR16x) are the EXP-zbc-regleaf
# builds in build-opt/ and are not listed here.
X="-DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1"
NI="-DLEAF_NOINLINE=1"
declare -A CFG=(
  # Phase 1: baseline reproduction + cheap sweeps
  [U0x]="$X"
  [U0ni]="$NI"
  [Uc1x]="$X -DT2CLM=m1"
  [Uc4x]="$X -DT2CLM=m4"
  [Up2x]="$X -DT2PLM=m2"
  [Upfx]="$X -DT2PREPF=1"
  [Uh0x]="$X -DT2HYB=0"
  [Uh20x]="$X -DT2HYB=20"
  [Uh36x]="$X -DT2HYB=36"
  [Uh71x]="$X -DT2HYB=71"
  [Urx]="$X -DT2RED=1"
  [Uax]="$X -DACCMID=1"
  [Uani]="$NI -DACCMID=1"
  # Phase 2: Toom-3 on Tier 2
  [S16x]="$X -DTC3=1"
  [S16ni]="$NI -DTC3=1"
  [V16x]="$X -DTC3=2"
  [V16ni]="$NI -DTC3=2"
  [V16m1x]="$X -DTC3=2 -DT2TLM=m1"
  [V16m4x]="$X -DTC3=2 -DT2TLM=m4"
  [V8x]="$X -DTC3=2 -DKT=8"
  [V8ni]="$NI -DTC3=2 -DKT=8"
)
# Probe-only (timing of the Toom layer; results are wrong, never eqchecked/timed in k3_run)
NI16="$NI -DTC3=2"
CFG+=(
  [P_nomul]="$NI16 -DTC3_NOMUL=1"
  [P_nomul_s1]="$NI16 -DTC3_NOMUL=1 -DTC3_SKIP=1"
  [P_nomul_s2]="$NI16 -DTC3_NOMUL=1 -DTC3_SKIP=2"
  [P_nomul_s4]="$NI16 -DTC3_NOMUL=1 -DTC3_SKIP=4"
  [P_nomul_s8]="$NI16 -DTC3_NOMUL=1 -DTC3_SKIP=8"
  [P_nomul_s16]="$NI16 -DTC3_NOMUL=1 -DTC3_SKIP=16"
  [P_nomul_all]="$NI16 -DTC3_NOMUL=1 -DTC3_SKIP=31"
)
# Session 2: branch-free fused Toom (TC3=3), software-pipelined RVV passes (T2VPIPE)
CFG+=(
  [W16x]="$X -DTC3=3"
  [W16ni]="$NI -DTC3=3"
  [W16px]="$X -DTC3=3 -DT2VPIPE=1"
  [W16pni]="$NI -DTC3=3 -DT2VPIPE=1"
  [W16prni]="$NI -DTC3=3 -DT2VPIPE=1 -DT2RED=1"
  [W16m4pni]="$NI -DTC3=3 -DT2VPIPE=1 -DT2TLM=m4"
  [U0px]="$X -DT2VPIPE=1"
  [U0pni]="$NI -DT2VPIPE=1"
  [U0prni]="$NI -DT2VPIPE=1 -DT2RED=1"
  # probe-only leaf row-block sweep
  [Lmp17]="$NI -DLEAVES_MP=17"
  [Lmp21]="$NI -DLEAVES_MP=21"
  [Lmp24]="$NI -DLEAVES_MP=24"
  [Lmp26]="$NI -DLEAVES_MP=26"
  [Lmp24x]="$X -DLEAVES_MP=24"
)
CFG+=(
  [W16pm]="-DLEAF_MIX=1 -DTC3=3 -DT2VPIPE=1"
  [W16prm]="-DLEAF_MIX=1 -DTC3=3 -DT2VPIPE=1 -DT2RED=1"
  [U0pm]="-DLEAF_MIX=1 -DT2VPIPE=1"
  [U0prm]="-DLEAF_MIX=1 -DT2VPIPE=1 -DT2RED=1"
)
CFG+=(
  [P3_nomul]="-DLEAF_MIX=1 -DTC3=3 -DT2VPIPE=1 -DT2RED=1 -DTC3_NOMUL=1"
  [P3_nomul_all]="-DLEAF_MIX=1 -DTC3=3 -DT2VPIPE=1 -DT2RED=1 -DTC3_NOMUL=1 -DTC3_SKIP=31"
)
# Session 3: TC3=4 (min-traffic Toom), all-vector bottom with pipelining, ACCMID
CFG+=(
  [Y16prm]="-DLEAF_MIX=1 -DTC3=4 -DT2VPIPE=1 -DT2RED=1"
  [Y16prm_h0]="-DLEAF_MIX=1 -DTC3=4 -DT2VPIPE=1 -DT2RED=1 -DT2HYB=0"
  [Y16prm_acc]="-DLEAF_MIX=1 -DTC3=4 -DT2VPIPE=1 -DT2RED=1 -DACCMID=1"
  [Y16prm_m1]="-DLEAF_MIX=1 -DTC3=4 -DT2VPIPE=1 -DT2RED=1 -DT2TLM=m1"
  [Y8prm]="-DLEAF_MIX=1 -DTC3=4 -DT2VPIPE=1 -DT2RED=1 -DKT=8"
  [W16prm_h0]="-DLEAF_MIX=1 -DTC3=3 -DT2VPIPE=1 -DT2RED=1 -DT2HYB=0"
  [U0prm_h0]="-DLEAF_MIX=1 -DT2VPIPE=1 -DT2RED=1 -DT2HYB=0"
  [U0prm_acc]="-DLEAF_MIX=1 -DT2VPIPE=1 -DT2RED=1 -DACCMID=1"
  [U0prm_c1]="-DLEAF_MIX=1 -DT2VPIPE=1 -DT2RED=1 -DT2CLM=m1"
  [U0prm_c4]="-DLEAF_MIX=1 -DT2VPIPE=1 -DT2RED=1 -DT2CLM=m4"
)
# Final: per-level winner (see T2BEST in gf2x_rvv_t2opt.c)
CFG+=([FIN]="-DT2BEST=1")
