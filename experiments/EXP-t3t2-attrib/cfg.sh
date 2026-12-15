# experiments/EXP-t3t2-attrib/cfg.sh — sourced; config tag -> Makefile.hw overrides
#
# cfg_set TAG  sets:
#   MK    array of Makefile.hw variable overrides (always used with make -B)
#   PSRC  polymul translation unit (for node_probe)
#   LEAF  node_probe leaf macros
# Only command-line overrides of Makefile.hw are used; no tracked file edits.

# The marches below are the pre-Zkt (2026-12-07) ones and are used only by the
# historical parity tags; REF/T1/T2/T3 take Makefile.hw's own (shipped) settings.
V_M=rv64gcv_zbc_zbb_zba_zbs           # Tier 2 -march (Makefile.hw vector_rvv, pre-Zkt)
Z_M=rv64gcv_zbc_zbb_zba_zbs_zvbc      # Tier 3 -march without Zvbb (parity)
ZB_M=rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb # Tier 3 -march as shipped
NV=-fno-tree-vectorize
EXP=experiments

cfg_set() {
    local t=$1
    PSRC=src/mult/karatsuba_rvv/gf2x_clmul.c
    LEAF="-DHAS_SCALAR_LEAF=1"
    case $t in
    REF)  # vendor reference polymul + ref decoder, as shipped (Makefile.hw scalar_ref)
        PSRC=vendor/hqc-ref/src/ref/gf2x.c; LEAF=""
        MK=(POLYMUL=scalar_ref DECODE=ref) ;;
    T1)   # Tier 1 as shipped: scalar Zbc Karatsuba + scalar RM/RS (lib_bench.sh track map),
          # no overrides, so the binaries are the plain Makefile.hw ones
        PSRC=src/mult/karatsuba_zbc/gf2x_clmul.c; LEAF=""
        MK=(POLYMUL=scalar_zb DECODE=scalar_zb) ;;
    T2)   # as shipped (no overrides: Makefile.hw marches and flags)
        MK=(POLYMUL=vector_rvv DECODE=rvv) ;;
    T2ns) # Tier 2 polymul with sched1 off for the polymul TU (parity for P2ns1)
        PSRC=$EXP/EXP-zvbc-fused-node/t2_nosched.c
        MK=(POLYMUL=vector_rvv DECODE=rvv POLYMUL_SRC=$PSRC DECODE_MARCH=$V_M "DECODE_EXTRA_CFLAGS=$NV") ;;
    T2av) # Tier 2 with GCC auto-vectorization (parity the other way)
        MK=(POLYMUL=vector_rvv DECODE=rvv "EXTRA_CFLAGS=" DECODE_MARCH=$V_M "DECODE_EXTRA_CFLAGS=") ;;
    Hdec) # Tier 2 polymul + zvbc decoder
        MK=(POLYMUL=vector_rvv DECODE=zvbc MARCH=$Z_M "EXTRA_CFLAGS=$NV" DECODE_MARCH=$Z_M "DECODE_EXTRA_CFLAGS=$NV") ;;
    Hdecns) # T2ns polymul + zvbc decoder (parity for P2ns1 in the full KEM)
        PSRC=$EXP/EXP-zvbc-fused-node/t2_nosched.c
        MK=(POLYMUL=vector_rvv DECODE=zvbc MARCH=$Z_M POLYMUL_SRC=$PSRC "EXTRA_CFLAGS=$NV"
            DECODE_MARCH=$Z_M "DECODE_EXTRA_CFLAGS=$NV") ;;
    T3)   # as shipped (no overrides: Makefile.hw marches and flags)
        MK=(POLYMUL=vector_zvk DECODE=zvbc)
        PSRC=src/mult/karatsuba_zvbc/gf2x_vclmul.c; LEAF="-DHAS_VCLMUL_LEAF=1" ;;
    T3par) # flag parity with Tier 2
        MK=(POLYMUL=vector_zvk DECODE=zvbc MARCH=$Z_M "EXTRA_CFLAGS=-DHQC_POLYMUL_ZVBC=1 $NV"
            DECODE_MARCH=$Z_M "DECODE_EXTRA_CFLAGS=$NV")
        PSRC=src/mult/karatsuba_zvbc/gf2x_vclmul.c; LEAF="-DHAS_VCLMUL_LEAF=1" ;;
    T3C)  # parity + EXP-zvbc-leaf-regacc mode C
        PSRC=$EXP/EXP-zvbc-leaf-regacc/gf2x_vclmul.c; LEAF="-DHAS_VCLMUL_LEAF=1"
        MK=(POLYMUL=vector_zvk DECODE=zvbc MARCH=$Z_M POLYMUL_SRC=$PSRC
            "EXTRA_CFLAGS=-DHQC_POLYMUL_ZVBC=1 $NV -DREGACC_MODE=3"
            DECODE_MARCH=$Z_M "DECODE_EXTRA_CFLAGS=$NV") ;;
    *)    # experiment configs: one line per tag in xcfg.txt
          #   TAG|polymul .c|extra cflags|node_probe leaf macros|decoder
        local line
        line=$(grep -E "^$t\|" "${XCFG:-$EXP/EXP-t3t2-attrib/xcfg.txt}" 2>/dev/null | head -1)
        if [[ -z $line ]]; then echo "cfg_set: unknown tag $t" >&2; return 1; fi
        local xf dec
        IFS='|' read -r _ PSRC xf LEAF dec <<<"$line"
        MK=(POLYMUL=vector_zvk DECODE=$dec MARCH=$Z_M POLYMUL_SRC=$PSRC
            "EXTRA_CFLAGS=-DHQC_POLYMUL_ZVBC=1 $NV $xf"
            DECODE_MARCH=$Z_M "DECODE_EXTRA_CFLAGS=$NV") ;;
    esac
}
