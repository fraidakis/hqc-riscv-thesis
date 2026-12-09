#!/usr/bin/env python3
"""t2probe_summarize.py CSV... — per-call cycle split of vect_mul from t2probe output.

Tree structure is recomputed (split ceil/floor, leaves at n <= KT; TC3 top
level: 5 sub-products k,l,k,m,m). For every internal node N:
  self(N) = incl(N) - incl(n0) - incl(n1) - incl(n0)
Buckets per vect_mul call: leaves = sum count * leaf(n); bottom = self of nodes
N <= HYB (scalar prep/combine); upper = self of nodes N > HYB; top = vect_mul
minus the root sub-products (reduce, and the Toom-3 passes when TC3).
Usage: t2probe_summarize.py --kt 16 --hyb 29 [--tc3] file.csv
"""
import argparse, csv
from collections import Counter

p = argparse.ArgumentParser()
p.add_argument("--kt", type=int, default=16)
p.add_argument("--hyb", type=int, default=29)
p.add_argument("--tc3", action="store_true")
p.add_argument("files", nargs="+")
a = p.parse_args()
TC3 = {128: (93, 91, 94), 192: (187, 187, 189), 256: (301, 299, 302)}
ROOT = {128: 277, 192: 561, 256: 901}
for fn in a.files:
    rows = [r for r in csv.DictReader(l for l in open(fn) if not l.startswith("#"))]
    if not rows:
        continue
    L = int(rows[0]["level"]); tag = rows[0]["tag"]
    leaf = {int(r["n"]): float(r["median_cyc"]) for r in rows if r["kind"] == "leaf"}
    node = {int(r["n"]): float(r["median_cyc"]) for r in rows if r["kind"] == "node"}
    vm = next(float(r["median_cyc"]) for r in rows if r["kind"] == "vect_mul")
    incl = lambda n: leaf[n] if n <= a.kt else node[n]
    cnt = Counter()  # (kind, n) -> calls per vect_mul

    def walk(n, c=1):
        if n <= a.kt:
            cnt[("leaf", n)] += c; return
        cnt[("node", n)] += c
        n0, n1 = (n + 1) // 2, n // 2
        walk(n0, 2 * c)   # z0 and zmid
        walk(n1, c)       # z2
    if a.tc3:
        k, l, m = TC3[L]; roots = [k, l, k, m, m]
    else:
        roots = [ROOT[L]]
    for r in roots:
        walk(r)
    leaves = sum(c * leaf[n] for (kd, n), c in cnt.items() if kd == "leaf")
    bottom = upper = 0.0
    for (kd, n), c in cnt.items():
        if kd != "node":
            continue
        n0, n1 = (n + 1) // 2, n // 2
        s = node[n] - 2 * incl(n0) - incl(n1)
        if n <= a.hyb: bottom += c * s
        else: upper += c * s
    top = vm - sum(incl(r) for r in roots)
    leafstr = " ".join(f"n{n}:{leaf[n]:.0f}x{c}" for (kd, n), c in sorted(cnt.items()) if kd == "leaf")
    print(f"{tag} L{L}: vect_mul {vm:,.0f} = leaves {leaves:,.0f} ({leaves/vm:.1%}) + bottom {bottom:,.0f} "
          f"({bottom/vm:.1%}) + upper {upper:,.0f} ({upper/vm:.1%}) + top {top:,.0f} ({top/vm:.1%})   [{leafstr}]")
