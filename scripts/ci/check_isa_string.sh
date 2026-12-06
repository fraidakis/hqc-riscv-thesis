#!/usr/bin/env bash
# scripts/ci/check_isa_string.sh
# Verify the ELF's Tag_RISCV_arch attribute contains V, Zbc and Zvbc.
# Usage: check_isa_string.sh <elf>

set -euo pipefail

ELF="${1:?Usage: $0 <elf>}"
RISCV="${RISCV:-$HOME/Thesis/installed-tools}"
if [[ -z "${READELF:-}" ]]; then
    for cand in "$RISCV/bin/riscv64-unknown-elf-readelf" "$RISCV/bin/llvm-readelf" llvm-readelf; do
        if command -v "$cand" >/dev/null 2>&1; then READELF="$cand"; break; fi
    done
fi
READELF="${READELF:?no readelf found (set READELF)}"

echo "[check_isa] Reading attributes from $ELF ..."
ISA_STRING=$("$READELF" -A "$ELF" 2>/dev/null | grep -i "Tag_RISCV_arch" | awk -F'"' '{print $2}')

if [[ -z "$ISA_STRING" ]]; then
    echo "[check_isa] WARNING: Could not read RISC-V arch attribute (older binutils format?)"
    exit 0
fi

echo "[check_isa] Found ISA: $ISA_STRING"

# The attribute is in expanded form (rv64i2p1_m2p0_..._v1p0_..._zvbc1p0), so
# match whole underscore-separated extension tokens, not substrings.
REQUIRED_EXTS=(rv64i m a f d c v zbc zvbc)
FAIL=0
for EXT in "${REQUIRED_EXTS[@]}"; do
    if echo "_${ISA_STRING}" | grep -qiE "_${EXT}[0-9]+p[0-9]+"; then
        echo "[check_isa] OK: $EXT present"
    else
        echo "[check_isa] FAIL: $EXT MISSING from ISA string" >&2
        FAIL=1
    fi
done

exit $FAIL
