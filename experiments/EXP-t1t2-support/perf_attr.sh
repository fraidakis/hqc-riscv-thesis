#!/usr/bin/env bash
# perf_attr.sh OUT ["TAGS"] ["LEVELS"]   (on cloudv, from the repo-copy root, after hw_build_fast)
#   In-situ share of vect_write_support_to_vector in the KEM, for builds where
#   -Wl,--wrap cannot see it (T1: LTO inlines it into
#   vect_sample_fixed_weight{1,2}.constprop). For each TAG x LEVEL:
#     1. builds prof_hqc<L>: the tag's exact KEM gcc line with bench_kem.c ->
#        tests/bench/bench_profile_kem.c (keypair+encaps+decaps once per
#        iteration, no harness) plus -g (debug info only, same code)
#     2. perf stat cycles:u/instructions:u, then perf record -e cycles:u
#     3. resolves every sampled IP with addr2line -f -i; a sample is "support"
#        if vect_write_support_to_vector is anywhere in its inline chain, and
#        "gen" if vect_generate_random_support{1,2} is (and support is not)
#   Writes OUT/perf_attr.csv: tag,level,samples,support,gen,cycles_per_kem,instret_per_kem
set -uo pipefail
cd "$(dirname "$0")/../.."
D=experiments/EXP-t1t2-support
source $D/cfg.sh
OUT=$1; TAGS=${2:-T1 T1nl T2 T3}; LEVELS=${3:-128 192 256}
busy=$(pgrep -af "${BUSY_RE:-k3_run|k3_probe|k3_campaign|k3_dudect|run_cfg.sh}" | grep -v -e pgrep -e perf_attr)
if [[ -n $busy && ${FORCE:-0} != 1 ]]; then
    echo "timing job active on this host (shares core 7), FORCE=1 to run anyway:" >&2
    echo "$busy" >&2
    exit 1
fi
mkdir -p "$OUT"
csv=$OUT/perf_attr.csv
echo "tag,level,samples,support,gen,cycles_per_kem,instret_per_kem" >"$csv"
for L in $LEVELS; do
  case $L in 128) NP=400 ;; 192) NP=200 ;; 256) NP=100 ;; esac
  for T in $TAGS; do
    t1t2s_cfg "$T"
    O=build-t1t2s/$T/L$L
    MKA=(-f Makefile.hw SUITE=bench LEVEL=$L N_ITER=100 N_WARMUP=10 OUTDIR=$O CC=gcc "${MK[@]}")
    base=$(make -B -n -s "${MKA[@]}" kem | sed -e ':a' -e '/\\$/N; s/\\\n//; ta' | grep -E '^gcc ' | head -1)
    base=$(sed -E "s# -o [^ ]+##" <<<"$base")
    bin=$O/prof_hqc$L
    cmd="${base/tests\/bench\/bench_kem.c/tests/bench/bench_profile_kem.c} -g -DN_PROFILE=$NP -o $bin"
    echo "$cmd" >"$O/build_prof.cmd"
    taskset -c 0-6 bash -c "$cmd" >/dev/null 2>&1 || { echo "build fail $T L$L" >&2; continue; }
    st=$(perf stat -x, -e cycles:u,instructions:u -- taskset -c 7 ./$bin 2>&1 >/dev/null)
    cyc=$(awk -F, '/cycles/{print $1}' <<<"$st"); ins=$(awk -F, '/instructions/{print $1}' <<<"$st")
    n=$((NP + 10))
    data=$OUT/${T}_L$L.data
    perf record -q -e cycles:u -c 10007 -o "$data" -- taskset -c 7 ./$bin >/dev/null 2>&1
    perf script -i "$data" -F ip 2>/dev/null | awk '{print $1}' | sort | uniq -c >"$OUT/${T}_L$L.ips"
    awk '{print "0x"$2}' "$OUT/${T}_L$L.ips" | addr2line -f -i -a -e $bin |
      awk '/^0x/{a=$1; next} {print a, $0}' >"$OUT/${T}_L$L.a2l"
    read -r tot sup gen < <(python3 - "$OUT/${T}_L$L.ips" "$OUT/${T}_L$L.a2l" <<'EOF'
import sys, collections
cnt = {}
for l in open(sys.argv[1]):
    c, ip = l.split()
    cnt[int(ip, 16)] = int(c)
chain = collections.defaultdict(set)
for l in open(sys.argv[2]):
    p = l.split(None, 1)
    if len(p) == 2:
        chain[int(p[0], 16)].add(p[1].strip())
tot = sum(cnt.values())
sup = sum(c for ip, c in cnt.items() if "vect_write_support_to_vector" in chain[ip])
gen = sum(c for ip, c in cnt.items() if "vect_write_support_to_vector" not in chain[ip]
          and chain[ip] & {"vect_generate_random_support1", "vect_generate_random_support2"})
print(tot, sup, gen)
EOF
)
    echo "$T,$L,$tot,$sup,$gen,$((cyc / n)),$((ins / n))" | tee -a "$csv"
  done
done
