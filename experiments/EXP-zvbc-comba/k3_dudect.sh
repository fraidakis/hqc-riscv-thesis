#!/usr/bin/env bash
# k3_dudect.sh ["TARGETS"] ["LEVELS"] [MODE] — on cloudv, from the repo-copy root: dudect for the
# promoted vector_zvk polymul (plain Makefile.hw, DECODE=zvbc, = T3_PROM in build_spec.sh).
#   polymul  vect_mul, fixed vs random operands (tests/ct/dudect/dudect_polymul.c)
#   kem      crypto_kem_dec, fixed vs fresh (sk, ct) pairs (dudect_kem.c)
#   kemfsk   crypto_kem_dec with a fixed sk (-DDUDECT_KEM_FIXED_SK=1: class B re-encapsulates
#            to the fixed pk), so the polymul runs on secret y and the re-encryption's r2
# TARGETS default "polymul kem kemfsk", LEVELS "128 192 256", MODE dev (N 100k) | publish.
# PSRC=path builds the polymul from that file instead (POLYMUL_SRC), e.g. the pre-promotion
# experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/gf2x_vclmul.c, as a control.
# Logs: OUT/dudect_<target>_<L>.txt (default OUT data-zvbccomba-dudect). Aborts if another
# timing/dudect/build job runs on the host (exp_busy). Builds every binary first (off the
# timing cores), then runs them on the timing cores (exp_par_cores, CORES).
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
TARGETS=${1:-"polymul kem kemfsk"}; LEVELS=${2:-"128 192 256"}; MODE=${3:-dev}
O=${OUT:-data-zvbccomba-dudect}; B=${BUILD_ROOT:-build-zvbccomba-dudect}; mkdir -p "$O"
exp_status_file "$O/.status-k3_dudect" || exit 1
busy=$(exp_busy); [[ -z $busy ]] || { echo "host busy, not starting:"; echo "$busy"; exit 3; }
BC=$(exp_build_cpus)

jobs=()
for t in $TARGETS; do for L in $LEVELS; do jobs+=("$t $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j
  case $1 in
    polymul) a=(TARGET=polymul) ;;
    kem)     a=(TARGET=kem DECODE=zvbc) ;;
    kemfsk)  a=(TARGET=kem DECODE=zvbc "EXTRA_CFLAGS=-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize -DDUDECT_KEM_FIXED_SK=1") ;;
    *) echo "bad target $1" >&2; exit 2 ;;
  esac
  [[ -n ${PSRC:-} ]] && a+=(POLYMUL_SRC="$PSRC")
  mkdir -p "$B/$1"
  taskset -c "$BC" make -B -s -f Makefile.hw SUITE=dudect LEVEL="$2" POLYMUL=vector_zvk MODE="$MODE" \
    OUTDIR="$B/$1" CC=gcc "${a[@]}" >/dev/null
  echo "built $1 L$2"
done

run_one() {  # CORE "TARGET L"
  local core=$1 T L bin f
  read -r T L <<<"$2"
  bin=$B/$T/dudect_$([[ $T == polymul ]] && echo polymul || echo kem)_hqc${L}_vector_zvk
  mkdir -p "$O/$T.$L"
  f=$O/dudect_${T}_$L.txt
  { echo "# $(TZ=Europe/Athens date '+%F %T %Z') core=$core load=$(cut -d' ' -f1 /proc/loadavg) bin=$bin"
    taskset -c "$core" "./$bin" --outdir "$O/$T.$L"; } >"$f" 2>&1 || true
  echo "$T L$L (core $core): $(grep RESULT "$f" || echo 'no RESULT line')"
}
exp_par_cores run_one "${jobs[@]}"
