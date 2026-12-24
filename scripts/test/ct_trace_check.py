#!/usr/bin/env python3
"""Spike trace-equivalence constant-time check.

Runs a ct_trace ELF (tests/ct/trace/ct_trace.c) under `spike --log-commits`
and checks that every trial of an operation executes the same sequence of
program counters and touches the same sequence of memory addresses (scalar
accesses and every element of vector accesses). Each trial uses different
secret inputs, so any difference is secret-dependent control flow, loop
bounds, vl, or addressing.

Not covered: operand-dependent instruction latency (a hardware property).

Usage:
  ct_trace_check.py --elf build/.../ct_trace_hqc128_vector_zvk.elf \
                    --isa rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb_zvl256b

Exit status: 0 all ops trace-equivalent, 1 divergence found, 2 harness error.
"""

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile
from collections import defaultdict

import numpy as np

MEM_TAG = np.uint64(1 << 63)
EVENT_RE = re.compile(rb"(: \d|mem) 0x([0-9a-f]{16})")
HEX_LUT = np.zeros(256, dtype=np.uint64)
HEX_LUT[np.frombuffer(b"0123456789", np.uint8)] = np.arange(10, dtype=np.uint64)
HEX_LUT[np.frombuffer(b"abcdef", np.uint8)] = np.arange(10, 16, dtype=np.uint64)
CHUNK = 32 << 20


def tool(name: str) -> str:
    riscv = os.environ.get("RISCV", os.path.expanduser("~/Thesis/installed-tools"))
    for cand in (os.path.join(riscv, "bin", f"riscv64-unknown-elf-{name}"), f"riscv64-unknown-elf-{name}"):
        path = shutil.which(cand)
        if path:
            return path
    sys.exit(f"[ct-trace] ERROR: riscv64-unknown-elf-{name} not found (source toolchain/toolchain.env)")


def default_spike() -> str:
    """$SPIKE, else $RISCV/bin/spike, else spike from PATH (as sim/spike/run.sh)."""
    if os.environ.get("SPIKE"):
        return os.environ["SPIKE"]
    riscv = os.environ.get("RISCV", os.path.expanduser("~/Thesis/installed-tools"))
    return shutil.which(os.path.join(riscv, "bin", "spike")) or shutil.which("spike") or "spike"


class Symbols:
    """Function symbols of the ELF, for attributing PCs."""

    def __init__(self, elf):
        out = subprocess.run([tool("nm"), "-n", "--defined-only", elf],
                             capture_output=True, text=True, check=True).stdout
        addrs, names = [], []
        for line in out.splitlines():
            parts = line.split()
            if len(parts) == 3 and parts[1] in "tTWw":
                addrs.append(int(parts[0], 16))
                names.append(parts[2])
        self.addr = np.array(addrs, dtype=np.uint64)
        self.names = names
        self.by_name = dict(zip(names, addrs))
        self.elf = elf
        self._lines = {}
        self._insn_len = None

    def insn_len(self, pc):
        """Length in bytes of the instruction at pc (2 = compressed)."""
        if self._insn_len is None:
            out = subprocess.run([tool("objdump"), "-d", self.elf],
                                 capture_output=True, text=True, check=True).stdout
            self._insn_len = {}
            for m in re.finditer(r"^\s*([0-9a-f]+):\t([0-9a-f]{4}(?:[0-9a-f]{4})?)\s", out, re.M):
                self._insn_len[int(m.group(1), 16)] = len(m.group(2)) // 2
        return self._insn_len[pc]

    def fid(self, pcs):
        return np.searchsorted(self.addr, pcs, side="right") - 1

    def describe(self, pc):
        i = int(self.fid(np.array([pc], dtype=np.uint64))[0])
        sym = f"{self.names[i]}+0x{pc - int(self.addr[i]):x}" if i >= 0 else "?"
        return f"0x{pc:x} {sym} ({self.line(pc)})"

    def line(self, pc):
        if pc not in self._lines:
            out = subprocess.run([tool("addr2line"), "-e", self.elf, f"0x{pc:x}"],
                                 capture_output=True, text=True).stdout.strip()
            path, _, ln = out.rpartition(":")
            self._lines[pc] = f"{os.path.relpath(path) if path.startswith('/') else path}:{ln}"
        return self._lines[pc]


def parse_chunk(buf):
    """Commit-log text -> uint64 events: pc, or address | MEM_TAG."""
    found = EVENT_RE.findall(buf)
    if not found:
        return np.empty(0, dtype=np.uint64)
    tags = np.frombuffer(b"".join(t[:1] for t, _ in found), np.uint8) == ord("m")
    hexd = HEX_LUT[np.frombuffer(b"".join(h for _, h in found), np.uint8).reshape(-1, 16)]
    val = np.zeros(len(found), dtype=np.uint64)
    for k in range(16):
        val = (val << np.uint64(4)) | hexd[:, k]
    val[tags] |= MEM_TAG
    return val


def run_and_segment(elf, isa, spike, begin_pc, end_pc, tmpdir):
    """Run Spike, cut the event stream into [begin, end) segments on disk."""
    rfd, wfd = os.pipe()
    stdout_path = os.path.join(tmpdir, "stdout.txt")
    with open(stdout_path, "wb") as out:
        proc = subprocess.Popen([spike, f"--isa={isa}", "--log-commits", f"--log=/dev/fd/{wfd}", elf],
                                stdout=out, stderr=subprocess.STDOUT, pass_fds=(wfd,))
    os.close(wfd)

    seg_files, cur, recording, tail = [], [], False, b""
    bpc, epc = np.uint64(begin_pc), np.uint64(end_pc)
    with os.fdopen(rfd, "rb", buffering=0) as log:
        while True:
            data = log.read(CHUNK)
            if not data:
                break
            data = tail + data
            cut = data.rfind(b"\n") + 1
            tail, data = data[cut:], data[:cut]
            ev = parse_chunk(data)
            marks = np.flatnonzero((ev == bpc) | (ev == epc))
            pos = 0
            for m in marks:
                if ev[m] == bpc:
                    if recording:
                        sys.exit("[ct-trace] ERROR: nested ct_trace_begin")
                    recording, cur, pos = True, [], m
                else:
                    if not recording:
                        sys.exit("[ct-trace] ERROR: ct_trace_end without begin")
                    cur.append(ev[pos:m])
                    path = os.path.join(tmpdir, f"seg{len(seg_files):03d}.npy")
                    np.save(path, np.concatenate(cur))
                    seg_files.append(path)
                    recording, cur = False, []
            if recording:
                cur.append(ev[pos:].copy())
    rc = proc.wait()
    with open(stdout_path, "r", errors="replace") as f:
        stdout = f.read()
    return rc, stdout, seg_files


def parse_manifest(stdout):
    m = re.search(r"CT_TRACE ops=(\S+)", stdout)
    if not m:
        sys.exit("[ct-trace] ERROR: no CT_TRACE manifest in Spike output:\n" + stdout[-2000:])
    ops = [(name, int(n)) for name, n in (p.split(":") for p in m.group(1).split(","))]
    trials = defaultdict(dict)
    for op, t, desc in re.findall(r"CT_TRIAL (\S+) (\d+) (.*)", stdout):
        trials[op][int(t)] = desc.strip()
    return ops, trials


def load_allowlist(path):
    """Lines: `<function>  # reason`. Returns {function: reason}."""
    allow = {}
    if path and os.path.exists(path):
        with open(path) as f:
            for line in f:
                body, _, reason = line.partition("#")
                if body.strip():
                    allow[body.split()[0]] = reason.strip()
    return allow


def excise(ev, syms, allow):
    """Drop every call to an allowlisted function (callees included) from the
    trace, keeping only its entry pc, so the rest can be compared exactly."""
    entries = [np.uint64(syms.by_name[f]) for f in allow if f in syms.by_name]
    if not entries:
        return ev
    hits = np.flatnonzero(np.isin(ev, entries))
    if len(hits) == 0:
        return ev
    keep = np.ones(len(ev), dtype=bool)
    pc_idx = np.flatnonzero((ev & MEM_TAG) == 0)
    resume = 0
    for h in hits:
        if h < resume:
            continue                       # recursive/nested entry, already dropped
        k = np.searchsorted(pc_idx, h) - 1
        if k < 0:
            continue
        site = int(ev[pc_idx[k]])
        ret = np.uint64(site + syms.insn_len(site))
        after = np.flatnonzero(ev[h + 1:] == ret)
        end = h + 1 + int(after[0]) if len(after) else len(ev)
        keep[h + 1:end] = False
        resume = end
    return ev[keep]


def function_profile(ev, syms):
    """Per function: (instructions, calls, pc-stream hash, address-stream hash)."""
    is_pc = (ev & MEM_TAG) == 0
    idx = np.where(is_pc, np.arange(len(ev)), 0)
    np.maximum.accumulate(idx, out=idx)
    fid = syms.fid(ev[idx])          # mem events inherit the function of their instruction
    order = np.argsort(fid, kind="stable")
    sfid, sev, spc = fid[order], ev[order], is_pc[order]
    starts = np.flatnonzero(np.r_[True, sfid[1:] != sfid[:-1]])
    ends = np.r_[starts[1:], len(sfid)]
    prof = {}
    for s, e in zip(starts, ends):
        f = int(sfid[s])
        name = syms.names[f] if f >= 0 else "?"
        grp, gpc = sev[s:e], spc[s:e]
        pcs, mems = grp[gpc], grp[~gpc]
        prof[name] = (len(pcs), int(np.count_nonzero(pcs == syms.addr[f])) if f >= 0 else 0,
                      hashlib.blake2b(pcs.tobytes(), digest_size=16).digest(),
                      hashlib.blake2b(mems.tobytes(), digest_size=16).digest())
    return prof


def first_divergence(ref, tr, syms):
    n = min(len(ref), len(tr))
    diff = np.flatnonzero(ref[:n] != tr[:n])
    i = int(diff[0]) if len(diff) else n
    pcs_before = np.flatnonzero((ref[: i + 1] & MEM_TAG) == 0)
    if len(pcs_before) == 0:
        return f"at event {i}: diverges at segment start"
    last = int(ref[pcs_before[-1]])
    a = int(ref[i]) if i < len(ref) else None
    b = int(tr[i]) if i < len(tr) else None
    if a is None or b is None:
        return f"one trace ends early after {syms.describe(last)}"
    a_mem, b_mem = bool(a >> 63), bool(b >> 63)
    if not a_mem and not b_mem:
        # i is a pc event, so `last` is that instruction; the branch is the one before it.
        prev = np.flatnonzero((ref[:i] & MEM_TAG) == 0)
        br = int(ref[prev[-1]]) if len(prev) else last
        return (f"control flow: after {syms.describe(br)}\n"
                f"        next pc  trial0={syms.describe(a)}\n"
                f"                 this ={syms.describe(b)}")
    if a_mem and b_mem:
        return (f"address: {syms.describe(last)}\n"
                f"        accesses trial0=0x{a & ~(1 << 63):x}  this=0x{b & ~(1 << 63):x}")
    return f"number of memory accesses differs at {syms.describe(last)} (vl or element count)"


def same(a, b):
    return len(a) == len(b) and np.array_equal(a, b)


def check_op(op, files, descs, syms, max_funcs, allow):
    ref_raw = np.load(files[0])
    ref = excise(ref_raw, syms, allow)
    n_ins = int(np.count_nonzero((ref_raw & MEM_TAG) == 0))
    bad, allowed = [], []
    for t in range(1, len(files)):
        tr_raw = np.load(files[t])
        if same(tr_raw, ref_raw):
            continue
        tr = excise(tr_raw, syms, allow)
        if same(tr, ref):
            allowed.append(t)
        else:
            bad.append((t, tr))
    label = f"{op:8s} {len(files)} trials"
    if not bad:
        print(f"[ct-trace] PASS {label}: identical traces ({n_ins} instructions, "
              f"{len(ref_raw) - n_ins} memory accesses in trial 0)")
        if allowed:
            used = sorted(f for f in allow if f in syms.by_name and
                          np.any(ref_raw == np.uint64(syms.by_name[f])))
            print(f"           trials {','.join(map(str, allowed))} differ only inside "
                  f"allowlisted {', '.join(used)}")
        return True

    print(f"[ct-trace] FAIL {label}: {len(bad)} of {len(files) - 1} trials diverge from trial 0 "
          f"({descs.get(0, '?')})" + (" outside allowlisted functions" if allow else ""))
    ref_prof = function_profile(ref, syms)
    funcs = {}
    for t, tr in bad:
        print(f"  trial {t} ({descs.get(t, '?')}): {first_divergence(ref, tr, syms)}")
        prof = function_profile(tr, syms)
        for name in set(ref_prof) | set(prof):
            r, p = ref_prof.get(name), prof.get(name)
            if r is None or p is None or r[2] != p[2]:
                kind = "control flow"
            elif r[3] != p[3]:
                kind = "address"
            else:
                continue
            e = funcs.setdefault(name, {"kind": set(), "ins": set(), "calls": set(),
                                        "ref": (r[0], r[1]) if r else (0, 0)})
            e["kind"].add(kind)
            e["ins"].add(p[0] if p else 0)
            e["calls"].add(p[1] if p else 0)
    print("  functions whose trace differs (instructions / calls: trial0 vs other trials):")
    rows = sorted(funcs.items(), key=lambda kv: ("control flow" not in kv[1]["kind"], kv[0]))
    for name, e in rows[:max_funcs]:
        calls_differ = any(c != e["ref"][1] for c in e["calls"])
        note = "  (called a different number of times)" if calls_differ else ""
        ins = ",".join(str(x) for x in sorted(e["ins"]))
        calls = ",".join(str(x) for x in sorted(e["calls"]))
        print(f"    {'/'.join(sorted(e['kind'])):13s} {name:40s} "
              f"ins {e['ref'][0]} vs {ins}; calls {e['ref'][1]} vs {calls}{note}")
    if len(rows) > max_funcs:
        print(f"    ... {len(rows) - max_funcs} more")
    return False


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--elf", required=True)
    ap.add_argument("--isa", default="rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb_zvl256b")
    ap.add_argument("--spike", default=default_spike())
    ap.add_argument("--allowlist", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests", "ct", "trace", "allowlist.txt"),
        help="functions whose internal divergence is accepted (default: tests/ct/trace/allowlist.txt)")
    ap.add_argument("--no-allowlist", action="store_true", help="report every divergence")
    ap.add_argument("--max-funcs", type=int, default=25)
    ap.add_argument("--tmpdir", default=None, help="directory for segment files (default: system temp)")
    args = ap.parse_args()

    if not shutil.which(args.spike):
        sys.exit(f"[ct-trace] ERROR: Spike not found: {args.spike} (source toolchain/toolchain.env)")
    syms = Symbols(args.elf)
    allow = {} if args.no_allowlist else load_allowlist(args.allowlist)
    for marker in ("ct_trace_begin", "ct_trace_end"):
        if marker not in syms.by_name:
            sys.exit(f"[ct-trace] ERROR: {marker} not found in {args.elf}")

    with tempfile.TemporaryDirectory(prefix="ct_trace_", dir=args.tmpdir) as tmp:
        rc, stdout, segs = run_and_segment(args.elf, args.isa, args.spike,
                                           syms.by_name["ct_trace_begin"],
                                           syms.by_name["ct_trace_end"], tmp)
        if rc != 0 or "CT_TRACE done" not in stdout:
            print(stdout[-2000:])
            sys.exit(f"[ct-trace] ERROR: Spike exited with {rc} before finishing")
        ops, trials = parse_manifest(stdout)
        expected = sum(n for _, n in ops)
        if len(segs) != expected:
            sys.exit(f"[ct-trace] ERROR: {len(segs)} segments, manifest says {expected}")

        ok, k = True, 0
        for op, n in ops:
            if n > 1:
                ok &= check_op(op, segs[k:k + n], trials.get(op, {}), syms, args.max_funcs, allow)
            k += n
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
