# EXP-cosched-write-keccak: run scalar Keccak in the shadow of the vector support write (dropped)

**Dropped 2026-12-13 at the feasibility probe.** No KEM code was written.

## Hypothesis

On Tiers 2/3 the support write (`vect_write_support_to_vector`, RVV SC2: passes of 12 m2
strips in registers, per entry one `vmseq` + 12 masked `vor`) keeps the vector unit busy and
the scalar pipes mostly idle, and has no vector memory chain. EXP-t3t2-attrib found that the
X100 overlaps scalar and vector code only without such a chain and with interleaving finer
than its ~150-instruction window (P2 vs P1). Independent scalar work exists next to every
write: h expansion (`vect_set_random` on the public `seed_ek`, 17 / 53 Keccak permutations
at L128 / L256) and the next sampler-2 call. Upper bound at L128: ~57k cycles of Keccak
next to ~63k of writes, ~10% of the Tier 3 KEM.

## Probe (`overlap_probe.c`, K3 native GCC 15.2, core 7)

The shipped SC2 write, a Keccak-f1600 round, and a fused loop that runs R rounds after every
G entries of the write's entry loop. Each part is timed alone, back to back ("seq") and
fused (minimum of 400 repetitions); hidden = write + keccak - fused. The fused output and
Keccak state are checked against the separate runs (all OK).

- **v1** (`data/k3/probe_v1.txt`): 12-strip write, whole Keccak state in locals inlined in
  the entry loop. GCC spills 17 vector registers and ~180 stack words per entry
  (`fused_1_1`: 996 instructions), so fused is 1.3-2.7x slower than running the parts in
  turn. This version measured GCC's register allocation, not the core.
- **v2** (`data/k3/probe_v2.txt`, the file kept here): the fused write uses FS = 4 or 6
  strips (vector registers to spare), and the round is a streaming one (state in memory,
  double-buffered, one output plane at a time, ~12 live scalar registers), with and
  without sched1.

v2 result: the X100 does overlap. With sched1 on and FS = 6, up to 0.4-0.55 of the shorter
part is hidden (L128 G8R1: 11,905 in turn vs 10,020 fused). But making the two fit together
costs more than that:

- 6 strips: +18% write cycles over the shipped 12 at L128 (8,444 vs 7,172); 4 strips +36%.
- The register-light round: 1,584 cycles per 24 rounds vs ~1,111 for the shipped KWS
  permutation (`fips202_zbb.c`, register-resident, which cannot live next to the write's
  scalar state: 25 lanes + temporaries already fill the 31 registers).

Against what ships (12-strip write + KWS), the best of 48 configurations is -625 cycles on
one L256 write (op256fs6 G8R1: 61,220 vs 61,845, -1% of the write, noise); every other one
is slower, by +348 (L128 best) up to several times the write. Net KEM gain: none.

**Verdict:** dropped. Overlap on the X100 needs both units' working sets to fit at once, and
the support write (12 strips = 24 vector registers) and Keccak (25 lanes) are each sized to
fill their register file. Not worth retrying with Keccak; a partner with a small scalar
working set might fit, but the only other scalar work next to the writes is sampling,
which EXP-sample-swar has already shrunk.

## Reproduce (cloudv, after the busy check)

```bash
gcc -O3 -march=rv64gcv_zbc_zba_zbb -DFS=6 -DNW=277 -DW=75 overlap_probe.c -o op128fs6   # L256: -DNW=901 -DW=149
taskset -c 7 ./op128fs6
```

## Data

Tracked: `data/k3/probe_v1.txt`, `data/k3/probe_v2.txt` (complete probe output, small).
Nothing archived.
