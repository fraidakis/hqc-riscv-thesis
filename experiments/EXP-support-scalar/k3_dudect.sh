#!/usr/bin/env bash
# k3_dudect.sh "TAG:LEVELS ..." [MODE] — on cloudv, from the repo-copy root: dudect for the
# Tier 1 support write (scalar_zb). TAG = T1_SHIPPED (the pre-promotion snapshot,
# experiments/dropped/snapshots/vector_pre_support_prefix/vector.c), T1_PROM (src/vector.c, P20s
# since the promotion) or T1_P20s / T1_P16s (this experiment's src/vector.c with the
# build_spec.sh defines).
#   TGT=sup (default): vect_write_support_to_vector alone, through the unchanged polymul
#          harness and EXP-support-rvv/dudect_support_shim.c (fixed vs random support, weight
#          omega_r; its multiply-shift can repeat an entry, which changes the output of the
#          prefix variants but not their instruction stream). Logs dudect_sup_<TAG>_<L>.txt.
#   TGT=kemfsk: crypto_kem_dec with a fixed sk (-DDUDECT_KEM_FIXED_SK=1: class B
#          re-encapsulates to the fixed pk); decaps re-encrypts with secret r1, r2, e
#          supports, so the write runs on secret data. Logs dudect_kemfsk_<TAG>_<L>.txt.
# Aborts if another timing/dudect/build job runs on the host (exp_busy). Builds every binary
# first (off the timing cores), then runs them on the timing cores (exp_par_cores, CORES).
# Example: TGT=sup k3_dudect.sh "T1_SHIPPED:128 T1_P20s:128,192,256" dev
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
E=experiments/EXP-support-scalar
TGT=${TGT:-sup}; MODE=${2:-dev}
[[ $TGT == sup || $TGT == kemfsk ]] || { echo "TGT must be sup or kemfsk" >&2; exit 2; }
O=${OUT:-data-supportscalar-dudect}; B=${BUILD_ROOT:-build-supportscalar-dudect-$TGT}; mkdir -p "$O"
exp_status_file "$O/.status-k3_dudect-$TGT" || exit 1
busy=$(exp_busy); [[ -z $busy ]] || { echo "host busy, not starting:"; echo "$busy"; exit 3; }
BC=$(exp_build_cpus)

tag_cfg() {  # TAG -> sets P D X VSRC DEFS
  P=scalar_zb D=ref X=-fno-tree-vectorize
  case $1 in
    T1_SHIPPED) VSRC=experiments/dropped/snapshots/vector_pre_support_prefix/vector.c DEFS="" ;;
    T1_PROM) VSRC=src/vector.c DEFS="" ;;
    T1_P20s) VSRC=$E/src/vector.c DEFS="-DSUPPORT_MODE=2 -DSUP_K=20 -DSUP_NOSCHED=1" ;;
    T1_P16s) VSRC=$E/src/vector.c DEFS="-DSUPPORT_MODE=2 -DSUP_K=16 -DSUP_NOSCHED=1" ;;
    *) echo "bad tag $1" >&2; exit 2 ;;
  esac
}

jobs=()
for TL in $1; do for L in $(echo "${TL#*:}" | tr , ' '); do jobs+=("${TL%%:*} $L"); done; done
for j in "${jobs[@]}"; do
  set -- $j; tag_cfg "$1"
  if [[ $TGT == sup ]]; then
    # shellcheck disable=SC2016  # $(...) is for make
    a=(SUITE=dudect TARGET=polymul LEVEL=$2 POLYMUL=$P MODE=$MODE OUTDIR=$B/$1 CC=gcc
       'DUDECT_POLYMUL_SOURCES=$(DUDECT_DIR)/dudect_polymul.c '"experiments/EXP-support-rvv/dudect_support_shim.c $VSRC"' $(VENDOR)/src/common/symmetric.c $(KEM_KECCAK_SOURCES)'
       "EXTRA_CFLAGS=$X -Dvect_mul=support_dudect_target $DEFS")
  else
    # shellcheck disable=SC2016
    a=(SUITE=dudect TARGET=kem LEVEL=$2 POLYMUL=$P DECODE=$D MODE=$MODE OUTDIR=$B/$1 CC=gcc
       'KEM_CHAIN=$(CORE_SOURCES) $(SRC)/hqc.c $(VENDOR)/src/common/code.c $(VENDOR)/src/common/symmetric.c '"$VSRC"' $(SRC)/common/randombytes.c $(POLYMUL_SRC) $(KEM_KECCAK_SOURCES) $(KEM_DECODE_SOURCES)'
       "EXTRA_CFLAGS=$X $DEFS -DDUDECT_KEM_FIXED_SK=1")
  fi
  mkdir -p "$B/$1"
  taskset -c "$BC" make -B -s -f Makefile.hw "${a[@]}" >/dev/null
  echo "built $TGT $1 L$2"
done

run_one() {  # CORE "TAG L"
  local core=$1 T L bin f
  read -r T L <<<"$2"; tag_cfg "$T"
  bin=$B/$T/dudect_$([[ $TGT == sup ]] && echo polymul || echo kem)_hqc${L}_$P
  mkdir -p "$O/$TGT.$T.$L"
  f=$O/dudect_${TGT}_${T}_$L.txt
  { echo "# $(TZ=Europe/Athens date '+%F %T %Z') core=$core load=$(cut -d' ' -f1 /proc/loadavg) bin=$bin"
    taskset -c "$core" "./$bin" --outdir "$O/$TGT.$T.$L"; } >"$f" 2>&1 || true
  echo "$TGT $T L$L (core $core): $(grep RESULT "$f" || echo 'no RESULT line')"
}
exp_par_cores run_one "${jobs[@]}"
