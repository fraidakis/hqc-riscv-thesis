#!/usr/bin/env python3
"""
tests/kat/kat_check.py

Compare the output of the KAT runner (captured from the Spike console, QEMU with
--qemu, or the native board build) against the reference .rsp file.

Usage:
    kat_check.py --actual <log file or "-" for stdin> \
                 --rsp    <path to PQCkemKAT_*.rsp>   \
                 [--level <128|192|256>]

Exit codes:
    0 — all vectors matched
    1 — mismatch or wrong number of vectors
    2 — usage error

The "actual" file should contain lines of the form:
    pk: <hex string>
    sk: <hex string>
    ct: <hex string>
    ss: <64-char hex string>
exactly 100 of each, interspersed with other diagnostic output which is
silently ignored. All four fields are compared.
"""

import argparse
import sys
import re


FIELDS = ("pk", "sk", "ct", "ss")


def parse_actual(path: str):
    """Return {field: [bytes, ...]} from the "<field>: <hex>" lines in the log."""
    out = {f: [] for f in FIELDS}
    src = sys.stdin if path == "-" else open(path)
    with src as f:
        for line in f:
            m = re.match(r"^(pk|sk|ct|ss):\s*((?:[0-9a-fA-F]{2})+)\s*$", line)
            if m:
                out[m.group(1)].append(bytes.fromhex(m.group(2)))
    return out


def parse_rsp(path: str):
    """Return {field: [bytes, ...]} with the expected values from the .rsp file."""
    out = {f: [] for f in FIELDS}
    with open(path) as f:
        for line in f:
            m = re.match(r"^(pk|sk|ct|ss)\s*=\s*((?:[0-9a-fA-F]{2})+)\s*$", line)
            if m:
                out[m.group(1)].append(bytes.fromhex(m.group(2)))
    return out


def short(b: bytes) -> str:
    return b.hex() if len(b) <= 32 else f"{b[:32].hex()}... ({len(b)} bytes)"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--actual", required=True, help='Log file or "-" for stdin')
    ap.add_argument("--rsp",    required=True, help="Reference .rsp file")
    ap.add_argument("--level",  default=None,  help="Security level (informational only)")
    args = ap.parse_args()

    actual = parse_actual(args.actual)
    expected = parse_rsp(args.rsp)

    label = f"HQC-{args.level}" if args.level else "HQC"

    count = len(expected["ss"])
    if count == 0:
        print(f"FAIL [{label}]: no vectors in {args.rsp}", file=sys.stderr)
        sys.exit(1)
    for f in FIELDS:
        if len(actual[f]) != count or len(expected[f]) != count:
            print(f"FAIL [{label}]: got {len(actual[f])} {f} lines, expected {count}",
                  file=sys.stderr)
            sys.exit(1)

    failures = 0
    for i in range(count):
        bad = [f for f in FIELDS if actual[f][i] != expected[f][i]]
        if bad:
            print(f"FAIL [{label}] vector {i:3d} ({', '.join(bad)}):")
            for f in bad:
                print(f"  {f} expected: {short(expected[f][i])}")
                print(f"  {f} actual:   {short(actual[f][i])}")
            failures += 1

    what = f" ({', '.join(FIELDS)})"
    if failures:
        print(f"FAIL [{label}]: {failures}/{count} vectors mismatched{what}")
        sys.exit(1)
    else:
        print(f"PASS [{label}]: {count}/{count} vectors matched{what}")
        sys.exit(0)


if __name__ == "__main__":
    main()
