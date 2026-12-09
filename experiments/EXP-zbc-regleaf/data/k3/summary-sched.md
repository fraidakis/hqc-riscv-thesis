# EXP-zbc-regleaf: sched1 on vs off for the Tier 1 champion (2026-12-09)

**Question.** The measured champion T1LRni is built with `-DNOSCHED1=1`, i.e.
`#pragma GCC optimize("no-schedule-insns")` for the whole TU (see `cfg.sh`). The
config table in `notes.md` lists it as "sched1 on", which is wrong. Checked in the
measured cloudv binary: the n=9 leaf has 84 ld/sd with NOSCHED1, 129 without, 36 minimum.
T1LRsni (same flags without NOSCHED1) had been built but never timed.

| Tag | Flags |
|---|---|
| T1LRni | `-DREGLEAF=1 -DREFINED=1 -DNOSCHED1=1 -DLEAF_NOINLINE=1` |
| T1LRsni | `-DREGLEAF=1 -DREFINED=1 -DLEAF_NOINLINE=1` |

**Protocol.** Same as the earlier sessions: K3 X100 (cloudv), core 7, GCC 15.2,
Makefile.hw `-O3 -flto`, binaries from `build-opt/` (built 2026-12-08), 5 interleaved
shuffled rounds x N_ITER=1000, median of per-run medians [min-max].
`k3_run.sh 5 "SHIPPED T1LRni T1LRsni" "mul kem" data-sched`, 15:53-15:58, host load 2.4-3.2.
Raw CSVs: cloudv `~/hqc-tier1-opt/data-sched/` (not tracked).

**Correctness.** eqcheck T1LRsni vs shipped (rebuilt 2026-12-09): OK 1000/1000 at all levels.


## mul: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / shipped T1 | rounds |
|---|---|---|---|---|---|
| 128 | T1LRni | 45,374 [45,215-45,859] | 146,034 | 0.684 | 5 |
| 128 | T1LRsni | 47,691 [47,273-47,844] | 156,171 | 0.719 | 5 |
| 128 | SHIPPED | 66,305 [65,987-66,650] | 206,300 | 1.000 | 5 |
| 192 | T1LRni | 139,334 [138,950-139,473] | 450,817 | 0.633 | 5 |
| 192 | T1LRsni | 146,168 [145,457-146,456] | 483,856 | 0.664 | 5 |
| 192 | SHIPPED | 220,030 [219,068-221,513] | 648,998 | 1.000 | 5 |
| 256 | T1LRni | 296,395 [295,612-297,909] | 1,021,479 | 0.550 | 5 |
| 256 | T1LRsni | 298,799 [297,637-298,972] | 1,039,941 | 0.554 | 5 |
| 256 | SHIPPED | 539,173 [537,813-539,428] | 1,639,212 | 1.000 | 5 |

## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / shipped T1 | rounds |
|---|---|---|---|---|---|
| 128 | T1LRni | 1,187,965 [1,164,913-1,196,832] | 3,662,544 | 0.927 | 5 |
| 128 | T1LRsni | 1,191,167 [1,188,673-1,203,672] | 3,723,371 | 0.929 | 5 |
| 128 | SHIPPED | 1,282,126 [1,278,041-1,286,728] | 4,024,159 | 1.000 | 5 |
| 192 | T1LRni | 2,798,666 [2,785,551-2,801,732] | 8,501,192 | 0.858 | 5 |
| 192 | T1LRsni | 2,822,022 [2,816,371-2,834,021] | 8,699,415 | 0.865 | 5 |
| 192 | SHIPPED | 3,263,607 [3,250,215-3,268,070] | 9,690,280 | 1.000 | 5 |
| 256 | T1LRni | 5,407,397 [5,398,672-5,429,292] | 18,179,849 | 0.787 | 5 |
| 256 | T1LRsni | 5,424,073 [5,410,660-5,444,478] | 18,290,615 | 0.789 | 5 |
| 256 | SHIPPED | 6,873,701 [6,839,224-6,887,237] | 21,886,228 | 1.000 | 5 |

## Result

| vect_mul cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| T1LRni vs T1LRsni | 0.951x | 0.953x | 0.992x |
| T1LRsni vs shipped | -28.1% | -33.6% | -44.6% |
| T1LRni vs shipped | -31.6% | -36.7% | -45.0% |

- sched1 off for the whole TU is worth ~5% at HQC-128/192 and ~1% at HQC-256 in polymul.
  The KEM difference is 0.3-0.8%.
- With sched1 on, GCC retires +7% instructions at HQC-128 (156,171 vs 146,034): extra
  spill ld/sd in the leaves.
- sched1 off in the leaves only (T1LRx, session 1: 46,673 / 144,237 / 298,827) lands in
  between, so whole-TU off also helps the tree nodes.
- T1LRni reproduces session 1 within 0.4%.

## Decision (2026-12-09)

Promote **T1LRni with the whole-TU pragma** (`#pragma GCC optimize("no-schedule-insns")`
in the Tier 1 polymul source). Clang ignores it. It applies to the Comba-leaf step only;
earlier ablation steps are built and measured without it. Not named in the paper or thesis
text (decided 2026-12-09).
