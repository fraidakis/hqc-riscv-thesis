#!/usr/bin/env bash
# toolchain/build-spike.sh
# Clone and build Spike (riscv-isa-sim) optimised for benchmarking.
#
# Key flags:
#   CXXFLAGS="-O3 -march=native"   — maximise host simulation throughput
#   --enable-commitlog             — keep the capability (disabled at runtime
#                                    by not passing --log-commits / -l)
#
# Omitting -O3/-march=native leaves Spike at the autoconf default of -O2,
# which combined with an unstripped debug binary (201 MB) can add 20–40%
# extra overhead on top of any logging-related slowdowns.

#
# The Spike commit is pinned (same as CI and toolchain/VERSIONS.md).
# Override with SPIKE_REF=<commit> to build a different one.

set -euo pipefail

# Install next to the toolchain that toolchain.env finds ($HOME/riscv-tools if none).
# Override the source directory with SPIKE_SRC=<dir>.
if [[ -z "${RISCV:-}" ]]; then
    source "$(dirname "${BASH_SOURCE[0]}")/toolchain.env" >/dev/null 2>&1 || true
fi
PREFIX="$RISCV"
SRCDIR="${SPIKE_SRC:-$PREFIX/src/riscv-isa-sim}"
SPIKE_REF="${SPIKE_REF:-770ce31f7543f57472b35e66600085ea81184bb2}"

if [[ ! -d "$SRCDIR" ]]; then
    echo "[build-spike] Cloning riscv-isa-sim ..."
    git clone https://github.com/riscv-software-src/riscv-isa-sim.git "$SRCDIR"
fi

if ! git -C "$SRCDIR" cat-file -e "${SPIKE_REF}^{commit}" 2>/dev/null; then
    echo "[build-spike] Fetching $SPIKE_REF ..."
    git -C "$SRCDIR" fetch -q origin
fi
echo "[build-spike] Checking out $SPIKE_REF ..."
git -C "$SRCDIR" checkout -q --detach "$SPIKE_REF"

echo "[build-spike] Configuring with -O3 -march=native ..."
mkdir -p "$SRCDIR/build"
(cd "$SRCDIR/build" && \
    CXXFLAGS="-O3 -march=native" \
    CFLAGS="-O3 -march=native" \
    "$SRCDIR/configure" \
        --prefix="$PREFIX" \
        2>&1 | tail -5)

# Clean object files so that the new CXXFLAGS are actually applied.
# Without this, make is a no-op when sources are unchanged.
echo "[build-spike] Cleaning stale object files ..."
make clean -C "$SRCDIR/build" 2>&1 | tail -2

echo "[build-spike] Building ..."
make -j"$(nproc)" -C "$SRCDIR/build" 2>&1 | tail -5

echo "[build-spike] Installing ..."
make install -C "$SRCDIR/build"

echo "[build-spike] Stripping debug symbols to reduce binary size ..."
strip "$PREFIX/bin/spike" || true

echo "[build-spike] Done. Spike: $PREFIX/bin/spike"
# Spike has no --version and exits non-zero after --help, so read its banner without
# letting that (or SIGPIPE from head) become this script's exit status.
banner="$("$PREFIX/bin/spike" --help 2>&1 || true)"
echo "${banner%%$'\n'*}"
[[ "$banner" == *"Spike RISC-V ISA Simulator"* ]]
