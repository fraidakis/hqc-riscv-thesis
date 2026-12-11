#!/usr/bin/env bash
# sweep_ra.sh [FLAGSETS_FILE] — compile-only sweep of GCC options for the C
# Keccak permutation (KWS = KECCAK_INC_WORD=1, KECCAK_PERM_SCHED=1) on the K3
# (cloudv, run from the repo-copy root). For each flag set and each tier march
# it compiles fips202_opt.c with -c and counts, in KeccakF1600_StatePermute:
#   all   = sp-relative loads/stores in the whole function (the metric of notes.md)
#   loop  = those inside the 12-iteration round loop (they run 12x per call)
#   insns = instructions inside the loop body
# One flag set per line of FLAGSETS_FILE: "<name>|<SCHED>|<extra gcc flags>",
# SCHED = KECCAK_PERM_SCHED (1 = KWS's no-schedule-insns attribute, 0 = none).
# Compiles run on CPUs 0-6 only (core 7 is the timing core).
set -euo pipefail
cd "$(dirname "$0")/../.."
E=experiments/EXP-keccak-scalar-opt
SETS=${1:-$E/sweep_ra_sets.txt}
OUT=${OUT:-build-keccak/sweep_ra}
mkdir -p "$OUT"
if [[ -z ${FORCE:-} ]] && pgrep -af "k3_run|k3_campaign|k3_probe|k3_dudect|run_cfg|dudect|perf_attr" | grep -v pgrep; then
  echo "sweep_ra: a timing/dudect job is running; not starting (FORCE=1 overrides)" >&2; exit 1
fi
INC="-Ivendor/hqc-ref/lib/fips202 -I$E"
BASE="-O3 -mabi=lp64d -fno-tree-vectorize -DKECCAK_INC_WORD=1 -DKECCAK_PERM=0"
declare -A MARCH=([T1]=rv64gc_zbc [T2]=rv64gcv_zbc_zba)

count() {  # objfile -> "all loop insns"
  objdump -d --no-show-raw-insn "$1" | python3 -c '
import re, sys
lines, on = [], False
for l in sys.stdin:
    if re.match(r"^[0-9a-f]+ <KeccakF1600_StatePermute[^>]*>:", l): on = True; continue
    if on and re.match(r"^[0-9a-f]+ <(?!\.L)", l): break
    m = on and re.match(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$", l)
    if m: lines.append((int(m.group(1), 16), m.group(2), m.group(3)))
if not lines: print("NA NA NA"); sys.exit()
st = lambda op, a: re.match(r"^f?(ld|sd|lw|sw|lwu|lh|sh|lb|sb|lhu|lbu)$", op) and "(sp)" in a
lo = hi = None
for addr, op, a in lines:
    t = re.search(r"\b([0-9a-f]+) <", a)
    if (op.startswith("b") or op == "j") and t and int(t.group(1), 16) < addr:
        lo, hi = int(t.group(1), 16), addr
allc = sum(1 for _, o, a in lines if st(o, a))
inl = [(o, a) for ad, o, a in lines if lo is not None and lo <= ad <= hi]
print(allc, sum(1 for o, a in inl if st(o, a)), len(inl))
'
}

job() {  # name sched flags
  local name=$1 sched=$2 flags=$3 res="" T
  for T in T1 T2; do
    local o=$OUT/${name}_$T.o
    # shellcheck disable=SC2086
    if gcc $BASE -march=${MARCH[$T]} -DKECCAK_PERM_SCHED=$sched $flags $INC -c $E/fips202_opt.c -o "$o" 2>"$o.err"; then
      res+=" $(count "$o")"
    else
      res+=" ERR ERR ERR"
    fi
  done
  printf '%-28s%s |%s\n' "$name" "$res" "$flags"
}
export -f job count; export BASE INC E OUT
declare -p MARCH > "$OUT/march.sh"
echo "# name  T1:all loop insns  T2:all loop insns | flags"
grep -v '^\s*#' "$SETS" | grep -v '^\s*$' | while IFS='|' read -r n s f; do printf '%s\0%s\0%s\0' "$n" "$s" "$f"; done |
  xargs -0 -n3 -P6 taskset -c 0-6 bash -c 'source "$OUT/march.sh"; job "$@"' _
