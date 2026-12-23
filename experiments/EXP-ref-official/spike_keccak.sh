#!/usr/bin/env bash
# spike_keccak.sh: Keccak instret inside the KEM on Spike, Reference vs shipped (scalar_zb).
# Links spike_split.c into the objects of an existing KEM bench build (default: the one behind
# sim_kem_{scalar-ref,scalar-zb}_latest.csv) with --wrap on the k3_keccak.sh boundaries. Prints CSV.
set -euo pipefail
cd "$(dirname "$0")/../.."; ROOT=$PWD
source toolchain/toolchain.env >/dev/null 2>&1 || true
B=${1:-$ROOT/build/spike/bench_kopt_dref}; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
WRAP=""; for s in vect_mul reed_muller_decode reed_solomon_decode fft fft_retrieve_error_poly code_encode xof_init \
  xof_get_bytes hash_g hash_h hash_i hash_j vect_sample_fixed_weight1 vect_sample_fixed_weight2 vect_set_random; do WRAP+=" -Wl,--wrap=$s"; done
cd "$B"
echo "level,variant,op,component,calls,instructions"
for v in scalar_ref scalar_zb; do for l in 128 192 256; do (
  t=bench_hqc${l}_$v; o=$T/$t
  cc=$(python3 -c 'import json,sys
print(next(r["command"] for r in json.load(open("compile_commands.json")) if sys.argv[1] in r["command"] and r["file"].endswith("bench_kem.c")))' "/$t.dir/")
  cc=${cc%% -o CMakeFiles*}; [[ $v == scalar_zb ]] && cc+=" -DSPLIT_NO_FFT=1"
  eval "$cc -DSPLIT_TAG='\"$v\"' -o $o.o -c $ROOT/experiments/EXP-ref-official/spike_split.c"
  ln=$(sed -E "s#CMakeFiles/$t.dir/tests/bench/bench_kem.c.obj#$o.o#; s# -o $t.elf# -o $o.elf#; s#-Wl,-Map=[^ ]+##" "CMakeFiles/$t.dir/link.txt")
  eval "$ln $WRAP"
  "$SPIKE" --isa=rv64gc_zba_zbb_zbc_zbs "$o.elf" >"$o.csv"
) & done; done; wait
cat "$T"/*.csv | grep -E '^(128|192|256),' | sort -t, -k1,1n -k2,2 -s
