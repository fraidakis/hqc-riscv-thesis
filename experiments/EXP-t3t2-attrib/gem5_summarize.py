#!/usr/bin/env python3
"""gem5_summarize.py G5DIR BIN [BIN ...]  -> CSV on stdout

Attributes gem5 O3 stats to regions using the label list the binary printed:
  *_split / *_plain : "REGIONS op:comp ..." ; stats block i <-> label i
                      -> one row per (op, component), summed over regions
  *_node            : "NODE_REGIONS func:n:R ..." ; timed regions are the
                      even stats blocks (odd blocks are untimed gaps)
                      -> one row per function, values divided by R (per call)
"""
import re
import sys
from collections import OrderedDict, defaultdict

P = "board.processor.cores.core."
KEEP = [
    "numCycles", "commitStats0.numInsts", "commitStats0.numOps", "instsIssued",
    "numIssuedDist::0", "rename.IQFullEvents", "rename.LQFullEvents", "rename.SQFullEvents",
    "rename.ROBFullEvents", "iew.lsqFullEvents", "iew.memOrderViolationEvents",
    "lsq0.forwLoads", "lsq0.rescheduledLoads", "lsq0.blockedByCache", "lsq0.squashedLoads",
    "decode.status::Blocked", "rename.status::Blocked", "rename.status::SerializeStall",
    "commit.commitNonSpecStalls",
]
CLASSES = ["IntAlu", "IntMult", "MemRead", "MemWrite", "SimdAlu", "SimdMult", "SimdMisc",
           "SimdUnitStrideLoad", "SimdUnitStrideStore", "SimdConfig", "SimdReduceAlu"]
for c in CLASSES:
    KEEP.append("issuedInstType_0::" + c)
    KEEP.append("statFuBusy::" + c)
L1D = "board.cache_hierarchy.l1d-cache-0."
KEEP_L1D = ["overallMisses::total", "overallAccesses::total"]


def blocks(path):
    out, cur = [], None
    for line in open(path):
        if "Begin Simulation Statistics" in line:
            cur = {}
            continue
        if "End Simulation Statistics" in line:
            out.append(cur)
            cur = None
            continue
        if cur is None:
            continue
        p = line.split()
        if len(p) < 2:
            continue
        k = p[0]
        try:
            v = float(p[1])
        except ValueError:
            continue
        if k.startswith(P):
            k2 = k[len(P):]
            if k2 in KEEP or k2.startswith("statFuBusy::"):
                cur[k2] = v
        elif k.startswith(L1D):
            k2 = k[len(L1D):]
            if k2 in KEEP_L1D:
                cur["l1d." + k2] = v
    return out


def labels(logpath, key):
    for line in open(logpath):
        if line.startswith(key + " "):
            return line.split()[1:]
    return []


def main():
    g5 = sys.argv[1]
    cols = ["numCycles", "commitStats0.numInsts"]
    extra = [k for k in KEEP if k not in cols] + ["statFuBusy::total", "l1d.overallMisses::total",
                                                  "l1d.overallAccesses::total"]
    print("bin,kind,op_or_func,comp_or_n,R,cycles,insts,ipc," + ",".join(extra))
    for b in sys.argv[2:]:
        st = blocks(f"{g5}/{b}/stats.txt")
        for blk in st:
            blk["statFuBusy::total"] = sum(v for k, v in blk.items() if k.startswith("statFuBusy::"))
        if b.endswith("_node"):
            labs = labels(f"{g5}/{b}.log", "NODE_REGIONS")
            for i, lab in enumerate(labs):
                func, n, r = lab.split(":")
                r = int(r)
                blk = st[2 * i + 1] if 2 * i + 1 < len(st) else {}
                cyc = blk.get("numCycles", 0) / r
                ins = blk.get("commitStats0.numInsts", 0) / r
                vals = [blk.get(k, 0) / r for k in extra]
                print(f"{b},node,{func},{n},{r},{cyc:.1f},{ins:.1f},{ins / cyc if cyc else 0:.3f}," +
                      ",".join(f"{v:.1f}" for v in vals))
        else:
            labs = labels(f"{g5}/{b}.log", "REGIONS")
            agg = OrderedDict()
            for i, lab in enumerate(labs):
                op, comp = lab.split(":")
                d = agg.setdefault((op, comp), defaultdict(float))
                d["_n"] += 1
                for k, v in st[i].items():
                    d[k] += v
            ops = OrderedDict()
            for (op, comp), d in agg.items():
                t = ops.setdefault(op, defaultdict(float))
                for k, v in d.items():
                    t[k] += v
            for (op, comp), d in list(agg.items()) + [((op, "TOTAL"), t) for op, t in ops.items()]:
                cyc, ins = d.get("numCycles", 0), d.get("commitStats0.numInsts", 0)
                print(f"{b},split,{op},{comp},{int(d['_n'])},{cyc:.0f},{ins:.0f},"
                      f"{ins / cyc if cyc else 0:.3f}," + ",".join(f"{d.get(k, 0):.0f}" for k in extra))


if __name__ == "__main__":
    main()
