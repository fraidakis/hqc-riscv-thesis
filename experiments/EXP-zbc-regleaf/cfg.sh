# cfg.sh — configuration table for EXP-zbc-regleaf (sourced by k3_build.sh / k3_run.sh).
# TAG -> extra -D flags for gf2x_clmul_regleaf.c. "SHIPPED" = src/ as-is, "T2" = vector_rvv,
# "AC" = src/ ablation scalar_zb_AC (word-level leaf + specialized tree, memset recomposition).
# "ACB" / "ACBL" = src/ ablation scalar_zb_ACB (row-wise leaf, = T1R) / scalar_zb_ACBL (Comba leaf,
# = SHIPPED = T1LRni since the 2026-12-09 Comba promotion).
# T2* tags (except T2 and T2S*) build Tier 2 through gf2x_rvv_regleaf.c, on top of the pre-T2LRv
# snapshot (experiments/dropped/snapshots/karatsuba_rvv_pre_comba/), so they keep their old meaning;
# T2PRE = that snapshot as-is (= the shipped vector_rvv before 2026-12-11).
# Since the T2LRv promotion (2026-12-11) "T2" = src/ vector_rvv as-is (T2LRv), and T2S<N> = the same
# source with -DHQC_RVV_LEAF_SCHED=N (0 sched1 on, 1 off in the n <= 9 leaves, 2 off TU-wide,
# 3 off TU-wide except the n >= 10 leaves).
declare -A CFG=(
  [SHIPPED]=""
  [AC]=""
  [ACB]=""
  [ACBL]=""
  [T1]="-DREGLEAF=0 -DREFINED=0"
  [T1R]="-DREFINED=1"
  [T1L]="-DREGLEAF=1 -DNOSCHED1=1"
  [T1Ls]="-DREGLEAF=1"
  [T1LR]="-DREGLEAF=1 -DREFINED=1 -DNOSCHED1=1"
  [T1LRni]="-DREGLEAF=1 -DREFINED=1 -DNOSCHED1=1 -DLEAF_NOINLINE=1"
  [T1LR8]="-DREGLEAF=1 -DREFINED=1 -DNOSCHED1=1 -DKT=8"
  [CTL8]="-DKT=8"
  [TC3_8]="-DTC3=1 -DKT=8"
  [TC3_16]="-DTC3=1 -DKT=16"
  [TC3LR8]="-DTC3=1 -DKT=8 -DREGLEAF=1 -DREFINED=1 -DNOSCHED1=1"
  [TC3LR16]="-DTC3=1 -DKT=16 -DREGLEAF=1 -DREFINED=1 -DNOSCHED1=1"
  [T1Lni]="-DREGLEAF=1 -DLEAF_NOINLINE=1"
  [T1LRsni]="-DREGLEAF=1 -DREFINED=1 -DLEAF_NOINLINE=1"
  [T1LRx]="-DREGLEAF=1 -DREFINED=1 -DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1"
  [T1LR8x]="-DREGLEAF=1 -DREFINED=1 -DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1 -DKT=8"
  [TC3LR8x]="-DTC3=1 -DKT=8 -DREGLEAF=1 -DREFINED=1 -DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1"
  [TC3LR16x]="-DTC3=1 -DKT=16 -DREGLEAF=1 -DREFINED=1 -DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1"
  [T2]=""
  [T2PRE]=""
  [T2S0]="-DHQC_RVV_LEAF_SCHED=0"
  [T2S1]="-DHQC_RVV_LEAF_SCHED=1"
  [T2S2]="-DHQC_RVV_LEAF_SCHED=2"
  [T2S3]="-DHQC_RVV_LEAF_SCHED=3"
  [T2W]="-DREGLEAF=0"
  [T2L]="-DREGLEAF=1"
  [T2Lni]="-DREGLEAF=1 -DLEAF_NOINLINE=1"
  [T2Lx]="-DREGLEAF=1 -DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1"
  [T2HW]="-DT2TREE=1"
  [T2LRs_ni]="-DT2TREE=1 -DREGLEAF=1 -DLEAF_NOINLINE=1 -DT2COMB_S=1"
  [T2LRs_x]="-DT2TREE=1 -DREGLEAF=1 -DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1 -DT2COMB_S=1"
  [T2LRv_ni]="-DT2TREE=1 -DREGLEAF=1 -DLEAF_NOINLINE=1 -DT2COMB_S=1 -DT2COMB_V=1"
  [T2LRv_x]="-DT2TREE=1 -DREGLEAF=1 -DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1 -DT2COMB_S=1 -DT2COMB_V=1"
  [T2LRa_ni]="-DT2TREE=1 -DREGLEAF=1 -DLEAF_NOINLINE=1 -DT2COMB_S=1 -DT2COMB_V=2"
  [T2LRa_x]="-DT2TREE=1 -DREGLEAF=1 -DLEAF_NOINLINE=1 -DLEAF_NOSCHED=1 -DT2COMB_S=1 -DT2COMB_V=2"
)
