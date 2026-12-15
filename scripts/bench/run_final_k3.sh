#!/usr/bin/env bash
# scripts/bench/run_final_k3.sh OUT   (on cloudv, from a clean git checkout of the freeze commit)
#
# Unattended final K3 round (submission results). Runs its steps in sequence. A failed
# step is logged and the next one still runs. The exit code is the number of failed steps.
#   bd  build the dudect binaries (build-dudect/, non-timing CPUs); not in the default STEPS,
#       run it beforehand with STEPS=bd while nothing is timing on the host
#   2a  run_hw_matrix.sh --board k3 --local --quality publish (N=10000, core 7):
#       KEM + polymul for every variant, decode ref/scalar_zb/rvv/zvbc, Keccak ref/opt
#       -> results/hardware/k3/benchmarks/**
#   2b  EXP-t3t2-attrib k3_campaign.sh (SKIP_BUILD=1): REF T1 T2 T3 x 3 levels, ROUNDS
#       interleaved rounds of kem/mul/split on core 7, then perf stat -> OUT/campaign/
#       (build first: T3_EXTRA=split hw_build_fast.sh experiments/EXP-t3t2-attrib/build_spec.sh
#        "REF T1 T2 T3" "128 192 256")
#   2c  polymul ablation steps (run_bench.sh --mode mul, publish): scalar_zb_A/_AC/_ACB,
#       vector_rvv_D/_V -> results/hardware/k3/benchmarks/components/poly_mul/
#   2d  dudect polymul + kem for scalar_zb, vector_rvv, vector_zvk x 3 levels, N_MAX=DUDECT_N,
#       one worker per timing core (exp_par_cores) -> OUT/dudect/
#
# Env: STEPS (default "2a 2b 2c 2d"), ROUNDS (5), DUDECT_N (1000000), CORES (lib_exp.sh).
# Status: OUT/.status-run_final_k3; wait from the dev machine with
#   scripts/experiments/wait_remote.sh cloudv OUT/.status-run_final_k3 --tail LOG
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh

OUT=$(realpath -m "${1:?usage: $0 OUT}")
STEPS=${STEPS:-"2a 2b 2c 2d"}
ROUNDS=${ROUNDS:-5}
DUDECT_N=${DUDECT_N:-1000000}
LEVELS_ALL="128 192 256"
SHIPPED="scalar_zb vector_rvv vector_zvk"
mkdir -p "$OUT"

busy=$(exp_busy); [[ -z $busy ]] || { echo "host busy, not starting:"; echo "$busy"; exit 3; }
exp_status_file "$OUT/.status-run_final_k3" || exit 1

ts() { TZ=Europe/Athens date '+%F %T'; }
echo "# run_final_k3 commit=$(git rev-parse --short HEAD 2>/dev/null || echo ?) steps=[$STEPS]" \
     "rounds=$ROUNDS dudect_n=$DUDECT_N start=$(ts) Athens" | tee -a "$OUT/steps.txt"

decode_of() { case $1 in scalar_zb) echo scalar_zb ;; vector_rvv) echo rvv ;; vector_zvk) echo zvbc ;; esac; }

step_bd() {
    local v L t rc=0
    for v in $SHIPPED; do for L in $LEVELS_ALL; do for t in polymul kem; do
        taskset -c "$(exp_build_cpus)" make -B -s -f Makefile.hw SUITE=dudect TARGET=$t LEVEL=$L \
            POLYMUL=$v DECODE="$(decode_of $v)" MODE=publish N_MAX="$DUDECT_N" BATCH_SIZE=10000 \
            OUTDIR=build-dudect CC=gcc >/dev/null || { echo "dudect build FAIL $t $v L$L"; rc=1; }
    done; done; done
    ls build-dudect/dudect_* | wc -l
    return $rc
}

step_2a() {
    scripts/bench/run_hw_matrix.sh --board k3 --local --quality publish
}

step_2b() {
    local S=final-k3 rc
    rm -rf "data/$S"
    SKIP_BUILD=1 bash experiments/EXP-t3t2-attrib/k3_campaign.sh "$S" "$LEVELS_ALL" "REF T1 T2 T3" \
        "$ROUNDS" "kem mul split"
    rc=$?
    rm -rf "$OUT/campaign"; mv "data/$S" "$OUT/campaign"
    return $rc
}

step_2c() {
    local v rc=0
    for v in scalar_zb_A scalar_zb_AC scalar_zb_ACB vector_rvv_D vector_rvv_V; do
        scripts/bench/run_bench.sh --platform hw --board k3 --local --quality publish \
            --mode mul --variant "$v" --level all || { echo "ablation FAIL $v"; rc=1; }
    done
    return $rc
}

_dudect_one() {  # CORE "TARGET VARIANT LEVEL"
    local c=$1 t v L bin f
    read -r t v L <<<"$2"
    bin=build-dudect/dudect_${t}_hqc${L}_${v}
    f=$OUT/dudect/dudect_${t}_${v}_${L}.txt
    mkdir -p "$OUT/dudect/$t-$v-$L"
    { echo "# $(ts) Athens core=$c load=$(cut -d' ' -f1 /proc/loadavg) bin=$bin n_max=$DUDECT_N"
      taskset -c "$c" "./$bin" --outdir "$OUT/dudect/$t-$v-$L"; } >"$f" 2>&1 || true
    echo "$(ts) dudect $t $v L$L (core $c): $(grep RESULT "$f" || echo 'no RESULT line')"
}

step_2d() {
    local jobs=() L t v missing=0
    for L in 256 192 128; do for t in kem polymul; do for v in $SHIPPED; do
        jobs+=("$t $v $L")
        [[ -x build-dudect/dudect_${t}_hqc${L}_${v} ]] || missing=1
    done; done; done
    if (( missing )); then step_bd || return 1; fi
    mkdir -p "$OUT/dudect"
    exp_par_cores _dudect_one "${jobs[@]}"
    ! grep -L 'no leakage' "$OUT"/dudect/dudect_*.txt | grep -q .
}

FAILED=0
for s in $STEPS; do
    echo "## step $s start $(ts) Athens load=$(cut -d' ' -f1 /proc/loadavg)" | tee -a "$OUT/steps.txt"
    "step_$s" >"$OUT/step_$s.log" 2>&1
    rc=$?
    (( rc == 0 )) || FAILED=$((FAILED + 1))
    echo "## step $s end $(ts) Athens rc=$rc" | tee -a "$OUT/steps.txt"
done
echo "# run_final_k3 done $(ts) Athens failed_steps=$FAILED" | tee -a "$OUT/steps.txt"
exit $FAILED
