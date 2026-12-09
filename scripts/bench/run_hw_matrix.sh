#!/usr/bin/env bash
# scripts/bench/run_hw_matrix.sh
# Run the core hardware benchmark matrix on one board:
#   KEM + polymul for every hw-supported variant of the board,
#   decode (ref, scalar_zb, rvv[, zvbc]) and keccak (ref, opt),
#   each at HQC-128/192/256.
#
# Thin loop over run_bench.sh --platform hw. Results go wherever run_bench.sh
# puts them for the board (bpi-f3 → results/hardware/x60/benchmarks/,
# k3 → results/hardware/k3/benchmarks/). The full log is written under
# build-hw/logs/ (untracked).
#
# Usage:
#   run_hw_matrix.sh --board k3 --local [--quality dev|publish]      # on cloudv, inside tmux
#   run_hw_matrix.sh --board bpi-f3 --remote HOST [--quality publish]
#   run_hw_matrix.sh --board k3 --local --dry-run
#
# Options:
#   --board k3|bpi-f3     Target board (default: k3; bpi-f3 is the historical X60)
#   --remote HOST         Deploy + run on HOST via ssh
#   --local               Run on this machine (must be riscv64)
#   --quality dev|publish Iteration preset (default: dev)
#   --allow-dirty         Skip the clean-tree check (CSV '# commit:' would be inexact)
#   --dry-run             Print the steps without running them

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

BOARD="k3"
QUALITY="dev"
TARGET_ARGS=()
ALLOW_DIRTY=0
DRY_RUN=0

usage() { sed -n '3,/^$/{s/^# \{0,1\}//;p}' "$0"; }

while [[ $# -gt 0 ]]; do
    case "$1" in
        --board)       BOARD="$2"; shift 2 ;;
        --remote)      TARGET_ARGS=(--remote "$2"); shift 2 ;;
        --local)       TARGET_ARGS=(--local); shift ;;
        --quality)     QUALITY="$2"; shift 2 ;;
        --allow-dirty) ALLOW_DIRTY=1; shift ;;
        --dry-run)     DRY_RUN=1; shift ;;
        -h|--help)     usage; exit 0 ;;
        *) echo "ERROR: Unknown option: $1" >&2; usage >&2; exit 1 ;;
    esac
done

if [[ ${#TARGET_ARGS[@]} -eq 0 ]]; then
    echo "ERROR: specify --remote HOST or --local" >&2
    exit 1
fi

case "$BOARD" in
    k3)     DECODE_IMPLS=(ref scalar_zb rvv zvbc) ;;
    bpi-f3) DECODE_IMPLS=(ref scalar_zb rvv) ;;
    *) echo "ERROR: --board must be bpi-f3 or k3, got '$BOARD'" >&2; exit 1 ;;
esac
KECCAK_IMPLS=(ref opt)

# ── Preflight ────────────────────────────────────────────────────────────────
if [[ $DRY_RUN -eq 0 ]]; then
    if [[ $ALLOW_DIRTY -eq 0 ]] && [[ -n "$(git -C "$REPO_ROOT" status --porcelain --untracked-files=no)" ]]; then
        echo "ERROR: working tree has uncommitted changes; the CSV '# commit:' header" >&2
        echo "       would not describe the code that ran. Commit/stash or pass --allow-dirty." >&2
        exit 1
    fi
    if [[ "${TARGET_ARGS[0]}" == "--remote" ]]; then
        if ! ssh -o BatchMode=yes -o ConnectTimeout=8 "${TARGET_ARGS[1]}" true; then
            echo "ERROR: cannot ssh to ${TARGET_ARGS[1]} with key auth" >&2
            exit 1
        fi
    elif [[ "$(uname -m)" != "riscv64" ]]; then
        echo "ERROR: --local requires a riscv64 host" >&2
        exit 1
    fi
fi

# ── Logging ──────────────────────────────────────────────────────────────────
LOG_DIR="${REPO_ROOT}/build-hw/logs"
LOG_FILE="${LOG_DIR}/hw_matrix_${BOARD}_$(date +'%Y-%m-%d_%H-%M').log"
if [[ $DRY_RUN -eq 0 ]]; then
    mkdir -p "$LOG_DIR"
    exec > >(tee -a "$LOG_FILE") 2>&1
fi

PASS=0
FAIL=0
FAILED_STEPS=()
START_TIME=$(date +%s)
COMMON=(--platform hw --board "$BOARD" --quality "$QUALITY" --level all "${TARGET_ARGS[@]}")

run() {
    echo ""
    echo "┌─────────────────────────────────────────────────────────────────"
    echo "│ run_bench.sh $*"
    echo "└─────────────────────────────────────────────────────────────────"
    if [[ $DRY_RUN -eq 1 ]]; then
        return 0
    fi
    if "${SCRIPT_DIR}/run_bench.sh" "${COMMON[@]}" "$@"; then
        PASS=$((PASS + 1))
    else
        FAIL=$((FAIL + 1))
        FAILED_STEPS+=("$*")
        echo "  ⚠ FAILED: $*"
    fi
}

echo "hw matrix: board=${BOARD} quality=${QUALITY} target=${TARGET_ARGS[*]} commit=$(git -C "$REPO_ROOT" rev-parse --short HEAD 2>/dev/null || echo unknown)"

run --mode kem --variant all
run --mode mul --variant all
for impl in "${DECODE_IMPLS[@]}"; do
    run --mode decode --decode "$impl"
done
for impl in "${KECCAK_IMPLS[@]}"; do
    run --mode keccak --keccak "$impl"
done

ELAPSED=$(( $(date +%s) - START_TIME ))
echo ""
echo "══════════════════════════════════════════════════════════════════"
echo "  hw matrix done (board=${BOARD})  passed: ${PASS}  failed: ${FAIL}  elapsed: $((ELAPSED / 60))m $((ELAPSED % 60))s"
for s in "${FAILED_STEPS[@]+"${FAILED_STEPS[@]}"}"; do
    echo "  ✗ $s"
done
if [[ $DRY_RUN -eq 0 ]]; then
    echo "  log: ${LOG_FILE}"
fi
echo "══════════════════════════════════════════════════════════════════"
[[ $FAIL -eq 0 ]]
