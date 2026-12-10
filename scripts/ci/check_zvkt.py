#!/usr/bin/env python3
"""Static Zvkt / Zkt audit of RISC-V object files / ELFs.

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

With --scalar, every scalar instruction is also checked against the scalar Zkt
list (RISC-V Scalar Crypto spec v1.0.1, riscv-crypto-scalar-zkt.adoc: RV32I/
RV64I arithmetic and logic, M multiplies, and Zbkb/Zbkc/Zbkx from bitmanip):

  ok       on the Zkt list (assembler pseudo-instructions are resolved to the
           instruction they encode, e.g. zext.h = packw on RV64)
  ctrl     branches and jumps   } excluded from Zkt; secret-independent control
  mem      loads/stores/AMOs    } flow and addresses are what the Spike trace
                                } check (scripts/test/run_ct_trace.sh) covers
  sys      CSR access, fences, ecall/ebreak/wfi (no secret operands)
  FAIL     not on the Zkt list: Zba (sh*add, add.uw, zext.w), the Zbb ops
           outside Zbkb (cpop, clz, ctz, min/max, sext.b/h, orc.b), Zbs
           (bset/bclr/binv/bext), clmulr, Zicond, div/rem, floating point, ...

This is a necessary, not sufficient, check: it cannot tell secret from public
operands, so a FAIL on public data (an address, a loop counter) is a false
positive to justify. Justified (function, mnemonic) pairs go in the allowlist
(default tests/ct/zkt_allowlist.txt, applies to vector and scalar findings).
Exit status 1 if any FAIL or REVIEW is left after the allowlist.

Usage: check_zvkt.py [--objdump PATH] [--scalar] [--allowlist FILE |
                     --no-allowlist] [--report-unused] [--quiet]
                     FILE.o|FILE.elf [...]

Uses llvm-objdump if found, else riscv64-unknown-elf-objdump (GNU, as in CI).
"""
import argparse
import fnmatch
import os
import re
import shutil
import subprocess
import sys
from collections import Counter, defaultdict

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DEFAULT_ALLOWLIST = os.path.join(REPO, "tests", "ct", "zkt_allowlist.txt")

# ---------------------------------------------------------------- vector (Zvkt)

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


def classify_vector(m):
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

# ---------------------------------------------------------------- scalar (Zkt)

# Full mnemonics on the Zkt list. The compressed forms on the list (c.addi,
# c.xor, c.mv, ...) disassemble to these or are matched after stripping "c.".
ZKT = {
    # RVI
    "lui", "auipc", "addi", "slti", "sltiu", "xori", "ori", "andi",
    "slli", "srli", "srai", "add", "sub", "sll", "slt", "sltu", "xor",
    "srl", "sra", "or", "and",
    "addiw", "slliw", "srliw", "sraiw", "addw", "subw", "sllw", "srlw", "sraw",
    # RVM: multiplies only (division is excluded)
    "mul", "mulh", "mulhsu", "mulhu", "mulw",
    # Zbkb / Zbkc / Zbkx
    "clmul", "clmulh", "xperm4", "xperm8",
    "ror", "rol", "rori", "rorw", "rolw", "roriw",
    "andn", "orn", "xnor", "pack", "packh", "packw", "brev8", "rev8", "zip", "unzip",
}
# Pseudo-instructions objdump prints for encodings of ZKT instructions.
ZKT_PSEUDO = {
    "nop",      # addi x0, x0, 0
    "mv",       # addi
    "li",       # addi / lui (+ addiw ...), printed per instruction
    "not",      # xori -1
    "neg",      # sub x0
    "negw",     # subw x0
    "sext.w",   # addiw 0
    "zext.b",   # andi 255
    "seqz",     # sltiu 1
    "snez",     # sltu x0
    "sltz",     # slt x0
    "sgtz",     # slt x0
    "zext.h",   # Zbb zext.h is encoded as packw rd, rs, x0 (RV64) / pack (RV32)
}
SCALAR_CTRL = {
    "beq", "bne", "blt", "bge", "bltu", "bgeu",
    "beqz", "bnez", "blez", "bgez", "bltz", "bgtz", "bgt", "ble", "bgtu", "bleu",
    "j", "jal", "jalr", "jr", "ret", "call", "tail",
}
SCALAR_MEM_RE = re.compile(
    r"^(l[bhwd]u?|s[bhwd]|f[ls][hwdq]|lr\.[wd]|sc\.[wd]|amo[a-z]+\.[wd])(\.[a-z]+)*$")
SCALAR_SYS = {
    "ecall", "ebreak", "fence", "fence.i", "fence.tso", "pause", "wfi",
    "mret", "sret", "sfence.vma", "unimp",
    "rdcycle", "rdtime", "rdinstret", "rdcycleh", "rdtimeh", "rdinstreth",
}


def classify_scalar(m):
    if m.startswith("c."):
        m = m[2:]
    if m in ZKT or m in ZKT_PSEUDO:
        return "ok"
    if m in SCALAR_CTRL:
        return "ctrl"
    if SCALAR_MEM_RE.match(m):
        return "mem"
    if m in SCALAR_SYS or m.startswith("csr"):
        return "sys"
    return "FAIL"

# ---------------------------------------------------------------- allowlist


def load_allowlist(path):
    """Lines '<function-glob> <mnemonic-glob>  # reason'. Every entry needs a reason."""
    entries = []
    with open(path) as fh:
        for n, raw in enumerate(fh, 1):
            line, _, reason = raw.partition("#")
            fields = line.split()
            if not fields:
                continue
            if len(fields) != 2 or not reason.strip():
                sys.exit(f"check_zvkt: {path}:{n}: expected "
                         "'<function-glob> <mnemonic-glob>  # reason'")
            entries.append((fields[0], fields[1], f"{os.path.relpath(path)}:{n}"))
    return entries


def allowed(entries, func, mnem, used):
    for fpat, mpat, where in entries:
        if fnmatch.fnmatchcase(func, fpat) and fnmatch.fnmatchcase(mnem, mpat):
            used.add(where)
            return True
    return False

# ---------------------------------------------------------------- driver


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


FUNC_RE = re.compile(r"^[0-9a-f]+ <([^>]+)>:")
ADDR_RE = re.compile(r"^\s*[0-9a-f]+:\s*$")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--objdump")
    ap.add_argument("--scalar", action="store_true",
                    help="also check scalar instructions against the Zkt list")
    ap.add_argument("--allowlist", default=DEFAULT_ALLOWLIST,
                    help="(function, mnemonic) pairs to accept (default: %(default)s)")
    ap.add_argument("--no-allowlist", action="store_true",
                    help="report every finding, including allowlisted ones")
    ap.add_argument("--report-unused", action="store_true",
                    help="list allowlist entries that matched nothing (run on all "
                         "variants and levels to find stale entries)")
    ap.add_argument("--quiet", action="store_true",
                    help="print only the per-file status lines")
    ap.add_argument("files", nargs="+")
    a = ap.parse_args()
    od = find_objdump(a.objdump)
    entries = []
    if not a.no_allowlist and os.path.exists(a.allowlist):
        entries = load_allowlist(a.allowlist)
    used = set()
    bad = 0
    for f in a.files:
        out = subprocess.run(objdump_cmd(od, f),
                             capture_output=True, text=True, check=True).stdout
        per_cls = {"v": Counter(), "s": Counter()}
        issues = defaultdict(Counter)
        n_allowed = 0
        func = "?"
        for line in out.splitlines():
            fm = FUNC_RE.match(line)
            if fm:
                if not fm.group(1).startswith(".L"):
                    func = fm.group(1)
                continue
            parts = line.split("\t")
            if len(parts) < 2 or not ADDR_RE.match(parts[0]):
                continue
            mnem = parts[1].strip().split()[0] if parts[1].strip() else ""
            if not mnem:
                continue
            if mnem.startswith("v"):
                kind, c = "v", classify_vector(mnem)
            elif a.scalar:
                kind, c = "s", classify_scalar(mnem)
            else:
                continue
            if c in ("FAIL", "REVIEW") and allowed(entries, func, mnem, used):
                n_allowed += 1
                continue
            per_cls[kind][c] += 1
            if c in ("FAIL", "REVIEW"):
                issues[func][f"{c}:{mnem}"] += 1
        name = os.path.relpath(f)
        status = "FAIL" if issues else "ok"
        v = per_cls["v"]
        summary = (f"vector ok={v['ok']} mem={v['mem']} review={v['REVIEW']} "
                   f"fail={v['FAIL']}")
        if a.scalar:
            s = per_cls["s"]
            summary += (f" | scalar ok={s['ok']} ctrl={s['ctrl']} mem={s['mem']} "
                        f"sys={s['sys']} fail={s['FAIL']}")
        if n_allowed:
            summary += f" | allowlisted={n_allowed}"
        print(f"[{status}] {name}  ({summary})")
        if not a.quiet:
            for fn, cnt in sorted(issues.items()):
                print(f"    {fn}: " + ", ".join(f"{k} x{n}" for k, n in sorted(cnt.items())))
        bad += bool(issues)
    unused = [w for _, _, w in entries if w not in used]
    if a.report_unused and unused:
        print("note: allowlist entries that matched nothing in these files: "
              + ", ".join(unused))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
