# EXP-keccak-scalar-opt: word-wise incremental absorb/squeeze + PQRV scalar Keccak-f[1600]

Date: 2026-12-10. Platforms: Spike (KAT, instret, CT trace) and SpacemiT K3 X100 (cloudv),
core 7, GCC 15.2, Makefile.hw `-O3` (+`-flto` on Tier 1 builds only, the Makefile.hw default; Tier 2 has no LTO), shared host.

## Hypothesis

Keccak is the largest KEM component that has not been optimized. Every tier still uses the
vendor `fips202.c`.

- Spike, `vector_rvv` HQC-128 KEM (profile of 2026-06-30, `results/simulation/profiling/hotspots/vector_rvv/`):
  `KeccakF1600_StatePermute` 29.0%, `keccak_inc_absorb` 7.4%, `keccak_inc_squeeze` 5.1% of
  instructions, 41.5% in total. That profile predates the later polymul gains, so the share is
  higher now.
- K3, `hw_keccak_opt_latest.csv`: the Keccak calls of one HQC-128 decaps alone take ~306k
  cycles (1.06M instructions), against ~544k cycles for a whole Tier 2 decaps.

HQC uses only the incremental API (`symmetric.c`: `shake256_inc_*` for the XOF and PRNG,
`sha3_{256,512}_inc_*` for H/G/I/J). Two independent costs:

1. **Byte-at-a-time absorb/squeeze.** The vendor `keccak_inc_absorb` does one 64-bit state
   read-modify-write per input byte (`s_inc[(s_inc[25] + i) >> 3] ^= (uint64_t)m[i] << ...`),
   and `keccak_inc_squeeze` one shift + byte store per output byte. HQC absorbs ~9 KB per
   decaps (H over `ek`, J over `u`/`v`) and squeezes ~2.2 KB per `vect_set_random`.
2. **The permutation.** PQRV (Zhang, Yan, Huang, Koç, TCHES 2025(1)) has an RV64 + Zbb
   assembly Keccak-f[1600] that keeps all 25 lanes in registers. On their in-order boards it is
   1770 cycles vs 2412 for the reference C with Zbb (−27%). The K3 X100 is out of order, so
   the gain there has to be measured.

Out of scope: the PQRV *hybrid* scalar+vector batches (EXP-keccak-rvv-x4-batching, dropped).
That drop cited "too few independent Keccak instances", which does not hold for encaps/decaps
(e.g. `hash_h(ek)` and the `h` expansion are independent). The real limit is the X100 vector
unit: a permutation costs 6213 cycles (base RVV) or 3559 (Zvbb) for 1–4 states vs 1111 per
scalar state, and the hybrid is no better (EXP-keccak-rvv-x100, dropped 2026-12-11).

## Implementation

`fips202_opt.c` is a copy of the vendor file (hqc-ref `f46e542`) with three switches; with all
at 0 it is the vendor code (tag K00).

- **`KECCAK_INC_WORD=1`.** `keccak_inc_absorb`/`keccak_inc_squeeze` move whole lanes. Bytes are
  handled one at a time only up to the next lane boundary and in the final partial lane. An
  8-byte-aligned buffer gets `ld`/`sd` (through a `may_alias` type); an unaligned one goes
  through the vendor `load64`/`store64` byte loops (no misaligned accesses: they trap on Spike
  and may be emulated on hardware). Same semantics as the vendor code: permute as soon as a
  block is full, and the same `s_inc[25]` bookkeeping (eqcheck compares it). The branches
  depend only on lengths, offsets and buffer addresses, never on data.
- **`KECCAK_PERM=1|2`.** `KeccakF1600_StatePermute` becomes PQRV's
  `KeccakF1600_StatePermute_RV64ASM` (1 = `fips202_rv64imb.S`, 2 = `fips202_rv64imb_unroll.S`;
  verbatim in `vendor/pqrv/`, MIT). `gen_asm_header.py` wraps each `.S` as a C header with one
  top-level `__asm__`, so no build-system change is needed and `hw_build_fast.sh`'s
  preprocessed-source cache key covers the assembly. It reproduces two things the C
  preprocessor would do or that a C TU needs: it joins `\`-continued lines, and it raises the
  round-constant table's `.align 2` (4 bytes) to `.balign 8`, since the table is read with
  `ld`.
  - The asm uses `gp` and `tp` as scratch (saved and restored). Fine for bare metal and the
    benchmarks; under Linux a signal handler that touches TLS during the call would break.
    Settle this before any promotion (e.g. a variant that spills two lanes instead).
- **`KECCAK_PERM_SCHED=1|2`** (C permutation only, GCC only). A function attribute compiles
  just `KeccakF1600_StatePermute` with `optimize("no-schedule-insns")` (1) or
  `optimize("sched-pressure")` (2). Added after session k2 showed the K3's GCC spilling the
  C permutation (see below).

| Tag | INC_WORD | PERM | Notes |
|---|---|---|---|
| SHIPPED | — | — | vendor `fips202.c` |
| K00 | 0 | 0 | the copy, both off (must equal SHIPPED) |
| KW | 1 | C | word-wise absorb/squeeze |
| KA / KU | 0 | asm / asm unrolled | PQRV permutation only |
| KWA / KWU | 1 | asm / asm unrolled | both |
| KS | 0 | C, pre-RA sched off | `KECCAK_PERM_SCHED=1` |
| KWS | 1 | C, pre-RA sched off | `KECCAK_PERM_SCHED=1` |
| KWP | 1 | C, `sched-pressure` | byte-identical to KW on the K3 |

Scripts:

- `cfg.sh` (tags).
- `run_sim.sh TAG [LEVELS]`: scratch-tree overlay of `vendor/hqc-ref/lib/fips202/fips202.c`, so
  every target uses the TAG. It runs the KAT and prints KEM instret for `scalar_zb` and
  `vector_rvv`, plus the instret of the Keccak decaps-pattern bench (`bench_keccak`).
  `VARIANTS=...` restricts the variants, and `CT=1` adds `run_ct_trace.sh`.
- `eqcheck.c` + `ref_rename.h` + `run_eqcheck.sh ["TAGS"]`: native, against the unmodified
  vendor file compiled as `ref_*`. 4000 random cases: SHAKE128/256 and SHA3-256/512, message
  0..6000 bytes (half near rate multiples), random source/destination misalignment, random
  absorb/squeeze chunking including empty calls; it also compares the leftover counter. On x86
  it skips the asm tags. On the K3 all tags run (`spec_post` runs it for the T1 tags).
  Mutation check: off-by-one in the squeeze counter, the head-loop mask and the squeeze start
  offset are all caught.
- `build_spec.sh` (for `hw_build_fast.sh`; tags `T1_<cfg>` = scalar_zb, `T2_<cfg>` =
  vector_rvv, overriding `KEM_KECCAK_SOURCES`, `KECCAK_SOURCES` and `EXTRA_CFLAGS`; LTO
  probes `T1L0_<cfg>` = T1 with `LTO=0`, `T2L1_<cfg>` = T2 with `LTO=1`) and
  `k3_run.sh ROUNDS "TAGS" "KINDS" [OUT]`. The keccak bench is built per tag: its sources are
  tier-independent, but `-march` and LTO are not, and it links `src/vector.c`, whose
  fixed-weight sampling has an RVV path in T2 builds.

## Results

### Correctness

- Native eqcheck: K00, KW, KS, KWS, KWP `OK 4000` on x86 (GCC); KW, KA, KU, KWA, KWU,
  KS, KWS, KWP `OK 4000` on the K3 (GCC 15.2, `spec_post` of `hw_build_fast.sh`).
- KWS: Spike KAT 100/100 and CT trace PASS at L128 on `scalar_zb` and `vector_rvv` (the
  attribute only changes instruction order; the local upstream GCC barely spills here, so
  Spike does not show the K3 effect).
- Spike KAT 100/100 for every tag at every level, on both `scalar_zb` and `vector_rvv`
  (42 runs). K00 gives exactly the SHIPPED instret.

### Spike instret (2026-12-10, `run_sim.sh`, GCC toolchain, N_ITER=1)

`keccak-bench` = Keccak call pattern of one decaps (`bench_keccak`, tier-independent). KEM =
keypair + encaps + decaps.

| tag | keccak-bench L128 | L192 | L256 | T1 KEM L128 | L192 | L256 | T2 KEM L128 | L192 | L256 |
|---|---|---|---|---|---|---|---|---|---|
| SHIPPED | 924,744 | 2,228,290 | 4,101,291 | 3,918,470 | 9,187,656 | 17,906,024 | 2,096,918 | 4,891,543 | 9,977,053 |
| KW | −14.7% | −12.1% | −10.4% | −6.0% | −5.0% | −4.1% | −10.8% | −9.0% | −7.0% |
| KA = KU | −6.2% | −5.1% | −4.3% | −2.7% | −2.2% | −1.8% | −5.1% | −4.2% | −3.2% |
| KWA = KWU | −21.0% | −17.2% | −14.7% | −8.7% | −7.2% | −5.9% | −15.9% | −13.2% | −10.2% |

- KA/KU (and KWA/KWU) have the same instret: the two PQRV files hold the same instructions in a
  different order (`vendor/pqrv/README.md`). Only K3 cycles can separate them.
- The permutation's instret gain is smaller than PQRV's cycle gain (−27% on their boards): the
  assembly saves spills and scheduling stalls more than instructions. The K3 has to show the
  cycle effect.
- Tier 2 gains roughly twice as much relative to its KEM as Tier 1, because Keccak is a larger
  share of a Tier 2 KEM.

### Constant time

- `run_ct_trace.sh` on KWA (word-wise absorb/squeeze + PQRV asm), scratch tree, `scalar_zb` and
  `vector_rvv` at all three levels: PASS. Keypair/encaps/decaps traces are identical across
  trials, apart from the allowlisted `vect_generate_random_support1`. The asm has no branches
  apart from its fixed 24-round loop; the word-wise paths branch only on lengths and buffer
  alignment.

### K3 X100 (session k1, 2026-12-10)

`data/k3/summary-k1.md`: 5 interleaved rounds, N_ITER=1000, median of per-run medians. Shipped =
current `src/` (after the constant-time sampler and support fixes of 2026-12-09/10, so the T2
KEM baseline is ~1.06M cycles at L128, not the ~0.92M of earlier sessions).

| | L128 | L192 | L256 |
|---|---|---|---|
| Keccak bench, KW | −11.8% | −10.8% | −9.4% |
| Keccak bench, KA / KU | −4.6% / −6.6% | −3.9% / −6.0% | −5.4% / −7.0% |
| Keccak bench, KWU | **−19.7%** | **−17.7%** | **−17.6%** |
| T1 (`scalar_zb`) KEM, KW / KWU | −8.6% / **−12.6%** | −5.6% / **−8.6%** | −2.7% / **−5.4%** |
| T2 (`vector_rvv`) KEM, KW / KWU | −6.9% / **−8.0%** | −5.7% / **−6.7%** | −4.7% / **−5.6%** |

- KU (the rescheduled PQRV file) beats KA by ~2% of the Keccak bench at every level, with
  the same instructions: KWU is the candidate.
- In cycles the PQRV permutation alone gives 4–7% of the Keccak bench (Spike instret: 4–6%), so
  less than the −27% PQRV report for the bare permutation on in-order cores. The X100 already
  runs the GCC-compiled C permutation well. The word-wise absorb/squeeze is the larger part.
- The cycles saved per KEM differ by tier: KWU saves 153k / 241k / 290k cycles in T1 but
  85k / 160k / 246k in T2, and in T2 the asm adds little on top of KW (73k → 85k at L128,
  against 104k → 153k in T1). Explained in sessions k2/k3 below.

### Why the asm gains more on Tier 1 (sessions k2 and k3, 2026-12-10)

`data/k3/summary-k2.md`, `data/k3/summary-k3.md`. Session k2 timed the keccak bench and the
KEM with T1 and T2 flags, each with and without LTO (T1L0, T2L1).

- **Not LTO.** The asm increment (KW → KWU) removes the same instructions with and without
  LTO (keccak bench L128: 117,116 in both T1 builds) and saves 24.8k / 23.9k cycles (T1 /
  T1L0) against 7.2k / 7.0k (T2 / T2L1). KEM L128: 46.3k / 42.5k against 11.9k / 12.0k.
- **The `v` in `-march`.** With the K3's GCC (Bianbu 15.2, default
  `-mtune=spacemit-x100`), the vendor C permutation has identical arithmetic in both tiers
  (152 xor, 58 rori, 50 andn) but 178 stack loads/stores under `rv64gc_zbc_zbb_zbs` and 112
  under `rv64gcv_zbc_zbb_zba_zbs`. A single-file sweep shows `v` is the switch (`zba` changes
  nothing). The PQRV asm keeps the state in registers, so it removes ~65k more instructions
  per L128 keccak bench in T1 than in T2, all of them spill code. Spike/upstream GCC shows the
  opposite tier ordering because that compiler hardly spills this function.
- **Pre-RA scheduling causes the spills.** Compiling only the permutation without it
  (`KECCAK_PERM_SCHED=1`) cuts the stack ops to 100 (T1) and 82 (T2); `sched-pressure`
  changes nothing (KWP = KW byte for byte). Session k3 (same tags + KS/KWS, 5 rounds):

| T1 (scalar_zb, LTO) | keccak L128 | L192 | L256 | KEM L128 | L192 | L256 |
|---|---|---|---|---|---|---|
| KS (sched off only) | −6.1% | −5.1% | −3.7% | −6.4% | −4.3% | −2.4% |
| KW | −11.8% | −11.0% | −10.4% | −9.0% | −5.2% | −2.6% |
| KWS (C only) | −18.4% | −16.5% | −17.0% | −10.4% | **−9.0%** | −4.6% |
| KWU (asm) | **−19.5%** | **−17.8%** | **−18.3%** | **−12.1%** | −8.9% | **−5.7%** |

| T2 (vector_rvv) | keccak L128 | L192 | L256 | KEM L128 | L192 | L256 |
|---|---|---|---|---|---|---|
| KS (sched off only) | −0.9% | −1.0% | −3.4% | −1.2% | +0.1% | −0.3% |
| KW | −15.6% | −14.8% | −16.2% | −7.0% | −5.6% | −4.7% |
| KWS (C only) | −16.8% | −15.8% | −17.5% | −7.6% | −6.2% | −5.1% |
| KWU (asm) | **−18.3%** | **−17.4%** | **−18.6%** | **−8.1%** | **−6.8%** | **−5.5%** |

  KWS, which is plain C, gets T1 within 1–2 points of the asm (equal at L192), so the asm's
  extra T1 gain was mostly undoing a GCC register-allocation problem. On T2 the asm still
  beats KWS by ~0.5 point of KEM.
- **Side finding (LTO).** Tier 1 with LTO (the Makefile.hw default for scalar variants) is
  slower than without in 16 of the 18 T1/T1L0 KEM pairs of the two sessions: SHIPPED
  +4.7 / +2.2 / +0.3%, KWU +1.4 / +1.5 / +1.7% (k2), with more instructions (KEM L128 +106k
  instret). The exceptions are KWS at L128/L192 (k3: LTO −0.4 / −0.5%). The best
  Tier 1 KEM measured is T1L0 KWU (1,043k cycles at L128 in k3). LTO on Tier 2 (T2L1) builds
  fine on GCC 15.2 and is within ±1% at L128/L192. The shipped Tier 1 LTO default deserves
  its own check (not part of this experiment).

## Zkt-safe march (after EXP-zkt-march, 2026-12-10)

The shipped optimized variants no longer have Zbb/Zbs in `-march` (`rv64gc_zbc`,
`rv64gcv_zbc_zba`); only Keccak gets Zbb, per function (`src/common/fips202_zbb.c`).
`fips202_opt.c` now does the same: the C permutation carries `KECCAK_ZBB_ATTR`
(`target("arch=+zbb")`, RISC-V GCC only, `-DKECCAK_ZBB=0` turns it off), and
`gen_asm_header.py` brackets the PQRV asm with `.option push` / `.option arch, +zbb` /
`.option pop`. Without that, the asm tags (KA/KU/KWA/KWU) failed to assemble
(`rori` needs Zbb) and the C tags lost `rori`/`andn`.

Checked: every tag compiles at both new marches (cross GCC and K3 GCC 15.2); native
eqcheck 4000/4000 for all six tags on the K3 at `-march=rv64gc_zbc` and for the C
tags on x86; Spike KAT PASS (L128, scalar_zb + vector_rvv) for K00, KW, KA, KWU; K00
keypair/encaps/keccak-bench instret equal to the shipped build (561,909 / 1,050,361 /
924,754 at L128; decaps differs by 1 instruction, not traced). Zbb appears only in the
permutation (C or asm) in every tag.

Consequences:
- The k1-k3 sessions above used the old `_zbb_zbs` marches. Keccak's own code is the
  same under the wrapper, but the rest of the KEM shifted (EXP-zkt-march: Tier 1/2
  KEM −2.9% to +2.8%), so re-time SHIPPED against the finalists before promoting.
- The attribute is on the permutation only. With Zbb on the whole file, the
  word-wise code (`KECCAK_INC_WORD=1`) compiled `min()` of lengths/offsets to `minu`
  (7 sites; not on the Zkt list). The permutation is out of line either way. The
  shipped wrapper was narrowed the same way (EXP-zkt-march, session z2), so K00 and
  SHIPPED still match; under Tier 1 LTO that moved SHIPPED by +1.2 / +1.5 / −0.9%
  KEM cycles.

### dudect (K3, 2026-12-10, KWS chosen over KWU)

KWS is the candidate (plain C; the asm's `gp`/`tp` use is unsafe under Linux signal
handlers). Dev mode (N_MAX 100k, batch 5k, |t| > 4.5 = leakage), core 7, 2026-12-10
23:30–23:44 (Athens), `k3_dudect_all.sh` (→ `k3_dudect.sh`). Logs:
`data/k3/dudect/dudect_<test>_<tag>_<L>.txt` (each prints its PRNG seed for replay). Build
flags are the tier's Makefile.hw defaults, already the **Zkt-safe** ones (cloudv's Makefile.hw
was synced at 22:12): T1 = `rv64gc_zbc` with LTO, T2 = `rv64gcv_zbc_zba`. KWS was built with
`KECCAK_ZBB=1`, so it is the promotion candidate as is: `rori`/`andn` only in the permutation,
100 (T1) / 82 (T2) stack ops there (checked in the L128 binaries). The SHIPPED reference is the
plain vendor `fips202.c` (no Zbb anywhere: 344 stack ops, rotations as shift pairs), not the
`fips202_zbb.c` wrapper; it serves only as a baseline for the |t| values.

| Test | What varies between the classes | SHIPPED | KWS |
|---|---|---|---|
| `keccak`: SHAKE256 alone (`dudect_keccak_shim.c`) | fixed vs random secret input | T1 and T2 pass at 128/192/256 (max \|t\| 1.40) | T1 and T2 pass at 128/192/256 (max \|t\| 1.72) |
| `kemfsk`: `crypto_kem_dec`, fixed sk | fixed vs fresh ciphertext | not run (EXP-rm-swar: T1 SHIPPED passes) | T1 and T2 pass at 128/192/256 (max \|t\| 1.45) |

- The `keccak` test times exactly the changed code. One call goes through every path of the
  word-wise absorb/squeeze (aligned and misaligned buffers, lane-aligned and mid-lane state)
  and ~34 / 67 / 107 permutations (L128/192/256), with only the data differing between the classes. Native
  ASan/UBSan run of the shim: no errors, output equal to the vendor code at all levels.
- The stock KEM harness (fresh keys) was not run: it flags the shipped code too, through the
  key-dependent rejection count of the secret-key re-expansion (EXP-rm-swar), which Keccak
  does not change.
- Caveats as in `tests/ct/dudect/README.md`: shared host, `userspace` governor, no positive
  control, dev-mode sample count (no publish-mode 10M run).

## KWS promotion checks (2026-12-10, Zkt-safe march)

KWS on all three tiers (T3 tags added to `build_spec.sh` / `k3_run.sh`):
- Spike (`CT=1 VARIANTS="scalar_zb vector_rvv vector_zvk" run_sim.sh KWS`): KAT
  100/100 and CT trace PASS at 128/192/256 for all three tiers.
- `check_zvkt.py --scalar`: Tier 1 clean without allowlist. Tiers 2/3 have Zba
  address arithmetic in the word-wise code (`keccak_{xor,extract}_bytes`,
  `keccak_inc_*`: pointers + 8 * lanes; `shake128/256`: nblocks * rate) and an
  out-of-line `vect_write_support_to_vector` (inlined in the shipped build);
  all public, now in `tests/ct/zkt_allowlist.txt`. Spike ELFs (9) and K3 kem +
  keccak binaries (18, `BUILD_ROOT=build-kws`) clean.
- K3 native eqcheck (`spec_post`): KWS 4000/4000.
- Still to do for promotion: re-time against SHIPPED on the new march (k1-k3
  used the old one). dudect is done: it already ran on the new march (section above).

## Promotion (2026-12-11): KWS → `src/common/fips202_zbb.c`

KWS (word-wise incremental absorb/squeeze + no pre-RA scheduling for the permutation, Zbb on
the permutation only) now lives in `src/common/fips202_zbb.c`, a copy of the vendor file with
the switches resolved. It replaces the wrapper that `#include`d the vendor file (snapshot:
`experiments/dropped/snapshots/fips202_zbb_pre_kws/`). The build wiring already pointed the
optimized tracks at that file. `vendor/` and `scalar_ref` are untouched (a patched vendor
file would also have changed the `scalar_ref` baseline). The CMake Spike Keccak bench
(`bench_keccak_hqc<L>`, opt march) now compiles this file too, like Makefile.hw's.

Re-timed on the Zkt-safe march (session z1, `data/k3/summary-z1.md`, 5 rounds):

| KEM vs SHIPPED | L128 | L192 | L256 |
|---|---|---|---|
| T1 `scalar_zb` | −10.2% | −7.0% | −6.1% |
| T2 `vector_rvv` | −7.8% | −5.8% | −5.0% |
| T3 `vector_zvk` | −5.2% | −4.6% | −3.8% |

Keccak bench: T1 −19.9 / −14.9 / −15.4%, T2 −16.6 / −16.7 / −14.9%, T3 −16.7 / −16.5 / −14.9%.

Checks on the promoted file:
- Same code as the timed KWS: RISC-V cross GCC 15.2 at `rv64gc_zbc`, `rv64gcv_zbc_zba`,
  `rv64gcv_zbc_zba_zvbc_zvbb` and native x86 GCC give identical disassembly for
  `fips202_zbb.c` and `fips202_opt.c` + KWS flags; on the K3, Makefile.hw builds with the
  promoted file (copied to a scratch path, `KEM_KECCAK_SOURCES=`) have `.text` identical to
  the timed `T*_KWS` binaries (18 of 18: 3 tiers × 3 levels × kem/keccak).
- Spike (fresh `build/spike-kws`, GCC toolchain): all 33 KATs pass; `run_ct_trace.sh --level all`
  PASS for scalar_zb, vector_rvv and vector_zvk (36 of 36).
- `check_zvkt.py --scalar`: scalar_zb clean. vector_rvv/vector_zvk report 4 `sh1add` in
  `compute_generator_poly` (Reed–Solomon); the pre-promotion wrapper gives the same 4 with
  the local GCC 15.2, so it is not from this change (CI's allowlist targets GCC 16.1). The
  word-wise code's Zba address arithmetic is already allowlisted.
- K3 dudect (above) ran on the same code.

## Follow-up (2026-12-11): GCC options for the permutation (sessions r1/r2)

`data/k3/summary-r.md`. Question: can other GCC options remove the remaining spills of the
shipped C permutation (100 stack ops at T1, 82 at T2)?

- `sweep_ra.sh` (+ `sweep_ra_sets.txt`) compiles `fips202_opt.c` on the K3 per flag set
  and counts the permutation's stack ops, in total and inside the round loop (which runs
  12 times per call). KWS: T1 100 / 60 in the loop, T2 82 / 40.
- No register-allocator or middle-end option gets below 40 in the loop (IRA
  algorithm/region/pressure options, `-fno-ivopts`, `-fno-tree-pre`, `-O1/-O2/-Os`,
  `-fsched-pressure` variants, selective scheduling, and their combinations). The 25 lanes
  plus theta temporaries do not fit the 28 allocatable GPRs; 40 is GCC's floor here.
- **The tune is the T1 switch.** `-mtune=rocket`, `sifive-7-series`, `sifive-p600-series`,
  `thead-c906` or `size` bring T1 to 82 / 40, the T2 code size (`spacemit-x60` and
  `generic-ooo` behave like the default `spacemit-x100`). New switch `KECCAK_PERM_TUNE`
  puts the tune into the permutation's own `target("arch=+zbb;tune=...")`; same code as the
  command-line flag, and 82 stack ops survive T1 LTO in the linked binaries.
- K3, 5 rounds (r2), KWSR (`tune=rocket`) vs KWS: T1 KEM **−0.49 / −0.68 / −1.22%**, T2 KEM
  +0.16 / −0.19 / −0.14% (noise; T2 already had 40). KWS6 (`sifive-p600-series`) is within
  0.1 point of KWSR. The T1 keccak bench is −0.1 / −1.9 / **+2.5%**: slower at L256 in
  every round, while the T1 KEM at L256 gains most; probably a layout effect in that bench
  binary, not investigated.
- Verdict: **not promoted** (2026-12-11). The gain is T1 only, at most 1.2% of KEM, and it
  works around the default `spacemit-x100` cost model of one GCC build (Bianbu 15.2), forcing
  an in-order core's tune on an out-of-order core; another compiler or GCC version may not
  show the gap at all, and one T1 bench (keccak L256) gets slower. Not worth a promotion round
  (KAT, CT trace, dudect) or the explanation in the thesis. The result that stays: GCC options
  cannot take the C permutation below 40 stack ops per two-round loop iteration; going further
  needs a register-resident asm permutation (the PQRV asm without `gp`/`tp`).

## Next

1. Re-check the Makefile.hw LTO default for Tier 1 on the K3 (LTO=0 was faster
   in 16 of 18 KEM pairs here).

## Data

- Tracked: `data/k3/dudect/*.txt` (18 dudect logs), `data/k3/summary-z1.md` (KWS vs SHIPPED,
  Zkt-safe march, 3 tiers), `data/k3/summary-k1.md` (all configs, T1 keccak bench + T1/T2 KEM),
  `summary-k2.md` (T1/T2 × LTO on/off, SHIPPED/KW/KWU; the cause analysis),
  `summary-k3.md` (adds KS/KWS), `summary-r.md` (per-function tune: compile sweep + r2 timing).
- Archived: `~/Thesis/archive/keccak-scalar-opt-raw-2026-12-10.tar.gz`, the whole `data/` tree
  as of session k3 (995 files: `raw-k1` 240 CSVs, `raw-k2` 360 CSVs + `campaign-keccak-k2.log`,
  `raw-k3` 390 CSVs + `campaign-keccak-k3.log`, and the three summaries).
- Archived: `~/Thesis/archive/keccak-scalar-opt-raw-2026-12-11.tar.gz`, session z1
  (`raw-z1`: 180 CSVs + `campaign-kws-z.log`).
- Archived: `~/Thesis/archive/keccak-scalar-opt-raw-r-2026-12-11.tar.gz`, sessions r1/r2
  (332 entries: `raw-r1/data-kws-r1` 120 CSVs, `raw-r2/data-kws-r2` 180 CSVs, the two
  `campaign-kws-r*.log`, plus the tracked summaries and dudect logs).
  Regenerate: `tar xzf …-r-2026-12-11.tar.gz -C experiments` then
  `summarize_k3.py experiments/EXP-keccak-scalar-opt/data/k3/raw-r2/data-kws-r2`.
- Regenerate the tables:
  `tar xzf ~/Thesis/archive/keccak-scalar-opt-raw-2026-12-10.tar.gz -C experiments` then
  `experiments/EXP-keccak-scalar-opt/summarize_k3.py experiments/EXP-keccak-scalar-opt/data/k3/raw-k2`
  (or `raw-k1`, `raw-k3`; for z1 use the 2026-12-11 archive and `raw-z1`). `scripts/experiments/summarize_k3.py` does not handle the `keccak` op.
