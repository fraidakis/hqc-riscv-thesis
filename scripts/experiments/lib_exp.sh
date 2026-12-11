#!/usr/bin/env bash
# scripts/experiments/lib_exp.sh — shared helpers for experiments/EXP-*/ scripts.
#
# Source it from an experiment script. It defines functions only: it does not
# cd, exit or change shell options.
#
#   K3 timing (on cloudv, from the repo-copy root):
#     exp_k3_time ROUNDS "TAGS" "KINDS" OUT
#       The caller defines  exp_bin TAG KIND LEVEL  printing the benchmark
#       binary's path (relative to the repo-copy root, or absolute), or nothing
#       when that TAG has no binary for KIND/LEVEL.
#       Env: LEVELS (default "128 192 256"), CORE (default 7).
#
#   Spike overlay runs (local, on a scratch copy of the tree):
#     exp_sim_tree NAME              copy the repo to $WORK/tree_NAME, print its path
#     exp_cfg_defines TAG            print "#define" lines for CFG[TAG] (cfg.sh sourced)
#     exp_spike_run TREE DEC VARIANT LABEL "LEVELS" [KEM]
#       Configures TREE/build/spike_d<DEC>; per level runs the KAT and prints
#       the bench_polymul vect_mul instret, plus keypair/encaps/decaps instret
#       when KEM=1. Skips the KAT when EXP_KAT=0. After each passing KAT it runs
#       scripts/ci/check_zvkt.py --scalar on that KAT ELF (seconds; EXP_ZVKT=0 skips
#       it), so a design that needs non-Zkt/Zvkt instructions shows up in the screen.
#       Returns 1 if any KAT or check fails.
#       Logs go to $WORK/kat_<LABEL>_<L>.log and $WORK/zvkt_<LABEL>_<L>.log.
#
# Output CSVs of exp_k3_time are <TAG>_L<L>_r<R>_<KIND>.csv, the format read by
# scripts/experiments/summarize_k3.py.

EXP_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

exp_k3_time() {
    local rounds=$1 tags=$2 kinds=$3 out=$4
    local core=${CORE:-7} r k L T B f
    mkdir -p "$out"
    for r in $(seq 1 "$rounds"); do
        for k in $kinds; do
            for L in ${LEVELS:-128 192 256}; do
                for T in $(printf '%s\n' $tags | shuf); do
                    B=$(exp_bin "$T" "$k" "$L")
                    [[ -n $B && -x $B ]] || { echo "missing $T $k L$L${B:+ ($B)}" >&2; continue; }
                    [[ $B == /* ]] || B=./$B
                    f=$out/${T}_L${L}_r${r}_$k.csv
                    { echo "# $(date '+%F %T') core=$core load=$(cut -d' ' -f1 /proc/loadavg)"
                      taskset -c "$core" "$B"; } >"$f" 2>&1
                done
            done
        done
        echo "round $r done $(TZ=Europe/Athens date '+%T') Athens"
    done
}

exp_sim_tree() {
    local tree="$WORK/tree_$1"
    mkdir -p "$tree"
    rsync -a --delete --exclude '/build*' --exclude '/docs' --exclude '/results' --exclude '.git' \
        "$EXP_REPO/" "$tree/"
    echo "$tree"
}

exp_cfg_defines() {
    local d
    for d in ${CFG[$1]}; do
        d=${d#-D}
        echo "#define ${d%%=*} ${d#*=}"
    done
}

exp_spike_run() {
    local tree=$1 dec=$2 var=$3 label=$4 levels=$5 kem=${6:-0}
    (
        cd "$tree"
        # shellcheck disable=SC1091
        source toolchain/toolchain.env >/dev/null
        local b="$tree/build/spike_d$dec" rc=0 L t k z ins log elf
        cmake -S . -B "$b" -DCMAKE_TOOLCHAIN_FILE=toolchain/riscv-gcc.cmake \
            -DHQC_SIM=spike -DBENCH_N_ITER=1 -DHQC_DECODE_IMPL="$dec" >/dev/null
        for L in $levels; do
            k=skipped z=""
            if [[ ${EXP_KAT:-1} == 1 ]]; then
                log="$WORK/kat_${label}_$L.log"
                scripts/test/run_kat.sh --variant "$var" --level "$L" >"$log" 2>&1 \
                    && k=PASS || { k="FAIL ($log)"; rc=1; }
                elf=$(ls -t build/spike/kat_*/hqc${L}_$var.elf 2>/dev/null | head -1)
                if [[ $k == PASS && ${EXP_ZVKT:-1} == 1 && -n $elf ]]; then
                    log="$WORK/zvkt_${label}_$L.log"
                    python3 scripts/ci/check_zvkt.py --objdump riscv64-unknown-elf-objdump --scalar \
                        --quiet "$elf" >"$log" 2>&1 && z=", zvkt PASS" || { z=", zvkt FAIL ($log)"; rc=1; }
                fi
            fi
            t="bench_polymul_hqc${L}_$var"
            cmake --build "$b" --target "$t" >/dev/null
            ins=$(sim/spike/run.sh --clean "$b/$t.elf" 2>&1 | awk -F, '/^vect_mul,/{print $6}')
            echo "$label L$L: KAT $k$z, vect_mul instret $ins"
            if [[ $kem == 1 ]]; then
                t="bench_hqc${L}_$var"
                cmake --build "$b" --target "$t" >/dev/null
                sim/spike/run.sh --clean "$b/$t.elf" 2>&1 | awk -F, -v p="$label L$L:" \
                    '/^(keypair|encaps|decaps),/{printf "%s %s instret %s\n", p, $1, $6}'
            fi
        done
        exit $rc
    )
}
