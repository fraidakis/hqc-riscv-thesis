#!/usr/bin/env python3
"""Draw the KEM speedup chart of README.md from the K3 benchmark CSVs.

Speedup = scalar_ref cycles / variant cycles, where cycles is the sum of the
median keypair, encaps and decaps cycles in
results/hardware/k3/benchmarks/kem/hw_kem_<variant>_latest.csv.

Writes docs/assets/kem-speedup-{light,dark}.svg and prints the README table.

Usage:
    python3 scripts/report/plot_readme_speedup.py
"""

import csv
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
KEM_DIR = ROOT / "results/hardware/k3/benchmarks/kem"
OUT_DIR = ROOT / "docs/assets"

LEVELS = ("128", "192", "256")
OPS = ("keypair", "encaps", "decaps")
SERIES = (
    ("scalar-zb", "scalar_zb (Zbc)"),
    ("vector-rvv", "vector_rvv (+ RVV)"),
    ("vector-zvk", "vector_zvk (+ Zvbc)"),
)
THEMES = {
    "light": dict(surface="#ffffff", ink="#191919", muted="#666666",
                  axis="#c2c2c2", fills=("#257de0", "#f47230", "#00b894")),
    "dark": dict(surface="#191919", ink="#efefef", muted="#9c9c9c",
                 axis="#474747", fills=("#338ced", "#e76624", "#00a888")),
}

WIDTH, LEFT, RIGHT = 760, 96, 64
TOP, BAR, GAP, GROUP_GAP = 92, 20, 2, 22


def kem_cycles(variant):
    """Return {level: keypair + encaps + decaps median cycles}."""
    path = KEM_DIR / f"hw_kem_{variant}_latest.csv"
    with path.open() as f:
        rows = list(csv.DictReader(line for line in f if not line.startswith("#")))
    medians = {(r["level"], r["op"]): int(r["median_cycles"]) for r in rows}
    return {lv: sum(medians[lv, op] for op in OPS) for lv in LEVELS}


def bar(x, y, w, h, fill, r=4):
    """Bar with a square baseline end and a rounded data end."""
    return (f'<path fill="{fill}" d="M{x} {y}h{w - r:.1f}a{r} {r} 0 0 1 {r} {r}'
            f'v{h - 2 * r}a{r} {r} 0 0 1 -{r} {r}h-{w - r:.1f}z"/>')


def render(speedups, theme):
    group = len(SERIES) * BAR + (len(SERIES) - 1) * GAP
    bottom = TOP + len(LEVELS) * group + (len(LEVELS) - 1) * GROUP_GAP
    height = bottom + 20
    scale = (WIDTH - LEFT - RIGHT) / max(max(s.values()) for s in speedups.values())
    alt = "; ".join(
        f"HQC-{lv}: " + ", ".join(f"{key} {speedups[key][lv]:.1f}x" for key, _ in SERIES)
        for lv in LEVELS)

    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {WIDTH} {height}" '
        f'width="{WIDTH}" height="{height}" role="img" '
        'font-family="system-ui, -apple-system, \'Segoe UI\', sans-serif">',
        f"<title>KEM speedup over the reference on the SpacemiT K3. {alt}</title>",
        f'<rect width="{WIDTH}" height="{height}" rx="6" fill="{theme["surface"]}"/>',
        f'<text x="16" y="30" font-size="17" font-weight="600" fill="{theme["ink"]}">'
        "HQC speedup over the reference implementation</text>",
        f'<text x="16" y="50" font-size="13" fill="{theme["muted"]}">'
        "Key generation + encapsulation + decapsulation, cycles on a SpacemiT K3 (X100 core)</text>",
    ]
    x = 16
    for (_, name), fill in zip(SERIES, theme["fills"]):
        out.append(f'<rect x="{x}" y="65" width="11" height="11" rx="2" fill="{fill}"/>')
        out.append(f'<text x="{x + 17}" y="75" font-size="13" fill="{theme["muted"]}">{name}</text>')
        x += 170

    y = TOP
    for lv in LEVELS:
        out.append(f'<text x="{LEFT - 12}" y="{y + group / 2 + 5:.0f}" font-size="14" '
                   f'text-anchor="end" fill="{theme["ink"]}">HQC-{lv}</text>')
        for (key, _), fill in zip(SERIES, theme["fills"]):
            w = speedups[key][lv] * scale
            out.append(bar(LEFT, y, w, BAR, fill))
            out.append(f'<text x="{LEFT + w + 7:.1f}" y="{y + 15}" font-size="13" '
                       f'fill="{theme["ink"]}">{speedups[key][lv]:.1f}×</text>')
            y += BAR + GAP
        y += GROUP_GAP - GAP
    out.append(f'<path d="M{LEFT} {TOP - 6}V{bottom + 6}" stroke="{theme["axis"]}"/>')
    out.append("</svg>")
    return "\n".join(out) + "\n"


def main():
    ref = kem_cycles("scalar-ref")
    cycles = {key: kem_cycles(key) for key, _ in SERIES}
    speedups = {key: {lv: ref[lv] / c[lv] for lv in LEVELS} for key, c in cycles.items()}

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    for mode, theme in THEMES.items():
        path = OUT_DIR / f"kem-speedup-{mode}.svg"
        path.write_text(render(speedups, theme), encoding="utf-8")
        print(f"wrote {path.relative_to(ROOT)}")

    print("\n| | " + " | ".join(f"HQC-{lv}" for lv in LEVELS) + " |")
    print("|---|" + "---:|" * len(LEVELS))
    print("| `scalar_ref` | " + " | ".join(f"{ref[lv]:,}" for lv in LEVELS) + " |")
    for key, _ in SERIES:
        cells = (f"{cycles[key][lv]:,} ({speedups[key][lv]:.1f}×)" for lv in LEVELS)
        print(f"| `{key.replace('-', '_')}` | " + " | ".join(cells) + " |")


if __name__ == "__main__":
    main()
