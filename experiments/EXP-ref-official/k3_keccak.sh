#!/usr/bin/env bash
# k3_keccak.sh [ROUNDS]: Keccak steps as KEM stage times (kem_split), on cloudv from the repo-copy root.
#   REF    scalar_ref (vendor fips202.c at rv64gc)
#   REFKZ  scalar_ref with Zbb on the Keccak permutation only (the pre-KWS wrapper around the vendor file)
#   REFKZN REFKZ plus the shipped permutation's no-schedule-insns (fips202_zbb_nosched.c)
#   T1     scalar_zb (word-wise absorb/squeeze + Zbb permutation)
# bench_hw_keccak is not used: it also times the fixed-weight samplers, which dilutes the steps.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
source experiments/EXP-t3t2-attrib/cfg.sh
R=build-keccak; N=${1:-4}
b=$(exp_busy); [[ -z $b ]] || { echo "host busy, not starting:"; echo "$b"; exit 3; }
WRAP=""; for s in vect_mul reed_muller_decode reed_solomon_decode fft fft_retrieve_error_poly code_encode xof_init \
  xof_get_bytes hash_g hash_h hash_i hash_j vect_sample_fixed_weight1 vect_sample_fixed_weight2 vect_set_random; do WRAP+=" -Wl,--wrap=$s"; done
C=$(exp_build_cpus); n=0
for T in REF REFKZ REFKZN T1; do for L in 128 192 256; do
  cfg_set "${T%%KZ*}"
  [[ $T == REFKZ ]] && MK+=(KEM_KECCAK_SOURCES=experiments/dropped/snapshots/fips202_zbb_pre_kws/fips202_zbb.c)
  [[ $T == REFKZN ]] && MK+=(KEM_KECCAK_SOURCES=experiments/EXP-ref-official/fips202_zbb_nosched.c)
  mkdir -p $R/$T
  cmd=$(make -B -n -f Makefile.hw SUITE=bench LEVEL=$L N_ITER=30 N_WARMUP=3 CC=gcc "${MK[@]}" kem | grep -E '^gcc ' | head -1)
  cmd=${cmd/tests\/bench\/bench_kem.c/experiments/EXP-t3t2-attrib/kem_split.c}
  [[ $cmd == *fft.c* ]] || cmd+=" -DSPLIT_NO_FFT=1"
  cmd=$(sed -E "s# -o [^ ]+# -o $R/$T/split_$L#" <<<"$cmd")
  ( eval "taskset -c $C $cmd $WRAP -DSPLIT_TAG=\\\"$T\\\"" || echo "FAILED $T $L" ) &
  (( ++n % 6 == 0 )) && wait
done; done; wait
exp_bin() { echo "$R/$1/split_$3"; }
exp_k3_time "$N" "REF REFKZ REFKZN T1" split data-keccak
