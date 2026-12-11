#!/usr/bin/env python3
"""summarize_k3.py RAW_DIR — summarize EXP-keccak-scalar-opt K3 raw CSVs: BUILD_CFG_L<L>_r<N>_<kind>.csv.
Per run: keccak = keccak op median; kem = keypair+encaps+decaps medians.
Reported: median over rounds; delta vs the same build's SHIPPED."""
import csv, glob, os, re, statistics as st, sys
from collections import defaultdict

d = sys.argv[1]
builds = sys.argv[2].split() if len(sys.argv) > 2 else None
runs = defaultdict(list)   # (build,cfg,L,kind) -> [(cycles, instret)]
for f in glob.glob(os.path.join(d, "*.csv")):
    m = re.match(r"(T1L0|T2L1|T1|T2|T3)_(\w+?)_L(\d+)_r(\d+)_(keccak|kem)\.csv$", os.path.basename(f))
    if not m:
        continue
    b, c, L, _, k = m.groups()
    rows = [l for l in open(f) if l[:1].isalpha() and not l.startswith(("op,", "WARN"))]
    vals = {r[0]: (int(r[4]), int(r[8])) for r in csv.reader(rows) if len(r) > 8}
    ops = ["keccak"] if k == "keccak" else ["keypair", "encaps", "decaps"]
    if all(o in vals for o in ops):
        runs[(b, c, int(L), k)].append((sum(vals[o][0] for o in ops), sum(vals[o][1] for o in ops)))

med = {key: (st.median(x[0] for x in v), st.median(x[1] for x in v), len(v)) for key, v in runs.items()}
bs = builds or sorted({k[0] for k in med}, key=["T1", "T1L0", "T2", "T2L1", "T3"].index)
cfgs = sorted({k[1] for k in med}, key=lambda c: (c != "SHIPPED", c))
for kind in ("keccak", "kem"):
    for L in (128, 192, 256):
        print(f"\n### {kind} L{L} (cycles, median of {max((v[2] for k, v in med.items() if k[3]==kind), default=0)} rounds; Δ vs same build SHIPPED; instret)\n")
        print("| build | " + " | ".join(cfgs) + " |")
        print("|---" * (len(cfgs) + 1) + "|")
        for b in bs:
            base = med.get((b, "SHIPPED", L, kind))
            cells = []
            for c in cfgs:
                v = med.get((b, c, L, kind))
                if not v:
                    cells.append("–"); continue
                s = f"{v[0]:,.0f}"
                if base and c != "SHIPPED":
                    s += f" ({(v[0]/base[0]-1)*100:+.1f}%, −{base[0]-v[0]:,.0f})"
                s += f" [{v[1]:,.0f}]"
                cells.append(s)
            print(f"| {b} | " + " | ".join(cells) + " |")
