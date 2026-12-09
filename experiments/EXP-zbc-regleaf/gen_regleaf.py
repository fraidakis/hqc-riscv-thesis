#!/usr/bin/env python3
"""EXP-zbc-regleaf generator.

Two outputs:

  leaves  -> regleaf_leaves_gen.h
      Product-scanning ("Comba") scalar Zbc leaves clmul_leaf_comba_n<N> for
      N in [2, MAXN]. Each output word r[k] is computed in registers as a
      balanced XOR tree of clmul(a_i, b_{k-i}) and clmulh(a_i, b_{k-1-i}) and
      stored exactly once (no read-modify-write of r[]). Operands are loaded
      into locals once; GCC decides what stays in registers.
      Also emits LEAF_<N>(r, a, b) dispatch macros: REGLEAF=1 -> Comba leaf,
      otherwise the shipped row-wise leaf (clmul_leaf_n8/9/14/15 or the
      generic row-wise clmul_leaf_rw for other sizes).

  tree    -> tree_<name>_gen.h
      The shipped zbc noinit Karatsuba tree from
      scripts/gen/gen_karatsuba_specialized.py, with two hooks replaced:
        leaf calls  -> LEAF_<n>(dst, xa, xb)
        recombine   -> KCOMBINE(r, zmid, ta, n0, n1)
      so the C file can switch leaf and combine implementations with -D flags
      while the tree shape stays byte-for-byte the shipped one.

Usage (repo root):
  python3 experiments/EXP-zbc-regleaf/gen_regleaf.py leaves
  python3 experiments/EXP-zbc-regleaf/gen_regleaf.py tree --name main_t16 --threshold 16
  python3 experiments/EXP-zbc-regleaf/gen_regleaf.py tree --name tc3_t8 --threshold 8 \
          --roots 91,93,94,187,189,299,301,302
  python3 experiments/EXP-zbc-regleaf/gen_regleaf.py all   # every header the C file uses
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

EXP = Path(__file__).resolve().parent
REPO = EXP.parents[1]
sys.path.insert(0, str(REPO / "scripts/gen"))
import gen_karatsuba_specialized as g  # noqa: E402

MAXN = 18
SHIPPED_ROWWISE = {8, 9, 14, 15}

TREES = {
    "main_t16": (16, [277, 561, 901]),
    "main_t8": (8, [277, 561, 901]),
    "tc3_t16": (16, [91, 93, 94, 187, 189, 299, 301, 302]),
    "tc3_t8": (8, [91, 93, 94, 187, 189, 299, 301, 302]),
}
# Tier 2 (vector_rvv) tree: shipped shape, hooks LEAF_<n>, KCOMB_S, KCOMB_V.
RVV_TREES = {"rvv_t16": (16, [277, 561, 901])}


# ── Comba leaves ────────────────────────────────────────────────────────────
import os
MAX_PINNED = int(os.environ.get("MAX_PINNED", "19"))  # operands held in GPRs at once (28 allocatable - r - acc/temps)


def _chain(var: str, terms: list[str]) -> list[str]:
    out = [f"        uint64_t {var} = {terms[0]};"]
    out += [f"        {var} ^= {t};" for t in terms[1:]]
    return out


def emit_comba_leaf(n: int) -> str:
    """Product-scanning leaf, optionally split into row blocks.

    Rows (a indices) are split into blocks of h rows with h + n <= MAX_PINNED,
    so one block's a's plus all b's stay in registers. Within a block each
    output column is two linear XOR chains (lo / hi), finished and stored
    before the next column starts. An empty asm barrier after each column
    "modifies" the pinned operands, so the compiler cannot hoist the next
    column's clmuls above it (GCC otherwise interleaves columns and spills).
    Columns already produced by the previous block are XORed into r (the
    only read-modify-write: n words per extra block).
    """
    h = n if 2 * n <= 22 else max(1, MAX_PINNED - n)  # n <= 11: one block, all in GPRs
    blocks = [(i0, min(n, i0 + h)) for i0 in range(0, n, h)]
    L = []
    L.append(f"/* n={n}: {n * n} clmul + {n * n} clmulh, row blocks {blocks}. */")
    L.append("static LEAF_ATTR")
    L.append(f"void clmul_leaf_comba_n{n}(uint64_t * __restrict__ r,")
    L.append("                          const uint64_t * __restrict__ a,")
    L.append("                          const uint64_t * __restrict__ b)")
    L.append("{")
    L.append("    uint64_t " + ", ".join(f"b{j} = b[{j}]" for j in range(n)) + ";")
    written = -1  # highest column index already stored
    for (i0, i1) in blocks:
        L.append("    {")
        L.append("    uint64_t " + ", ".join(f"a{i} = a[{i}]" for i in range(i0, i1)) + ";")
        pins = [f"a{i}" for i in range(i0, i1)] + [f"b{j}" for j in range(n)]
        # "+r" counts as two asm operands (GCC max 30): chunks of <= 15.
        barrier = "\n".join(
            "    COLUMN_BARRIER(" + ", ".join(f'"+r"({p})' for p in pins[c:c + 15]) + ");"
            for c in range(0, len(pins), 15))
        for k in range(i0, i1 + n):  # columns touched by this block
            lo = [f"CLMUL(a{i}, b{k - i})" for i in range(i0, i1) if 0 <= k - i < n]
            hi = [f"CLMULH(a{i}, b{k - 1 - i})" for i in range(i0, i1) if 0 <= k - 1 - i < n]
            L.append("    {")
            if lo:
                L += _chain("lo", lo)
            if hi:
                L += _chain("hi", hi)
            val = "lo ^ hi" if lo and hi else ("lo" if lo else "hi")
            op = "^=" if k <= written else "="
            L.append(f"        r[{k}] {op} {val};")
            L.append("    }")
            L.append(barrier)
        written = i1 - 1 + n
        L.append("    }")
    L.append("}")
    L.append("")
    return "\n".join(L)


def gen_leaves() -> str:
    out = [
        "#ifndef EXP_ZBC_REGLEAF_LEAVES_GEN_H",
        "#define EXP_ZBC_REGLEAF_LEAVES_GEN_H",
        "/* Auto-generated by experiments/EXP-zbc-regleaf/gen_regleaf.py leaves. Do not edit. */",
        "/* Requires CLMUL/CLMULH/LEAF_ATTR, clmul_leaf_n8/9/14/15 and clmul_leaf_rw. */",
        "",
    ]
    for n in range(2, MAXN + 1):
        out.append(emit_comba_leaf(n))
    out.append("#if REGLEAF")
    for n in range(2, MAXN + 1):
        out.append(f"#define LEAF_{n}(r, a, b) clmul_leaf_comba_n{n}((r), (a), (b))")
    out.append("#else")
    for n in range(2, MAXN + 1):
        if n in SHIPPED_ROWWISE:
            out.append(f"#define LEAF_{n}(r, a, b) clmul_leaf_n{n}((r), (a), (b))")
        else:
            out.append(f"#define LEAF_{n}(r, a, b) clmul_leaf_rw((r), (a), (b), {n}u)")
    out.append("#endif")
    out.append("")
    out.append("#endif")
    out.append("")
    return "\n".join(out)


# ── Tree with hooked leaf / combine ─────────────────────────────────────────
def gen_tree(name: str, threshold: int, roots: list[int], mode: str = "zbc") -> str:
    def child_call(dst, xa, xb, n, leaf_fn, thr, leaf_style="noinit", mode="zbc"):
        if n <= thr:
            if n > MAXN:
                sys.exit(f"leaf size {n} > MAXN {MAXN}")
            return f"LEAF_{n}({dst}, {xa}, {xb});"
        return f"kmul_{n}({dst}, {xa}, {xb}, child_buf);"

    def combine(lines, n0, n1):
        lines.append(f"    KCOMBINE(r, zmid, ta, {n0}u, {n1}u);")

    # Tier 2 (mode rvv) has two recombine emitters: scalar loops at
    # n <= RVV_HYBRID_THRESHOLD and RVV helper calls above; hook both.
    def combine_s(lines, n0, n1):
        lines.append(f"    KCOMB_S(r, zmid, ta, {n0}u, {n1}u);")

    def combine_v(lines, n0, n1):
        lines.append(f"    KCOMB_V(r, zmid, ta, {n0}u, {n1}u);")

    g.child_call = child_call
    g._scalar_helper_recomposition_directwrite = combine
    g._scalar_recomposition_directwrite = combine_s
    g._helper_recomposition_directwrite = combine_v
    g.ROOT_NS = roots
    hdr = g.generate_header(mode, threshold, "noinit",
                            guard_override=f"EXP_ZBC_REGLEAF_TREE_{name.upper()}_GEN_H")
    lines = hdr.split("\n")
    if mode == "zbc":
        # Drop the shipped LEAF_CALL_N* dispatch block (unused here).
        s = next(i for i, l in enumerate(lines) if l.startswith("/* Leaf dispatch"))
        e = next(i for i in range(s, len(lines)) if lines[i] == "#endif")
        lines = lines[:s] + lines[e + 2:]
    lines.insert(2, f"/* EXP-zbc-regleaf: gen_regleaf.py tree --mode {mode} --name {name} --threshold {threshold} "
                    f"--roots {','.join(map(str, roots))} (hooks: LEAF_<n>, KCOMBINE). */")
    return "\n".join(lines)


def main() -> None:
    p = argparse.ArgumentParser()
    p.add_argument("what", choices=["leaves", "tree", "all"])
    p.add_argument("--name")
    p.add_argument("--threshold", type=int, default=16)
    p.add_argument("--roots", default="277,561,901")
    a = p.parse_args()
    if a.what in ("leaves", "all"):
        (EXP / "regleaf_leaves_gen.h").write_text(gen_leaves())
    if a.what == "tree":
        roots = [int(x) for x in a.roots.split(",")]
        (EXP / f"tree_{a.name}_gen.h").write_text(gen_tree(a.name, a.threshold, roots))
    if a.what == "all":
        for name, (t, roots) in TREES.items():
            (EXP / f"tree_{name}_gen.h").write_text(gen_tree(name, t, roots))
        for name, (t, roots) in RVV_TREES.items():
            (EXP / f"tree_{name}_gen.h").write_text(gen_tree(name, t, roots, "rvv"))


if __name__ == "__main__":
    main()
