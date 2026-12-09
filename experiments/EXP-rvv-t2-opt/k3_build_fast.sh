#!/usr/bin/env bash
# k3_build_fast.sh "TAGS" ["LEVELS"] — fast drop-in for k3_build.sh (same outputs).
# Thin wrapper; see scripts/bench/hw_build_fast.sh and ./build_spec.sh.
exec "$(dirname "$0")/../../scripts/bench/hw_build_fast.sh" "$(dirname "$0")/build_spec.sh" "$@"
