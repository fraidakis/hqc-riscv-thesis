# EXP-keccak-rvv-x100: can a vector Keccak make Tier 2 or Tier 3 beat the scalar Keccak on the X100?

**Verdict: no, for Tier 2 or Tier 3. Dropped after the go/no-go probe (2026-12-11).**

- **Tier 2.** A base-RVV Keccak-f[1600] (T2 march, no Zvbb) costs **6213 cycles per call for
  1 to 4 states** on the SpacemiT X100. The shipped scalar permutation
  (`src/common/fips202_zbb.c`) costs **1111 cycles per state**. For two states the best vector
  kernel is 2.80x slower than two scalar calls, and the hybrid is 3.02x; the gate was ≤ 0.85x.
- **Tier 3.** With Zvbb (`vror` and `vandn`, T3 march) a call costs **3559 cycles**. Two
  states are 1.60x slower, and the hybrid with 1 scalar + 1 vector state is 1.66x. Vector wins
  only with four states in lockstep (0.80x), which HQC's unbalanced streams can't feed.

Phase 2 (x2 API and stream pairing in `kem.c`/`hqc.c`) was not started.

## Why it was worth re-checking

All earlier vector Keccaks (EXP-keccak-zvbb-x2-soa, -rvv-only-legacy, -zvbb-gather-legacy,
-c4-register-wall, -rvv-x4-batching) were measured on the in-order X60 or only as Spike instret,
and none of them fed 2+ real states. The X100 is out of order, and HQC does have independent
SHAKE/SHA3 streams. The "too few independent instances" reason in EXP-keccak-scalar-opt is
wrong for encaps/decaps:
- encaps: `hash_h(ek)` (SHA3-256 over the public key, ~17 permutations at L128) and the `h`
  expansion from the ek seed (SHAKE256, ~17) are independent.
- decaps: `hash_j(c_kem)` (~33) depends only on the input ciphertext, `hash_h(ek)` and the
  `h` expansion are independent of each other and of the decryption, and so is `dk → y`.

The bottleneck is the vector unit's throughput, not the number of streams.

## Probe

`keccak_probe.c` (standalone, Linux perf counters via `EXP-t3t2-attrib/ctr.h`). The scalar,
vector and hybrid round bodies are generated from one round description by `gen_rounds.py`
(`keccak_rounds_gen.h`, not tracked: `k3_probe.sh` regenerates it).
- `S1`/`S2`: the shipped permutation (the file is `#include`d, so it keeps `target("arch=+zbb")`
  and `no-schedule-insns`), 1 state or 2 states back to back. `SG1`: the generated scalar round.
- `V<vl>` / `Vn<vl>`: SoA, LMUL=1, 25 lanes in named locals, vl = 1/2/4 states, rotate =
  `vsll`+`vsrl`+`vor`, and-not = `vnot`+`vand`; `Vn` without pre-RA scheduling.
- `H<vl>` / `Hs<vl>`: hybrid, 1 state in scalar registers plus vl states in vector registers,
  the two round bodies interleaved statement by statement in one function (Zbb on).
- `P:*`: 12 independent LMUL=1 ops per iteration (vl=2), dependent chains, scalar ‖ vector.

Every kernel is checked bit-exact against the shipped permutation on 1000 random states
before timing (PASS on the K3, and under qemu-riscv64 with `-DNO_PERF`).

K3 X100, GCC 15.2 (`-O3 -march=rv64gcv_zbc_zba`), core 7, best of 9 x 4000 calls, median of
3 rounds with rotated kernel order (session p1, 2026-12-11 17:25 Greek time, host load ~2.8,
no other timing job running). Spread between rounds ≤ 0.3%.

| Kernel | States | Cycles/call | Cycles/state | vs scalar per state |
|---|---:|---:|---:|---:|
| S1 / S2 (shipped scalar) | 1 / 2 | 1111 / 2222 | 1111 | 1.00x |
| SG1 (generated scalar) | 1 | 1102 | 1102 | 0.99x |
| V1 / V2 / V4 | 1 / 2 / 4 | 6213 | 6213 / 3106 / 1553 | 5.59 / 2.80 / 1.40x |
| Vn1 / Vn2 / Vn4 | 1 / 2 / 4 | 6513 | 6512 / 3256 / 1628 | 5.86 / 2.93 / 1.47x |
| H1 / H2 (hybrid) | 2 / 3 | 6711 | 3356 / 2237 | 3.02 / 2.01x |
| Hs1 / Hs2 | 2 / 3 | 6767 | 3383 / 2256 | 3.04 / 2.03x |

Pipe micro-benchmarks (LMUL=1, vl=2):

| Kernel | Cycles/op |
|---|---:|
| `vxor` / `vand` / `vnot`, and any mix of them | 1.00 |
| `vsll.vi` / `vsll.vx`, and 6 `vsll` + 6 `vsrl` | 2.00 |
| 6 `vsll` + 6 `vxor` | 1.42 |
| 4 `vsll` + 4 `vsrl` + 4 `vor` (one rotate = 4.75 cycles) | 1.58 |
| `vxor` / `vsll` dependent chain (latency) | 2 / 3 |
| scalar `xor` / `rori` (24 independent) | 0.36 (≈ 3 per cycle) |
| 12 `vxor` + 24 scalar `xor` | 12 cycles = the 12 `vxor` alone |

## Why it fails

- **The X100 vector unit is effectively one ALU pipe for this code.** Logic ops issue one per
  cycle, and shifts take that pipe for 2 cycles. vl = 1, 2 or 4 costs the same (VLEN = 256 =
  4 lanes), and LMUL=2 doubles the cost (`EXP-t3t2-attrib/data/k3/probe2_run1.csv`), so 4
  states per call is the most the vector unit can ever process at this price.
- **One round is ~212 vector ops in base RVV.** The K3 build of `perm_v_ns` has, per two
  rounds, 310 single-cycle logic ops and 116 shifts (2 cycles each): 542 cycles, so 271 per
  round and ~6500 per permutation, matching `Vn` (6513). The scalar round is ~130 ops
  (`rori` and `andn` are single instructions under Zbb) on ~3 ALUs: IPC 3.4, 1111 cycles.
- **Lower bound.** Even if shifts were single-cycle, 212 ops x 24 rounds ≈ 5100 cycles for at
  most 4 states is ≥ 1275 cycles per state, which is still above 1111. No reordering, spill
  removal or lane-complementing (−20 `vnot` per round) can close a 2.8x gap at two states.
- **Hybrid doesn't help.** Scalar and vector work overlap well (12 `vxor` + 24 `xor` = 12
  cycles), but the vector half of `H1` alone takes ~6200 cycles, while two scalar states take 2222.
- Vector spills are not the problem. The K3 build of `perm_v` reloads 51 whole registers and
  is still faster than the spill-free `perm_v_ns` (6213 vs 6513): the load/store path is
  separate from the ALU pipe.

## Tier 3 (Zvbb), session p2

Same probe built with `-DT3 -march=rv64gcv_zbc_zba_zvbc_zvbb`: rotate = one `vror`, and-not =
one `vandn`. The T3 build of `perm_v_ns` has, per two rounds, 150 `vxor` + 50 `vandn` + 58
`vror` (258 vector ops vs 426 in T2). Session p2: T2 and T3 binaries in the same 3 rounds,
tier order alternating (2026-12-11 17:32–17:33 Greek time, after the other session's
EXP-rm-rvv-batch timing job finished; no overlap). T2 repeated p1 within 0.2%.

| Kernel | States | T2 cycles/call | T3 cycles/call | T3 cycles/state | T3 vs scalar per state |
|---|---:|---:|---:|---:|---:|
| S1 / S2 (shipped scalar) | 1 / 2 | 1111 / 2219 | 1110 / 2222 | 1111 | 1.00x |
| V1 / V2 / V4 | 1 / 2 / 4 | 6212 | 3559 | 3559 / 1780 / 890 | 3.21 / 1.60 / **0.80x** |
| Vn1 / Vn2 / Vn4 | 1 / 2 / 4 | 6513 | 3639 | 3639 / 1819 / 910 | 3.28 / 1.64 / 0.82x |
| H1 / H2 (hybrid) | 2 / 3 | 6706 | 3681 | 1840 / 1227 | 1.66 / 1.10x |
| Hs1 / Hs2 | 2 / 3 | 6771 | 3665 | 1833 / 1222 | 1.65 / 1.10x |

Zvbb ops on the X100 (LMUL=1, vl=2): `vandn` 1 cycle (like `vand`); `vror.vi` **2 cycles**,
the same as the shifts, and it shares their pipe (6 `vror` + 6 `vsll` = 24 cycles); `vror` +
`vxor` overlap a little (17 cycles for 6 + 6); `vror` latency 3. A T3 round is ~101
single-cycle ops + 29 two-cycle rotates ≈ 159 cycles, or 3800 per call by the model;
measured: 3559.

What it would take in HQC (L128 permutation counts, estimates):
- **encaps:** two balanced streams (`hash_h(ek)` ~17 ‖ `h` expansion ~17). V2 is 1.60x and H1
  1.66x slower than two scalar calls, so both lose.
- **decaps:** `hash_j` ~33, `hash_h(ek)` ~17, `h` expansion ~17, `dk → y` ~3 (~70 total, ~78k
  cycles scalar). A 4-lane lockstep runs as long as the longest stream: 33 x 3560 ≈ 117k, so
  it loses. The best split (scalar `hash_j` ‖ vector {`hash_h`, `h` expansion, `y`}) costs
  17 x 3681 + 16 x 1111 ≈ 80k, a tie before any packing overhead.
- Running more scalar permutations under each vector call would hit the 4-wide front end
  first (3 scalar + 1 vector call ≈ 15k instructions in ~3600 cycles = IPC 4.2). The ideal
  gain is ≤ ~12k cycles per decaps (≤ 1% of the T3 KEM), and it would need `kem.c` restructured.

## Files

| File | Purpose |
|---|---|
| `gen_rounds.py` | emits `keccak_rounds_gen.h` (scalar, vector and hybrid round macros) |
| `keccak_probe.c` | kernels, bit-exact check, pipe micro-benchmarks |
| `k3_probe.sh` | host check, sync to cloudv, build T2 and T3 (`-DT3`) binaries, run N rounds of both on core 7 |
| `summarize_probe.py` | median over rounds, tables and the gate |

## Data

- Tracked: `data/k3/summary-probe-p1.md` (T2, session p1) and
  `data/k3/summary-probe-p2-t2.md` / `summary-probe-p2-t3.md` (session p2), as generated.
- Archived:
  - `~/Thesis/archive/keccak-rvv-x100-raw-2026-12-11.tar.gz`: p1, 3 per-round CSVs, the K3
    disassembly and the summary (5 files, 8 entries).
  - `~/Thesis/archive/keccak-rvv-x100-raw-p2-2026-12-11.tar.gz`: p2, 3 CSVs + disassembly per
    tier and the summaries (11 files, 16 entries).
- Regenerate the tables (`<p>` = `experiments/dropped/EXP-keccak-rvv-x100`):
  - p1: `tar xzf ~/Thesis/archive/keccak-rvv-x100-raw-2026-12-11.tar.gz -C <p> && python3 <p>/summarize_probe.py <p>/data/k3/raw-probe-p1`
  - p2: `tar xzf ~/Thesis/archive/keccak-rvv-x100-raw-p2-2026-12-11.tar.gz -C <p> && python3 <p>/summarize_probe.py <p>/data/k3/raw-probe-p2/t3` (or `t2`)
