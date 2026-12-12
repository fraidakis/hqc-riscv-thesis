#!/usr/bin/env bash
# scripts/experiments/lib_exp.sh — shared helpers for experiments/EXP-*/ scripts.
#
# Source it from an experiment script. It defines functions only: it does not
# cd, exit or change shell options.
#
#   K3 (on cloudv, from the repo-copy root). Timing cores: CORES, default "3 7"
#   (one X100 per 4-core L2 cluster; running both at once is within run-to-run
#   noise of core 7 alone, docs/hardware/K3_TIMING_CORES.md). CORES=7 (or the
#   old CORE=7) gives the single-core behaviour. Never build while timing.
#     exp_cores                      print the timing cores
#     exp_build_cpus                 print this process's CPUs minus the timing
#                                    cores, as a taskset list (e.g. 0,1,2,4,5,6)
#     exp_busy                       print other people's timing / dudect / perf /
#                                    build / gem5 jobs, by name or by single-CPU
#                                    affinity (own process tree and ancestors
#                                    excluded); empty when the host is free
#     exp_k3_time ROUNDS "TAGS" "KINDS" OUT
#       The caller defines  exp_bin TAG KIND LEVEL  printing the benchmark
#       binary's path (relative to the repo-copy root, or absolute), or nothing
#       when that TAG has no binary for KIND/LEVEL. ROUNDS is the total: with n
#       cores, core i runs rounds i, i+n, ... in parallel (each core its own
#       shuffled order of every tag), so the wall time drops n-fold. Each core
#       must time the base tags too: summarize_k3.py takes ratios within a core.
#       Env: LEVELS (default "128 192 256"), CORES.
#     exp_par_cores FN JOB...
#       Runs "FN CORE JOB" for every JOB, one worker per timing core, each worker
#       taking the next job when it finishes (dudect, probes). Returns when all are done.
#     exp_status_file FILE
#       Writes "running PID <time>" to FILE now and "done RC <time>" when this shell
#       exits, whether it succeeds, fails or gets INT/TERM (it sets the EXIT trap). Returns 1
#       without touching FILE when it says "running" with a live PID (another run, same OUT).
#       Prints the command that waits for it from the dev machine:
#         scripts/experiments/wait_remote.sh cloudv /abs/path/FILE
#       exp_k3_time calls it for OUT/.status-<script> unless the caller already did;
#       k3_screen.sh writes OUT/.status-k3_screen. Wait on that file, never on pgrep -f
#       over ssh: the pattern matches the remote bash -c running the pgrep itself.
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
# Output CSVs of exp_k3_time are <TAG>_L<L>_r<R>_<KIND>.csv on one core and
# <TAG>_L<L>_r<R>c<CORE>_<KIND>.csv on several, the format read by
# scripts/experiments/summarize_k3.py.

EXP_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

exp_cores() {
    echo "${CORES:-${CORE:-3 7}}"
}

exp_build_cpus() {
    local tc=" $(exp_cores) "
    awk '/^Cpus_allowed_list/{print $2}' /proc/self/status | tr ',' '\n' |
        while IFS=- read -r a b; do seq "$a" "${b:-$a}"; done |
        while read -r c; do [[ $tc == *" $c "* ]] || echo "$c"; done | paste -sd,
}

_exp_pinned() {  # pids of user processes (not kernel threads) with one-CPU affinity
    local pid
    grep -H '^Cpus_allowed_list:' /proc/[0-9]*/status 2>/dev/null |
        awk -F'[/:\t ]+' '$NF ~ /^[0-9]+$/ {print $3}' |
        while read -r pid; do
            [[ -n $(tr -d '\0' 2>/dev/null <"/proc/$pid/cmdline") ]] && echo "$pid"
        done
}

exp_busy() {
    local re=${EXP_BUSY_RE:-"k3_run|k3_campaign|k3_probe|k3_dudect|k3_screen|run_cfg|dudect|perf_attr|perf (stat|record)|gem5|hw_build_fast"}
    local anc=" " p=$$ q mine cmd
    while (( p > 1 )); do anc+="$p "; p=$(awk '{print $4}' /proc/$p/stat 2>/dev/null) || break; done
    # by name, plus any user process pinned to a single CPU (a measurement under
    # whatever script name: nothing else on the host runs with one-CPU affinity)
    for q in $( { pgrep -f "$re"; _exp_pinned; } | sort -un); do
        [[ $anc == *" $q "* ]] && continue
        mine=0; p=$q
        while (( p > 1 )); do
            [[ $p == "$$" ]] && { mine=1; break; }
            p=$(awk '{print $4}' /proc/$p/stat 2>/dev/null) || break
        done
        (( mine )) && continue
        # already gone: a short-lived process (often this check's own pipeline), not a job
        cmd=$(tr '\0' ' ' 2>/dev/null </proc/$q/cmdline) && [[ -n $cmd ]] || continue
        echo "  $q ${cmd:0:90}"
    done
}

_exp_k3_rounds() {  # CORE "ROUNDS" TAGS KINDS OUT SUFFIX(0|1)
    local core=$1 rs=$2 tags=$3 kinds=$4 out=$5 cs="" r k L T B f
    [[ $6 == 1 ]] && cs=c$core
    for r in $rs; do
        for k in $kinds; do
            for L in ${LEVELS:-128 192 256}; do
                for T in $(printf '%s\n' $tags | shuf); do
                    B=$(exp_bin "$T" "$k" "$L")
                    [[ -n $B && -x $B ]] || { echo "missing $T $k L$L${B:+ ($B)}" >&2; continue; }
                    [[ $B == /* ]] || B=./$B
                    f=$out/${T}_L${L}_r${r}${cs}_$k.csv
                    { echo "# $(date '+%F %T') core=$core load=$(cut -d' ' -f1 /proc/loadavg)"
                      taskset -c "$core" "$B"; } >"$f" 2>&1
                done
            done
        done
        echo "round $r done on core $core $(TZ=Europe/Athens date '+%T') Athens"
    done
}

_exp_status_exit() {
    echo "done $1 $(TZ=Europe/Athens date '+%F %T') Athens" >"$_EXP_STATUS_FILE"
}

exp_status_file() {
    local f=$1 s p
    mkdir -p "$(dirname "$f")"
    # another live run owns this file (same OUT): leave it alone, or our exit
    # would write "done" over a run that is still going
    if [[ -f $f ]] && read -r s p _ <"$f" && [[ $s == running && $p != "$$" ]] &&
        kill -0 "$p" 2>/dev/null; then
        echo "status file $f belongs to running PID $p: use another OUT" >&2
        return 1
    fi
    _EXP_STATUS_FILE=$(realpath "$f")
    echo "running $$ $(TZ=Europe/Athens date '+%F %T') Athens" >"$_EXP_STATUS_FILE"
    trap '_exp_status_exit $?' EXIT
    trap 'exit 130' INT
    trap 'exit 143' TERM
    echo "# status: $_EXP_STATUS_FILE (wait: scripts/experiments/wait_remote.sh ${EXP_SSH_HOST:-cloudv} $_EXP_STATUS_FILE)"
}

exp_k3_time() {
    local rounds=$1 tags=$2 kinds=$3 out=$4
    local cores=($(exp_cores)) n i r rs pids=()
    n=${#cores[@]}
    mkdir -p "$out"
    [[ -n ${_EXP_STATUS_FILE:-} ]] || exp_status_file "$out/.status-$(basename "$0" .sh)" || return 1
    if (( n == 1 )); then
        _exp_k3_rounds "${cores[0]}" "$(seq 1 "$rounds")" "$tags" "$kinds" "$out" 0
        return
    fi
    for i in "${!cores[@]}"; do
        rs=""; for ((r = i + 1; r <= rounds; r += n)); do rs+=" $r"; done
        [[ -n $rs ]] || continue
        _exp_k3_rounds "${cores[$i]}" "$rs" "$tags" "$kinds" "$out" 1 & pids+=($!)
    done
    wait "${pids[@]}"
}

exp_par_cores() {
    local fn=$1 q c pids=(); shift
    q=$(mktemp); printf '%s\n' "$@" >"$q"
    for c in $(exp_cores); do
        (
            while :; do
                job=$(flock "$q.lock" bash -c 'l=$(head -n1 "$1"); [[ -n $l ]] && sed -i 1d "$1"; printf %s "$l"' _ "$q")
                [[ -n $job ]] || break
                "$fn" "$c" "$job"
            done
        ) & pids+=($!)
    done
    wait "${pids[@]}"
    rm -f "$q" "$q.lock"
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
