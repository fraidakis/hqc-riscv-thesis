#!/usr/bin/env python3
"""Static Zvkt audit of RISC-V object files / ELFs.

Disassembles the given objects and classifies every vector instruction:

  ok       in the Zvkt data-independent-execution-latency (DIEL) list
           (RISC-V Vector Crypto spec v1.0, riscv-crypto-vector-zvkt.adoc),
           or vset*/vid (no data operand)
  mem      unit-stride / strided / whole-register loads and stores
           (fine when the address is public; not checkable statically)
  REVIEW   indexed (gather/scatter) memory accesses: the index is an address,
           so it must be public. Always reported.
  FAIL     not covered by Zvkt (reductions, min/max, vfirst, vcpop.m,
           vcompress, vmv.x.s, div/rem, saturating/averaging, float, ...)

This is a necessary, not sufficient, check: it cannot tell secret from public
operands (so FAIL on public data is a false positive to justify), and it does
not look at scalar code. Exit status 1 if any FAIL or REVIEW is found.

Usage: check_zvkt.py [--objdump PATH] [--quiet] FILE.o|FILE.elf [...]

Uses llvm-objdump if found, else riscv64-unknown-elf-objdump (GNU, as in CI).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
from collections import Counter, defaultdict

# Base mnemonics (without .vv/.vx/.vi/.vvm/.wv/... suffix) covered by Zvkt.
ZVKT = {
    # Zvbb / Zvbc
    "vandn", "vclz", "vctz", "vbrev", "vbrev8", "vrev8", "vrol", "vror", "vwsll",
    "vclmul", "vclmulh",
    # add/sub (+ carry)
    "vadd", "vsub", "vrsub", "vwadd", "vwaddu", "vwsub", "vwsubu",
    "vadc", "vmadc", "vsbc", "vmsbc",
    # compare
    "vmseq", "vmsne", "vmslt", "vmsltu", "vmsle", "vmsleu", "vmsgt", "vmsgtu",
    # copy / merge
    "vmerge", "vmv1r", "vmv2r", "vmv4r", "vmv8r",
    # extend
    "vsext", "vzext",
    # logical (vector and mask)
    "vand", "vor", "vxor", "vmand", "vmandn", "vmnand", "vmor", "vmnor",
    "vmorn", "vmxor", "vmxnor",
    # multiply / multiply-add
    "vmul", "vmulh", "vmulhu", "vmulhsu", "vwmul", "vwmulu", "vwmulsu",
    "vmacc", "vmadd", "vnmsac", "vnmsub", "vwmacc", "vwmaccu", "vwmaccsu", "vwmaccus",
    # permute / shift / slide
    "vrgather", "vrgatherei16",
    "vsll", "vsrl", "vsra", "vnsrl", "vnsra",
    "vslideup", "vslidedown", "vslide1up", "vslide1down",
    # objdump pseudo-instructions that expand to the above
    "vnot", "vneg", "vncvt", "vwcvt", "vwcvtu", "vmmv", "vmnot", "vmclr", "vmset",
}
# Full mnemonics that are ok although their base name is not in ZVKT.
ZVKT_FULL = {"vmv.v.v", "vmv.v.x", "vmv.v.i", "vmv.s.x", "vcpop.v"}
CONTROL = {"vsetvli", "vsetivli", "vsetvl", "vid.v"}

MEM_RE = re.compile(r"^v(l|s)(e\d+|se\d+|\dr|\dre\d+|m)\.v$|^vl(e\d+)ff\.v$")
IDX_RE = re.compile(r"^v(l|s)(u|o)xei\d+\.v$")
INSN_RE = re.compile(r"^\s*[0-9a-f]+:\s+(?:[0-9a-f]{2,8}\s+)+\s*(v[a-z0-9.]+)\b")
FUNC_RE = re.compile(r"^[0-9a-f]+ <([^>]+)>:")


def classify(m):
    if m in CONTROL:
        return "ok"
    if IDX_RE.match(m):
        return "REVIEW"
    if MEM_RE.match(m):
        return "mem"
    if m in ZVKT_FULL:
        return "ok"
    base = m.split(".")[0]
    if base in ZVKT:
        return "ok"
    return "FAIL"


def find_objdump(arg):
    riscv_bin = os.path.join(os.environ.get("RISCV", ""), "bin")
    for cand in [arg, "llvm-objdump",
                 os.path.join(riscv_bin, "llvm-objdump"),
                 "riscv64-unknown-elf-objdump",
                 os.path.join(riscv_bin, "riscv64-unknown-elf-objdump")]:
        if cand and shutil.which(cand):
            return cand
    sys.exit("check_zvkt: no llvm-objdump or riscv64-unknown-elf-objdump found "
             "(source toolchain/toolchain.env)")


def objdump_cmd(od, f):
    cmd = [od, "-d", "--no-show-raw-insn"]
    # llvm-objdump needs the extensions spelled out; GNU objdump takes them
    # from the ELF's .riscv.attributes and rejects --mattr.
    if "llvm" in os.path.basename(od):
        cmd.append("--mattr=+v,+zvbc,+zvbb,+zbc,+zbb,+zba,+zbs")
    return cmd + [f]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--objdump")
    ap.add_argument("--quiet", action="store_true")
    ap.add_argument("files", nargs="+")
    a = ap.parse_args()
    od = find_objdump(a.objdump)
    bad = 0
    for f in a.files:
        out = subprocess.run(objdump_cmd(od, f),
                             capture_output=True, text=True, check=True).stdout
        per_cls = Counter()
        issues = defaultdict(Counter)
        func = "?"
        for line in out.splitlines():
            fm = FUNC_RE.match(line)
            if fm:
                if not fm.group(1).startswith(".L"):
                    func = fm.group(1)
                continue
            parts = line.split("\t")
            if len(parts) < 2 or ":" not in parts[0]:
                continue
            mnem = parts[1].strip().split()[0] if parts[1].strip() else ""
            if not mnem.startswith("v"):
                continue
            c = classify(mnem)
            per_cls[c] += 1
            if c in ("FAIL", "REVIEW"):
                issues[func][f"{c}:{mnem}"] += 1
        name = os.path.relpath(f)
        status = "FAIL" if issues else "ok"
        print(f"[{status}] {name}  (ok={per_cls['ok']} mem={per_cls['mem']} "
              f"review={per_cls['REVIEW']} fail={per_cls['FAIL']})")
        for fn, cnt in issues.items():
            print(f"    {fn}: " + ", ".join(f"{k} x{v}" for k, v in sorted(cnt.items())))
        bad += bool(issues)
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
