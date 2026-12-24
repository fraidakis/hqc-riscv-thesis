#!/usr/bin/env bash
# scripts/bench/run_sweep.sh
# Hardware parameter sweep runner for HQC-RISC-V.
#
# Dedicated script for one-off tuning experiments (threshold and hybrid
# sweeps) that don't belong in the main benchmark runner.
#
# This script is ONLY valid for hardware platform usage (BPI-F3).
#
# Examples:
#   run_sweep.sh --type threshold --variant vector_rvv --values "8 16 32"
#   run_sweep.sh --type hybrid --variant vector_rvv --values "16 18 29 36"
#   run_sweep.sh --type threshold --variant vector_rvv --level 192 --values "8 16 32 64"

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

# ── Source shared library ────────────────────────────────────────────────────
# shellcheck source=lib_bench.sh
source "${SCRIPT_DIR}/lib_bench.sh"

# ── Usage ────────────────────────────────────────────────────────────────────
usage() {
    cat <<'EOF'
Usage:
  run_sweep.sh --type threshold|hybrid --variant VARIANT --values "V1 V2 V3" [OPTIONS]

Required:
  --type TYPE         Sweep type: threshold or hybrid
  --variant VARIANT   Variant to sweep (e.g. vector_rvv, vector_zvk)
  --values "V1 V2…"  Space-separated values to sweep over

Options:
  --level LEVEL       Security level: 128, 192, 256, or all (default: 128)
  --local             Run directly on this machine (auto-detected on riscv64)
  --remote HOST       Deploy and run via SSH on HOST
  --core N            CPU core to pin to (default: 7)
  --mode MODE         Generator mode: rvv or zvbc (default: auto from variant)
  -h, --help          Show this help and exit

Sweep types:
  threshold   Vary the Karatsuba recursive threshold parameter.
              Values are integer thresholds (e.g. "8 16 32 64").
              Calls gen_karatsuba_specialized.py --threshold T for each value,
              rebuilds, and runs the benchmark.

  hybrid      Vary the RVV hybrid threshold (scalar/vector transition point).
              Values are integer node sizes (e.g. "16 18 29 36 57").
              Nodes with n <= value use scalar recomposition loops;
              nodes with n > value use RVV intrinsics.
              Calls gen_karatsuba_specialized.py --rvv-hybrid-threshold H
              for each value, rebuilds, and runs the benchmark.

Notes:
  This script is hardware-only. It must run on a RISC-V board (--local)
  or deploy to one (--remote HOST).

Examples:
  run_sweep.sh --type threshold --variant vector_rvv --values "8 16 32"
  run_sweep.sh --type hybrid --variant vector_zvk --values "16 18 29 36 57"
  run_sweep.sh --type hybrid --variant vector_rvv --level all --values "16 18 29 36"
  run_sweep.sh --type threshold --variant vector_rvv --level 256 --values "16 32 64"
EOF
}

# ── Defaults ─────────────────────────────────────────────────────────────────
SWEEP_TYPE=""
VARIANT=""
VALUES=""
LEVEL="128"
REMOTE_HOST=""
LOCAL_MODE=0
CORE=7
GEN_MODE=""  # auto-detected from variant if empty

BENCH_DIR="${REPO_ROOT}/tests/bench"
GEN_SCRIPT="${REPO_ROOT}/scripts/gen/gen_karatsuba_specialized.py"
OUT_DIR="${REPO_ROOT}/results/hardware/sweeps"

# ── Auto-detect local mode ───────────────────────────────────────────────────
if [[ "$(uname -m)" == "riscv64" ]]; then
    LOCAL_MODE=1
fi

# ── Argument Parsing ─────────────────────────────────────────────────────────
while [[ $# -gt 0 ]]; do
    case "$1" in
        --type)
            if [[ $# -lt 2 ]]; then
                echo "ERROR: --type requires a value (threshold or hybrid)" >&2
                usage >&2
                exit 1
            fi
            SWEEP_TYPE="$2"
            shift 2
            ;;
        --variant)
            if [[ $# -lt 2 ]]; then
                echo "ERROR: --variant requires a value" >&2
                usage >&2
                exit 1
            fi
            VARIANT="$(bench_resolve_variant "$2")"
            shift 2
            ;;
        --values)
            if [[ $# -lt 2 ]]; then
                echo "ERROR: --values requires a quoted list of values" >&2
                usage >&2
                exit 1
            fi
            VALUES="$2"
            shift 2
            ;;
        --level)
            if [[ $# -lt 2 ]]; then
                echo "ERROR: --level requires a value" >&2
                usage >&2
                exit 1
            fi
            LEVEL="$2"
            shift 2
            ;;
        --remote)
            if [[ $# -lt 2 ]]; then
                echo "ERROR: --remote requires a host" >&2
                usage >&2
                exit 1
            fi
            REMOTE_HOST="$2"
            LOCAL_MODE=0
            shift 2
            ;;
        --local)
            LOCAL_MODE=1
            shift
            ;;
        --core)
            if [[ $# -lt 2 ]]; then
                echo "ERROR: --core requires a value" >&2
                usage >&2
                exit 1
            fi
            CORE="$2"
            shift 2
            ;;
        --mode)
            if [[ $# -lt 2 ]]; then
                echo "ERROR: --mode requires a value (rvv or zvbc)" >&2
                usage >&2
                exit 1
            fi
            GEN_MODE="$2"
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "ERROR: Unknown option: $1" >&2
            usage >&2
            exit 1
            ;;
    esac
done

# ── Validation ───────────────────────────────────────────────────────────────

# --type is required
if [[ -z "$SWEEP_TYPE" ]]; then
    echo "ERROR: --type is required (threshold or hybrid)" >&2
    usage >&2
    exit 1
fi

# Validate sweep type
if [[ "$SWEEP_TYPE" != "threshold" && "$SWEEP_TYPE" != "hybrid" ]]; then
    echo "ERROR: --type must be 'threshold' or 'hybrid', got: '$SWEEP_TYPE'" >&2
    usage >&2
    exit 1
fi

# --variant is required
if [[ -z "$VARIANT" ]]; then
    echo "ERROR: --variant is required" >&2
    usage >&2
    exit 1
fi

# --values is required
if [[ -z "$VALUES" ]]; then
    echo "ERROR: --values is required (e.g. --values \"8 16 32\")" >&2
    usage >&2
    exit 1
fi

# Validate level (support "all")
if [[ "$LEVEL" != "128" && "$LEVEL" != "192" && "$LEVEL" != "256" && "$LEVEL" != "all" ]]; then
    echo "ERROR: --level must be one of: 128, 192, 256, all; got: '$LEVEL'" >&2
    exit 1
fi

# ── Auto-detect generator mode from variant ──────────────────────────────────
if [[ -z "$GEN_MODE" ]]; then
    case "$VARIANT" in
        *zvk*|*zvbc*)  GEN_MODE="zvbc" ;;
        *)             GEN_MODE="rvv" ;;
    esac
fi

# Validate GEN_MODE
if [[ "$GEN_MODE" != "rvv" && "$GEN_MODE" != "zvbc" ]]; then
    echo "ERROR: --mode must be 'rvv' or 'zvbc', got: '$GEN_MODE'" >&2
    exit 1
fi

# ── Expand level ─────────────────────────────────────────────────────────────
if [[ "$LEVEL" == "all" ]]; then
    LEVELS="128 192 256"
else
    LEVELS="$LEVEL"
fi

# Hardware-only: must have a way to execute
if [[ "$LOCAL_MODE" -eq 0 && -z "$REMOTE_HOST" ]]; then
    echo "ERROR: Not on riscv64 — specify --local or --remote HOST" >&2
    echo "       This script is hardware-only." >&2
    exit 1
fi

# ── Helpers ──────────────────────────────────────────────────────────────────
REMOTE_DIR="~/hqc-riscv"

run_cmd() {
    # Run a command locally or remotely.
    if [[ "$LOCAL_MODE" -eq 1 ]]; then
        eval "$1"
    else
        ssh "$REMOTE_HOST" "$1"
    fi
}

deploy() {
    if [[ "$LOCAL_MODE" -eq 1 ]]; then return; fi
    echo "[deploy] Syncing to ${REMOTE_HOST}:${REMOTE_DIR} ..."
    rsync -az --delete \
        --exclude='.venv' --exclude='build*' --exclude='.git' \
        --exclude='__pycache__' --exclude='.hypothesis' --exclude='.tmp' \
        "${REPO_ROOT}/" "${REMOTE_HOST}:${REMOTE_DIR}/"
}

set_governor() {
    run_cmd "echo performance | sudo tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor >/dev/null 2>&1 || true"
}

hw_build_sweep() {
    local level="$1" variant="$2"
    local dir="$REPO_ROOT"
    if [[ "$LOCAL_MODE" -eq 0 ]]; then dir="${REMOTE_DIR}"; fi
    run_cmd "cd $dir && make -f Makefile.hw SUITE=bench LEVEL=$level POLYMUL=$variant MODE=dev clean >/dev/null 2>&1; make -f Makefile.hw SUITE=bench LEVEL=$level POLYMUL=$variant MODE=dev mul 2>&1 | tail -2"
}

hw_run_sweep() {
    local level="$1" variant="$2"
    local dir="$REPO_ROOT"
    if [[ "$LOCAL_MODE" -eq 0 ]]; then dir="${REMOTE_DIR}"; fi
    local bin="build-hw/bench_hw_mul_hqc${level}_${variant}"
    run_cmd "cd $dir && taskset -c $CORE ./$bin"
}

extract_median_cycles() { echo "$1" | awk -F',' '/^vect_mul,/ {print $4}'; }
extract_median_instret() { echo "$1" | awk -F',' '/^vect_mul,/ {print $9}'; }

print_sweep_result() {
    local label="$1" output="$2"
    local cyc ins
    cyc="$(extract_median_cycles "$output")"
    ins="$(extract_median_instret "$output")"
    if [[ -n "$cyc" && -n "$ins" ]]; then
        local ipc
        ipc=$(awk "BEGIN {printf \"%.3f\", $ins / $cyc}")
        printf "  %-24s median_cycles=%-8s instret=%-8s IPC=%s\n" "$label" "$cyc" "$ins" "$ipc"
    else
        printf "  %-24s (no data)\n" "$label"
    fi
}

# ── SSH connection validation ────────────────────────────────────────────────
if [[ "$LOCAL_MODE" -eq 0 && -n "$REMOTE_HOST" ]]; then
    if ! ssh -o ConnectTimeout=5 -o BatchMode=yes "$REMOTE_HOST" true 2>/dev/null; then
        echo "ERROR: Cannot connect to ${REMOTE_HOST} via SSH." >&2
        echo "       Check that the host is reachable and SSH keys are configured." >&2
        exit 2
    fi
fi

# ── Print configuration ─────────────────────────────────────────────────────
echo "╔══════════════════════════════════════════════════════════════╗"
printf "║  run_sweep.sh                                                ║\n"
printf "║  Type: %-11s  Variant: %-15s Level: %-3s  ║\n" "$SWEEP_TYPE" "$VARIANT" "$LEVEL"
printf "║  Values: %-49s ║\n" "$VALUES"
if [[ -n "$REMOTE_HOST" ]]; then
    printf "║  Remote: %-49s ║\n" "$REMOTE_HOST"
elif [[ "$LOCAL_MODE" -eq 1 ]]; then
    printf "║  Execution: local (core %s)                                  ║\n" "$CORE"
fi
echo "╚══════════════════════════════════════════════════════════════╝"
echo ""

# ── Create sweep output directory ───────────────────────────────────────────
TIMESTAMP="$(date +'%Y-%m-%d_%H-%M')"
SWEEP_OUT_DIR="${OUT_DIR}/${SWEEP_TYPE}/${TIMESTAMP}"
mkdir -p "$SWEEP_OUT_DIR"

# ── Sweep dispatch ───────────────────────────────────────────────────────────
case "$SWEEP_TYPE" in
    threshold)
        # ── Threshold sweep ──────────────────────────────────────────────
        # Vary the Karatsuba recursive threshold parameter.
        # For each threshold value:
        #   1. Regenerate specialized code via gen_karatsuba_specialized.py
        #   2. Rebuild the benchmark binary
        #   3. Run and collect results
        echo "━━━ Threshold Sweep: ${VARIANT}, HQC-${LEVEL} (mode=${GEN_MODE}) ━━━"
        echo "  Values: ${VALUES}"
        echo ""

        deploy
        set_governor

        # CSV output for sweep results
        SWEEP_CSV="${SWEEP_OUT_DIR}/sweep_threshold_$(bench_variant_slug "$VARIANT")_hqc${LEVEL}.csv"
        echo "# date: $(date +'%Y-%m-%d %H:%M')" > "$SWEEP_CSV"
        echo "# variant: ${VARIANT}" >> "$SWEEP_CSV"
        echo "# level: ${LEVEL}" >> "$SWEEP_CSV"
        echo "# mode: ${GEN_MODE}" >> "$SWEEP_CSV"
        echo "# sweep_type: threshold" >> "$SWEEP_CSV"
        echo "threshold,level,median_cycles,median_instret,ipc" >> "$SWEEP_CSV"

        for T in $VALUES; do
            echo "━━━ T=${T} ━━━"

            if [[ "$LOCAL_MODE" -eq 0 ]]; then
                # Remote: generate + build + run on the board
                run_cmd "cd ${REMOTE_DIR} && python3 scripts/gen/gen_karatsuba_specialized.py --mode ${GEN_MODE} --threshold $T"
            else
                # Local: generate + build + run directly
                python3 "$GEN_SCRIPT" --mode "$GEN_MODE" --threshold "$T"
            fi

            for lvl in $LEVELS; do
                hw_build_sweep "$lvl" "$VARIANT"
                output="$(hw_run_sweep "$lvl" "$VARIANT")"

                print_sweep_result "T=${T} L${lvl}" "$output"

                # Record to CSV
                cyc="$(extract_median_cycles "$output")"
                ins="$(extract_median_instret "$output")"
                if [[ -n "$cyc" && -n "$ins" ]]; then
                    ipc=$(awk "BEGIN {printf \"%.3f\", $ins / $cyc}")
                else
                    cyc="${cyc:-0}"; ins="${ins:-0}"; ipc="0.000"
                fi
                echo "${T},${lvl},${cyc},${ins},${ipc}" >> "$SWEEP_CSV"
            done
            echo ""
        done

        # Restore default threshold (T=16)
        if [[ "$LOCAL_MODE" -eq 0 ]]; then
            run_cmd "cd ${REMOTE_DIR} && python3 scripts/gen/gen_karatsuba_specialized.py --mode ${GEN_MODE} --threshold 16"
        else
            python3 "$GEN_SCRIPT" --mode "$GEN_MODE" --threshold 16
        fi
        echo "[sweep] Restored default T=16."
        echo ""
        echo "Results saved to: ${SWEEP_CSV}"
        ;;

    hybrid)
        # ── Hybrid threshold sweep ───────────────────────────────────────
        # Vary the RVV hybrid threshold: nodes with n <= H use scalar
        # recomposition loops, nodes with n > H use RVV intrinsics.
        # The leaf threshold (T=16) remains fixed.
        #
        # For each hybrid threshold value H:
        #   1. Regenerate specialized code with --rvv-hybrid-threshold H
        #   2. Rebuild the benchmark binary
        #   3. Run and collect results for all requested levels
        echo "━━━ Hybrid Threshold Sweep: ${VARIANT}, HQC-${LEVEL} (mode=${GEN_MODE}) ━━━"
        echo "  Values: ${VALUES}"
        echo "  (Leaf threshold T=16 fixed; varying scalar/RVV transition point)"
        echo ""

        deploy
        set_governor

        # CSV output for sweep results (one row per H×level)
        SWEEP_CSV="${SWEEP_OUT_DIR}/sweep_hybrid_$(bench_variant_slug "$VARIANT")_hqc${LEVEL}.csv"
        echo "# date: $(date +'%Y-%m-%d %H:%M')" > "$SWEEP_CSV"
        echo "# variant: ${VARIANT}" >> "$SWEEP_CSV"
        echo "# level: ${LEVEL}" >> "$SWEEP_CSV"
        echo "# mode: ${GEN_MODE}" >> "$SWEEP_CSV"
        echo "# sweep_type: hybrid (rvv_hybrid_threshold)" >> "$SWEEP_CSV"
        echo "hybrid_threshold,level,median_cycles,median_instret,ipc" >> "$SWEEP_CSV"

        for H in $VALUES; do
            echo "━━━ H=${H} (nodes ≤ ${H} → scalar recomp) ━━━"

            if [[ "$LOCAL_MODE" -eq 0 ]]; then
                run_cmd "cd ${REMOTE_DIR} && python3 scripts/gen/gen_karatsuba_specialized.py --mode ${GEN_MODE} --threshold 16 --rvv-hybrid-threshold $H"
            else
                python3 "$GEN_SCRIPT" --mode "$GEN_MODE" --threshold 16 --rvv-hybrid-threshold "$H"
            fi

            for lvl in $LEVELS; do
                hw_build_sweep "$lvl" "$VARIANT"
                output="$(hw_run_sweep "$lvl" "$VARIANT")"

                print_sweep_result "H=${H} L${lvl}" "$output"

                # Record to CSV
                cyc="$(extract_median_cycles "$output")"
                ins="$(extract_median_instret "$output")"
                if [[ -n "$cyc" && -n "$ins" ]]; then
                    ipc=$(awk "BEGIN {printf \"%.3f\", $ins / $cyc}")
                else
                    cyc="${cyc:-0}"; ins="${ins:-0}"; ipc="0.000"
                fi
                echo "${H},${lvl},${cyc},${ins},${ipc}" >> "$SWEEP_CSV"
            done
            echo ""
        done

        # Restore default hybrid threshold (H=29)
        if [[ "$LOCAL_MODE" -eq 0 ]]; then
            run_cmd "cd ${REMOTE_DIR} && python3 scripts/gen/gen_karatsuba_specialized.py --mode ${GEN_MODE} --threshold 16 --rvv-hybrid-threshold 29"
        else
            python3 "$GEN_SCRIPT" --mode "$GEN_MODE" --threshold 16 --rvv-hybrid-threshold 29
        fi
        echo "[sweep] Restored default H=29."
        echo ""
        echo "Results saved to: ${SWEEP_CSV}"
        ;;
esac
