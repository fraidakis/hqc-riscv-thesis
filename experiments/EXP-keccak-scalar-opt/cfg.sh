# cfg.sh — configuration table for EXP-keccak-scalar-opt (sourced by the scripts).
# TAG -> -D flags for fips202_opt.c. SHIPPED = vendor fips202.c as-is;
# K00 = the copy with both switches off (must equal SHIPPED).
#   W: word-wise incremental absorb/squeeze   A/U: PQRV asm permutation (loop/unrolled)
#   S/P: C permutation with GCC pre-RA scheduling off / register-pressure aware
declare -A CFG=(
  [SHIPPED]=""
  [K00]="-DKECCAK_INC_WORD=0 -DKECCAK_PERM=0"
  [KW]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=0"
  [KA]="-DKECCAK_INC_WORD=0 -DKECCAK_PERM=1"
  [KU]="-DKECCAK_INC_WORD=0 -DKECCAK_PERM=2"
  [KWA]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=1"
  [KWU]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=2"
  [KS]="-DKECCAK_INC_WORD=0 -DKECCAK_PERM=0 -DKECCAK_PERM_SCHED=1"
  [KWS]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=0 -DKECCAK_PERM_SCHED=1"
  [KWP]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=0 -DKECCAK_PERM_SCHED=2"
  # KWS + -mtune for the permutation only (KECCAK_PERM_TUNE, session r1)
  [KWSR]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=0 -DKECCAK_PERM_SCHED=1 -DKECCAK_PERM_TUNE=1"
  [KWS7]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=0 -DKECCAK_PERM_SCHED=1 -DKECCAK_PERM_TUNE=2"
  [KWS6]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=0 -DKECCAK_PERM_SCHED=1 -DKECCAK_PERM_TUNE=3"
  [KWSZ]="-DKECCAK_INC_WORD=1 -DKECCAK_PERM=0 -DKECCAK_PERM_SCHED=1 -DKECCAK_PERM_TUNE=4"
)
# Tags whose fips202_opt.c contains RISC-V assembly (no native x86 eqcheck).
ASM_TAGS="KA KU KWA KWU"
