#!/usr/bin/env python3
"""EXP-karatsuba-kway: Tier 1 (scalar_zb) trees with k-way Karatsuba nodes.

    python3 experiments/dropped/EXP-karatsuba-kway/gen_kway.py          # writes kway_plans_gen.h
    python3 experiments/dropped/EXP-karatsuba-kway/gen_kway.py --stats  # leaf work per plan, no write

A plan maps node sizes (64-bit words) to a split arity k. Sizes not in the plan
split 2-way while n > T (the shipped rule, T = 16), and are leaves otherwise.

k = 2   the shipped node, emitted with the shipped generator's helpers
        (direct-write z0/z2 + scalar_combine_refined): the all-2-way plan K2
        reproduces src/mult/karatsuba_zbc/karatsuba_specialized_gen.h.
k >= 3  generalized Karatsuba (Weimerskirch-Paar), as used by Jang et al.'s
        gf2x_opt_SIMD ("3-Karatsuba", "5-Karatsuba"): split into parts a_0..a_{k-1}
        of m = ceil(n/k) words (the last one shorter), then
          D_i  = a_i b_i                    (k products)
          D_ij = (a_i + a_j)(b_i + b_j)     (k(k-1)/2 products, i < j)
          C    = sum_i x^{2im} D_i + sum_{i<j} x^{(i+j)m} (D_ij + D_i + D_j).
        The D_i go straight to r (they tile r[0..2n) exactly, as z0/z2 do in the
        2-way node); the cross terms are accumulated in scratch (acc) with
        assign-on-first-write, then r[m..2n) ^= acc in one pass. The acc words
        past r[2n) are zero (the product has 2n words) and are not added.

Leaves are product-scanning (Comba) leaves from the shipped generator; sizes
8/9/14/15 come from the shipped clmul_leaf_comba_gen.h, other sizes are emitted
here. One header holds every plan, selected by KW_PLAN (cfg.sh).
"""
from __future__ import annotations

import argparse
import importlib.util
from math import comb
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
_spec = importlib.util.spec_from_file_location("gks", REPO / "scripts/gen/gen_karatsuba_specialized.py")
assert _spec is not None and _spec.loader is not None
G = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(G)

ROOTS = [277, 561, 901]
SHIPPED_LEAVES = {8, 9, 14, 15}   # in src/mult/karatsuba_zbc/clmul_leaf_comba_gen.h
OUT = HERE / "kway_plans_gen.h"

# (name, T, {node size: k}). Numbered by position: KW_PLAN=<index>.
PLANS = [
    ("K2",    16, {}),                                   # control = shipped tree
    ("K3L",   16, {17: 3, 18: 3, 28: 3, 29: 3}),         # 3-way at the last internal level
    ("K3M",   16, {56: 3, 57: 3}),                       # L256: 3-way one level higher (19-word products)
    ("K5",    16, {35: 5}),                              # L128/192: 35 = 5 x 7, one level instead of two
    ("K3LM",  16, {17: 3, 18: 3, 19: 3, 56: 3, 57: 3}),  # K3M with 3-way below it too
]


def parts(n: int, k: int) -> tuple[int, list[int]]:
    m = -(-n // k)
    last = n - (k - 1) * m
    if last < 1:
        raise SystemExit(f"cannot split {n} {k}-way (m={m})")
    return m, [m] * (k - 1) + [last]


class Plan:
    def __init__(self, name: str, T: int, ways: dict[int, int]):
        self.name, self.T, self.ways = name, T, ways

    def kind(self, n: int) -> int:
        """0 = leaf, else the split arity."""
        if n in self.ways:
            return self.ways[n]
        return 2 if n > self.T else 0

    def children(self, n: int) -> list[int]:
        k = self.kind(n)
        if k == 0:
            return []
        if k == 2:
            n0, n1 = G.split_sizes(n)
            return [n0, n1, n0]
        m, ps = parts(n, k)
        return ps + [m] * comb(k, 2)

    def collect(self) -> tuple[list[int], list[int]]:
        nodes: set[int] = set()
        leaves: set[int] = set()

        def walk(n: int) -> None:
            if self.kind(n) == 0:
                leaves.add(n)
                return
            if n in nodes:
                return
            nodes.add(n)
            for c in self.children(n):
                walk(c)

        for r in ROOTS:
            walk(r)
        return sorted(nodes), sorted(leaves)

    def own_tmp(self, n: int) -> int:
        k = self.kind(n)
        if k == 2:
            return 4 * G.split_sizes(n)[0]
        m, _ = parts(n, k)
        return (2 * k - 2) * m + m + m + 2 * m

    def tmp_need(self, n: int) -> int:
        if self.kind(n) == 0:
            return 0
        return self.own_tmp(n) + max(self.tmp_need(c) for c in set(self.children(n)))

    def leaf_stats(self, n: int) -> tuple[int, int]:
        """(clmul pairs in leaves, leaf calls) for one product of size n."""
        if self.kind(n) == 0:
            return n * n, 1
        p = c = 0
        for ch in self.children(n):
            a, b = self.leaf_stats(ch)
            p, c = p + a, c + b
        return p, c


def call(plan: Plan, dst: str, xa: str, xb: str, n: int) -> str:
    if plan.kind(n) == 0:
        return f"clmul_leaf_comba_n{n}({dst}, {xa}, {xb});"
    return f"kmul_{n}({dst}, {xa}, {xb}, child_buf);"


def emit_node2(plan: Plan, n: int) -> str:
    """Same text as gen_karatsuba_specialized.emit_function(n, 'zbc', T, 'noinit'),
    with leaf calls named directly instead of through LEAF_CALL_N*."""
    n0, n1 = G.split_sizes(n)
    L = [f"static void kmul_{n}(uint64_t * __restrict__ r,",
         "                    const uint64_t * __restrict__ a,",
         "                    const uint64_t * __restrict__ b,",
         "                    uint64_t * __restrict__ tmp)",
         "{",
         "    uint64_t *zmid      = tmp;",
         f"    uint64_t *ta        = zmid + {2 * n0}u;",
         f"    uint64_t *tb        = ta + {n0}u;",
         f"    uint64_t *child_buf = tb + {n0}u;",
         "",
         f"    /* Direct-write: z0 → r[0..{2 * n0 - 1}], z2 → r[{2 * n0}..{2 * n0 + 2 * n1 - 1}] */",
         f"    {call(plan, 'r', 'a', 'b', n0)}",
         f"    {call(plan, f'r + {2 * n0}u', f'a + {n0}u', f'b + {n0}u', n1)}",
         ""]
    G._scalar_helper_xor_prep(L, n0, n1)
    L.append("")
    L.append(f"    {call(plan, 'zmid', 'ta', 'tb', n0)}")
    L.append("")
    G._scalar_helper_recomposition_directwrite(L, n0, n1)
    L += ["}", ""]
    return "\n".join(L)


def emit_nodek(plan: Plan, n: int, k: int) -> str:
    m, ps = parts(n, k)
    acc_words = (2 * k - 2) * m
    L = [f"/* n={n}: {k}-way Karatsuba, parts {ps}: {k} + {comb(k, 2)} products. */",
         f"static void kmul_{n}(uint64_t * __restrict__ r,",
         "                    const uint64_t * __restrict__ a,",
         "                    const uint64_t * __restrict__ b,",
         "                    uint64_t * __restrict__ tmp)",
         "{",
         f"    uint64_t *acc       = tmp;   /* {acc_words} words: r[{m}..{m + acc_words}) cross terms */",
         f"    uint64_t *ta        = acc + {acc_words}u;",
         f"    uint64_t *tb        = ta + {m}u;",
         f"    uint64_t *dp        = tb + {m}u;",
         f"    uint64_t *child_buf = dp + {2 * m}u;",
         "",
         "    /* D_i = a_i b_i, written directly to r[2im ..] */"]
    for i, p in enumerate(ps):
        L.append(f"    {call(plan, f'r + {2 * i * m}u', f'a + {i * m}u', f'b + {i * m}u', p)}")
    L.append("")
    L.append("    /* acc[(i+j-1)m ..] ^= D_ij ^ D_i ^ D_j, i < j, in order of i + j */")
    written = 0
    pairs = sorted(((i, j) for i in range(k) for j in range(i + 1, k)), key=lambda t: (t[0] + t[1], t[0]))
    for i, j in pairs:
        s, pj = i + j, ps[j]
        lo = (s - 1) * m
        assign_from = max(0, min(2 * m, written - lo))  # acc words before this are already written
        L.append(f"    kw_pair_sum(ta, a + {i * m}u, a + {j * m}u, {pj}u, {m}u);")
        L.append(f"    kw_pair_sum(tb, b + {i * m}u, b + {j * m}u, {pj}u, {m}u);")
        L.append(f"    {call(plan, 'dp', 'ta', 'tb', m)}")
        L.append(f"    kw_pair_acc(acc + {lo}u, dp, r + {2 * i * m}u, r + {2 * j * m}u, "
                 f"{2 * pj}u, {2 * m}u, {assign_from}u);")
        written = max(written, lo + 2 * m)
    assert written == acc_words
    used = min(acc_words, 2 * n - m)
    L.append("")
    L.append(f"    kw_xor_into(r + {m}u, acc, {used}u);")
    L += ["}", ""]
    return "\n".join(L)


HELPERS = r"""/* ta[0..m) = x ^ y over the first ny words, x alone above (y is the shorter part). */
static __attribute__((always_inline)) inline
void kw_pair_sum(uint64_t * __restrict__ t, const uint64_t * __restrict__ x,
                 const uint64_t * __restrict__ y, size_t ny, size_t m)
{
    for (size_t i = 0; i < ny; i++)
        t[i] = x[i] ^ y[i];
    for (size_t i = ny; i < m; i++)
        t[i] = x[i];
}

/* acc[t] (op)= dp[t] ^ di[t] ^ dj[t] for t < n2 (dj only below nj2); op is ^= below
 * assign_from and = from there on (first write). */
static __attribute__((always_inline)) inline
void kw_pair_acc(uint64_t * __restrict__ acc, const uint64_t * __restrict__ dp,
                 const uint64_t * __restrict__ di, const uint64_t * __restrict__ dj,
                 size_t nj2, size_t n2, size_t assign_from)
{
    for (size_t t = 0; t < n2; t++) {
        uint64_t v = dp[t] ^ di[t] ^ (t < nj2 ? dj[t] : 0u);
        if (t < assign_from)
            acc[t] ^= v;
        else
            acc[t] = v;
    }
}

/* r[i] ^= x[i] (r and x do not overlap). */
static __attribute__((always_inline)) inline
void kw_xor_into(uint64_t * __restrict__ r, const uint64_t * __restrict__ x, size_t n)
{
    for (size_t i = 0; i < n; i++)
        r[i] ^= x[i];
}
"""


def generate() -> str:
    out = ["/* Generated by experiments/dropped/EXP-karatsuba-kway/gen_kway.py. Do not edit. */",
           "#ifndef HQC_KWAY_PLANS_GEN_H",
           "#define HQC_KWAY_PLANS_GEN_H",
           "",
           "#include <stddef.h>",
           "#include <stdint.h>",
           "",
           HELPERS]
    for idx, (name, T, ways) in enumerate(PLANS):
        plan = Plan(name, T, ways)
        nodes, leaves = plan.collect()
        for r in ROOTS:
            need = plan.tmp_need(r)
            if need > 4 * r:
                raise SystemExit(f"{name}: kmul_{r} needs {need} tmp words > 4*{r}")
        out.append(f"{'#if' if idx == 0 else '#elif'} KW_PLAN == {idx}  /* {name}: T={T}, k-way at {ways or 'none'} */")
        out.append(f"/* leaves {leaves}; nodes {nodes} */")
        for c in leaves:
            if c not in SHIPPED_LEAVES:
                out.append(G.emit_comba_leaf(c))
        for n in nodes:
            k = plan.kind(n)
            out.append(emit_node2(plan, n) if k == 2 else emit_nodek(plan, n, k))
    out += ["#else", '#error "KW_PLAN out of range (gen_kway.py PLANS)"', "#endif", "", "#endif", ""]
    return "\n".join(out)


def stats() -> None:
    base = Plan(*PLANS[0])
    print(f"{'plan':6} {'idx':>3}  " + "  ".join(f"L{r:<4} pairs   calls" for r in ROOTS))
    for idx, p in enumerate(PLANS):
        plan = Plan(*p)
        cols = []
        for r in ROOTS:
            pr, c = plan.leaf_stats(r)
            pb, _ = base.leaf_stats(r)
            cols.append(f"{pr:7d} ({100 * (pr / pb - 1):+5.1f}%) {c:4d}")
        print(f"{plan.name:6} {idx:3d}  " + "  ".join(cols))


def main() -> None:
    ap = argparse.ArgumentParser(description=(__doc__ or "").split("\n")[0])
    ap.add_argument("--stats", action="store_true", help="print leaf clmul pairs/calls per plan, write nothing")
    args = ap.parse_args()
    if args.stats:
        stats()
        return
    OUT.write_text(generate())
    print(f"wrote {OUT.relative_to(REPO)} ({len(PLANS)} plans)")


if __name__ == "__main__":
    main()
