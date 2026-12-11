#!/usr/bin/env python3
"""Summarize keccak_probe rounds: median over rounds per kernel, plus the gate.

Usage: summarize_probe.py DATA_DIR   (reads DATA_DIR/probe_r*.csv, prints Markdown)

Gate (plan): best two-state kernel (V2, Vn2, H1, Hs1) <= 0.85 x S2 cycles.
"""
import csv
import glob
import statistics
import sys


def main():
    d = sys.argv[1]
    rows = {}
    for f in sorted(glob.glob(f"{d}/probe_r*.csv")):
        with open(f) as fh:
            for r in csv.DictReader(l for l in fh if not l.startswith("#")):
                key = (r["section"], r["kernel"])
                rows.setdefault(key, {"vl": r["vl"], "states": int(r["states"]), "c": [], "i": []})
                rows[key]["c"].append(float(r["cyc_per_call"]))
                rows[key]["i"].append(float(r["ins_per_call"]))
    if not rows:
        sys.exit(f"no probe_r*.csv in {d}")
    med = {k: statistics.median(v["c"]) for k, v in rows.items()}
    s1, s2 = med[("K", "S1")], med[("K", "S2")]
    nr = len(next(iter(rows.values()))["c"])

    print(f"## Permutation kernels (K3 X100, core 7, median of {nr} rounds, best of 9 x 4000 calls)\n")
    print("| Kernel | vl | States | Cycles/call | Cycles/state | vs scalar per state | Instr/call | Spread |")
    print("|---|---:|---:|---:|---:|---:|---:|---:|")
    for (sec, k), v in rows.items():
        if sec != "K":
            continue
        c = med[(sec, k)]
        n = v["states"]
        spread = (max(v["c"]) - min(v["c"])) / c * 100
        print(f"| {k} | {v['vl']} | {n} | {c:.0f} | {c / n:.0f} | {c / n / s1:.2f}x | "
              f"{statistics.median(v['i']):.0f} | {spread:.1f}% |")

    print("\n## Pipe micro-benchmarks (LMUL=1, vl=2; cycles per op, 12 ops per iteration unless noted)\n")
    print("| Kernel | Cycles/iter | Cycles/op | Instr/iter |")
    print("|---|---:|---:|---:|")
    for (sec, k), v in rows.items():
        if sec != "P":
            continue
        c = med[(sec, k)]
        ops = 24 if k.startswith("24") else 12
        print(f"| {k} | {c:.2f} | {c / ops:.3f} | {statistics.median(v['i']):.1f} |")

    two = {k: med[("K", k)] for k in ("V2", "Vn2", "H1", "Hs1") if ("K", k) in med}
    best = min(two, key=lambda k: two[k])
    ratio = two[best] / s2
    print(f"\n## Gate\n\nBest two-state kernel: {best} = {two[best]:.0f} cycles vs S2 = {s2:.0f} "
          f"({ratio:.2f}x). Gate (<= 0.85x): **{'PASS' if ratio <= 0.85 else 'FAIL'}**.")
    for k, m in (("V4", 2.0), ("Vn4", 2.0), ("H2", 1.5), ("Hs2", 1.5)):
        if ("K", k) in med:
            print(f"- {k}: {med[('K', k)]:.0f} cycles vs {m:g} x S2 = {m * s2:.0f} "
                  f"({med[('K', k)] / (m * s2):.2f}x)")


if __name__ == "__main__":
    main()
