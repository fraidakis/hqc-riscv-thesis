#!/usr/bin/env python3
"""Turn a run_kat.sh / run_ct_trace.sh log into a Markdown table.

Used by the GitHub Actions workflows to fill $GITHUB_STEP_SUMMARY:

  step_summary.py kat VARIANT LOG   # PASS/FAIL [HQC-<L>]: ... lines (kat_check.py)
  step_summary.py ct  VARIANT LOG   # === ct_trace_hqc<L>_<v> headers + [ct-trace] lines

Prints the table on stdout. A level that has no result line (build failure,
simulator crash) is shown as "no result".
"""
import re
import sys

LEVELS = ("128", "192", "256")


def kat(lines):
    res = {}
    for line in lines:
        m = re.match(r"(PASS|FAIL) \[HQC-(\d+)\]: (.*)", line)
        if m and (m.group(2) not in res or m.group(1) == "FAIL"):
            res[m.group(2)] = (m.group(1), m.group(3).strip())
    rows = ["| Level | Result | Detail |", "|---|---|---|"]
    for lvl in LEVELS:
        st, detail = res.get(lvl, ("MISSING", "no result (build or simulator failure, see log)"))
        rows.append(f"| HQC-{lvl} | {icon(st)} | {detail} |")
    return rows


def ct(lines):
    res, level = {}, None
    for line in lines:
        m = re.match(r"=== ct_trace_hqc(\d+)_", line)
        if m:
            level = m.group(1)
            res.setdefault(level, {})
            continue
        m = re.match(r"\[ct-trace\] (PASS|FAIL) (\S+)\s+(\d+) trials", line)
        if m and level:
            res[level][m.group(2)] = (m.group(1), m.group(3))
        elif line.startswith("[ct-trace] ERROR") and level:
            res[level]["error"] = ("FAIL", line.split(":", 1)[-1].strip())
    ops = ("polymul", "keypair", "encaps", "decaps")
    rows = ["| Level | " + " | ".join(ops) + " |", "|---" * (len(ops) + 1) + "|"]
    for lvl in LEVELS:
        r = res.get(lvl, {})
        if "error" in r:
            rows.append(f"| HQC-{lvl} | {icon('FAIL')}: {r['error'][1]} |" + " |" * (len(ops) - 1))
            continue
        if not r:
            rows.append(f"| HQC-{lvl} | {icon('MISSING')} (build failure, see log) |"
                        + " |" * (len(ops) - 1))
            continue
        cells = [f"{icon(r[o][0])} ({r[o][1]} trials)" if o in r else icon("MISSING") for o in ops]
        rows.append(f"| HQC-{lvl} | " + " | ".join(cells) + " |")
    return rows


def icon(status):
    return {"PASS": "✅ pass", "FAIL": "❌ fail"}.get(status, "⚠️ no result")


def main():
    if len(sys.argv) != 4 or sys.argv[1] not in ("kat", "ct"):
        sys.exit(__doc__)
    mode, variant, path = sys.argv[1:]
    try:
        with open(path, errors="replace") as f:
            lines = [l.rstrip("\n") for l in f]
    except FileNotFoundError:
        lines = []
    title = {"kat": "KAT", "ct": "Constant-time trace"}[mode]
    print(f"### {title}: `{variant}`\n")
    print("\n".join(kat(lines) if mode == "kat" else ct(lines)))
    print()


if __name__ == "__main__":
    main()
