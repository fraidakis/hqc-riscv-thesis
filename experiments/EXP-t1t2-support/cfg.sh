# experiments/EXP-t1t2-support/cfg.sh — sourced; tag -> Makefile.hw overrides (MK=(...))
#
#   T1    Tier 1 as shipped (scalar_zb, LTO on: Makefile.hw default for scalar)
#   T1nl  Tier 1 with LTO=0: only for kem_split, because -Wl,--wrap does not
#         see calls the LTO plugin resolves; its KEM total shows the LTO effect
#   T2    Tier 2 as shipped (vector_rvv + RVV decoder)
#   T3    Tier 3 as shipped (vector_zvk + Zvbc decoder)
# T1/T2/T3 are the EXP-t3t2-attrib cfg.sh definitions, reused as is.
source experiments/EXP-t3t2-attrib/cfg.sh

T1T2S_TAGS="T1 T1nl T2 T3"

t1t2s_cfg() {
    case $1 in
    T1nl) cfg_set T1; MK+=(LTO=0) ;;
    T1 | T2 | T3) cfg_set "$1" ;;
    *) echo "t1t2s_cfg: unknown tag $1" >&2; return 1 ;;
    esac
}
