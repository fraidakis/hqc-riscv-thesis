#!/usr/bin/env python3
"""summarize_k3.py DATA_DIR [--base TAG ...] — median over rounds of per-run median cycles.

Reads <TAG>_L<L>_r<R>_<kind>.csv (one timing core) and <TAG>_L<L>_r<R>c<CORE>_<kind>.csv
(several, CORES in scripts/experiments/lib_exp.sh) files written by exp_k3_time, via each
experiment's k3_run.sh. Prints one markdown table per kind (mul, decode, keccak, kem): L,
TAG, median [min-max over rounds], instret, the ratio to each --base TAG that is present
at that level, and the round count. For kem, the value is keypair+encaps+decaps medians
summed per run.

Ratios are taken within a core: per core, median(tag) / median(base), then the median of
those per-core ratios (the X100 cores differ by up to ~1% on short benches, so a ratio
across cores would mix the core with the tag). The cycles column pools all cores.

--base defaults to SHIPPED and T2 (the reference tags of EXP-zbc-regleaf and
EXP-rvv-t2-opt). Rows are sorted by median cycles within each level.

--verdict PCT adds, per kind, a screen verdict for every non-base tag against
its own base (the base with the same prefix before the first "_", e.g.
T2_RMB -> T2_SHIPPED; else the only base present; else the first): "faster" /
"slower" when the ratio differs from 1 by more than PCT percent, else "noise".
With several cores it also lists the per-core deltas. Used by
scripts/experiments/k3_screen.sh (stage-1 screen).
"""
import argparse
import csv
import re
import statistics
from collections import defaultdict
from pathlib import Path

KEM_OPS = ("keypair", "encaps", "decaps")
SINGLE_OP = {"mul": "vect_mul", "decode": "decode", "keccak": "keccak"}  # kind -> op row of a one-op bench


def main():
    ap = argparse.ArgumentParser(description="Median over rounds of per-run median cycles (K3 campaign CSVs).")
    ap.add_argument("data_dir", type=Path)
    ap.add_argument("--base", action="append", metavar="TAG",
                    help="tag to report ratios against (repeatable; default: SHIPPED, T2)")
    ap.add_argument("--verdict", type=float, metavar="PCT",
                    help="print faster/slower/noise per tag vs its base, threshold PCT percent")
    args = ap.parse_args()
    bases = args.base or ["SHIPPED", "T2"]

    runs = defaultdict(lambda: defaultdict(list))  # (kind, L, TAG) -> core -> [cycles per round]
    ins = {}
    for f in sorted(args.data_dir.glob("*_L*_r*_*.csv")):
        m = re.match(r"(.+)_L(\d+)_r(\d+)(?:c(\d+))?_(mul|decode|keccak|kem)\.csv", f.name)
        if not m:
            continue
        tag, L, core, kind = m.group(1), int(m.group(2)), m.group(4) or "-", m.group(5)
        rows = [l for l in f.read_text().splitlines()
                if l and not l.startswith(("#", "WARNING", "  Run"))]
        rd = list(csv.DictReader(rows))
        if kind in SINGLE_OP:
            r = [x for x in rd if x["op"] == SINGLE_OP[kind]]
            if not r:
                continue
            runs[(kind, L, tag)][core].append(int(r[0]["median_cycles"]))
            ins[(kind, L, tag)] = int(r[0]["instret"])
        else:
            ops = {x["op"]: x for x in rd}
            if not all(o in ops for o in KEM_OPS):
                continue
            runs[(kind, L, tag)][core].append(sum(int(ops[o]["median_cycles"]) for o in KEM_OPS))
            ins[(kind, L, tag)] = sum(int(ops[o]["instret"]) for o in KEM_OPS)

    for kind in ("mul", "decode", "keccak", "kem"):
        keys = sorted(k for k in runs if k[0] == kind)
        if not keys:
            continue
        print(f"\n## {kind}: median cycles over rounds [min-max]")
        print("| L | TAG | cycles | instret | " + " | ".join(f"/ {b}" for b in bases) + " | rounds |")
        print("|---|---|---|---|" + "---|" * len(bases) + "---|")
        for L in sorted({k[1] for k in keys}):
            lv = {k[2]: runs[k] for k in keys if k[1] == L}
            med = {t: statistics.median(pooled(c)) for t, c in lv.items()}
            for tag in sorted(med, key=lambda t: med[t]):
                v = pooled(lv[tag])
                rel = " | ".join(f"{ratio(lv[tag], lv[b])[0]:.3f}" if b in lv else "-" for b in bases)
                nc = f" ({len(lv[tag])} cores)" if len(lv[tag]) > 1 else ""
                print(f"| {L} | {tag} | {med[tag]:,.0f} [{min(v):,}-{max(v):,}] "
                      f"| {ins[(kind, L, tag)]:,} | {rel} | {len(v)}{nc} |")
        if args.verdict is not None:
            print_verdict(kind, keys, runs, bases, args.verdict)


def pooled(by_core):
    return [x for v in by_core.values() for x in v]


def ratio(t, b):
    """(median over shared cores of median(t)/median(b), {core: ratio}); pooled if no core is shared."""
    per = {c: statistics.median(t[c]) / statistics.median(b[c]) for c in t if c in b}
    if not per:
        return statistics.median(pooled(t)) / statistics.median(pooled(b)), {}
    return statistics.median(per.values()), per


def own_base(tag, present):
    """The base a tag is compared with: same prefix before '_', else the only/first base."""
    if "_" in tag:
        same = [b for b in present if "_" in b and b.split("_")[0] == tag.split("_")[0]]
        if same:
            return same[0]
    return present[0] if present else None


def print_verdict(kind, keys, runs, bases, pct):
    print(f"\n### {kind}: screen verdict (threshold {pct:g}%)")
    print("| L | TAG | vs | delta | verdict | per core |")
    print("|---|---|---|---|---|---|")
    for L in sorted({k[1] for k in keys}):
        lv = {k[2]: runs[k] for k in keys if k[1] == L}
        present = [b for b in bases if b in lv]
        for tag in sorted(t for t in lv if t not in bases):
            b = own_base(tag, present)
            if b is None:
                print(f"| {L} | {tag} | - | - | no base | |")
                continue
            r, per = ratio(lv[tag], lv[b])
            d = (r - 1) * 100
            v = "faster" if d < -pct else "slower" if d > pct else "noise"
            pc = ", ".join(f"c{c} {(x - 1) * 100:+.2f}%" for c, x in sorted(per.items())) if len(per) > 1 else ""
            print(f"| {L} | {tag} | {b} | {d:+.2f}% | {v} | {pc} |")


if __name__ == "__main__":
    main()
