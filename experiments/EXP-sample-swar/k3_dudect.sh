#!/usr/bin/env bash
# k3_dudect.sh "TAG:LEVELS ..." [MODE] — on cloudv, from the repo-copy root: dudect for the
# sampling change. TAG = <tier>_<cfg>, tier T1 (scalar_zb) / T2 (vector_rvv) / T3
# (vector_zvk), cfg SHIPPED (pre-promotion snapshot), PROM (src/vector.c) or SWAR (this experiment's src/vector.c, via the
# KEM_CHAIN override of build_spec.sh).
# Target: crypto_kem_dec with a fixed sk (-DDUDECT_KEM_FIXED_SK=1: class B re-encapsulates to
# the fixed pk). Decaps re-encrypts with vect_sample_fixed_weight2 (r1, r2, e), whose
# vect_generate_random_support2 runs the duplicate check (packed in SWAR) on secret supports; the keygen
# sampler (support1) re-expands the fixed sk, so it is the same in both classes. Logs
# dudect_kemfsk_<TAG>_<L>.txt.
# Aborts if another timing/dudect/build job runs on the host. Builds every binary first
# (off the timing cores), then runs them on the timing cores (exp_par_cores, CORES).
# Example: k3_dudect.sh "T1_SWAR:128,192,256 T2_SWAR:128,192,256 T3_SWAR:128,192,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
E=experiments/EXP-sample-swar
MODE=${2:-dev}
O=${OUT:-data-sampleswar-dudect}; B=${BUILD_ROOT:-build-sampleswar-dudect}; mkdir -p "$O"
busy=$(exp_busy); [[ -z $busy ]] || { echo "host busy, not starting:"; echo "$busy"; exit 3; }
exp_status_file "$O/.status-k3_dudect"
BC=$(exp_build_cpus)

tag_cfg() {  # TAG -> sets P D X CHAIN
  case $1 in
    T1_*) P=scalar_zb D=scalar_zb X=-fno-tree-vectorize ;;
    T2_*) P=vector_rvv D=rvv X=-fno-tree-vectorize ;;
    T3_*) P=vector_zvk D=zvbc X="-DHQC_POLYMUL_ZVBC=1 -fno-tree-vectorize" ;;
    *) echo "bad tag $1" >&2; exit 2 ;;
  esac
  case ${1#*_} in
    PROM) CHAIN=() ;;
    # shellcheck disable=SC2016
    SHIPPED) CHAIN=('KEM_CHAIN=$(CORE_SOURCES) $(SRC)/hqc.c $(VENDOR)/src/common/code.c $(VENDOR)/src/common/symmetric.c experiments/dropped/snapshots/vector_pre_sample_swar/vector.c $(SRC)/common/randombytes.c $(POLYMUL_SRC) $(KEM_KECCAK_SOURCES) $(KEM_DECODE_SOURCES)') ;;
    # shellcheck disable=SC2016  # $(...) is for make
    SWAR) CHAIN=('KEM_CHAIN=$(CORE_SOURCES) $(SRC)/hqc.c $(VENDOR)/src/common/code.c $(VENDOR)/src/common/symmetric.c '"$E"'/src/vector.c $(SRC)/common/randombytes.c $(POLYMUL_SRC) $(KEM_KECCAK_SOURCES) $(KEM_DECODE_SOURCES)') ;;
    *) echo "bad cfg in $1" >&2; exit 2 ;;
  esac
}

jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j; tag_cfg "$1"
  a=(SUITE=dudect TARGET=kem LEVEL=$2 POLYMUL=$P DECODE=$D MODE=$MODE OUTDIR=$B/$1 CC=gcc
     "${CHAIN[@]}" "EXTRA_CFLAGS=$X -DDUDECT_KEM_FIXED_SK=1")
  mkdir -p "$B/$1"
  taskset -c "$BC" make -B -s -f Makefile.hw "${a[@]}" >/dev/null
  echo "built kemfsk $1 L$2"
done

run_one() {  # CORE "TAG L"
  local core=$1 T L bin f
  read -r T L <<<"$2"; tag_cfg "$T"
  bin=$B/$T/dudect_kem_hqc${L}_$P
  mkdir -p "$O/$T.$L"
  f=$O/dudect_kemfsk_${T}_$L.txt
  { echo "# $(TZ=Europe/Athens date '+%F %T %Z') core=$core load=$(cut -d' ' -f1 /proc/loadavg) bin=$bin"
    taskset -c "$core" "./$bin" --outdir "$O/$T.$L"; } >"$f" 2>&1 || true
  echo "kemfsk $T L$L (core $core): $(grep RESULT "$f" || echo 'no RESULT line')"
}
exp_par_cores run_one "${jobs[@]}"
