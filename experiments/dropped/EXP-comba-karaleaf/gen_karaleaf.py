#!/usr/bin/env python3
"""EXP-comba-karaleaf: Karatsuba inside the product-scanning (Comba) leaf.

Writes karaleaf_gen.h next to this script: leaves r[0..2n) = a[0..n) * b[0..n)
over GF(2)[x], 64-bit words, for n = 8..16, in the column order of the shipped
Comba leaf (scripts/gen/gen_karatsuba_specialized.py: emit_comba_leaf).

KWP (Weimerskirch-Paar, one Karatsuba step per word pair):
    for i < j:  a_i b_j + a_j b_i = (a_i + a_j)(b_i + b_j) + D_i + D_j,  D_i = a_i b_i
  Product column c (i + j = c) is then
    P_c = sum_{i<j, i+j=c} M_ij  +  sum_{i in R_c} D_i,
    R_c = [max(0, c-n+1), min(n-1, c)]
  (every index of R_c is in exactly one pair of the column, or is c/2), so the D
  part is a contiguous range: S_c = prefix_c for c < n, and
  S_c = S_{n-1} + S_{c-n} for c >= n. Products: n(n+1)/2 instead of n^2
  (each = one clmul + one clmulh), plus 2 XORs per pair for the operand sums.
  r[c] = lo(P_c) + hi(P_{c-1}): the column's hi half is carried in a register.

Control flow and addresses depend only on n (constant time).
Usage: python3 gen_karaleaf.py [--pin-max N]   (columns pin a/b when 2n <= 2*N)
"""
from __future__ import annotations

import argparse
from pathlib import Path

SIZES = range(8, 17)


def emit_kwp(n: int, pin_max: int) -> str:
    L: list[str] = []
    npairs = n * (n - 1) // 2
    L.append(f"/* KWP n={n}: {n} diagonal + {npairs} pair products "
             f"({n + npairs} clmul + {n + npairs} clmulh, Comba: {n * n} + {n * n}). */")
    L.append("static KL_ATTR")
    L.append(f"void clmul_leaf_kwp_n{n}(uint64_t * __restrict__ r,")
    L.append("                        const uint64_t * __restrict__ a,")
    L.append("                        const uint64_t * __restrict__ b)")
    L.append("{")
    L.append("    uint64_t " + ", ".join(f"a{i} = a[{i}]" for i in range(n)) + ";")
    L.append("    uint64_t " + ", ".join(f"b{i} = b[{i}]" for i in range(n)) + ";")
    # prefix copies S_0..S_{n-2} (lo/hi), running S, carried hi half
    L.append("    uint64_t " + ", ".join(f"sl{i}, sh{i}" for i in range(n - 1)) + ";")
    L.append("    uint64_t SL, SH, carry;")
    pins = [f"a{i}" for i in range(n)] + [f"b{i}" for i in range(n)] if n <= pin_max else []
    barrier = "\n".join(
        "    KL_COLUMN_BARRIER(" + ", ".join(f'"+r"({p})' for p in pins[c:c + 15]) + ");"
        for c in range(0, len(pins), 15))
    for c in range(2 * n - 1):
        L.append(f"    {{   /* column {c} */")
        if c < n:
            dl, dh = f"KL_CLMUL(a{c}, b{c})", f"KL_CLMULH(a{c}, b{c})"
            if c == 0:
                L.append(f"        SL = {dl}; SH = {dh};")
            else:
                L.append(f"        SL ^= {dl}; SH ^= {dh};")
            if c <= n - 2:
                L.append(f"        sl{c} = SL; sh{c} = SH;")
            L.append("        uint64_t lo = SL, hi = SH;")
        else:
            L.append(f"        uint64_t lo = SL ^ sl{c - n}, hi = SH ^ sh{c - n};")
        i0 = max(0, c - n + 1)
        for i in range(i0, n):
            j = c - i
            if j <= i:
                break
            L.append(f"        {{ uint64_t x = a{i} ^ a{j}, y = b{i} ^ b{j};"
                     f" lo ^= KL_CLMUL(x, y); hi ^= KL_CLMULH(x, y); }}")
        L.append(f"        r[{c}] = " + ("lo;" if c == 0 else "lo ^ carry;"))
        L.append("        carry = hi;")
        L.append("    }")
        if barrier:
            L.append(barrier)
    L.append(f"    r[{2 * n - 1}] = carry;")
    L.append("}")
    L.append("")
    return "\n".join(L)


def emit_kwpr(n: int, pin_max: int) -> str:
    """KWP with a suffix sum for the high columns: S_c = S_{c-1} + D_{c-n} for c >= n,
    recomputing D_{c-n} (2 extra clmul per high column) instead of keeping 2(n-1)
    prefix copies live. Live words: a, b, S (2), carry, lo, hi, x, y = 2n + 7."""
    L: list[str] = []
    npairs = n * (n - 1) // 2
    nprod = n + (n - 1) + npairs
    L.append(f"/* KWPr n={n}: {nprod} products ({nprod} clmul + {nprod} clmulh, Comba: {n * n} + {n * n}). */")
    L.append("static KL_ATTR")
    L.append(f"void clmul_leaf_kwpr_n{n}(uint64_t * __restrict__ r,")
    L.append("                         const uint64_t * __restrict__ a,")
    L.append("                         const uint64_t * __restrict__ b)")
    L.append("{")
    L.append("    uint64_t " + ", ".join(f"a{i} = a[{i}]" for i in range(n)) + ";")
    L.append("    uint64_t " + ", ".join(f"b{i} = b[{i}]" for i in range(n)) + ";")
    L.append("    uint64_t SL, SH, carry;")
    pins = [f"a{i}" for i in range(n)] + [f"b{i}" for i in range(n)] if n <= pin_max else []
    barrier = "\n".join(
        "    KL_COLUMN_BARRIER(" + ", ".join(f'"+r"({p})' for p in pins[c:c + 15]) + ");"
        for c in range(0, len(pins), 15))
    for c in range(2 * n - 1):
        L.append(f"    {{   /* column {c} */")
        d = c if c < n else c - n
        dl, dh = f"KL_CLMUL(a{d}, b{d})", f"KL_CLMULH(a{d}, b{d})"
        if c == 0:
            L.append(f"        SL = {dl}; SH = {dh};")
        else:
            L.append(f"        SL ^= {dl}; SH ^= {dh};")
        L.append("        uint64_t lo = SL, hi = SH;")
        i0 = max(0, c - n + 1)
        for i in range(i0, n):
            j = c - i
            if j <= i:
                break
            L.append(f"        {{ uint64_t x = a{i} ^ a{j}, y = b{i} ^ b{j};"
                     f" lo ^= KL_CLMUL(x, y); hi ^= KL_CLMULH(x, y); }}")
        L.append(f"        r[{c}] = " + ("lo;" if c == 0 else "lo ^ carry;"))
        L.append("        carry = hi;")
        L.append("    }")
        if barrier:
            L.append(barrier)
    L.append(f"    r[{2 * n - 1}] = carry;")
    L.append("}")
    L.append("")
    return "\n".join(L)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--pin-max", type=int, default=11,
                    help="pin all a/b words in registers across columns when n <= this")
    ap.add_argument("--out", default=str(Path(__file__).with_name("karaleaf_gen.h")))
    args = ap.parse_args()
    out = [
        "#ifndef EXP_KARALEAF_GEN_H",
        "#define EXP_KARALEAF_GEN_H",
        "/* Auto-generated by experiments/EXP-comba-karaleaf/gen_karaleaf.py"
        f" --pin-max {args.pin_max}. Do not edit. */",
        "#include <stdint.h>",
        "#ifndef KL_CLMUL",
        "#include <riscv_bitmanip.h>",
        "#define KL_CLMUL(x, y)  __riscv_clmul_64((x), (y))",
        "#define KL_CLMULH(x, y) __riscv_clmulh_64((x), (y))",
        "#endif",
        "#ifndef KL_COLUMN_BARRIER",
        "#define KL_COLUMN_BARRIER(...) __asm__ volatile(\"\" : __VA_ARGS__)",
        "#endif",
        "#ifndef KL_ATTR",
        "#define KL_ATTR __attribute__((noinline))",
        "#endif",
        "",
    ]
    for n in SIZES:
        out.append(emit_kwp(n, args.pin_max))
        out.append(emit_kwpr(n, args.pin_max))
    out.append("#endif")
    Path(args.out).write_text("\n".join(out) + "\n")
    print(f"Generated {args.out}")


if __name__ == "__main__":
    main()
