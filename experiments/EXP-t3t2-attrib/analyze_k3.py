#!/usr/bin/env python3
"""analyze_k3.py DATA_DIR [--tags T2,T3,...] [--levels 128,...] [--md]

Summarises a K3 campaign directory (data/<session>/, files from run_cfg.sh):
  kem    : per-round median cycles per op (keypair/encaps/decaps) -> KEM total;
           reported value = median over rounds, plus min/max over rounds
  mul    : vect_mul median cycles / instret
  decode : RM+RS decode bench median cycles
  keccak : Keccak bench rows
  split  : kem_split per (op, component) median cycles/instret (median over rounds)
  node   : node_probe per (func, n) median cycles (median over rounds)
"""
import csv
import glob
import io
import os
import re
import statistics as st
import sys
from collections import defaultdict


def rows(path):
    lines = [l for l in open(path) if l.strip() and not l.startswith("#") and not l.startswith("WARNING")
             and not l.startswith("  Run:")]
    hdr = None
    for i, l in enumerate(lines):
        if "," in l and (l.startswith("op,") or l.startswith("tag,") or l.startswith("component,")
                         or l.startswith("kernel,") or l.startswith("decode,") or l.startswith("keccak,")):
            hdr = i
            break
    if hdr is None:
        return []
    return list(csv.DictReader(io.StringIO("".join(lines[hdr:]))))


def med(v):
    return st.median(v) if v else float("nan")


def main():
    d = sys.argv[1]
    args = sys.argv[2:]
    tags = levels = None
    md = "--md" in args
    if "--tags" in args:
        tags = args[args.index("--tags") + 1].split(",")
    if "--levels" in args:
        levels = args[args.index("--levels") + 1].split(",")
    files = glob.glob(f"{d}/*_L*_r*_*.csv")
    pat = re.compile(r"(.+)_L(\d+)_r(\d+)_(\w+)\.csv$")
    data = defaultdict(lambda: defaultdict(list))  # (tag, L, kind) -> round -> rows
    for f in files:
        m = pat.match(os.path.basename(f))
        if not m:
            continue
        tag, L, r, kind = m.groups()
        data[(tag, L, kind)][int(r)] = rows(f)
    all_tags = sorted({k[0] for k in data}, key=lambda t: (tags.index(t) if tags and t in tags else 99, t))
    all_L = sorted({k[1] for k in data})
    if tags:
        all_tags = [t for t in tags if t in all_tags]
    if levels:
        all_L = [L for L in all_L if L in levels]

    out = []
    p = out.append
    # ── KEM totals ────────────────────────────────────────────────────────
    p("## KEM (bench_kem, median cycles per op; value = median over rounds [min-max])")
    p("| L | tag | keypair | encaps | decaps | KEM total | rounds | instret total |")
    p("|---|---|---|---|---|---|---|---|")
    kem_tot = {}
    for L in all_L:
        for t in all_tags:
            rr = data.get((t, L, "kem"), {})
            if not rr:
                continue
            per_round = []
            ops = defaultdict(list)
            ins = 0
            for r, rs in sorted(rr.items()):
                tot = 0
                for row in rs:
                    c = float(row["median_cycles"])
                    ops[row["op"]].append(c)
                    tot += c
                    if r == min(rr):
                        ins += float(row["instret"])
                per_round.append(tot)
            kem_tot[(t, L)] = med(per_round)
            p(f"| {L} | {t} | {med(ops['keypair']):,.0f} | {med(ops['encaps']):,.0f} | {med(ops['decaps']):,.0f} | "
              f"**{med(per_round):,.0f}** [{min(per_round):,.0f}-{max(per_round):,.0f}] | {len(per_round)} | {ins:,.0f} |")
    # ratios vs T2
    p("")
    p("| L | tag | KEM / T2 |")
    p("|---|---|---|")
    for L in all_L:
        base = kem_tot.get(("T2", L))
        for t in all_tags:
            if (t, L) in kem_tot and base:
                p(f"| {L} | {t} | {kem_tot[(t, L)] / base:.3f} |")
    # ── mul / decode / keccak ─────────────────────────────────────────────
    p("")
    p("## Component benches (median over rounds of per-run median)")
    p("| L | tag | vect_mul cyc | vect_mul instret | decode cyc | decode instret | keccak rows |")
    p("|---|---|---|---|---|---|---|")
    for L in all_L:
        for t in all_tags:
            def get(kind, col, filt=None):
                v = []
                for r, rs in data.get((t, L, kind), {}).items():
                    for row in rs:
                        if filt and not filt(row):
                            continue
                        if col in row:
                            v.append(float(row[col]))
                            break
                return med(v)
            mc = get("mul", "median_cycles")
            mi = get("mul", "instret")
            dc = get("decode", "median_cycles")
            di = get("decode", "instret")
            kk = []
            for r, rs in sorted(data.get((t, L, "keccak"), {}).items())[:1]:
                kk = [f"{row.get('op', row.get('component', '?'))}={float(row['median_cycles']):,.0f}"
                      for row in rs if "median_cycles" in row]
            p(f"| {L} | {t} | {mc:,.0f} | {mi:,.0f} | {dc:,.0f} | {di:,.0f} | {' '.join(kk)} |")
    # ── split ─────────────────────────────────────────────────────────────
    p("")
    p("## kem_split: KEM total per component (sum over ops; median over rounds)")
    comps = ["polymul", "rm", "rs", "fft", "keccak", "sample", "encode", "other", "TOTAL"]
    p("| L | tag | " + " | ".join(comps) + " |")
    p("|---|---|" + "---|" * len(comps))
    split_tab = {}
    for L in all_L:
        for t in all_tags:
            rr = data.get((t, L, "split"), {})
            if not rr:
                continue
            vals = defaultdict(list)
            ivals = defaultdict(list)
            for r, rs in rr.items():
                acc = defaultdict(float)
                iacc = defaultdict(float)
                for row in rs:
                    acc[row["component"]] += float(row["median_cycles"])
                    iacc[row["component"]] += float(row["median_instret"])
                for c in comps:
                    vals[c].append(acc[c])
                    ivals[c].append(iacc[c])
            split_tab[(t, L)] = ({c: med(vals[c]) for c in comps}, {c: med(ivals[c]) for c in comps})
            p(f"| {L} | {t} | " + " | ".join(f"{med(vals[c]):,.0f}" for c in comps) + " |")
    p("")
    p("instret:")
    p("| L | tag | " + " | ".join(comps) + " |")
    p("|---|---|" + "---|" * len(comps))
    for (t, L), (cy, ins) in split_tab.items():
        p(f"| {L} | {t} | " + " | ".join(f"{ins[c]:,.0f}" for c in comps) + " |")
    # gap vs T2
    p("")
    p("## kem_split gap vs T2 (cycles)")
    p("| L | tag | " + " | ".join(comps) + " |")
    p("|---|---|" + "---|" * len(comps))
    for L in all_L:
        if ("T2", L) not in split_tab:
            continue
        b = split_tab[("T2", L)][0]
        for t in all_tags:
            if t == "T2" or (t, L) not in split_tab:
                continue
            c = split_tab[(t, L)][0]
            p(f"| {L} | {t} | " + " | ".join(f"{c[k] - b[k]:+,.0f}" for k in comps) + " |")
    # ── node ──────────────────────────────────────────────────────────────
    p("")
    p("## node_probe (median over rounds; cycles per call / instret per call)")
    for L in all_L:
        funcs = []
        tabs = {}
        for t in all_tags:
            rr = data.get((t, L, "node"), {})
            if not rr:
                continue
            v = defaultdict(list)
            vi = {}
            for r, rs in rr.items():
                for row in rs:
                    k = (row["func"], int(row["n"]))
                    v[k].append(float(row["median_cyc"]))
                    vi[k] = float(row["median_ins"])
                    if k not in funcs:
                        funcs.append(k)
            tabs[t] = {k: (med(x), vi[k]) for k, x in v.items()}
        if not tabs:
            continue
        p(f"\nL{L}:")
        p("| func | n | " + " | ".join(tabs) + " |")
        p("|---|---|" + "---|" * len(tabs))
        for k in funcs:
            p(f"| {k[0]} | {k[1]} | " + " | ".join(
                f"{tabs[t][k][0]:,.0f} ({tabs[t][k][1]:,.0f})" if k in tabs[t] else "" for t in tabs) + " |")
    # ── perf stat ─────────────────────────────────────────────────────────
    pf = sorted(glob.glob(f"{d}/*_perfstat_*.csv"))
    if pf:
        p("")
        p("## perf stat (whole bench binary, user-only)")
        p("| file | cycles | instructions | IPC | br-miss | L1D loads | L1D load-miss | L1D stores | L1D store-miss |")
        p("|---|---|---|---|---|---|---|---|---|")
        for f in pf:
            ev = {}
            for l in open(f):
                parts = l.strip().split(",")
                if len(parts) > 2 and parts[0].replace(".", "").isdigit():
                    ev[parts[2].replace(":u", "")] = float(parts[0])
            cyc = ev.get("cycles", 0)
            ins = ev.get("instructions", 0)
            p(f"| {os.path.basename(f)} | {cyc:,.0f} | {ins:,.0f} | {ins / cyc if cyc else 0:.2f} | "
              f"{ev.get('branch-misses', 0):,.0f} | {ev.get('L1-dcache-loads', 0):,.0f} | "
              f"{ev.get('L1-dcache-load-misses', 0):,.0f} | {ev.get('L1-dcache-stores', 0):,.0f} | "
              f"{ev.get('L1-dcache-store-misses', 0):,.0f} |")
    print("\n".join(out))


if __name__ == "__main__":
    main()
