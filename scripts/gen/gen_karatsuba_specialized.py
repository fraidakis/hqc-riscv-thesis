#!/usr/bin/env python3
"""Generate fixed-size Karatsuba kernel headers for HQC poly-mul variants.

Supports backends via --mode:
  --mode zbc      Scalar zbc: direct-write (noinit, one-pass refined combine)
                  or memset recomposition. noinit also writes
                  clmul_leaf_comba_gen.h (product-scanning leaves, selected in
                  the tree's leaf dispatch by HQC_COMBA_LEAF=1)
  --mode rvv      RVV (vector_rvv): the zbc tree with the Comba leaves of
                  clmul_leaf_comba_gen.h and the refined one-pass combine;
                  nodes above RVV_HYBRID_THRESHOLD do the ta/tb prep and the
                  combine with RVV (rvv_xor_u64 / rvv_combine_refined)
  --mode rvv_noD  RVV vectorized recomposition without direct-write (ablation)
  --mode rvv_D    RVV direct-write tree with all-scalar ta/tb prep + recomposition
                  (ablation vector_rvv_D: D without V; hybrid threshold forced
                  above every root, so no RVV intrinsics appear in the tree)
  --mode zvbc     Zvbc (vector_zvk): the rvv tree, with every bottom node (three
                  leaf children) fused: z2 on Zvbc, accumulating in registers,
                  between the product-scanning (Comba) columns of z0 and zmid
                  (fused_comba_<n0>_<n1>, emitted into the same header; the
                  vector-row macros live in karatsuba_zvbc/gf2x_vclmul.c).
                  EXP-zvbc-comba.
  --mode zvbc_rowleaf  the pre-Comba vector_zvk tree (row-wise vclmul_leaf,
                  overlap-save recomposition); reproduces
                  experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/ and
                  the trees of EXP-zvbc-fused-node / EXP-zvbc-dual-unit

Split rule:
  n0 = ceil(n/2), n1 = floor(n/2)
Stop recursion at n <= 16.

Usage:
  python3 scripts/gen/gen_karatsuba_specialized.py --mode zbc
  python3 scripts/gen/gen_karatsuba_specialized.py --mode zbc --leaf-style memset
  python3 scripts/gen/gen_karatsuba_specialized.py --mode rvv
  python3 scripts/gen/gen_karatsuba_specialized.py --mode zvbc
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT_NS = [277, 561, 901]

# Hybrid RVV threshold: functions with n <= this use scalar recomposition loops
# to avoid scalar↔vector pipeline transitions at the bottom recursion levels.
# At these sizes the RVV loops process ≤2 iterations and transition overhead dominates.
# Empirically validated via hardware sweep on BPI-F3 (SpacemiT X60, VLEN=256):
#   H=29 is optimal for HQC-256 (−2.1% vs H=18) and within noise for HQC-128/192.
RVV_HYBRID_THRESHOLD = 29

# RVV LMUL: flat m2 everywhere. Empirically validated on SpacemiT X60 (VLEN=256)
# to be optimal or within 1% of optimal at all HQC security levels. Lower LMUL
# avoids register pressure on in-order cores and reduces pipeline stalls.
_RVV_LMUL = "m2"

REPO_ROOT = Path(__file__).resolve().parents[2]

_MODE_CONFIG: dict[str, dict] = {
    "zbc": {
        "out": REPO_ROOT / "src/mult/karatsuba_zbc/karatsuba_specialized_gen.h",
        "guard": "HQC_KARATSUBA_SPECIALIZED_GEN_H",
        "leaf_fn": "scalar",
    },
    "rvv": {
        "out": REPO_ROOT / "src/mult/karatsuba_rvv/karatsuba_rvv_specialized_gen.h",
        "guard": "HQC_KARATSUBA_RVV_SPECIALIZED_GEN_H",
        "leaf_fn": "scalar",
    },
    "rvv_noD": {
        "out": REPO_ROOT / "src/mult/karatsuba_rvv/ablation/karatsuba_rvv_ablation_v_only_gen.h",
        "guard": "HQC_KARATSUBA_RVV_ABLATION_V_ONLY_GEN_H",
        "leaf_fn": "scalar",
    },
    "rvv_D": {
        "out": REPO_ROOT / "src/mult/karatsuba_rvv/ablation/karatsuba_rvv_ablation_dw_scalar_gen.h",
        "guard": "HQC_KARATSUBA_RVV_ABLATION_DW_SCALAR_GEN_H",
        "leaf_fn": "scalar",
        # Emitted with the rvv tree logic; see main() for the threshold override.
        "emit_as": "rvv",
    },
    "zvbc": {
        "out": REPO_ROOT / "src/mult/karatsuba_zvbc/karatsuba_zvbc_specialized_gen.h",
        "guard": "HQC_KARATSUBA_ZVBC_SPECIALIZED_GEN_H",
        "leaf_fn": "scalar",
    },
    "zvbc_rowleaf": {
        "out": REPO_ROOT / "experiments/dropped/snapshots/karatsuba_zvbc_pre_comba/karatsuba_zvbc_specialized_gen.h",
        "guard": "HQC_KARATSUBA_ZVBC_SPECIALIZED_GEN_H",
        "leaf_fn": "zvbc",
    },
}


def validate_threshold(t: int) -> None:
    """Validate that threshold is a power of 2 in [8, 128]."""
    if t < 8 or t > 128 or (t & (t - 1)) != 0:
        sys.exit(f"Error: --threshold must be a power of 2 in [8, 128], got {t}")


def split_sizes(n: int) -> tuple[int, int]:
    """Split: n0 = ceil(n/2), n1 = floor(n/2)."""
    return (n + 1) // 2, n // 2


def collect_sizes(n: int, out: set[int], threshold: int) -> None:
    if n <= threshold:
        return
    if n in out:
        return
    out.add(n)
    n0, n1 = split_sizes(n)
    collect_sizes(n0, out, threshold)
    collect_sizes(n1, out, threshold)


def collect_leaf_sizes(roots: list[int], threshold: int) -> list[int]:
    """Leaf sizes (children <= threshold) of the recursion trees of `roots`."""
    internal: set[int] = set()
    for root in roots:
        collect_sizes(root, internal, threshold)
    leaves = {c for n in internal for c in split_sizes(n) if c <= threshold}
    return sorted(leaves)


# ── Product-scanning (Comba) leaves, Tier 1 ─────────────────────────────────
# Operands held in GPRs at once: 28 allocatable minus r and the lo/hi chains.
COMBA_MAX_PINNED = 19
COMBA_LEAF_FILE = "clmul_leaf_comba_gen.h"
# Leaves n <= this get COMBA_LEAF_ATTR_SMALL, the rest COMBA_LEAF_ATTR_LARGE.
# Both default to noinline; an includer can override them per size class
# (vector_rvv: GCC sched1 helps n <= 9 and hurts n >= 10, EXP-rvv-t2-opt t2probe).
COMBA_SMALL_MAX = 9


def _comba_chain(var: str, terms: list[str]) -> list[str]:
    out = [f"        uint64_t {var} = {terms[0]};"]
    out += [f"        {var} ^= {t};" for t in terms[1:]]
    return out


def emit_comba_leaf(n: int) -> str:
    """Product-scanning leaf r[0..2n) = a[0..n) * b[0..n), split into row blocks.

    Rows (a indices) are split into blocks of h rows with h + n <= COMBA_MAX_PINNED,
    so one block's a's plus all b's stay in registers (n <= 11: one block). Within
    a block each output column is two linear XOR chains (clmul lo / clmulh hi),
    finished and stored before the next column starts. An empty asm barrier after
    each column takes the pinned operands as "+r": it emits no instruction, but
    the compiler cannot hoist the next column's products above it (otherwise it
    interleaves columns and spills). Columns already stored by the previous block
    are XORed into r: the only read-modify-write, n words per extra block.
    Control flow and addresses depend only on n (constant time).
    """
    h = n if 2 * n <= 22 else max(1, COMBA_MAX_PINNED - n)
    blocks = [(i0, min(n, i0 + h)) for i0 in range(0, n, h)]
    L = []
    L.append(f"/* n={n}: {n * n} clmul + {n * n} clmulh, row blocks {blocks}. */")
    L.append("static " + ("COMBA_LEAF_ATTR_SMALL" if n <= COMBA_SMALL_MAX else "COMBA_LEAF_ATTR_LARGE"))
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
            "    COMBA_COLUMN_BARRIER(" + ", ".join(f'"+r"({p})' for p in pins[c:c + 15]) + ");"
            for c in range(0, len(pins), 15))
        for k in range(i0, i1 + n):  # columns touched by this block
            lo = [f"COMBA_CLMUL(a{i}, b{k - i})" for i in range(i0, i1) if 0 <= k - i < n]
            hi = [f"COMBA_CLMULH(a{i}, b{k - 1 - i})" for i in range(i0, i1) if 0 <= k - 1 - i < n]
            L.append("    {")
            if lo:
                L += _comba_chain("lo", lo)
            if hi:
                L += _comba_chain("hi", hi)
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


def _comba_enabled(mode: str, leaf_style: str) -> bool:
    """The shipped zbc tree (noinit) can dispatch to the Comba leaves."""
    return mode == "zbc" and leaf_style == "noinit"


def generate_comba_leaves(sizes: list[int], threshold: int) -> str:
    out = [
        "#ifndef HQC_CLMUL_LEAF_COMBA_GEN_H",
        "#define HQC_CLMUL_LEAF_COMBA_GEN_H",
        "",
        "#include <stdint.h>",
        "#include <riscv_bitmanip.h>",
        "",
        f"/* Auto-generated by scripts/gen/gen_karatsuba_specialized.py --mode zbc --threshold {threshold}. Do not edit. */",
        f"/* Product-scanning (Comba) Zbc leaves for the tree leaf sizes {', '.join(map(str, sizes))}. */",
        "/* Each output word r[k] is computed in registers and stored once. */",
        "",
        "#define COMBA_CLMUL(x, y)  __riscv_clmul_64((x), (y))",
        "#define COMBA_CLMULH(x, y) __riscv_clmulh_64((x), (y))",
        "/* Zero-instruction ordering barrier between columns (see emit_comba_leaf). */",
        "#define COMBA_COLUMN_BARRIER(...) __asm__ volatile(\"\" : __VA_ARGS__)",
        f"/* Function attributes for leaves n <= {COMBA_SMALL_MAX} (SMALL) and larger (LARGE).",
        " * Default: out of line. vector_rvv overrides SMALL (see its gf2x_clmul.c). */",
        "#ifndef COMBA_LEAF_ATTR_SMALL",
        "#define COMBA_LEAF_ATTR_SMALL __attribute__((noinline))",
        "#endif",
        "#ifndef COMBA_LEAF_ATTR_LARGE",
        "#define COMBA_LEAF_ATTR_LARGE __attribute__((noinline))",
        "#endif",
        "",
    ]
    for n in sizes:
        out.append(emit_comba_leaf(n))
    out.append("#endif")
    out.append("")
    return "\n".join(out)


def child_call(dst: str, xa: str, xb: str, n: int, leaf_fn: str, threshold: int,
               leaf_style: str = "noinit", mode: str = "zbc") -> str:
    if n <= threshold:
        if leaf_fn == "zvbc":
            return f"vclmul_leaf({dst}, {xa}, {xb}, {n}u);"
        # scalar / rvv
        # rvv: the product-scanning leaves shared with scalar_zb
        if leaf_style == "noinit" and mode == "rvv" and n in (8, 9, 14, 15):
            return f"clmul_leaf_comba_n{n}({dst}, {xa}, {xb});"
        # rvv_noD uses same specialized leaves as rvv
        if leaf_style == "noinit" and mode == "rvv_noD":
            if n == 8:
                return f"clmul_leaf_n8({dst}, {xa}, {xb});"
            if n == 9:
                return f"clmul_leaf_n9({dst}, {xa}, {xb});"
            if n == 14:
                return f"clmul_leaf_n14({dst}, {xa}, {xb});"
            if n == 15:
                return f"clmul_leaf_n15({dst}, {xa}, {xb});"
        # zbc noinit: use LEAF_CALL_N8/N9 macros for specialized leaves
        if leaf_style == "noinit" and mode == "zbc":
            if n == 8:
                return f"LEAF_CALL_N8({dst}, {xa}, {xb});"
            if n == 9:
                return f"LEAF_CALL_N9({dst}, {xa}, {xb});"
            if n == 14:
                return f"LEAF_CALL_N14({dst}, {xa}, {xb});"
            if n == 15:
                return f"LEAF_CALL_N15({dst}, {xa}, {xb});"
        # zbc memset: also use LEAF_CALL_N8/N9 macros (resolve to generic
        # clmul_leaf when ABLATION_NOINIT=0, or to specialized leaves otherwise)
        if leaf_style == "memset" and mode == "zbc":
            if n == 8:
                return f"LEAF_CALL_N8({dst}, {xa}, {xb});"
            if n == 9:
                return f"LEAF_CALL_N9({dst}, {xa}, {xb});"
        # All other modes: use generic clmul_leaf
        return f"clmul_leaf({dst}, {xa}, {xb}, {n}u);"
    return f"kmul_{n}({dst}, {xa}, {xb}, child_buf);"


def _manual_loop_recomposition(lines: list[str], n0: int, n1: int) -> None:
    """Emit scalar manual-loop recomposition with direct-write (noinit) discipline.

    Assign-on-first-write: Loop 1 and 2 use '=' (direct assign), Loop 3 uses '^='.
    No memset needed — every position in r[] is written before being read.
    Uses 4-wide manual unrolling to minimize loop overhead on in-order cores.
    """
    two_n0 = 2 * n0
    two_n1 = 2 * n1

    lines.append("    /* Loop 1: r[0..2*n0-1] = z0 */")
    lines.append("    {")
    lines.append("        uint64_t *r_p = r;")
    lines.append("        const uint64_t *z0_p = z0;")
    lines.append(f"        for (size_t i = 0; i + 4u <= {two_n0}u; i += 4u) {{")
    lines.append("            r_p[0] = z0_p[0];")
    lines.append("            r_p[1] = z0_p[1];")
    lines.append("            r_p[2] = z0_p[2];")
    lines.append("            r_p[3] = z0_p[3];")
    lines.append("            r_p += 4;")
    lines.append("            z0_p += 4;")
    lines.append("        }")
    lines.append(f"        for (size_t i = ({two_n0}u & ~3u); i < {two_n0}u; i++) {{")
    lines.append("            *r_p++ = *z0_p++;")
    lines.append("        }")
    lines.append("    }")
    lines.append("")
    lines.append("    /* Loop 2: r[2*n0..2*n0+2*n1-1] = z2 */")
    lines.append("    {")
    lines.append(f"        uint64_t *rh_p = r + {two_n0}u;")
    lines.append("        const uint64_t *z2_p = z2;")
    lines.append(f"        for (size_t i = 0; i + 4u <= {two_n1}u; i += 4u) {{")
    lines.append("            rh_p[0] = z2_p[0];")
    lines.append("            rh_p[1] = z2_p[1];")
    lines.append("            rh_p[2] = z2_p[2];")
    lines.append("            rh_p[3] = z2_p[3];")
    lines.append("            rh_p += 4;")
    lines.append("            z2_p += 4;")
    lines.append("        }")
    lines.append(f"        for (size_t i = ({two_n1}u & ~3u); i < {two_n1}u; i++) {{")
    lines.append("            *rh_p++ = *z2_p++;")
    lines.append("        }")
    lines.append("    }")
    lines.append("")
    lines.append("    /* Loop 3: r[n0+i] ^= zmid[i] ^ z0[i] ^ z2[i] (where z2 exists) */")
    lines.append("    {")
    lines.append(f"        uint64_t *rm_p = r + {n0}u;")
    lines.append("        const uint64_t *zm_p = zmid;")
    lines.append("        const uint64_t *z0_p = z0;")
    lines.append("        const uint64_t *z2_p = z2;")
    lines.append("")
    lines.append(f"        for (size_t i = 0; i + 4u <= {two_n1}u; i += 4u) {{")
    lines.append("            rm_p[0] ^= zm_p[0] ^ z0_p[0] ^ z2_p[0];")
    lines.append("            rm_p[1] ^= zm_p[1] ^ z0_p[1] ^ z2_p[1];")
    lines.append("            rm_p[2] ^= zm_p[2] ^ z0_p[2] ^ z2_p[2];")
    lines.append("            rm_p[3] ^= zm_p[3] ^ z0_p[3] ^ z2_p[3];")
    lines.append("            rm_p += 4;")
    lines.append("            zm_p += 4;")
    lines.append("            z0_p += 4;")
    lines.append("            z2_p += 4;")
    lines.append("        }")
    lines.append(f"        for (size_t i = ({two_n1}u & ~3u); i < {two_n1}u; i++) {{")
    lines.append("            *rm_p++ ^= *zm_p++ ^ *z0_p++ ^ *z2_p++;")
    lines.append("        }")
    lines.append(f"        for (size_t i = {two_n1}u; i < {two_n0}u; i++) {{")
    lines.append("            *rm_p++ ^= *zm_p++ ^ *z0_p++;")
    lines.append("        }")
    lines.append("    }")


def _manual_loop_recomposition_memset(lines: list[str], n0: int, n1: int) -> None:
    """Emit scalar manual-loop recomposition with memset + XOR-accumulate discipline.

    Zeroes r[] first, then uses '^=' for all three sub-products.
    This is the reference-style recomposition — orthogonal to B (noinit).
    """
    two_n0 = 2 * n0
    two_n1 = 2 * n1
    total_words = two_n0 + two_n1  # = 2*n total output words

    # Compute actual output size (same as 2*n where n = n0 + n1)
    n = n0 + n1
    lines.append(f"    memset(r, 0, {2 * n}u * sizeof(uint64_t));")
    lines.append("")
    lines.append("    /* Accumulate z0 into r[0..2*n0-1] */")
    lines.append("    {")
    lines.append("        uint64_t *r_p = r;")
    lines.append("        const uint64_t *z0_p = z0;")
    lines.append(f"        for (size_t i = 0; i + 4u <= {two_n0}u; i += 4u) {{")
    lines.append("            r_p[0] ^= z0_p[0];")
    lines.append("            r_p[1] ^= z0_p[1];")
    lines.append("            r_p[2] ^= z0_p[2];")
    lines.append("            r_p[3] ^= z0_p[3];")
    lines.append("            r_p += 4;")
    lines.append("            z0_p += 4;")
    lines.append("        }")
    lines.append(f"        for (size_t i = ({two_n0}u & ~3u); i < {two_n0}u; i++) {{")
    lines.append("            *r_p++ ^= *z0_p++;")
    lines.append("        }")
    lines.append("    }")
    lines.append("")
    lines.append("    /* Accumulate z2 into r[2*n0..2*n0+2*n1-1] */")
    lines.append("    {")
    lines.append(f"        uint64_t *rh_p = r + {two_n0}u;")
    lines.append("        const uint64_t *z2_p = z2;")
    lines.append(f"        for (size_t i = 0; i + 4u <= {two_n1}u; i += 4u) {{")
    lines.append("            rh_p[0] ^= z2_p[0];")
    lines.append("            rh_p[1] ^= z2_p[1];")
    lines.append("            rh_p[2] ^= z2_p[2];")
    lines.append("            rh_p[3] ^= z2_p[3];")
    lines.append("            rh_p += 4;")
    lines.append("            z2_p += 4;")
    lines.append("        }")
    lines.append(f"        for (size_t i = ({two_n1}u & ~3u); i < {two_n1}u; i++) {{")
    lines.append("            *rh_p++ ^= *z2_p++;")
    lines.append("        }")
    lines.append("    }")
    lines.append("")
    lines.append("    /* Accumulate zmid ^ z0 ^ z2 into r[n0..n0+2*n1-1] */")
    lines.append("    {")
    lines.append(f"        uint64_t *rm_p = r + {n0}u;")
    lines.append("        const uint64_t *zm_p = zmid;")
    lines.append("        const uint64_t *z0_p = z0;")
    lines.append("        const uint64_t *z2_p = z2;")
    lines.append("")
    lines.append(f"        for (size_t i = 0; i + 4u <= {two_n1}u; i += 4u) {{")
    lines.append("            rm_p[0] ^= zm_p[0] ^ z0_p[0] ^ z2_p[0];")
    lines.append("            rm_p[1] ^= zm_p[1] ^ z0_p[1] ^ z2_p[1];")
    lines.append("            rm_p[2] ^= zm_p[2] ^ z0_p[2] ^ z2_p[2];")
    lines.append("            rm_p[3] ^= zm_p[3] ^ z0_p[3] ^ z2_p[3];")
    lines.append("            rm_p += 4;")
    lines.append("            zm_p += 4;")
    lines.append("            z0_p += 4;")
    lines.append("            z2_p += 4;")
    lines.append("        }")
    lines.append(f"        for (size_t i = ({two_n1}u & ~3u); i < {two_n1}u; i++) {{")
    lines.append("            *rm_p++ ^= *zm_p++ ^ *z0_p++ ^ *z2_p++;")
    lines.append("        }")
    lines.append(f"        for (size_t i = {two_n1}u; i < {two_n0}u; i++) {{")
    lines.append("            *rm_p++ ^= *zm_p++ ^ *z0_p++;")
    lines.append("        }")
    lines.append("    }")


def _rvv_recomposition_noD(lines: list[str], n0: int, n1: int) -> None:
    """Emit RVV recomposition with ref (non-direct-write) layout.

    In rvv_noD mode, z0 and z2 are in tmp (ref layout). We need:
      - Loop 1: copy z0 → r[0..2*n0-1] using RVV
      - Loop 2: copy z2 → r[2*n0..2*n0+2*n1-1] using RVV
      - Loop 3: r[n0+i] ^= zmid[i] ^ z0[i] ^ z2[i] using RVV

    No aliasing issues: z0/z2/zmid are in tmp, dst is in r.
    """
    two_n0 = 2 * n0
    two_n1 = 2 * n1

    # --- Loop 1: RVV copy z0 → r[0..2*n0-1] ---
    lines.append(f"    /* Loop 1: r[0..2*n0-1] = z0 — inline RVV copy (LMUL={_RVV_LMUL}) */")
    lines.append("    {")
    lines.append(f"        size_t rem = {two_n0}u;")
    lines.append("        const uint64_t *src = z0;")
    lines.append("        uint64_t *dst = r;")
    lines.append("        while (rem > 0) {")
    lines.append(f"            size_t vl = __riscv_vsetvl_e64{_RVV_LMUL}(rem);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v = __riscv_vle64_v_u64{_RVV_LMUL}(src, vl);")
    lines.append(f"            __riscv_vse64_v_u64{_RVV_LMUL}(dst, v, vl);")
    lines.append("            src += vl; dst += vl; rem -= vl;")
    lines.append("        }")
    lines.append("    }")
    lines.append("")

    # --- Loop 2: RVV copy z2 → r[2*n0..2*n0+2*n1-1] ---
    lines.append(f"    /* Loop 2: r[2*n0..2*n0+2*n1-1] = z2 — inline RVV copy (LMUL={_RVV_LMUL}) */")
    lines.append("    {")
    lines.append(f"        size_t rem = {two_n1}u;")
    lines.append("        const uint64_t *src = z2;")
    lines.append(f"        uint64_t *dst = r + {two_n0}u;")
    lines.append("        while (rem > 0) {")
    lines.append(f"            size_t vl = __riscv_vsetvl_e64{_RVV_LMUL}(rem);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v = __riscv_vle64_v_u64{_RVV_LMUL}(src, vl);")
    lines.append(f"            __riscv_vse64_v_u64{_RVV_LMUL}(dst, v, vl);")
    lines.append("            src += vl; dst += vl; rem -= vl;")
    lines.append("        }")
    lines.append("    }")
    lines.append("")

    # --- Loop 3: RVV XOR accumulation r[n0+i] ^= zmid[i] ^ z0[i] ^ z2[i] ---
    lines.append(f"    /* Loop 3: r[n0+i] ^= zmid[i] ^ z0[i] ^ z2[i] — inline RVV (LMUL={_RVV_LMUL}) */")
    lines.append("    {")
    lines.append(f"        size_t rem = {two_n1}u;")
    lines.append(f"        uint64_t *dst = r + {n0}u;")
    lines.append("        const uint64_t *zm_p = zmid;")
    lines.append("        const uint64_t *z0_p = z0;")
    lines.append("        const uint64_t *z2_p = z2;")
    lines.append("        while (rem > 0) {")
    lines.append(f"            size_t vl = __riscv_vsetvl_e64{_RVV_LMUL}(rem);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_dst = __riscv_vle64_v_u64{_RVV_LMUL}(dst, vl);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_zm = __riscv_vle64_v_u64{_RVV_LMUL}(zm_p, vl);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_z0 = __riscv_vle64_v_u64{_RVV_LMUL}(z0_p, vl);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_z2 = __riscv_vle64_v_u64{_RVV_LMUL}(z2_p, vl);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_acc = __riscv_vxor_vv_u64{_RVV_LMUL}(v_zm, v_z0, vl);")
    lines.append(f"            v_acc = __riscv_vxor_vv_u64{_RVV_LMUL}(v_acc, v_z2, vl);")
    lines.append(f"            v_dst = __riscv_vxor_vv_u64{_RVV_LMUL}(v_dst, v_acc, vl);")
    lines.append(f"            __riscv_vse64_v_u64{_RVV_LMUL}(dst, v_dst, vl);")
    lines.append("            dst += vl; zm_p += vl; z0_p += vl; z2_p += vl; rem -= vl;")
    lines.append("        }")
    if two_n0 > two_n1:
        # Odd-n tail: zmid[i] ^ z0[i] (no z2)
        rem = two_n0 - two_n1
        lines.append(f"        /* Tail: {rem} elements where z2 is absent */")
        lines.append(f"        rem = {rem}u;")
        lines.append("        while (rem > 0) {")
        lines.append(f"            size_t vl = __riscv_vsetvl_e64{_RVV_LMUL}(rem);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_dst = __riscv_vle64_v_u64{_RVV_LMUL}(dst, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_zm = __riscv_vle64_v_u64{_RVV_LMUL}(zm_p, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_z0 = __riscv_vle64_v_u64{_RVV_LMUL}(z0_p, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_acc = __riscv_vxor_vv_u64{_RVV_LMUL}(v_zm, v_z0, vl);")
        lines.append(f"            v_dst = __riscv_vxor_vv_u64{_RVV_LMUL}(v_dst, v_acc, vl);")
        lines.append(f"            __riscv_vse64_v_u64{_RVV_LMUL}(dst, v_dst, vl);")
        lines.append("            dst += vl; zm_p += vl; z0_p += vl; rem -= vl;")
        lines.append("        }")
    lines.append("    }")


def _rvv_recomposition(lines: list[str], n0: int, n1: int) -> None:
    """Emit optimized RVV recomposition with direct-write discipline.

    In rvv mode, z0 and z2 are written directly to r by child calls:
      - z0 lives at r[0..2*n0-1]
      - z2 lives at r[2*n0..2*n0+2*n1-1]
    No Loop 1 or Loop 2 needed. Only Loop 3 (XOR accumulation) remains,
    reading z0 from r[0..] and z2 from r[2*n0..].

    Buffer aliasing fix: dst (r+n0) overlaps with z0 (r) in the region
    r[n0..2*n0-1]. Forward processing of the first n0 elements is safe
    (z0 reads from r[0..n0-1] which is below dst). But for i >= n0,
    z0[i] = r[i] which was already overwritten by the first half.

    Solution: Save r[n0..2*n0-1] (n0 words) into ta (which is free after
    zmid computation) before Loop 3. Then:
      - First half (i=0..n0-1): z0[i] = r[i] (safe, below dst range)
      - Second half (i=n0..2*n1-1): z0[i] = ta[i-n0] (saved copy)
      - Loop 3B tail (i=2*n1..2*n0-1): z0[i] = ta[i-n0] (saved copy)

    Note: z2 reads (r[2*n0+i]) never overlap with dst writes (r[n0..n0+2*n1-1])
    because z2 starts at r[2*n0] which is at or above the dst upper bound.
    """
    two_n0 = 2 * n0
    two_n1 = 2 * n1
    second_half_count = two_n1 - n0  # elements in second half of Loop 3A

    # --- Save overlap region r[n0..2*n0-1] to ta using inline RVV (LMUL=m4) ---
    lines.append(f"    /* Save overlap region r[n0..2*n0-1] to ta — inline RVV copy (LMUL={_RVV_LMUL}) */")
    lines.append("    {")
    lines.append(f"        size_t rem = {n0}u;")
    lines.append(f"        const uint64_t *cp_src = r + {n0}u;")
    lines.append(f"        uint64_t *cp_dst = ta;")
    lines.append("        while (rem > 0) {")
    lines.append(f"            size_t vl = __riscv_vsetvl_e64{_RVV_LMUL}(rem);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v = __riscv_vle64_v_u64{_RVV_LMUL}(cp_src, vl);")
    lines.append(f"            __riscv_vse64_v_u64{_RVV_LMUL}(cp_dst, v, vl);")
    lines.append("            cp_src += vl; cp_dst += vl; rem -= vl;")
    lines.append("        }")
    lines.append("    }")
    lines.append("")

    # --- Loop 3A first half: inline XOR3 with LMUL=m2 ---
    lines.append("    /* Loop 3A first half: i in [0, n0) — z0[i]=r[i] is safe (below dst) */")
    lines.append("    {")
    lines.append(f"        size_t rem = {n0}u;")
    lines.append(f"        uint64_t *dst = r + {n0}u;")
    lines.append(f"        const uint64_t *zm_p = zmid;")
    lines.append(f"        const uint64_t *z0_p = r;")
    lines.append(f"        const uint64_t *z2_p = r + {two_n0}u;")
    lines.append("        while (rem > 0) {")
    lines.append(f"            size_t vl = __riscv_vsetvl_e64{_RVV_LMUL}(rem);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_dst = __riscv_vle64_v_u64{_RVV_LMUL}(dst, vl);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_zm = __riscv_vle64_v_u64{_RVV_LMUL}(zm_p, vl);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_z0 = __riscv_vle64_v_u64{_RVV_LMUL}(z0_p, vl);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_z2 = __riscv_vle64_v_u64{_RVV_LMUL}(z2_p, vl);")
    lines.append(f"            vuint64{_RVV_LMUL}_t v_acc = __riscv_vxor_vv_u64{_RVV_LMUL}(v_zm, v_z0, vl);")
    lines.append(f"            v_acc = __riscv_vxor_vv_u64{_RVV_LMUL}(v_acc, v_z2, vl);")
    lines.append(f"            v_dst = __riscv_vxor_vv_u64{_RVV_LMUL}(v_dst, v_acc, vl);")
    lines.append(f"            __riscv_vse64_v_u64{_RVV_LMUL}(dst, v_dst, vl);")
    lines.append("            dst += vl; zm_p += vl; z0_p += vl; z2_p += vl; rem -= vl;")
    lines.append("        }")
    lines.append("    }")

    if second_half_count > 0:
        lines.append("")
        lines.append(f"    /* Loop 3A second half: i in [n0, 2*n1) — z0[i]=ta[i-n0] (saved copy) */")
        lines.append("    {")
        lines.append(f"        size_t rem = {second_half_count}u;")
        lines.append(f"        uint64_t *dst = r + {two_n0}u;")
        lines.append(f"        const uint64_t *zm_p = zmid + {n0}u;")
        lines.append(f"        const uint64_t *z0_p = ta;")
        lines.append(f"        const uint64_t *z2_p = r + {3 * n0}u;")
        lines.append("        while (rem > 0) {")
        lines.append(f"            size_t vl = __riscv_vsetvl_e64{_RVV_LMUL}(rem);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_dst = __riscv_vle64_v_u64{_RVV_LMUL}(dst, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_zm = __riscv_vle64_v_u64{_RVV_LMUL}(zm_p, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_z0 = __riscv_vle64_v_u64{_RVV_LMUL}(z0_p, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_z2 = __riscv_vle64_v_u64{_RVV_LMUL}(z2_p, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_acc = __riscv_vxor_vv_u64{_RVV_LMUL}(v_zm, v_z0, vl);")
        lines.append(f"            v_acc = __riscv_vxor_vv_u64{_RVV_LMUL}(v_acc, v_z2, vl);")
        lines.append(f"            v_dst = __riscv_vxor_vv_u64{_RVV_LMUL}(v_dst, v_acc, vl);")
        lines.append(f"            __riscv_vse64_v_u64{_RVV_LMUL}(dst, v_dst, vl);")
        lines.append("            dst += vl; zm_p += vl; z0_p += vl; z2_p += vl; rem -= vl;")
        lines.append("        }")
        lines.append("    }")

    if two_n0 > two_n1:
        rem = two_n0 - two_n1
        rm_off = n0 + two_n1
        # For the tail, i in [2*n1, 2*n0), z0[i] = ta[i-n0] = ta[2*n1-n0..]
        ta_off = two_n1 - n0
        lines.append("")
        lines.append("    /* Loop 3B: odd-n tail where z2 is absent, z0 from saved ta */")
        lines.append("    {")
        lines.append(f"        size_t rem = {rem}u;")
        lines.append(f"        uint64_t *dst = r + {rm_off}u;")
        lines.append(f"        const uint64_t *zm_p = zmid + {two_n1}u;")
        lines.append(f"        const uint64_t *z0_p = ta + {ta_off}u;")
        lines.append("        while (rem > 0) {")
        lines.append(f"            size_t vl = __riscv_vsetvl_e64{_RVV_LMUL}(rem);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_dst = __riscv_vle64_v_u64{_RVV_LMUL}(dst, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_zm = __riscv_vle64_v_u64{_RVV_LMUL}(zm_p, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_z0 = __riscv_vle64_v_u64{_RVV_LMUL}(z0_p, vl);")
        lines.append(f"            vuint64{_RVV_LMUL}_t v_acc = __riscv_vxor_vv_u64{_RVV_LMUL}(v_zm, v_z0, vl);")
        lines.append(f"            v_dst = __riscv_vxor_vv_u64{_RVV_LMUL}(v_dst, v_acc, vl);")
        lines.append(f"            __riscv_vse64_v_u64{_RVV_LMUL}(dst, v_dst, vl);")
        lines.append("            dst += vl; zm_p += vl; z0_p += vl; rem -= vl;")
        lines.append("        }")
        lines.append("    }")


# ── zvbc: fused bottom nodes (EXP-zvbc-comba) ─────────────────────────────

def _fused_comba_columns(p: str, R: str, A: str, B: str, n: int) -> list[list[str]]:
    """Comba product R[0..2n) = A[0..n) * B[0..n) as one chunk of lines per column
    (block entry/exit lines ride on the block's first/last column). Same row blocks
    and column barrier as emit_comba_leaf; operands prefixed with p. A block after
    the first starts with FUSED_ENTRY_BARRIER (empty asm, memory clobber), so the
    earlier block's columns are reread from R for the r[k] ^= instead of being
    kept live in registers across the block."""
    h = n if 2 * n <= COMBA_MAX_PINNED + 3 else max(1, COMBA_MAX_PINNED - n)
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
                if bi > 0:
                    L.append("    FUSED_ENTRY_BARRIER();")
                L.append("    {")
                L.append("    uint64_t " + ", ".join(f"{p}a{i} = {A}[{i}]" for i in range(i0, i1)) + ";")
            lo = [f"COMBA_CLMUL({p}a{i}, {p}b{k - i})" for i in range(i0, i1) if 0 <= k - i < n]
            hi = [f"COMBA_CLMULH({p}a{i}, {p}b{k - 1 - i})" for i in range(i0, i1) if 0 <= k - 1 - i < n]
            L.append("    {")
            if lo:
                L += _comba_chain("lo", lo)
            if hi:
                L += _comba_chain("hi", hi)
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


def _fused_vector_units(n1: int) -> list[str]:
    """z2 = a2 * b2 (n1 x n1) on Zvbc, register-accumulating: the VR_ (8 lanes,
    n1 = 8/9) and VG_ (16 lanes, 9 < n1 <= 16) macros of gf2x_vclmul.c, one entry
    per vector unit (init + row 0, rows 1.., final fold and store)."""
    if n1 in (8, 9):
        u = ["    VR_INIT(b2)\n    VR_ROW0(a2)"]
        u += [f"    VR_ROW(a2, {i});" for i in range(1, 8)]
        u.append("    VR_FINI9(rz2, a2, b2);" if n1 == 9 else "    VR_FINI8(rz2);")
    elif 9 < n1 <= 16:
        u = [f"    VG_INIT(b2, {n1})\n    VG_ROW0(a2)"]
        u += [f"    VG_ROW(a2, {i});" for i in range(1, n1)]
        u.append(f"    VG_FINI(rz2, {n1});")
    else:
        sys.exit(f"Error: no fused Zvbc leaf shape for n1={n1} (needs 8 <= n1 <= 16)")
    return u


def emit_fused_node(n0: int, n1: int) -> str:
    """fused_comba_<n0>_<n1>: z0 = a0*b0 and zmid = am*bm (n0 x n0, Comba, one
    after the other, so one product's operands are pinned at a time) with the
    z2 = a2*b2 vector units spread evenly over their columns: both multipliers
    work in the same instruction window and the vector unit has no memory
    read-modify-write chain. Sizes are public; no data-dependent control flow."""
    cols = _fused_comba_columns("x0_", "rz0", "a0", "b0", n0) + \
           _fused_comba_columns("xm_", "rzm", "am", "bm", n0)
    units = _fused_vector_units(n1)
    C, U = len(cols), len(units)
    at = {u * C // U: u for u in range(U)}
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


_LEAF_CALL_RE = re.compile(r"(?:clmul_leaf_comba_n\d+\((?P<d1>[^,]+), (?P<a1>[^,]+), (?P<b1>[^)]+)\)"
                           r"|clmul_leaf\((?P<d2>[^,]+), (?P<a2>[^,]+), (?P<b2>[^,]+), (?P<n2>\d+)u\));")


def emit_zvbc_fused_function(n: int, threshold: int, sizes_out: set) -> str:
    """kmul_<n> of the rvv tree; a bottom node's three leaf calls become
    ta/tb prep ; fused_comba_<n0>_<n1>(...) ; combine."""
    lines = emit_function(n, "rvv", threshold, "noinit").split("\n")
    marks = [i for i, l in enumerate(lines) if _LEAF_CALL_RE.search(l)]
    if not marks:
        return "\n".join(lines)
    if len(marks) != 3:
        sys.exit(f"Error: kmul_{n}: a zvbc node has all three children as leaves or none (got {len(marks)})")
    n0, n1 = split_sizes(n)
    i0, i2, iz = marks  # emit order: z0, z2, (prep), zmid
    assert "(r, a, b" in lines[i0] and f"(r + {2 * n0}u, a + {n0}u, b + {n0}u" in lines[i2] \
        and "(zmid, ta, tb" in lines[iz], f"kmul_{n}: unexpected leaf calls"
    sizes_out.add((n0, n1))
    call = (f"    fused_comba_{n0}_{n1}(r, a, b, r + {2 * n0}u, a + {n0}u, b + {n0}u, "
            f"zmid, ta, tb);  /* z2: Zvbc rows; z0, zmid: Comba columns */")
    out = []
    for i, l in enumerate(lines):
        if i in (i0, i2):
            continue
        out.append(call if i == iz else l)
    return "\n".join(out)


def generate_zvbc_header(threshold: int, guard: str) -> str:
    sizes: set[int] = set()
    for root in ROOT_NS:
        collect_sizes(root, sizes, threshold)
    fused: set[tuple[int, int]] = set()
    funcs = [emit_zvbc_fused_function(n, threshold, fused) for n in sorted(sizes)]
    out = [f"#ifndef {guard}", f"#define {guard}", "",
           "#include <stddef.h>", "#include <stdint.h>", "",
           f"/* Auto-generated by scripts/gen/gen_karatsuba_specialized.py --mode zvbc --threshold {threshold}. Do not edit. */",
           f"/* Fixed-size recursion roots: {', '.join(str(r) for r in ROOT_NS)}. The vector_rvv tree with fused */",
           f"/* bottom nodes (n0,n1) = {', '.join(f'({a},{b})' for a, b in sorted(fused))}. Needs FUSED_ARGS, the VR_ and VG_ macros, */",
           "/* COMBA_CLMUL[H], COMBA_COLUMN_BARRIER, FUSED_ENTRY_BARRIER, the RVV and scalar combine (gf2x_vclmul.c). */",
           ""]
    out += [emit_fused_node(n0, n1) for n0, n1 in sorted(fused)]
    out += funcs
    out += ["#endif", ""]
    return "\n".join(out)


def _scalar_recomposition_directwrite(lines: list[str], n0: int, n1: int) -> None:
    """Emit scalar recomposition for RVV direct-write discipline (hybrid mode).

    Same logic as _rvv_recomposition but uses plain scalar C loops instead of
    RVV intrinsics. This avoids scalar↔vector pipeline transitions at small
    recursion sizes where the transition penalty dominates the XOR work.

    Like _rvv_recomposition, z0 is at r[0..2*n0-1] and z2 is at r[2*n0..].
    Only Loop 3 is needed (no Loop 1/2 copy).
    """
    two_n0 = 2 * n0
    two_n1 = 2 * n1
    second_half_count = two_n1 - n0  # elements in second half of Loop 3A

    # --- Save overlap region r[n0..2*n0-1] to ta (scalar copy) ---
    lines.append(f"    /* Save overlap region r[n0..2*n0-1] to ta — scalar copy */")
    lines.append("    {")
    lines.append(f"        const uint64_t *cp_src = r + {n0}u;")
    lines.append(f"        uint64_t *cp_dst = ta;")
    lines.append(f"        for (size_t i = 0; i < {n0}u; i++)")
    lines.append("            cp_dst[i] = cp_src[i];")
    lines.append("    }")
    lines.append("")

    # --- Loop 3A first half: i in [0, n0) — z0[i]=r[i] is safe (below dst) ---
    lines.append("    /* Loop 3A first half: i in [0, n0) — scalar XOR3 */")
    lines.append("    {")
    lines.append(f"        uint64_t *dst = r + {n0}u;")
    lines.append(f"        const uint64_t *zm_p = zmid;")
    lines.append(f"        const uint64_t *z0_p = r;")
    lines.append(f"        const uint64_t *z2_p = r + {two_n0}u;")
    lines.append(f"        for (size_t i = 0; i < {n0}u; i++)")
    lines.append("            dst[i] ^= zm_p[i] ^ z0_p[i] ^ z2_p[i];")
    lines.append("    }")

    if second_half_count > 0:
        lines.append("")
        lines.append(f"    /* Loop 3A second half: i in [n0, 2*n1) — z0[i]=ta[i-n0] (saved copy) */")
        lines.append("    {")
        lines.append(f"        uint64_t *dst = r + {two_n0}u;")
        lines.append(f"        const uint64_t *zm_p = zmid + {n0}u;")
        lines.append(f"        const uint64_t *z0_p = ta;")
        lines.append(f"        const uint64_t *z2_p = r + {3 * n0}u;")
        lines.append(f"        for (size_t i = 0; i < {second_half_count}u; i++)")
        lines.append("            dst[i] ^= zm_p[i] ^ z0_p[i] ^ z2_p[i];")
        lines.append("    }")

    if two_n0 > two_n1:
        rem = two_n0 - two_n1
        rm_off = n0 + two_n1
        ta_off = two_n1 - n0
        lines.append("")
        lines.append("    /* Loop 3B: odd-n tail where z2 is absent, z0 from saved ta */")
        lines.append("    {")
        lines.append(f"        uint64_t *dst = r + {rm_off}u;")
        lines.append(f"        const uint64_t *zm_p = zmid + {two_n1}u;")
        lines.append(f"        const uint64_t *z0_p = ta + {ta_off}u;")
        lines.append(f"        for (size_t i = 0; i < {rem}u; i++)")
        lines.append("            dst[i] ^= zm_p[i] ^ z0_p[i];")
        lines.append("    }")


def _helper_recomposition_directwrite(lines: list[str], n0: int, n1: int) -> None:
    """Emit direct-write recomposition using rvv_copy_u64 / rvv_xor3_u64 helper calls.

    Same logic as _rvv_recomposition but emits clean function calls instead of
    inline intrinsic loops. Identical performance (helpers are static inline).
    Much more readable generated code.

    z0 is at r[0..2*n0-1], z2 is at r[2*n0..].
    Steps:
      1. Save overlap region r[n0..2*n0-1] to ta (via rvv_copy_u64)
      2. Loop 3A first half: r[n0+i] ^= zmid[i] ^ r[i] ^ r[2*n0+i]
      3. Loop 3A second half: r[2*n0+i] ^= zmid[n0+i] ^ ta[i] ^ r[3*n0+i]
      4. Loop 3B tail (odd-n): r[n0+2*n1+i] ^= zmid[2*n1+i] ^ ta[2*n1-n0+i]
    """
    two_n0 = 2 * n0
    two_n1 = 2 * n1
    second_half_count = two_n1 - n0  # elements in second half of Loop 3A

    # --- Save overlap region r[n0..2*n0-1] to ta ---
    lines.append(f"    /* Save overlap region r[n0..2*n0-1] to ta */")
    lines.append(f"    rvv_copy_u64(ta, r + {n0}u, {n0}u);")
    lines.append("")

    # --- Loop 3A first half: i in [0, n0) ---
    lines.append(f"    /* Loop 3A: r[n0..2*n0-1] ^= zmid[0..n0-1] ^ z0[0..n0-1] ^ z2[0..n0-1] */")
    lines.append(f"    rvv_xor3_u64(r + {n0}u, zmid, r, r + {two_n0}u, {n0}u);")

    if second_half_count > 0:
        lines.append("")
        lines.append(f"    /* Loop 3A second half: z0 from saved ta, z2 from r[3*n0..] */")
        lines.append(f"    rvv_xor3_u64(r + {two_n0}u, zmid + {n0}u, ta, r + {3 * n0}u, {second_half_count}u);")

    if two_n0 > two_n1:
        rem = two_n0 - two_n1
        rm_off = n0 + two_n1
        ta_off = two_n1 - n0
        lines.append("")
        lines.append(f"    /* Loop 3B: odd-n tail where z2 is absent */")
        lines.append(f"    rvv_xor3_u64(r + {rm_off}u, zmid + {two_n1}u, ta + {ta_off}u, (const uint64_t *)0, {rem}u);")


def _rvv_helper_recomposition_refined(lines: list[str], n0: int, n1: int) -> None:
    """Emit the refined one-pass combine in RVV (rvv mode, n > RVV_HYBRID_THRESHOLD).

    Same formula as _scalar_helper_recomposition_directwrite, computed in place by
    rvv_combine_refined (karatsuba_rvv/karatsuba_rvv_combine.h): 6 vector loads + 2 stores
    per strip, no overlap save.
    """
    lines.append(f"    /* Refined one-pass combine in RVV (in place, no overlap save) */")
    lines.append(f"    rvv_combine_refined(r, zmid, {n0}u, {n1}u);")


def _scalar_helper_recomposition_directwrite(lines: list[str], n0: int, n1: int) -> None:
    """Emit the one-pass refined Karatsuba combine for the pure-scalar (zbc) variant.

    On entry r[0..2*n0) holds z0 and r[2*n0..2*n0+2*n1) holds z2 (direct write);
    zmid is in scratch. scalar_combine_refined (gf2x_clmul.c) computes in place
        t        = z0[n0+i] ^ z2[i]
        r[n0+i]  = t ^ z0[i]     ^ zmid[i]
        r[2n0+i] = t ^ z2[n0+i] ^ zmid[n0+i]   (z2 term only while n0+i < 2*n1)
    Iteration i reads r[i], r[n0+i], r[2n0+i], r[3n0+i] and writes only
    r[n0+i], r[2n0+i]; no later iteration reads those, so no overlap save
    (and no copy into ta) is needed.
    """
    lines.append(f"    /* Refined one-pass combine (in place, no overlap save) */")
    lines.append(f"    scalar_combine_refined(r, zmid, {n0}u, {n1}u);")


def _scalar_inline_xor_prep(lines: list[str], n0: int, n1: int) -> None:
    """Emit scalar inline XOR preparation for ta/tb (hybrid mode).

    Same as _emit_inline_xor_prep but uses plain scalar loops instead of RVV.
    """
    lines.append(f"    /* ta/tb preparation: scalar XOR (n1={n1}) */")
    lines.append("    {")
    lines.append(f"        for (size_t i = 0; i < {n1}u; i++) {{")
    lines.append(f"            ta[i] = a[i] ^ a[{n0}u + i];")
    lines.append(f"            tb[i] = b[i] ^ b[{n0}u + i];")
    lines.append("        }")
    if n0 > n1:
        lines.append(f"        ta[{n1}u] = a[{n1}u];")
        lines.append(f"        tb[{n1}u] = b[{n1}u];")
    lines.append("    }")


def _helper_xor_prep(lines: list[str], n0: int, n1: int) -> None:
    """Emit ta/tb XOR preparation using rvv_xor_u64 helper function call.

    Cleaner than inline intrinsics — same performance (static inline).
    Handles the odd-tail element (n0 > n1) with a scalar assignment.
    """
    lines.append(f"    rvv_xor_u64(ta, a, a + {n0}u, {n1}u);")
    lines.append(f"    rvv_xor_u64(tb, b, b + {n0}u, {n1}u);")
    if n0 > n1:
        lines.append(f"    ta[{n1}u] = a[{n1}u];")
        lines.append(f"    tb[{n1}u] = b[{n1}u];")


def _scalar_helper_xor_prep(lines: list[str], n0: int, n1: int) -> None:
    """Emit ta/tb XOR preparation using scalar_xor_u64 helper function call.

    Clean single-line calls. Handles the odd-tail element with scalar assignment.
    """
    lines.append(f"    scalar_xor_u64(ta, a, a + {n0}u, {n1}u);")
    lines.append(f"    scalar_xor_u64(tb, b, b + {n0}u, {n1}u);")
    if n0 > n1:
        lines.append(f"    ta[{n1}u] = a[{n1}u];")
        lines.append(f"    tb[{n1}u] = b[{n1}u];")


def _emit_inline_xor_prep(lines: list[str], n0: int, n1: int) -> None:
    """Emit inline RVV intrinsics for ta/tb XOR preparation (rvv mode).

    Replaces rvv_xor_u64(ta, a, a+n0, n1) / rvv_xor_u64(tb, b, b+n0, n1)
    with inline vle64/vxor/vse64 loop. Uses LMUL policy function.
    Handles the scalar tail element when n0 > n1 (odd-n case).
    """
    # Use flat LMUL
    lmul = _RVV_LMUL

    lines.append(f"    /* ta/tb preparation: inline RVV XOR (LMUL={lmul}, n1={n1}) */")
    lines.append("    {")
    lines.append(f"        size_t rem = {n1}u;")
    lines.append("        const uint64_t *sa = a, *sb = b;")
    lines.append(f"        const uint64_t *sa2 = a + {n0}u, *sb2 = b + {n0}u;")
    lines.append("        uint64_t *da = ta, *db = tb;")
    lines.append("        while (rem > 0) {")
    lines.append(f"            size_t vl = __riscv_vsetvl_e64{lmul}(rem);")
    lines.append(f"            vuint64{lmul}_t va1 = __riscv_vle64_v_u64{lmul}(sa, vl);")
    lines.append(f"            vuint64{lmul}_t va2 = __riscv_vle64_v_u64{lmul}(sa2, vl);")
    lines.append(f"            __riscv_vse64_v_u64{lmul}(da, __riscv_vxor_vv_u64{lmul}(va1, va2, vl), vl);")
    lines.append(f"            vuint64{lmul}_t vb1 = __riscv_vle64_v_u64{lmul}(sb, vl);")
    lines.append(f"            vuint64{lmul}_t vb2 = __riscv_vle64_v_u64{lmul}(sb2, vl);")
    lines.append(f"            __riscv_vse64_v_u64{lmul}(db, __riscv_vxor_vv_u64{lmul}(vb1, vb2, vl), vl);")
    lines.append("            sa += vl; sa2 += vl; da += vl;")
    lines.append("            sb += vl; sb2 += vl; db += vl;")
    lines.append("            rem -= vl;")
    lines.append("        }")
    if n0 > n1:
        lines.append(f"        ta[{n1}u] = a[{n1}u];")
        lines.append(f"        tb[{n1}u] = b[{n1}u];")
    lines.append("    }")


def emit_function(n: int, mode: str, threshold: int, leaf_style: str = "noinit") -> str:
    n0, n1 = split_sizes(n)
    two_n0 = 2 * n0
    two_n1 = 2 * n1
    leaf_fn = _MODE_CONFIG[mode]["leaf_fn"]

    lines: list[str] = []
    lines.append(f"static void kmul_{n}(uint64_t * __restrict__ r,")
    lines.append("                    const uint64_t * __restrict__ a,")
    lines.append("                    const uint64_t * __restrict__ b,")
    lines.append("                    uint64_t * __restrict__ tmp)")
    lines.append("{")

    if mode in ("rvv", "zvbc_rowleaf"):
        # Direct-write discipline: z0 → r[0..], z2 → r[2*n0..]
        # tmp layout: zmid + ta + tb + child_buf (no z0/z2 slots)
        lines.append("    uint64_t *zmid      = tmp;")
        lines.append(f"    uint64_t *ta        = zmid + {two_n0}u;")
        lines.append(f"    uint64_t *tb        = ta + {n0}u;")
        lines.append(f"    uint64_t *child_buf = tb + {n0}u;")
        lines.append("")
        lines.append(f"    /* Direct-write: z0 → r[0..{two_n0-1}], z2 → r[{two_n0}..{two_n0+two_n1-1}] */")
        lines.append(f"    {child_call('r', 'a', 'b', n0, leaf_fn, threshold, leaf_style, mode)}")
        lines.append(f"    {child_call(f'r + {two_n0}u', f'a + {n0}u', f'b + {n0}u', n1, leaf_fn, threshold, leaf_style, mode)}")
    elif mode == "zbc" and leaf_style == "noinit":
        # Direct-write discipline for scalar: z0 → r[0..], z2 → r[2*n0..]
        # tmp layout: zmid + ta + tb + child_buf (no z0/z2 slots)
        lines.append("    uint64_t *zmid      = tmp;")
        lines.append(f"    uint64_t *ta        = zmid + {two_n0}u;")
        lines.append(f"    uint64_t *tb        = ta + {n0}u;")
        lines.append(f"    uint64_t *child_buf = tb + {n0}u;")
        lines.append("")
        lines.append(f"    /* Direct-write: z0 → r[0..{two_n0-1}], z2 → r[{two_n0}..{two_n0+two_n1-1}] */")
        lines.append(f"    {child_call('r', 'a', 'b', n0, leaf_fn, threshold, leaf_style, mode)}")
        lines.append(f"    {child_call(f'r + {two_n0}u', f'a + {n0}u', f'b + {n0}u', n1, leaf_fn, threshold, leaf_style, mode)}")
    else:
        # Original layout: z0 + z2 + zmid + ta + tb + child_buf in tmp
        lines.append("    uint64_t *z0        = tmp;")
        lines.append(f"    uint64_t *z2        = z0 + {two_n0}u;")
        lines.append(f"    uint64_t *zmid      = z2 + {two_n1}u;")
        lines.append(f"    uint64_t *ta        = zmid + {two_n0}u;")
        lines.append(f"    uint64_t *tb        = ta + {n0}u;")
        lines.append(f"    uint64_t *child_buf = tb + {n0}u;")
        lines.append("")
        lines.append(f"    {child_call('z0', 'a', 'b', n0, leaf_fn, threshold, leaf_style, mode)}")
        lines.append(f"    {child_call('z2', f'a + {n0}u', f'b + {n0}u', n1, leaf_fn, threshold, leaf_style, mode)}")
    lines.append("")

    # ta/tb preparation: ta[i] = a[i] ^ a[n0+i], tb[i] = b[i] ^ b[n0+i]
    if mode in ("rvv", "zvbc_rowleaf"):
        # Hybrid: use scalar loops at bottom levels to avoid pipeline transitions
        if n <= RVV_HYBRID_THRESHOLD:
            _scalar_inline_xor_prep(lines, n0, n1)
        else:
            _helper_xor_prep(lines, n0, n1)
    elif mode == "rvv_noD":
        # Same hybrid as rvv: RVV ta/tb prep at upper levels, scalar at bottom
        if n <= RVV_HYBRID_THRESHOLD:
            _scalar_inline_xor_prep(lines, n0, n1)
        else:
            _emit_inline_xor_prep(lines, n0, n1)
    elif mode == "zbc" and leaf_style == "noinit":
        _scalar_helper_xor_prep(lines, n0, n1)
    else:
        lines.append(f"    for (size_t i = 0; i < {n0}u; i++) {{")
        lines.append(f"        ta[i] = a[i] ^ (i < {n1}u ? a[{n0}u + i] : 0u);")
        lines.append(f"        tb[i] = b[i] ^ (i < {n1}u ? b[{n0}u + i] : 0u);")
        lines.append("    }")
    lines.append("")
    lines.append(f"    {child_call('zmid', 'ta', 'tb', n0, leaf_fn, threshold, leaf_style, mode)}")
    lines.append("")

    if mode == "rvv":
        # Refined one-pass combine: scalar at the bottom levels, RVV above
        if n <= RVV_HYBRID_THRESHOLD:
            _scalar_helper_recomposition_directwrite(lines, n0, n1)
        else:
            _rvv_helper_recomposition_refined(lines, n0, n1)
    elif mode == "zvbc_rowleaf":
        # Hybrid: use scalar recomposition at bottom levels, helper calls at upper
        if n <= RVV_HYBRID_THRESHOLD:
            _scalar_recomposition_directwrite(lines, n0, n1)
        else:
            _helper_recomposition_directwrite(lines, n0, n1)
    elif mode == "rvv_noD":
        # Ref layout + RVV vectorized loops (V without D)
        if n <= RVV_HYBRID_THRESHOLD:
            _manual_loop_recomposition(lines, n0, n1)
        else:
            _rvv_recomposition_noD(lines, n0, n1)
    else:
        # zbc mode: select recomposition style based on leaf_style flag.
        # leaf_style="noinit" → direct-write + refined one-pass combine
        # leaf_style="memset" → memset + XOR-accumulate (B off, reference style)
        if leaf_style == "memset":
            _manual_loop_recomposition_memset(lines, n0, n1)
        else:
            _scalar_helper_recomposition_directwrite(lines, n0, n1)

    lines.append("}")
    lines.append("")
    return "\n".join(lines)


def generate_header(mode: str, threshold: int, leaf_style: str = "noinit",
                    guard_override: str | None = None) -> str:
    cfg = _MODE_CONFIG[mode]
    guard = cfg["guard"]
    if mode == "zvbc":
        return generate_zvbc_header(threshold, guard_override or guard)

    root_ns = ROOT_NS

    sizes: set[int] = set()
    for root in root_ns:
        collect_sizes(root, sizes, threshold)
    ordered = sorted(sizes)

    # For memset leaf style, adjust guard to avoid collision with noinit header
    # (only when no explicit output path overrides the default file)
    if guard_override is not None:
        guard = guard_override
    elif leaf_style == "memset":
        guard = guard.replace("_GEN_H", "_MEMSET_GEN_H")

    out: list[str] = []
    out.append(f"#ifndef {guard}")
    out.append(f"#define {guard}")
    out.append("")
    out.append("#include <stddef.h>")
    out.append("#include <stdint.h>")
    if leaf_style == "memset" and mode in ("zbc",):
        out.append("#include <string.h>")
    out.append("")
    out.append(f"/* Auto-generated by scripts/gen/gen_karatsuba_specialized.py --mode {mode} --leaf-style {leaf_style} --threshold {threshold}. */")
    out.append(f"/* Fixed-size recursion roots: {', '.join(str(r) for r in root_ns)}. */")
    if mode == "zbc" and leaf_style == "noinit":
        out.append("/* Leaf specializations (clmul_leaf_n8/n9) use assign-on-first-write discipline. */")
    out.append("")

    # Emit LEAF_CALL ablation dispatch macros for zbc mode (both noinit and memset)
    if mode == "zbc":
        out.append("/* Leaf dispatch: when ABLATION_NOINIT=1 (or not in ablation mode),")
        out.append(" * use fixed-size specialized leaves (part of the B assign-on-first-write policy).")
        out.append(" * In ablation mode with NOINIT=0, fall back to generic clmul_leaf. */")
        if _comba_enabled(mode, leaf_style):
            out.append("/* HQC_COMBA_LEAF=1 (scalar_zb, scalar_zb_ACBL): product-scanning leaves")
            out.append(" * from clmul_leaf_comba_gen.h instead of the row-wise ones. */")
            out.append("#if defined(HQC_COMBA_LEAF) && HQC_COMBA_LEAF")
            for n in collect_leaf_sizes(root_ns, threshold):
                out.append(f"#define LEAF_CALL_N{n}(r, a, b){' ' * (4 if n < 10 else 3)}clmul_leaf_comba_n{n}((r), (a), (b))")
            out.append("#elif !defined(ABLATION_NOINIT) || ABLATION_NOINIT")
        else:
            out.append("#if !defined(ABLATION_NOINIT) || ABLATION_NOINIT")
        out.append("#define LEAF_CALL_N9(r, a, b)    clmul_leaf_n9((r), (a), (b))")
        out.append("#define LEAF_CALL_N8(r, a, b)    clmul_leaf_n8((r), (a), (b))")
        if leaf_style == "noinit":
            out.append("#define LEAF_CALL_N14(r, a, b)   clmul_leaf_n14((r), (a), (b))")
            out.append("#define LEAF_CALL_N15(r, a, b)   clmul_leaf_n15((r), (a), (b))")
        out.append("#else")
        out.append("#define LEAF_CALL_N9(r, a, b)    clmul_leaf((r), (a), (b), 9u)")
        out.append("#define LEAF_CALL_N8(r, a, b)    clmul_leaf((r), (a), (b), 8u)")
        if leaf_style == "noinit":
            out.append("#define LEAF_CALL_N14(r, a, b)   clmul_leaf((r), (a), (b), 14u)")
            out.append("#define LEAF_CALL_N15(r, a, b)   clmul_leaf((r), (a), (b), 15u)")
        out.append("#endif")
        out.append("")

    emit_mode = cfg.get("emit_as", mode)
    for n in ordered:
        out.append(emit_function(n, emit_mode, threshold, leaf_style))

    out.append("#endif")
    out.append("")
    return "\n".join(out)


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Generate fixed-size Karatsuba kernel header for a specific ISA backend."
    )
    parser.add_argument(
        "--mode",
        choices=["zbc", "rvv", "rvv_noD", "rvv_D", "zvbc", "zvbc_rowleaf"],
        required=True,
        help="Backend mode: zbc (scalar clmul), rvv (RVV direct-write), rvv_noD (RVV vectorized recomposition without direct-write), zvbc (Zvbc + Comba fused bottom nodes), zvbc_rowleaf (pre-Comba Zvbc tree)",
    )
    parser.add_argument(
        "--threshold",
        type=int,
        default=16,
        help="Leaf threshold (power of 2, 8..128)",
    )
    parser.add_argument(
        "--output",
        type=str,
        default=None,
        help="Output file path (overrides mode default)",
    )
    parser.add_argument(
        "--leaf-style",
        choices=["noinit", "memset"],
        default="noinit",
        help="Leaf function style: noinit (assign-on-first-write; row-wise clmul_leaf_n8/9/14/15, "
             "or the Comba leaves of clmul_leaf_comba_gen.h under HQC_COMBA_LEAF=1) "
             "or memset (zeroing leaf, uses generic clmul_leaf for all sizes)",
    )
    parser.add_argument(
        "--rvv-hybrid-threshold",
        type=int,
        default=None,
        help="RVV hybrid threshold: functions with n <= this use scalar loops (default: 29)",
    )
    parser.add_argument(
        "--roots",
        type=str,
        default=None,
        help="Comma-separated recursion roots (default: 277,561,901). Used by "
             "experiments that need trees for other sizes, e.g. Toom-3 sub-products.",
    )
    args = parser.parse_args()

    validate_threshold(args.threshold)

    if args.roots is not None:
        global ROOT_NS
        ROOT_NS = [int(x) for x in args.roots.split(",") if x.strip()]

    # Allow overriding RVV_HYBRID_THRESHOLD from CLI
    if args.rvv_hybrid_threshold is not None:
        global RVV_HYBRID_THRESHOLD
        RVV_HYBRID_THRESHOLD = args.rvv_hybrid_threshold

    # rvv_D: every level takes the scalar (n <= threshold) path.
    if args.mode == "rvv_D":
        if args.rvv_hybrid_threshold is not None:
            sys.exit("Error: --rvv-hybrid-threshold is fixed for --mode rvv_D")
        RVV_HYBRID_THRESHOLD = max(ROOT_NS)

    if args.output is not None:
        out_path = Path(args.output)
        # Derive guard from filename when output is explicitly specified
        stem = out_path.stem.upper().replace("-", "_").replace(".", "_")
        guard_override = f"HQC_{stem}_H"
    else:
        out_path = _MODE_CONFIG[args.mode]["out"]
        guard_override = None
        # For memset leaf style in zbc mode, use a separate output file
        if args.leaf_style == "memset" and args.mode == "zbc":
            out_path = out_path.parent / "karatsuba_specialized_memset_gen.h"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(generate_header(args.mode, args.threshold, args.leaf_style, guard_override))
    print(f"Generated {out_path}")

    # The zbc noinit tree dispatches to the Comba leaves under HQC_COMBA_LEAF;
    # emit them next to it so one invocation keeps both headers in sync.
    if _comba_enabled(args.mode, args.leaf_style):
        leaf_path = out_path.parent / COMBA_LEAF_FILE
        leaf_path.write_text(generate_comba_leaves(collect_leaf_sizes(ROOT_NS, args.threshold),
                                                   args.threshold))
        print(f"Generated {leaf_path}")


if __name__ == "__main__":
    main()
