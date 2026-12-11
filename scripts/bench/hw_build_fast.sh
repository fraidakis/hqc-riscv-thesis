#!/usr/bin/env bash
# hw_build_fast.sh SPEC "TAGS" ["LEVELS"]
#   Parallel, cached, byte-identical replacement for a serial loop of
#   `make -B -f Makefile.hw SUITE=bench ...` over (TAG x LEVEL), on the board
#   (cloudv K3, BPI-F3). Run from anywhere; it works from the repo root.
#
# SPEC is an experiment's build_spec.sh. It is sourced at top level and defines
#   SPEC_OUT_ROOT  output root (also holds the object cache and .verify/)
#   SPEC_TAGS      default tags            SPEC_KINDS   default kinds (kem mul decode keccak)
#   SPEC_N_ITER / SPEC_N_WARMUP            defaults for N_ITER / N_WARMUP
#   spec_tag_ok T      returns 0 if T is a known tag
#   spec_make T L      sets MK=(...): the Makefile.hw overrides for this tag
#   spec_outdir T L    prints OUTDIR for this tag/level
#   spec_pre L         optional, once per level before the tag jobs (shared eqcheck refs)
#   spec_post T L O    optional, per tag/level after its binaries are linked
#                      (eqcheck, extra probes); its stdout is the job's report line
#
# How it stays exact:
#   1. `make -n` prints each binary's gcc command (same make variables as the
#      serial script). Each binary is rebuilt from that command: every .c is
#      compiled with -c using exactly its flags, then linked with the same
#      command and source order, the .c names swapped for the objects.
#   2. An object is keyed by sha256(compiler identity, codegen flags = the flags
#      without -D/-U/-I/-include, `gcc -E` output under the full flags). A -D a
#      TU never looks at leaves its preprocessed text unchanged, so its object is
#      shared across tags. Same principle as ccache's preprocessor mode.
#   3. Identity check: the VERIFY tags are rebuilt with the original make -B
#      into SPEC_OUT_ROOT/.verify/ and compared with cmp. Any mismatch fails.
#   4. Never runs while a timing job is active; builds stay off the timing cores.
#
# Env: KINDS, N_ITER, N_WARMUP override the SPEC defaults.
#   J           parallel jobs (default: number of build CPUs)
#   BUILD_CPUS  taskset CPU list (default: this process's allowed CPUs minus TIMING_CORES)
#   TIMING_CORES cores the timing scripts pin to (default: CORES, else "3 7", as
#               scripts/experiments/lib_exp.sh; the old TIMING_CORE=7 still works)
#   VERIFY      auto (default: first tag + first LTO tag) | all | none | "TAG ..."
#   FRESH=1     empty the object cache first (it persists across runs; keys
#               include the compiler identity, so a toolchain change misses)
#   FORCE=1     build even though a timing job seems active
#   BUSY_RE     pgrep -f regex for timing jobs (default k3_run|k3_probe|k3_campaign|k3_dudect|k3_screen|run_cfg.sh)
set -uo pipefail
[[ $# -ge 1 && -f $1 ]] || { sed -n '2,42p' "$0"; exit 2; }
SPEC=$(realpath "$1")
cd "$(dirname "$0")/../.."
source "$SPEC"
TAGS=${2:-$SPEC_TAGS}; LEVELS=${3:-"128 192 256"}
KINDS=${KINDS:-$SPEC_KINDS}
export N_ITER=${N_ITER:-$SPEC_N_ITER} N_WARMUP=${N_WARMUP:-$SPEC_N_WARMUP}
TIMING_CORES=${TIMING_CORES:-${TIMING_CORE:-${CORES:-3 7}}}
VERIFY=${VERIFY:-auto}
R=$SPEC_OUT_ROOT
ST=$R/.fast; CACHE=$R/.objcache
rm -rf "$ST"; mkdir -p "$ST"/plan "$ST"/tu "$ST"/log
[[ ${FRESH:-0} == 1 ]] && rm -rf "$CACHE"
mkdir -p "$CACHE"
FAILS=$ST/fails; : >"$FAILS"
T0=$(date +%s)
el() { echo "$(( $(date +%s) - T0 )) s"; }
die() { echo "$*" >&2; exit 1; }

for k in $KINDS; do [[ $k =~ ^(kem|mul|decode|keccak)$ ]] || die "unknown kind $k"; done
for T in $TAGS; do spec_tag_ok "$T" || die "unknown tag $T"; done
re='[^A-Za-z0-9_ ]'; [[ $TAGS =~ $re ]] && die "tag names must be [A-Za-z0-9_]"

# ── 0. Never build while timing; pin off the timing cores ───────────────────
anc=" "; p=$$; while (( p > 1 )); do anc+="$p "; p=$(awk '{print $4}' /proc/$p/stat); done
busy=""   # timing scripts by name, or any user process pinned to a single CPU (a measurement)
for q in $( { pgrep -f "${BUSY_RE:-k3_run|k3_probe|k3_campaign|k3_dudect|k3_screen|run_cfg.sh}"
              grep -H '^Cpus_allowed_list:' /proc/[0-9]*/status 2>/dev/null |
                awk -F'[/:\t ]+' '$NF ~ /^[0-9]+$/ {print $3}' |
                while read -r q; do [[ -n $(tr -d '\0' 2>/dev/null <"/proc/$q/cmdline") ]] && echo "$q"; done
            } | sort -un); do
  [[ $anc == *" $q "* ]] && continue
  cmd=$(tr '\0' ' ' 2>/dev/null </proc/$q/cmdline) && [[ -n $cmd ]] || continue   # already gone
  busy+=" $q(${cmd:0:60})"
done
if [[ -n $busy && ${FORCE:-0} != 1 ]]; then
  die "timing job(s) active on this host:$busy -- FORCE=1 to build anyway"
fi
if [[ -z ${BUILD_CPUS:-} ]]; then
  BUILD_CPUS=$(awk '/^Cpus_allowed_list/{print $2}' /proc/self/status | tr ',' '\n' |
               while IFS=- read -r a b; do seq "$a" "${b:-$a}"; done |
               while read -r c; do [[ " $TIMING_CORES " == *" $c "* ]] || echo "$c"; done | paste -sd,)
fi
taskset -pc "$BUILD_CPUS" $$ >/dev/null || die "taskset $BUILD_CPUS failed"
J=${J:-$(tr ',' '\n' <<<"$BUILD_CPUS" | wc -l)}
CID=$( { gcc -dumpfullversion; gcc -dumpmachine; sha256sum <"$(gcc -print-prog-name=cc1)";
         as --version | head -1; } | sha256sum | cut -c1-16)
echo "# hw_build_fast: $SPEC | $(wc -w <<<"$TAGS") tags x [$LEVELS] x [$KINDS] | J=$J cpus=$BUILD_CPUS | gcc $(gcc -dumpfullversion) | cache $CACHE"

# ── job pool: a job is called as a plain command, so set -e inside it holds ──
pool() {  # pool DESC FUNC ARGS...
  while (( $(jobs -rp | wc -l) >= J )); do wait -n 2>/dev/null; done
  local d=$1; shift
  { "$@"; rc=$?; (( rc == 0 )) || echo "$d (rc=$rc)" >>"$FAILS"; } &
}
check_fails() { if [[ -s $FAILS ]]; then echo "FAILED:"; sed 's/^/  /' "$FAILS"; exit 1; fi; }

make_args() {  # T L OUTDIR -> MKA array
  spec_make "$1" "$2"
  MKA=(-f Makefile.hw SUITE=bench LEVEL=$2 N_ITER=$N_ITER N_WARMUP=$N_WARMUP CC=gcc OUTDIR=$3 "${MK[@]}")
}
split_tok() {  # TOK -> FL (compile flags), OUT
  FL=(); OUT=""; local skip=0 t
  for t in "${TOK[@]:1}"; do
    ((skip)) && { skip=0; OUT=$t; continue; }
    [[ $t == -o ]] && { skip=1; continue; }
    [[ $t == *.c || $t == -lm ]] || FL+=("$t")
  done
}
codegen_flags() {  # FL -> CG (FL without preprocessor-only flags)
  CG=(); local skip=0 t
  for t in "${FL[@]}"; do
    ((skip)) && { skip=0; continue; }
    case $t in
      -D|-U|-I|-include|-imacros|-isystem|-iquote|-idirafter) skip=1 ;;
      -D*|-U*|-I*) ;;
      *) CG+=("$t") ;;
    esac
  done
}

# ── 1. plan: the exact gcc command of every (TAG, LEVEL, KIND) ──────────────
plan_one() {  # T L
  set -e
  local T=$1 L=$2 O k line
  O=$(spec_outdir "$T" "$L"); mkdir -p "$O"
  make_args "$T" "$L" "$O"
  for k in $KINDS; do
    line=$(make -B -n -s "${MKA[@]}" "$k" | sed -e ':a' -e '/\\$/N; s/\\\n//; ta' | grep -E '^gcc ' | head -1)
    [[ -n $line ]] || { echo "make -n printed no gcc command for $T L$L $k" >&2; return 1; }
    eval "TOK=($line)"
    declare -p TOK >"$ST/plan/$T.$L.$k"
  done
  echo "$O" >"$ST/plan/$T.$L.outdir"
}
for L in $LEVELS; do
  for T in $TAGS; do pool "plan $T L$L" plan_one "$T" "$L"; done
  if declare -F spec_pre >/dev/null; then pool "spec_pre L$L" spec_pre "$L"; fi
done
wait; check_fails

# unique (source, flags) pairs -> TU ids (pure bash, no forks)
declare -A TUID
ntu=0; ninst=0
for f in "$ST"/plan/*.*.*; do
  [[ $f == *.outdir ]] && continue
  source "$f"; split_tok
  : >"$f.map"
  for s in "${TOK[@]}"; do
    [[ $s == *.c ]] || continue
    key="$s"$'\x1f'"${FL[*]}"; ninst=$((ninst + 1))
    if [[ -z ${TUID[$key]:-} ]]; then
      ntu=$((ntu + 1)); TUID[$key]=$ntu
      { declare -p FL; echo "S=$(printf %q "$s")"; } >"$ST/tu/$ntu.sh"
    fi
    echo "$s ${TUID[$key]}" >>"$f.map"
  done
done

# ── 2. object key per TU: compiler id + codegen flags + preprocessed text ───
key_tu() {  # id
  set -e
  local FL S; source "$ST/tu/$1.sh"; codegen_flags
  { echo "$CID"; printf '%s\x1f' "${CG[@]}"; echo; gcc "${FL[@]}" -E "$S"; } \
    | sha256sum | cut -c1-32 >"$ST/tu/$1.key"
}
for i in $(seq 1 $ntu); do pool "preprocess TU $i" key_tu "$i"; done
wait; check_fails

# ── 3. compile each object key once (skipped if already cached) ────────────
declare -A FIRST
for i in $(seq 1 $ntu); do k=$(<"$ST/tu/$i.key"); [[ -n ${FIRST[$k]:-} ]] || FIRST[$k]=$i; done
compile_tu() {  # id key
  set -e
  local FL S; source "$ST/tu/$1.sh"
  gcc "${FL[@]}" -c "$S" -o "$CACHE/$2.o.tmp.$BASHPID" 2>"$ST/log/$2.log" || { cat "$ST/log/$2.log" >&2; return 1; }
  mv -f "$CACHE/$2.o.tmp.$BASHPID" "$CACHE/$2.o"
}
nnew=0
for k in "${!FIRST[@]}"; do
  [[ -f $CACHE/$k.o ]] && continue
  nnew=$((nnew + 1)); pool "compile $(source "$ST/tu/${FIRST[$k]}.sh"; echo "$S") [$k]" compile_tu "${FIRST[$k]}" "$k"
done
wait; check_fails
echo "# $ninst TU builds -> $ntu distinct commands -> ${#FIRST[@]} distinct objects ($nnew compiled, $(( ${#FIRST[@]} - nnew )) cached) ($(el))"

# ── 4. link every binary, then the spec's post step (eqcheck, probes) ──────
link_tag() {  # T L
  set -e
  local T=$1 L=$2 O k t s id lk
  O=$(<"$ST/plan/$T.$L.outdir")
  for k in $KINDS; do
    local f=$ST/plan/$T.$L.$k; source "$f"; split_tok
    declare -A M=(); while read -r s id; do M[$s]=$(<"$ST/tu/$id.key"); done <"$f.map"
    lk=(); for t in "${TOK[@]}"; do
      if [[ $t == *.c ]]; then lk+=("$CACHE/${M[$t]}.o"); else lk+=("$t"); fi
    done
    printf '%q ' "${lk[@]}" >"$O/build_${k}_$L.cmd"
    "${lk[@]}" >"$ST/log/link.$T.$L.$k" 2>&1 || { cat "$ST/log/link.$T.$L.$k"; return 1; }
    [[ -x $OUT ]]
    echo "$L $k $T $OUT" >>"$ST/binaries.$T.$L"
  done
  if declare -F spec_post >/dev/null; then spec_post "$T" "$L" "$O"; else echo "built $T L$L"; fi
}
for T in $TAGS; do for L in $LEVELS; do pool "link/post $T L$L" link_tag "$T" "$L"; done; done
wait
echo "# binaries done ($(el))"

# ── 5. identity check against the original make -B ─────────────────────────
case $VERIFY in
  none) VT="" ;;
  all)  VT=$TAGS ;;
  auto) VT=${TAGS%% *}
        for T in $TAGS; do
          if grep -q -- "-flto" "$ST"/plan/$T.*.kem "$ST"/plan/$T.*.mul 2>/dev/null; then
            [[ " $VT " == *" $T "* ]] || VT+=" $T"; break; fi
        done ;;
  *)    VT=$VERIFY ;;
esac
verify_tag() {  # T L
  set -e
  local T=$1 L=$2 V=$R/.verify/$1/L$2 k b a
  rm -rf "$V"; mkdir -p "$V"
  make_args "$T" "$L" "$V"
  make -B -s "${MKA[@]}" $KINDS >"$V/build.log" 2>&1 || { tail -20 "$V/build.log"; return 1; }
  while read -r _ k _ a; do
    b=$V/$(basename "$a")
    if cmp -s "$a" "$b"; then echo "  identical: $T L$L $k"; continue; fi
    echo "  MISMATCH: $T L$L $k ($a vs $b)"
    diff <(objdump -d "$a" | tail -n +3) <(objdump -d "$b" | tail -n +3) | head -20 || true
    return 1
  done <"$ST/binaries.$T.$L"
}
if [[ -n $VT ]]; then
  echo "# identity check vs make -B: $VT"
  for T in $VT; do for L in $LEVELS; do pool "verify $T L$L" verify_tag "$T" "$L"; done; done
  wait
fi

# ── 6. tags with byte-identical binaries (time them once) ───────────────────
cat "$ST"/binaries.* 2>/dev/null | while read -r L k T f; do
  echo "$L $k $(sha256sum <"$f" | cut -c1-16) $T"
done | sort | awk '{id=$1" "$2" "$3; g[id]=g[id]" "$4; n[id]++}
  END{for (i in g) if (n[i] > 1) { split(i, a, " "); print "  same binary: L" a[1] " " a[2] ":" g[i] }}' | sort

echo "# done in $(el)"
check_fails
