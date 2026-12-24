#!/usr/bin/env bash
# check_zvbc_codegen.sh [LEVELS] — GCC codegen check of the vector_zvk fused bottom nodes
# (src/mult/karatsuba_zvbc/gf2x_vclmul.c, kmul_17/18 at HQC-128/192, kmul_28/29 at HQC-256).
#
# Their speed rests on two GCC settings in that file that the compiler is free to undo
# (the KATs still pass if it does; clang ignores both settings, so this needs GCC):
#   - no-tree-reassoc: otherwise the Comba column products spill (271 stack loads/stores in
#     kmul_17 instead of 20 under GCC 15.2);
#   - no-schedule-insns: otherwise GCC clusters the vector rows (EXP-zvbc-fused-node: an
#     ~870-instruction stretch with no vector op).
# Per function holding fused rows (a node, or its parent where GCC inlined it), it fails when
#   - the stack loads/stores exceed MAX_SP (default 48; the callee-saved saves/restores are
#     20-32 when shipped, 186-439 with either setting undone at HQC-256, 271-384 without
#     no-tree-reassoc at every level),
#   - instructions per scalar clmul/clmulh exceed MAX_IPC (default 3.4; 2.9-3.1 when shipped,
#     3.7 with sched1 back on at HQC-128/192, where it does not spill), or
#   - the gap before the first vclmul.vx, or between two of them, exceeds MAX_GAP (default
#     2.5) times the function's average spacing (instructions / vclmul.vx count).
# Env: GCC (default: $GCC from toolchain/toolchain.env, else riscv64-unknown-elf-gcc, else gcc),
#      OBJDUMP (default: the objdump next to GCC), VLEN (HQC_ZVBC_VLEN, default 256).
set -uo pipefail
cd "$(dirname "$0")/../.."
[[ -n ${GCC:-} ]] || source toolchain/toolchain.env >/dev/null 2>&1 || true
GCC=${GCC:-$(command -v riscv64-unknown-elf-gcc || command -v gcc)}
OBJDUMP=${OBJDUMP:-${GCC%gcc}objdump}
"$GCC" --version 2>/dev/null | grep -qi clang && { echo "GCC=$GCC is clang; this check needs GCC" >&2; exit 2; }
MAX_SP=${MAX_SP:-48}; MAX_GAP=${MAX_GAP:-2.5}; MAX_IPC=${MAX_IPC:-3.4}; VLEN=${VLEN:-256}
T=$(mktemp -d "${TMPDIR:-/tmp}/zvbc-codegen-XXXXXX"); trap 'rm -rf "$T"' EXIT
echo "# $("$GCC" --version | head -1), HQC_ZVBC_VLEN=$VLEN, MAX_SP=$MAX_SP, MAX_IPC=$MAX_IPC, MAX_GAP=$MAX_GAP"
rc=0
for L in ${1:-128 192 256}; do
  case $L in 128) P=1 ;; 192) P=3 ;; 256) P=5 ;; *) echo "bad level $L" >&2; exit 2 ;; esac
  "$GCC" -O3 -march=rv64gcv_zbc_zba_zvbc_zvbb -mabi=lp64d -fno-tree-vectorize \
    -DHQC_POLYMUL_ZVBC=1 -DHQC_ZVBC_VLEN="$VLEN" -DSECURITY_LEVEL="$L" -DHQC_"$L" \
    -Ivendor/hqc-ref/src/common/hqc-$P -Ivendor/hqc-ref/src/ref/hqc-$P \
    -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common \
    -c src/mult/karatsuba_zvbc/gf2x_vclmul.c -o "$T/z$L.o" || { echo "L$L: compile FAIL"; rc=1; continue; }
  "$OBJDUMP" -d --no-show-raw-insn "$T/z$L.o" >"$T/z$L.dis"
  # every function holding the fused rows (a node, or the parent GCC inlined it into)
  nodes=$(awk '/^[0-9a-f]+ <.*>:/{f=$2} /\svclmul\.vx\s/{print f}' "$T/z$L.dis" | tr -d '<>:' | sort -u)
  [[ -n $nodes ]] || { echo "L$L: FAIL (no vclmul.vx in the object)"; rc=1; continue; }
  for f in $nodes; do
    awk -v f="<$f>:" '$2==f{p=1;next} /^[0-9a-f]+ <.*>:/{p=0} p' "$T/z$L.dis" >"$T/$f.s"
    awk -v L="$L" -v f="$f" -v msp="$MAX_SP" -v mg="$MAX_GAP" -v mi="$MAX_IPC" '
      { n++ }
      /\s(sd|ld)\s+[a-z0-9]+,-?[0-9]+\(sp\)/ { sp++ }
      /\svclmul\.vx\s/ { pos[++k] = n }
      /\sclmulh?\s/ { cl++ }
      END {
        if (k == 0) { printf "L%s %s: FAIL (no vclmul.vx: not a fused node?)\n", L, f; exit 1 }
        avg = n / k; g = pos[1]
        for (i = 2; i <= k; i++) if (pos[i] - pos[i-1] > g) g = pos[i] - pos[i-1]
        ipc = cl ? n / cl : 99
        bad = (sp > msp) || (ipc > mi) || (g > mg * avg)
        printf "L%s %s: %d insns, %d stack ld/sd, %.2f insns/clmul, %d vclmul.vx, max gap %d (%.2f x avg %.0f): %s\n",
               L, f, n, sp, ipc, k, g, g / avg, avg, bad ? "FAIL" : "ok"
        exit bad
      }' "$T/$f.s" || rc=1
  done
done
exit $rc
