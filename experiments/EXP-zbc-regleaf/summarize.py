#!/usr/bin/env python3
"""summarize.py DATA_DIR — median over rounds of per-run median cycles.

Reads <TAG>_L<L>_r<R>_<kind>.csv written by k3_run.sh. Prints, per kind,
a table: L, TAG, median [min-max over rounds], instret, x vs T1 and vs T2.
For kem, the value is keypair+encaps+decaps medians summed per run.
"""
import csv, re, statistics, sys
from collections import defaultdict
from pathlib import Path

d = Path(sys.argv[1])
runs = defaultdict(list)   # (kind, L, TAG) -> [cycles per round]
ins = {}
for f in sorted(d.glob("*_L*_r*_*.csv")):
    m = re.match(r"(.+)_L(\d+)_r(\d+)_(mul|kem)\.csv", f.name)
    if not m:
        continue
    tag, L, _, kind = m.group(1), int(m.group(2)), m.group(3), m.group(4)
    rows = [l for l in f.read_text().splitlines() if l and not l.startswith(("#", "WARNING", "  Run"))]
    rd = list(csv.DictReader(rows))
    if kind == "mul":
        r = [x for x in rd if x["op"] == "vect_mul"]
        if not r:
            continue
        runs[(kind, L, tag)].append(int(r[0]["median_cycles"]))
        ins[(kind, L, tag)] = int(r[0]["instret"])
    else:
        ops = {x["op"]: x for x in rd}
        if not all(o in ops for o in ("keypair", "encaps", "decaps")):
            continue
        runs[(kind, L, tag)].append(sum(int(ops[o]["median_cycles"]) for o in ("keypair", "encaps", "decaps")))
        ins[(kind, L, tag)] = sum(int(ops[o]["instret"]) for o in ("keypair", "encaps", "decaps"))

for kind in ("mul", "kem"):
    keys = sorted(k for k in runs if k[0] == kind)
    if not keys:
        continue
    print(f"\n## {kind}: median cycles over rounds [min-max]")
    print("| L | TAG | cycles | instret | / shipped T1 | / T2 | rounds |")
    print("|---|---|---|---|---|---|---|")
    for L in sorted({k[1] for k in keys}):
        med = {k[2]: statistics.median(runs[k]) for k in keys if k[1] == L}
        for tag in sorted(med, key=med.get):
            v = runs[(kind, L, tag)]
            rel = lambda b: f"{med[tag] / med[b]:.3f}" if b in med else "-"
            print(f"| {L} | {tag} | {med[tag]:,.0f} [{min(v):,}-{max(v):,}] | {ins[(kind, L, tag)]:,} "
                  f"| {rel('SHIPPED')} | {rel('T2')} | {len(v)} |")
