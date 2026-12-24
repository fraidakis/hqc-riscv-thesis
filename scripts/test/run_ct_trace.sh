#!/usr/bin/env bash
# scripts/test/run_ct_trace.sh
# Spike trace-equivalence constant-time check (tests/ct/trace/).
#
# Builds ct_trace_hqc<L>_<variant> in the variant's KAT build dir (same
# decoder track mapping as run_kat.sh) and runs scripts/test/ct_trace_check.py:
# every trial of polymul / keypair / encaps / decaps must execute the same PCs
# and touch the same memory addresses (vector accesses per element).
#
# Usage:
#   run_ct_trace.sh --variant <name|all> [--level <128|192|256|all|csv>]
#                   [--decode <impl>] [--vlen <bits>] [--no-allowlist]
#
# --vlen (default 256) sets both the VLEN the code is built for and Spike's.
#
# Exit status: 0 all pass, 1 divergence or build failure.

set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
source "${SCRIPT_DIR}/../bench/lib_bench.sh"

usage() { sed -n '2,16p' "$0" | sed 's/^# \{0,1\}//'; }

VARIANT_INPUT="" LEVEL_INPUT="all" VLEN=256 EXTRA=()
ARGS=("$@")
while [[ $# -gt 0 ]]; do
    case "$1" in
        --variant) VARIANT_INPUT="${2:?}"; shift 2 ;;
        --level)   LEVEL_INPUT="${2:?}"; shift 2 ;;
        --decode)  shift 2 ;;                       # handled by bench_parse_track_args
        --vlen)    VLEN="${2:?}"; shift 2 ;;
        --no-allowlist) EXTRA+=(--no-allowlist); shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "ERROR: unknown option $1" >&2; usage >&2; exit 1 ;;
    esac
done
[[ -n "$VARIANT_INPUT" ]] || { echo "ERROR: --variant is required" >&2; exit 1; }

if [[ "$VARIANT_INPUT" == "all" ]]; then
    bench_load_implemented_variants "$REPO_ROOT"
    VARIANTS=("${IMPLEMENTED_VARIANTS[@]}")
else
    VARIANTS=("$VARIANT_INPUT")
fi
if [[ "$LEVEL_INPUT" == "all" ]]; then LEVELS=(128 192 256); else read -r -a LEVELS <<< "${LEVEL_INPUT//,/ }"; fi

ISA="rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb_zvl${VLEN}b"
# The Zvbc leaf shapes and the vector decoder are compiled for one VLEN, and vect_mul
# traps on another, so build for the VLEN that Spike runs (read by
# bench_auto_configure_and_build).
export HQC_VECTOR_BITS="$VLEN"
status=0
for variant in "${VARIANTS[@]}"; do
    # Re-derive the decoder track per variant (the last --variant wins; an
    # explicit --decode is honoured).
    bench_parse_track_args "${ARGS[@]}" --variant "$variant"
    export KECCAK_IMPL=opt
    build_dir="${REPO_ROOT}/build/spike/kat_k${KECCAK_IMPL}_d${DECODE_IMPL}"
    # Own build dir, so the 256-bit KAT build is not reconfigured.
    [[ "$VLEN" == 256 ]] || build_dir+="_vlen${VLEN}"
    for level in "${LEVELS[@]}"; do
        target="ct_trace_hqc${level}_${variant}"
        echo "=== ${target} (decode=${DECODE_IMPL}, VLEN=${VLEN})"
        if ! bench_auto_configure_and_build "$build_dir" "$REPO_ROOT" "$target" spike 0 ct-trace; then
            status=1; continue
        fi
        python3 "${SCRIPT_DIR}/ct_trace_check.py" --elf "${build_dir}/${target}.elf" \
            --isa "$ISA" ${EXTRA[@]+"${EXTRA[@]}"} || status=1
    done
done
exit "$status"
