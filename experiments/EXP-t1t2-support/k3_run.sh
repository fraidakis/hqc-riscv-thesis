#!/usr/bin/env bash
# k3_run.sh ROUNDS ["TAGS"] ["KINDS"] [OUT]   (on cloudv, from the repo-copy root)
#   Kinds: kem (bench_kem), split (kem_split -DSPLIT_SUPPORT), probe (support_probe).
#   Interleaved, shuffled, core 7: exp_k3_time in scripts/experiments/lib_exp.sh.
set -uo pipefail
cd "$(dirname "$0")/../.."
source scripts/experiments/lib_exp.sh
exp_bin() {
    local d=build-t1t2s/$1/L$3
    case $2 in
    kem) ls $d/bench_hw_kem_hqc$3_* 2>/dev/null | head -1 ;;
    split) [[ -x $d/kem_split_hqc$3 ]] && echo $d/kem_split_hqc$3 ;;
    probe) echo $d/support_probe_hqc$3 ;;
    esac
}
exp_k3_time "${1:-3}" "${2:-T1 T1nl T2 T3}" "${3:-kem split probe}" "${4:-data-t1t2s}"
