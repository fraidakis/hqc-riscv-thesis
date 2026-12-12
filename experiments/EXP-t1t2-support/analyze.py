#!/usr/bin/env python3
"""analyze.py DATA_DIR [PERF_ATTR_CSV] — EXP-t1t2-support tables (markdown on stdout).

Reads the <TAG>_L<L>_r<R>_<kind>.csv files of k3_run.sh (kinds kem, split, probe).
Every value is the median over rounds of the per-run median (KEM = keypair +
encaps + decaps). Tables:
  1. KEM totals (uninstrumented bench_kem)
  2. kem_split per component, summed over the three ops (T1nl, T2, T3)
  3. support_probe: cycles/instret per call and per KEM
  4. Attribution of the T1-T2 (and T1-T3) KEM gap, in cycles: support write,
     support generation, decoder, polymul, Keccak. Shipped T1 (LTO) inlines the
     write into vect_sample_fixed_weight*.constprop, where neither --wrap nor
     the probe sees the shipped code, so T1's support/gen cycles are the
     perf_attr.sh sample share x the bench KEM total (validated against the
     kem_split numbers of T1nl/T2/T3 in section 4a). The other components
     come from the T1nl split.
  4b. The same gap in instret, from the splits
"""
import csv
import re
import statistics
import sys
from collections import defaultdict
from pathlib import Path

OPS = ("keypair", "encaps", "decaps")
med = statistics.median


def rows(f):
    return list(csv.DictReader(l for l in f.read_text().splitlines()
                               if l and not l.startswith(("#", "WARNING", "  Run"))))


def main():
    d = Path(sys.argv[1])
    perf = {}
    if len(sys.argv) > 2:
        for r in csv.DictReader(open(sys.argv[2])):
            perf[(int(r["level"]), r["tag"])] = r
    kem = defaultdict(list)      # (L, tag) -> [cycles]
    kem_i = {}
    split = defaultdict(list)    # (L, tag, comp) -> [cycles]
    split_i = defaultdict(list)
    probe = defaultdict(list)    # (L, tag, weight) -> [cycles]
    probe_i = {}
    for f in sorted(d.glob("*_L*_r*_*.csv")):
        m = re.match(r"(.+)_L(\d+)_r(\d+)(?:c\d+)?_(kem|split|probe)\.csv", f.name)
        if not m:
            continue
        tag, L, kind = m.group(1), int(m.group(2)), m.group(4)
        rd = rows(f)
        if kind == "kem":
            ops = {x["op"]: x for x in rd}
            if all(o in ops for o in OPS):
                kem[(L, tag)].append(sum(int(ops[o]["median_cycles"]) for o in OPS))
                kem_i[(L, tag)] = sum(int(ops[o]["instret"]) for o in OPS)
        elif kind == "split":
            acc, acc_i = defaultdict(int), defaultdict(int)
            for x in rd:
                acc[x["component"]] += int(x["median_cycles"])
                acc_i[x["component"]] += int(x["median_instret"])
            if acc:
                for c in acc:
                    split[(L, tag, c)].append(acc[c])
                    split_i[(L, tag, c)].append(acc_i[c])
        else:
            for x in rd:
                probe[(L, tag, x["weight"])].append(int(x["median_cycles"]))
                probe_i[(L, tag, x["weight"])] = int(x["median_instret"])

    levels = sorted({k[0] for k in kem} | {k[0] for k in split})
    tags = ["T1", "T1nl", "T2", "T3"]
    K = lambda L, t: med(kem[(L, t)]) if kem.get((L, t)) else None
    S = lambda L, t, c: med(split[(L, t, c)]) if split.get((L, t, c)) else None
    Si = lambda L, t, c: med(split_i[(L, t, c)]) if split_i.get((L, t, c)) else None
    P = lambda L, t: med(probe[(L, t, "per_kem")]) if probe.get((L, t, "per_kem")) else None

    print("## 1. KEM total (bench_kem, keypair+encaps+decaps; median over rounds [min-max])")
    print("| L | tag | cycles | instret | / T2 | rounds |\n|---|---|---|---|---|---|")
    for L in levels:
        for t in tags:
            v = kem.get((L, t))
            if not v:
                continue
            r = f"{K(L, t) / K(L, 'T2'):.3f}" if K(L, "T2") else "-"
            print(f"| {L} | {t} | {K(L, t):,.0f} [{min(v):,}-{max(v):,}] | {kem_i[(L, t)]:,} | {r} | {len(v)} |")

    comps = ["polymul", "rm", "rs", "fft", "encode", "keccak", "sample", "support", "other", "TOTAL"]
    for title, F in (("cycles", S), ("instret", Si)):
        print(f"\n## 2. kem_split per component, {title} (sum over ops; exclusive; instrumented)")
        print("| L | tag | " + " | ".join(comps) + " |\n|---|---|" + "---|" * len(comps))
        for L in levels:
            for t in tags:
                if F(L, t, "TOTAL") is None:
                    continue
                print(f"| {L} | {t} | " + " | ".join(f"{F(L, t, c) or 0:,.0f}" for c in comps) + " |")

    print("\n## 3. support_probe (vect_write_support_to_vector alone, tag's exact KEM build flags)")
    print("T1 rows (LTO) are NOT the shipped code: GCC specializes the probe's copy differently "
          "(8.9 / 7.4 instret per pair at 192/256). Use T1nl for the function, section 4 for shipped T1.\n")
    print("| L | tag | weight | calls/KEM | cycles/call | instret/call | instret/(word*entry) |")
    print("|---|---|---|---|---|---|---|")
    words = {128: 277, 192: 561, 256: 901}  # VEC_N_SIZE_64
    for L in levels:
        for t in tags:
            for (LL, tt, w), v in sorted(probe.items()):
                if LL != L or tt != t:
                    continue
                calls = {"per_kem": 9}.get(w)
                ipp = "" if w == "per_kem" else f"{probe_i[(L, t, w)] / (words[L] * int(w)):.2f}"
                print(f"| {L} | {t} | {w} | {calls or ''} | {med(v):,.0f} | {probe_i[(L, t, w)]:,} | {ipp} |")

    def share(L, t, col):
        r = perf[(L, t)]
        return int(r[col]) / int(r["samples"])

    if perf:
        print("\n## 4a. perf_attr.sh check: perf share x bench KEM vs kem_split (support write, cycles)")
        print("| L | tag | perf | split | diff |\n|---|---|---|---|---|")
        for L in levels:
            for t in ("T1nl", "T2", "T3"):
                if (L, t) in perf and S(L, t, "support") is not None:
                    p, q = share(L, t, "support") * K(L, t), S(L, t, "support")
                    print(f"| {L} | {t} | {p:,.0f} | {q:,.0f} | {p / q - 1:+.1%} |")

        print("\n## 4. T1 - Tx KEM gap by component (cycles; + = Tx faster)")
        print("| L | vs | KEM gap | Δsupport write | Δsupport gen | write+gen | Δdecoder (rm+rs+fft) "
              "| Δpolymul | Δkeccak |")
        print("|---|---|---|---|---|---|---|---|---|")
        dec = lambda L, t: S(L, t, "rm") + S(L, t, "rs") + S(L, t, "fft")
        for L in levels:
            for x in ("T2", "T3"):
                if K(L, "T1") is None or K(L, x) is None or (L, "T1") not in perf:
                    continue
                gap = K(L, "T1") - K(L, x)
                ds = share(L, "T1", "support") * K(L, "T1") - S(L, x, "support")
                dg = share(L, "T1", "gen") * K(L, "T1") - share(L, x, "gen") * K(L, x)
                dd = dec(L, "T1nl") - dec(L, x)
                dp = S(L, "T1nl", "polymul") - S(L, x, "polymul")
                dk = S(L, "T1nl", "keccak") - S(L, x, "keccak")
                f = lambda v: f"{v:+,.0f} ({v / gap:.0%})"
                print(f"| {L} | {x} | {gap:+,.0f} | {f(ds)} | {f(dg)} | {f(ds + dg)} | {f(dd)} | {f(dp)} | {f(dk)} |")

    print("\n## 4b. Same in instret (T1 support from the T1nl split: the out-of-line function)")
    print("| L | vs | KEM gap T1-Tx | support T1nl | support Tx | Δsupport / gap | Δsample |")
    print("|---|---|---|---|---|---|---|")
    for L in levels:
        for x in ("T2", "T3"):
            if (L, "T1") not in kem_i or (L, x) not in kem_i:
                continue
            gap = kem_i[(L, "T1")] - kem_i[(L, x)]
            s1, sx = Si(L, "T1nl", "support"), Si(L, x, "support")
            dsm = Si(L, "T1nl", "sample") - Si(L, x, "sample")
            print(f"| {L} | {x} | {gap:,} | {s1:,.0f} | {sx:,.0f} | {(s1 - sx) / gap:.1%} | {dsm:+,.0f} |")

    print("\n## 5. Share of the KEM (cycles)")
    print("| L | tag | support | support / KEM | sample / KEM |\n|---|---|---|---|---|")
    for L in levels:
        for t, src in (("T1", "perf"), ("T2", "split"), ("T3", "split")):
            if K(L, t) is None or (src == "perf" and (L, t) not in perf):
                continue
            s = share(L, t, "support") * K(L, t) if src == "perf" else S(L, t, "support")
            sm = S(L, "T1nl" if t == "T1" else t, "sample")
            print(f"| {L} | {t} | {s:,.0f} ({src}) | {s / K(L, t):.1%} | {sm / K(L, t):.1%} |")


if __name__ == "__main__":
    main()
