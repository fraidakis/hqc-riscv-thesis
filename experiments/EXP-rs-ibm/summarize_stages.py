#!/usr/bin/env python3
"""summarize_stages.py [--compare[-only] BASE] SPLIT_CSV [SPLIT_CSV ...] — markdown tables from
run_rs_stages.sh output.

Per (level, track): median over rounds of the per-run median cycles per stage, instret,
IPC, share of the stage sum, and the max round-to-round spread. With several CSVs, each
gets its own table set, headed by its path. --compare BASE adds, for runs with VARS
(tracks named <track>@<var>), the BM (elp) and full-RS cycles of every variant against
<track>@BASE (--compare-only: just those)."""
import csv
import re
import statistics as st
import sys
from collections import defaultdict

STAGES = ["syn", "elp", "zpoly", "eval", "corr"]


def table(path):
    d = defaultdict(list)
    for r in csv.DictReader(open(path)):
        d[(r["level"], r["track"], r["stage"])].append(
            (float(r["median_cycles"]), float(r["median_instret"])))
    tracks = sorted({k[1] for k in d}, key=lambda t: (("scalar", "rvv", "zvbc").index(re.split("[_@]", t)[0]), t))
    levels = sorted({k[0] for k in d}, key=int)
    print(f"### {path}\n")
    print("Cycles per call (instret, IPC, share of the stage sum); spread = max round-to-round range.\n")
    print("| L | track | " + " | ".join(STAGES) + " | sum | full RS | spread |")
    print("|---|---|" + "---|" * (len(STAGES) + 3))
    for L in levels:
        for t in tracks:
            cyc = {s: st.median(x[0] for x in d[(L, t, s)]) for s in STAGES + ["full"]}
            ins = {s: st.median(x[1] for x in d[(L, t, s)]) for s in STAGES + ["full"]}
            spread = max((max(x[0] for x in d[(L, t, s)]) - min(x[0] for x in d[(L, t, s)]))
                         / cyc[s] * 100 for s in STAGES + ["full"])
            tot = sum(cyc[s] for s in STAGES)
            cells = [f"{cyc[s]:,.0f} ({ins[s]:,.0f}, {ins[s] / cyc[s]:.2f}, {cyc[s] / tot:.0%})"
                     for s in STAGES]
            print(f"| {L} | {t} | " + " | ".join(cells)
                  + f" | {tot:,.0f} | {cyc['full']:,.0f} ({ins['full'] / cyc['full']:.2f}) | {spread:.1f}% |")
    print()


def compare(path, base):
    d = defaultdict(list)
    for r in csv.DictReader(open(path)):
        d[(r["level"], r["track"], r["stage"])].append(
            (float(r["median_cycles"]), float(r["median_instret"])))
    med = {k: (st.median(x[0] for x in v), st.median(x[1] for x in v)) for k, v in d.items()}
    levels = sorted({k[0] for k in d}, key=int)
    tracks = sorted({k[1].split("@")[0] for k in d if "@" in k[1]},
                    key=lambda t: ("scalar", "rvv", "zvbc").index(t))
    print(f"### {path}: variants against {base}\n")
    print("BM cycles (instret, IPC) and full-RS cycles (change against the base).\n")
    print("| L | track | variant | BM | BM change | RS | RS change |")
    print("|---|---|---|---|---|---|---|")
    for L in levels:
        for t in tracks:
            b = (L, f"{t}@{base}")
            if (b + ("elp",)) not in med:
                continue
            vs = sorted({k[1] for k in d if k[0] == L and k[1].startswith(t + "@")},
                        key=lambda v: (v != b[1], v))
            for v in vs:
                e, f = med[(L, v, "elp")], med[(L, v, "full")]
                be, bf = med[b + ("elp",)], med[b + ("full",)]
                print(f"| {L} | {t} | {v.split('@')[1]} | {e[0]:,.0f} ({e[1]:,.0f}, {e[1] / e[0]:.2f}) | "
                      f"{e[0] / be[0] - 1:+.1%} | {f[0]:,.0f} | {f[0] - bf[0]:+,.0f} ({f[0] / bf[0] - 1:+.1%}) |")
    print()


args = sys.argv[1:]
base, only = None, False
if args[:1] in (["--compare"], ["--compare-only"]):
    base, only, args = args[1], args[0] == "--compare-only", args[2:]
for p in args:
    if not only:
        table(p)
    if base:
        compare(p, base)
