#!/usr/bin/env python3
"""gen_t3.py — Tier 3 (vector_zvk) trees with the Tier 1/2 upgrades (experiment-local).

Imports scripts/gen/gen_karatsuba_specialized.py and emits its --mode rvv tree
(the shipped Tier 2 tree: direct write, refined one-pass combine, scalar ta/tb
prep and scalar_combine_refined at n <= 29, rvv_xor_u64 + rvv_combine_refined
above). Only the leaves change:

  tree_t3_gen.h        every leaf call becomes t3_leaf(dst, a, b, n), which
                       gf2x_t3.c maps to a Zvbc leaf (T3_MODE 1: shipped
                       vclmul_leaf, 2: EXP-zvbc-leaf-regacc mode C).
  tree_t3_fused_gen.h  bottom nodes (all three children are leaves) become
                         ta/tb prep ; fused_comba_<n0>_<n1>(...) ; combine
                       as in EXP-zvbc-fused-node (T3_MODE 3).
  fused_comba_gen.h    the fused bottom-node bodies: z2 on Zvbc, accumulating
                       in registers (the VR_*/VG_* macros of gf2x_t3.c), with
                       z0 and then zmid as product-scanning (Comba) columns
                       interleaved between the vector rows.

The Comba columns follow emit_comba_leaf (same row blocks, same column
barrier); in the fused node the operands are prefixed per product (x0_ for z0,
xm_ for zmid) and the products run one after the other, so only one product's
operands are pinned at a time (two would need 36 GPRs). The vector units (init
+ row 0, rows 1.., the final fold/store) are spread evenly over the columns.
Control flow and addresses depend only on the public sizes.

Usage:
  python3 experiments/EXP-zvbc-comba/gen_t3.py   (writes the three headers here)
"""
import argparse
import importlib.util
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
spec = importlib.util.spec_from_file_location("gks", REPO / "scripts/gen/gen_karatsuba_specialized.py")
gks = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gks)

_orig_child_call = gks.child_call
_orig_emit = gks.emit_function
MARK = re.compile(r"@@LEAF\|(?P<dst>[^|]+)\|(?P<xa>[^|]+)\|(?P<xb>[^|]+)\|(?P<n>\d+)@@")
FUSED_SIZES: set[tuple[int, int]] = set()


def leaf_child_call(dst, xa, xb, n, leaf_fn, threshold, leaf_style="noinit", mode="rvv"):
    if n > threshold:
        return _orig_child_call(dst, xa, xb, n, leaf_fn, threshold, leaf_style, mode)
    return f"t3_leaf({dst}, {xa}, {xb}, {n}u);"


def mark_child_call(dst, xa, xb, n, leaf_fn, threshold, leaf_style="noinit", mode="rvv"):
    if n > threshold:
        return _orig_child_call(dst, xa, xb, n, leaf_fn, threshold, leaf_style, mode)
    return f"@@LEAF|{dst}|{xa}|{xb}|{n}@@"


def fused_emit(n, mode, threshold, leaf_style="noinit"):
    """Bottom node: drop the z0/z2 leaf calls, put the fused call where zmid was
    (after the ta/tb prep, before the combine)."""
    lines = _orig_emit(n, mode, threshold, leaf_style).split("\n")
    marks = [(i, MARK.search(l)) for i, l in enumerate(lines) if MARK.search(l)]
    if not marks:
        return "\n".join(lines)
    if len(marks) != 3:
        raise SystemExit(f"kmul_{n}: expected 3 leaf calls (bottom node), got {len(marks)}")
    by_dst = {m.group("dst"): (i, m) for i, m in marks}
    i0, m0 = by_dst["r"]
    iz, mz = by_dst["zmid"]
    (i2, m2), = [(i, m) for i, m in marks if m.group("dst").startswith("r + ")]
    n0, n1 = int(m0.group("n")), int(m2.group("n"))
    assert int(mz.group("n")) == n0 and (m0.group("xa"), m0.group("xb")) == ("a", "b")
    assert (mz.group("xa"), mz.group("xb")) == ("ta", "tb")
    FUSED_SIZES.add((n0, n1))
    call = (f"    fused_comba_{n0}_{n1}(r, a, b, {m2.group('dst')}, {m2.group('xa')}, "
            f"{m2.group('xb')}, zmid, ta, tb);  /* z2: Zvbc rows; z0, zmid: Comba columns */")
    out = []
    for i, l in enumerate(lines):
        if i in (i0, i2):
            continue
        out.append(call if i == iz else l)
    return "\n".join(out)


# ── fused bottom-node bodies ────────────────────────────────────────────────

def comba_stream(p: str, R: str, A: str, B: str, n: int, max_pinned: int) -> list[list[str]]:
    """Comba product R[0..2n) = A[0..n) * B[0..n) as a list of chunks; each chunk
    is the lines of one column (block entry/exit lines ride on the first/last
    column of the block). Same row blocks and barrier as gks.emit_comba_leaf
    (whose one-block rule 2n <= 22 is 2n <= max_pinned + 3 at the default 19)."""
    h = n if 2 * n <= max_pinned + 3 else max(1, max_pinned - n)
    blocks = [(i0, min(n, i0 + h)) for i0 in range(0, n, h)]
    chunks: list[list[str]] = []
    head = [f"    /* {p}: {R} = {A} * {B}, n={n}, row blocks {blocks} */",
            "    {",
            "    uint64_t " + ", ".join(f"{p}b{j} = {B}[{j}]" for j in range(n)) + ";"]
    written = -1
    for bi, (i0, i1) in enumerate(blocks):
        pins = [f"{p}a{i}" for i in range(i0, i1)] + [f"{p}b{j}" for j in range(n)]
        barrier = ["    COMBA_COLUMN_BARRIER(" + ", ".join(f'"+r"({q})' for q in pins[c:c + 15]) + ");"
                   for c in range(0, len(pins), 15)]
        cols = list(range(i0, i1 + n))
        for ci, k in enumerate(cols):
            L: list[str] = []
            if ci == 0:
                L += head
                head = []
                if bi > 0:  # the earlier block's columns are reread from r, not kept live
                    L.append("    FUSED_ENTRY_BARRIER();")
                L.append("    {")
                L.append("    uint64_t " + ", ".join(f"{p}a{i} = {A}[{i}]" for i in range(i0, i1)) + ";")
            lo = [f"COMBA_CLMUL({p}a{i}, {p}b{k - i})" for i in range(i0, i1) if 0 <= k - i < n]
            hi = [f"COMBA_CLMULH({p}a{i}, {p}b{k - 1 - i})" for i in range(i0, i1) if 0 <= k - 1 - i < n]
            L.append("    {")
            if lo:
                L += gks._comba_chain("lo", lo)
            if hi:
                L += gks._comba_chain("hi", hi)
            val = "lo ^ hi" if lo and hi else ("lo" if lo else "hi")
            L.append(f"        {R}[{k}] {'^=' if k <= written else '='} {val};")
            L.append("    }")
            L += barrier
            if ci == len(cols) - 1:
                L.append("    }")
                if bi == len(blocks) - 1:
                    L.append("    }")
            chunks.append(L)
        written = i1 - 1 + n
    return chunks


def vector_units(n0: int, n1: int) -> list[str]:
    """z2 = a2 * b2 (n1 x n1) on Zvbc, register-accumulating (gf2x_t3.c macros)."""
    if n1 in (8, 9):
        u = ["    VR_INIT(b2)\n    VR_ROW0(a2)"]
        u += [f"    VR_ROW(a2, {i});" for i in range(1, 8)]
        u.append("    VR_FINI9(rz2, a2, b2);" if n1 == 9 else "    VR_FINI8(rz2);")
    elif 9 < n1 <= 16:
        u = [f"    VG_INIT(b2, {n1})\n    VG_ROW0(a2)"]
        u += [f"    VG_ROW(a2, {i});" for i in range(1, n1)]
        u.append(f"    VG_FINI(rz2, {n1});")
    else:
        raise SystemExit(f"no vector leaf shape for n1={n1}")
    return u


def emit_fused(n0: int, n1: int, max_pinned: int) -> str:
    cols = comba_stream("x0_", "rz0", "a0", "b0", n0, max_pinned) + \
           comba_stream("xm_", "rzm", "am", "bm", n0, max_pinned)
    units = vector_units(n0, n1)
    C, U = len(cols), len(units)
    at = {u * C // U: u for u in range(U)}  # vector unit u goes before column u*C/U
    L = [f"/* z0 = a0*b0, zmid = am*bm ({n0}x{n0}, Comba, {C} columns) interleaved with",
         f" * z2 = a2*b2 ({n1}x{n1}, Zvbc, {U} vector units). */",
         f"static __attribute__((always_inline)) inline void fused_comba_{n0}_{n1}(FUSED_ARGS)",
         "{",
         "    /* No forwarding from the ta/tb prep: operands are reloaded here, not kept",
         "     * live (and spilled) across the node. Emits no instruction. */",
         "    FUSED_ENTRY_BARRIER();"]
    for c, chunk in enumerate(cols):
        if c in at:
            L.append(units[at[c]])
        L += chunk
    L.append("}")
    L.append("")
    return "\n".join(L)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--threshold", type=int, default=16)
    ap.add_argument("--max-pinned", type=int, default=gks.COMBA_MAX_PINNED,
                    help="Comba row-block limit (rows + n), as COMBA_MAX_PINNED")
    ap.add_argument("--outdir", default=str(HERE))
    a = ap.parse_args()
    outdir = Path(a.outdir)
    src = "/* Auto-generated by scripts/gen/gen_karatsuba_specialized.py --mode rvv"
    note = "/* Auto-generated by experiments/EXP-zvbc-comba/gen_t3.py (tree: gen_karatsuba_specialized.py --mode rvv"

    gks.child_call = leaf_child_call
    hdr = gks.generate_header("rvv", a.threshold, "noinit", "HQC_TREE_T3_GEN_H").replace(src, note)
    (outdir / "tree_t3_gen.h").write_text(hdr)

    gks.child_call = mark_child_call
    gks.emit_function = fused_emit
    hdr = gks.generate_header("rvv", a.threshold, "noinit", "HQC_TREE_T3_FUSED_GEN_H").replace(src, note)
    if "@@LEAF" in hdr:
        raise SystemExit("unreplaced leaf marker (leaf call outside a bottom node)")
    (outdir / "tree_t3_fused_gen.h").write_text(hdr)

    out = ["#ifndef HQC_FUSED_COMBA_GEN_H", "#define HQC_FUSED_COMBA_GEN_H", "",
           f"/* Auto-generated by experiments/EXP-zvbc-comba/gen_t3.py --max-pinned {a.max_pinned}. Do not edit. */",
           "/* Needs FUSED_ARGS, the VR_ and VG_ macros, COMBA_CLMUL[H] and COMBA_COLUMN_BARRIER (gf2x_t3.c). */", ""]
    for n0, n1 in sorted(FUSED_SIZES):
        out.append(emit_fused(n0, n1, a.max_pinned))
    out += ["#endif", ""]
    (outdir / "fused_comba_gen.h").write_text("\n".join(out))
    print(f"Generated tree_t3_gen.h, tree_t3_fused_gen.h, fused_comba_gen.h in {outdir}: "
          f"fused (n0,n1) = {sorted(FUSED_SIZES)}")


if __name__ == "__main__":
    main()
