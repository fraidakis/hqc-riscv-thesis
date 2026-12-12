#!/usr/bin/env python3
"""summarize_probe.py DATA_DIR [BASE_TAG] — support_probe CSVs of k3_run.sh (kind probe):
per level and tag, the median over rounds of the per-run median cycles / instret of the
support write per call (omega, omega_r) and per KEM (3 x omega + 6 x omega_r calls),
relative to BASE_TAG (default T2_SHIPPED). Markdown on stdout."""
import csv
import statistics
import sys
from collections import defaultdict
from pathlib import Path

d = Path(sys.argv[1])
base = sys.argv[2] if len(sys.argv) > 2 else "T2_SHIPPED"
v = defaultdict(list)
for f in sorted(d.glob("*_probe.csv")):
    for r in csv.DictReader(l for l in f.read_text().splitlines() if l.strip() and not l.startswith("#")):
        v[(int(r["level"]), r["tag"], r["weight"])].append((int(r["median_cycles"]), int(r["median_instret"])))
med = statistics.median
tags = sorted({k[1] for k in v}, key=lambda t: (t != base, t))
print("| L | tag | cycles/call (omega, omega_r) | per KEM cycles | per KEM instret | / %s | IPC | rounds |" % base)
print("|---|---|---|---:|---:|---:|---:|---:|")
for L in sorted({k[0] for k in v}):
    b = med(c for c, _ in v[(L, base, "per_kem")])
    ws = sorted({k[2] for k in v if k[0] == L and k[2] != "per_kem"}, key=int)
    for t in tags:
        pk = v.get((L, t, "per_kem"))
        if not pk:
            continue
        c, i = med(x for x, _ in pk), med(y for _, y in pk)
        calls = ", ".join(f"{med(x for x, _ in v[(L, t, w)]):,.0f}" for w in ws)
        print(f"| {L} | {t} | {calls} | {c:,.0f} | {i:,.0f} | {c / b:.3f} | {i / c:.2f} | {len(pk)} |")
