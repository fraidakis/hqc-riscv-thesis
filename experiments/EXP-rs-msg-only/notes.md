# EXP-rs-msg-only: message-only RS error correction (Chien + batch-inverse Forney) on v5.0

Date: 2026-12-11. Platforms so far: Spike (KAT, instret, CT trace, eqcheck) and native x86
(eqcheck). K3 timing and dudect not done yet.

## Hypothesis

The HQC v5.1.0 reference (2026-10-26, shipped by liboqs) drops the additive FFT from the RS
decoder. It runs Chien search and Forney only at the k message positions and inverts all
denominators with one field inversion. The idea does not depend on the v5.1 field change
(0x11B, alpha = 3), so it can be backported to the v5.0 decoders without changing any output
for a successful decode:

- v5.0 `reed_solomon_decode` returns only the message bytes
  (`memcpy(msg, cdw_bytes + (PARAM_G - 1), PARAM_K)`, i.e. positions n1-k .. n1-1). Finding
  and evaluating errors at the n1-k parity positions, and at the 256-n1 field elements that are
  not codeword positions (the FFT evaluates all 2^8), is wasted work.
- Root at position p: the FFT sets `error[p]` iff sigma(alpha^{-p}) = 0
  (`fft_retrieve_error_poly`: `index = 255 - log(root)`). Chien evaluates exactly that.
- Error value: v5.0 computes e_j = z(X_j^{-1}) / prod_{k != j} (1 + X_k X_j^{-1}) over the
  roots it found. With sigma(x) = prod_k (1 + X_k x), sigma_odd(x) = x sigma'(x), so
  sigma_odd(X_j^{-1}) = prod_{k != j} (1 + X_k X_j^{-1}). Same value whenever deg sigma equals
  the number of roots (<= delta errors).
- Beyond capacity the two decoders can return different wrong messages. At KEM level that
  changes nothing unless exactly one of them returns the true message (then one accepts and the
  other rejects): only for an honest ciphertext in a decoding-failure event (DFR ~2^-128), and
  eqcheck saw no such case (below).

Expected size (Spike profiles of 2026-06-30, `results/simulation/profiling/hotspots/`): Stages
C+D (`fft*`, `compute_error_values*`, `compute_z_poly`, part of `gf_mul`/`gf_reduce`) about
1.5-3% of KEM instret. It came out larger (see results).

## Implementation

`reed_solomon_msgonly.c` `#include`s the track's shipped decoder (renaming its
`reed_solomon_decode` to `reed_solomon_decode_shipped`), reuses its syndromes, Berlekamp-Massey
and `compute_z_poly`, and replaces Stages C+D:

- Evaluate at the k public points x = alpha^{-p}, p = n1-k .. n1-1:
  sigma_even(x) = E(x^2), sigma_odd(x) = x O(x^2) (Horner in y = x^2, so sigma costs
  delta+1 multiplies, not 2 delta), and z(x) (Horner, delta multiplies). Root iff
  sigma_even ^ sigma_odd = 0.
- Batch inversion of the k values sigma_odd (zeros replaced by 1): one `gf_inverse`, 4 `gf_mul`
  per position. e = z(x) / sigma_odd(x), applied where sigma(x) = 0 and sigma_odd(x) != 0
  (as v5.1). Masks through `ct_mask_nonzero_u32`, no secret branches or addresses.
- Zeroization as shipped (`cdw_bytes`), plus the corrected-message copy.

`RS_MSGONLY`:

| Tag | RS_MSGONLY | Evaluation | Tracks |
|---|---|---|---|
| SHIPPED | — | `src/` as-is | all |
| MO00 | 0 | wrapper, decode = shipped (control) | all |
| MO | 1 | scalar `gf_mul` | all |
| MOV | 2 | RVV, bit-sliced Horner over k lanes (e8, m1, strip-mined) | `vector_rvv`, `vector_zvk` |

MOV uses the Axis A technique of `reed_solomon_rvv.c`: acc * P = XOR_k bit_k(acc) & (P alpha^k)
with eight public per-lane constants for x and eight for y, built by xtime on public data. Only
`vsll`/`vsra` by immediates, `vand`, `vxor`, `vxor.vx`, `vmv.v.x`, unit-stride loads/stores
(and `vmul` on public data, as Axis A). On `vector_zvk` it uses the same RVV code; a `vclmul`
version is not written.

Scripts:

- `cfg.sh`: tags and the variants each applies to.
- `run_sim.sh TAG [LEVELS]`: scratch-tree overlay (stubs replace
  `src/decode/reed_solomon_{scalar,rvv,zvbc}.c`, real tree untouched). It runs KAT and KEM
  instret (`exp_spike_run`) and the decode bench per variant. `CT=1` adds
  `run_ct_trace.sh`. `EQ=1` overlays `tests/bench/bench_decode.c` with `eqcheck.c` and runs it
  on Spike (shipped and new decoder in one ELF). `VARIANTS=...` restricts the variants.
- `eqcheck.c` + `run_eqcheck.sh`: native x86 (scalar track only). Per level, random messages
  RS-encoded with e = 0..delta symbol errors at distinct random positions (both decoders must
  return the message), then e = delta+1 .. delta+6 and uniform random words (reported only:
  equal outputs, and cases where exactly one decoder returns the message).
  `EQ_N` cases per error count (native default 400, Spike 40).

## Results (Spike session s1, 2026-12-11)

Tree: HEAD 5b65cde3 + the uncommitted KWS Keccak promotion (same tree for all tags), GCC
toolchain, N_ITER=1. `data/spike/summary-s1.md` has all numbers.

### Correctness and constant time

- Spike KAT 100/100: all 4 tags, all tracks they apply to, all three levels (33 runs).
- MO00 = SHIPPED + 2 instructions per decaps/decode (the extra call).
- eqcheck, Spike (`EQ=1`, 40 per error count): MO and MOV on every track and level, within
  capacity 640/680/1200 of 640/680/1200 equal and correct. Beyond capacity: equal outputs
  231/223/209 of 240, random words 37/38/34 of 40, **exactly-one-correct 0** everywhere.
- eqcheck, native x86 (MO, scalar, 400 per error count): 6400/6800/12000 within capacity;
  beyond capacity 2273/2190/2125 of 2400 equal, exactly-one-correct 0.
- Mutations caught (native, L128): dropping the root mask, dropping the final `* x` of
  sigma_odd, shifting the evaluation point by one position.
- `run_ct_trace.sh` PASS for MO (3 tracks) and MOV (2 tracks) at 128/192/256.
- `check_zvkt.py --scalar` on the KAT ELFs (128/192/256): PASS for MO (3 tracks) and MOV
  (2 tracks), no allowlist changes.

### Instret

Decaps and KEM (keypair + encaps + decaps), change vs SHIPPED:

| Track | Tag | decaps L128 | L192 | L256 | KEM L128 | L192 | L256 |
|---|---|---|---|---|---|---|---|
| `scalar_zb` | MO | −4.0% | −2.4% | −2.4% | −2.4% | −1.3% | −1.3% |
| `vector_rvv` | MO | −7.0% | −3.7% | −4.1% | −4.0% | −2.0% | −2.2% |
| `vector_rvv` | MOV | **−8.5%** | **−4.8%** | **−5.3%** | **−4.8%** | **−2.6%** | **−2.8%** |
| `vector_zvk` | MO | −5.2% | −2.4% | −4.4% | −2.9% | −1.3% | −2.4% |
| `vector_zvk` | MOV | **−7.2%** | **−4.0%** | **−6.7%** | **−4.1%** | **−2.2%** | **−3.7%** |

Decode bench (RM + RS, one call), SHIPPED / new:

| Track | Tag | L128 | L192 | L256 |
|---|---|---|---|---|
| `vector_rvv` | MO / MOV | 1.93x / 2.40x | 1.87x / 2.48x | 1.79x / 2.34x |
| `vector_zvk` | MO / MOV | 1.75x / 2.51x | 1.53x / 2.39x | 1.78x / 3.04x |
| `scalar_zb` | MO | 1.12x | 1.10x | 1.13x |

- The Tier 1 decode-bench ratio understates the change: `exp_spike_run` build dirs compile the
  decode bench at the default `HQC_DECODE_BENCH_MARCH` (`rv64gcv_zbc_zba_zvbc_zvbb`), not the
  `scalar_zb` march, and the bench is dominated by the RM decoder (EXP-rm-swar). Use the
  decaps numbers for Tier 1 (−87k / −113k / −225k instructions).
- On Tier 3 the change also replaces the BFS Zvbc FFT and the Zvbc Forney that the thesis
  presents (`sec:decode-zvbc-bm-forney`); MOV beats them by ~1.5-3x on the decode bench.
- The relative gain is smallest at L192 on every track (not investigated; the absolute
  decaps saving is between L128's and L256's).

## Combined with EXP-rm-swar (Spike session s2, 2026-12-11)

Tier 1 only: EXP-rm-swar replaces the RM decoder, this experiment RS Stages C+D. `run_sim.sh`
with `RM_TAG=RMSP` applies both overlays in one tree. Same tree as s1; all four configs KAT
100/100 and CT trace PASS at all levels, eqcheck as in s1. `data/spike/summary-s2.md`.

| `scalar_zb` decaps instret | L128 | L192 | L256 |
|---|---|---|---|
| SHIPPED | 2,171,692 | 4,775,580 | 9,302,382 |
| RMSP (EXP-rm-swar) | −314,470 (−14.5%) | −477,538 (−10.0%) | −767,490 (−8.3%) |
| MO | −87,386 (−4.0%) | −113,189 (−2.4%) | −224,521 (−2.4%) |
| **RMSP + MO** | **−401,856 (−18.5%)** | **−590,727 (−12.4%)** | **−992,011 (−10.7%)** |
| KEM, RMSP + MO | −11.0% | −6.8% | −5.8% |

- The savings add exactly: combined = RMSP + MO to the instruction at every level (the two
  changes touch disjoint code).
- RMSP saves more on today's tree than in EXP-rm-swar's own session (−314k vs −287k at L128;
  that session predates the Zkt-safe march).

## K3 setup (2026-12-11)

`build_spec.sh` (for `hw_build_fast.sh`) and `k3_run.sh` (shared `exp_k3_time` loop). Tags
`T1_SHIPPED T1_RMSP T1_MO T1_MORMSP T2_SHIPPED T2_MOV T3_SHIPPED T3_MOV`, kinds `decode kem`,
N_ITER=1000, N_WARMUP=50, `BUILD_ROOT=build-rsmo`.

- MO/MOV are built with `RS_KEEP_SHIPPED=0`: the wrapper makes the shipped RS decoder static,
  GCC drops it with its FFT/Forney helpers, and the FFT source is not linked (`nm`: no `fft*`
  symbols in the MO/MOV KEM binaries, 2-5 in the shipped ones). The timed layout is the one a
  promotion would ship. T1_RMSP is built exactly as in EXP-rm-swar.
- The cloudv copy was checksum-identical to the local tree (src, vendor, tests/bench,
  Makefile.hw, shared scripts, EXP-rm-swar files) before the build, i.e. the same state as
  Spike sessions s1/s2 (HEAD 5b65cde3 + uncommitted KWS).
- Build 2026-12-11 13:56 (Athens), 89 s: 48 binaries; `spec_post` native eqchecks on the K3
  (GCC 15.2, track marches, 200 per error count) all OK: RS MO track 0, MOV tracks 1 and 2,
  within capacity 3200/3400/6000, exactly-one-correct 0; RM (EXP-rm-swar eqcheck) 6002/6002.
  `make -B` identity: T1_SHIPPED, T1_MORMSP, T2_MOV, T3_MOV byte-identical at all levels.
- Run (on cloudv, from `~/hqc-tier1-opt`, after the busy check):
  `nohup experiments/EXP-rs-msg-only/k3_run.sh 5 > campaign-rsmo.log 2>&1 &`, then
  `scripts/experiments/summarize_k3.py data-rsmo --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED`.

## Results: K3 X100 (session r1, 2026-12-11)

`data/k3/summary-r1.md`: 5 interleaved rounds, 14:01-14:10 (Athens), host load 2.3-3.4,
round-to-round spread mostly < 1% (T1_SHIPPED/T1_MO decode min-max ~8%). Change vs the tier's
SHIPPED:

| Tag | KEM L128 | L192 | L256 | decode L128 | L192 | L256 |
|---|---|---|---|---|---|---|
| T1_RMSP (EXP-rm-swar) | −9.4% | −7.8% | −5.1% | 1.72x | 1.70x | 1.86x |
| T1_MO | −1.9% | −2.1% | −2.3% | 1.12x | 1.11x | 1.11x |
| **T1_MORMSP** | **−11.6%** | **−9.1%** | **−6.6%** | **2.09x** | **2.14x** | **2.31x** |
| **T2_MOV** | **−3.8%** | **−2.3%** | **−2.7%** | **1.31x** | **1.32x** | **1.39x** |
| **T3_MOV** | **−2.5%** | **−1.1%** | **−1.6%** | **1.26x** | **1.22x** | **1.32x** |

- **T1 combined:** −125k / −238k / −341k KEM cycles. Sum of the separate gains:
  −122k / −259k / −382k. Additive at L128, ~10% less than the sum at L192/L256 (in instret it
  was exactly additive, so this is a cycle effect, e.g. LTO inlining/layout; not investigated).
- **Cycles gain less than instret on the vector tiers.** T3_MOV decode: instret 2.62x fewer
  (90.9k → 34.7k at L128), cycles 1.26x. The bit-sliced vector Horner retires few
  instructions per cycle on the X100, and the remaining decode time is mostly the RM decoder.
  T2_MOV KEM −3.8% vs −4.8% Spike, T3_MOV −2.5% vs −4.1% (L128).
- MO alone on T1: −1.9 to −2.3% KEM (Spike −1.3 to −2.4%).
- Absolute decode savings per call (cycles, L128/192/256): T1 MO 29k / 34k / 76k, T2 MOV
  37k / 52k / 112k, T3 MOV 30k / 35k / 86k.

## dudect (K3, session d1, 2026-12-11)

Dev mode (N_MAX 100k, batch 5k, |t| > 4.5 = leakage), core 7, 14:20:50-14:58:54 (Athens), host
load 2.3-3.4, `k3_dudect.sh` (builds on CPUs 0-6 first, aborts if the host is busy). Logs:
`data/k3/dudect/dudect_<test>_<TAG>_<L>.txt` (each prints its PRNG seed for replay). Build flags
as the timed binaries (track march, `-fno-tree-vectorize`, T1 LTO, `RS_KEEP_SHIPPED=0`).

| Test | What varies between the classes | Tags | Result | max \|t\| |
|---|---|---|---|---|
| `rs`: `reed_solomon_decode` alone (`dudect_rs_shim.c` through the unchanged `dudect_polymul.c`) | error pattern on a fixed codeword: class A one fixed pattern, class B errors where `a[i] < 256 delta / (2 n1)` with random nonzero values (mean delta/2 errors; 0.15% beyond capacity, checked natively) | T1_SHIPPED, T1_MO, T2_SHIPPED, T2_MOV, T3_SHIPPED, T3_MOV x 128/192/256 | 18/18 no leakage | 2.16 (T3_MOV L192, t2) |
| `kemfsk`: `crypto_kem_dec`, fixed sk (`-DDUDECT_KEM_FIXED_SK=1`) | fixed vs fresh ciphertext | T1_SHIPPED, T1_MORMSP, T2_SHIPPED, T2_MOV, T3_SHIPPED, T3_MOV x 128/192/256 | 18/18 no leakage | 3.10 (T1_MORMSP L192, t1) |

- The shim builds the received word with masks only (`ct_barrier_u32`) and re-encodes the fixed
  message in every call, so both classes run the same shim code; the shipped decoders through
  the same shim pass too.
- Largest |t| per new tag (t1/t2 over levels): `rs` T1_MO 0.96, T2_MOV 1.42, T3_MOV 2.16;
  `kemfsk` T1_MORMSP 3.10, T2_MOV 1.69, T3_MOV 1.17. Shipped: `rs` <= 1.26, `kemfsk` <= 2.00.
- Caveats as in `tests/ct/dudect/README.md`: shared host, no root/governor control, no
  positive control, dev-mode sample count (no publish-mode 10M run). The stock KEM harness (fresh
  keys) was not run: it flags the shipped code through the keygen sampler (EXP-rm-swar).

## Promotion (2026-12-11)

Promoted together with EXP-rm-swar RMSP:

| Track | RS (this experiment) | RM | Files |
|---|---|---|---|
| `scalar_zb` | MO (scalar `gf_mul` Horner) | RMSP | `src/decode/reed_solomon_scalar.c`, `src/decode/reed_muller_scalar.c` |
| `vector_rvv` | MOV (RVV bit-sliced Horner) | unchanged | `src/decode/reed_solomon_rvv.c` |
| `vector_zvk` | MOV | unchanged | `src/decode/reed_solomon_zvbc.c` |

- **Code.** Each RS file keeps its syndromes, Berlekamp–Massey and `compute_z_poly` and replaces
  `compute_roots` + `compute_error_values(_zvbc)` + `correct_errors` with `compute_msg_evals`
  and `correct_msg_errors` (the wrapper's `rsm_eval_msg` / `rsm_correct`, switches resolved).
  The function order is the same as in the timed wrapper builds. `src/decode/fft_zvbc.c` was
  removed; no optimized track links an FFT any more (CMake `FFT_SOURCES` / `VARIANT_FFT_SOURCES`
  and Makefile.hw). The vendor `fft.c` is now linked only with the vendor `reed_solomon.c`
  (`scalar_ref` and the `rm_rvv_*` decode ablations). The FFT entries of
  `tests/ct/zkt_allowlist.txt` were removed (they matched nothing any more).
- **Snapshots:** `experiments/dropped/snapshots/reed_solomon_pre_msgonly/` (the three RS files
  and `fft_zvbc.c`) and `reed_muller_scalar_pre_swar/`.
- **Harness from this date.** `reed_solomon_msgonly.c` includes the snapshot as its "shipped"
  base by default, and `build_spec.sh`, `k3_dudect.sh` and `run_eqcheck.sh` take all
  pre-promotion decoder sources from the snapshots, so every tag (SHIPPED included) still
  builds what r1/d1 measured. Plain Makefile.hw now builds the promoted code. `run_sim.sh`
  needs the pre-promotion CMake wiring for non-SHIPPED tags: it refuses on the promoted tree
  and its header shows how to run it from a worktree of the commit before the promotion.
- **Checks on the promoted code:**
  - K3 (GCC 15.2, plain `make -f Makefile.hw`, 15:20 Athens): all 9 KEM binaries and the 6
    T2/T3 decode benches have `.text` byte-identical to `build-rsmo/T1_MORMSP`, `T2_MOV` and
    `T3_MOV`. The 3 T1 decode benches differ only by the wrapper's unused old RM functions
    (`expand_and_sum`, `hadamard`, `find_peaks`, `reed_muller_decode_shipped`, kept because the
    decode bench has no LTO); every decoder function is the same after normalizing PC-relative
    operands. So the r1 timings and d1 dudect results apply to the shipped code.
  - Native x86 eqcheck, promoted `reed_solomon_scalar.c` vs the snapshot in one binary:
    6400/6800/12000 within capacity, beyond-capacity outputs as before, `exactly_one_ok` 0.
    Promoted `reed_muller_scalar.c` vs its snapshot: 6002/6002 per level.
  - Spike (`run_sim.sh SHIPPED` on the promoted tree, CT=1): KAT 9/9, CT trace 9/9,
    `check_zvkt.py --scalar` 9/9.

    | decaps instret | L128 | L192 | L256 |
    |---|---|---|---|
    | `scalar_zb` | 1,769,638 (−18.5%) | 4,188,761 (−12.3%) | 8,310,746 (−10.7%) |
    | `vector_rvv` | 935,719 (−8.5%) | 2,245,666 (−4.6%) | 4,662,664 (−5.3%) |
    | `vector_zvk` | 669,541 (−7.2%) | 1,477,311 (−4.0%) | 2,387,331 (−6.7%) |

    Percentages are against s1's SHIPPED. The numbers are within 0.2% of s1/s2's MO+RMSP/MOV,
    but not equal (largest at L192: +3.9k / +3.8k on the two tracks with the scalar
    `compute_elp`). Most likely cause, not checked: the Spike wrapper builds used
    `RS_KEEP_SHIPPED=1`, so the old decoder stayed linked and the shared helpers had two
    callers, which changes GCC's inlining. The K3 builds used `RS_KEEP_SHIPPED=0`, hence the
    identical `.text` above.
  - `HQC_DECODE_IMPL=zvbc_BD` and `rm_rvv_EHP` still configure and link. `zvbc_BD` now builds
    the same RS decoder as `zvbc`. The pre-promotion Zvbc decode ablation
    (`results/reports/ablation/decode_zvbc.md`) is historical.

## Next

1. Thesis/deck: the Stage C description (FFT root finding), the Forney stage and the Zvbc
   decode ablation table describe code that is no longer shipped. The decoder, decaps and KEM
   numbers in the results chapter and the `*_latest.csv` files predate this promotion.
2. Optional: a `vclmul` evaluation for `vector_zvk`, or an RVV variant with fewer dependent
   bit-slices: MOV retires few instructions per cycle on the X100 (r1).
3. dudect publish mode (10M) on the shipped code, if wanted for the paper.

## Data

- Tracked: `data/spike/summary-s1.md` (all tags and tracks: KAT, instret, CT, eqcheck),
  `data/spike/summary-s2.md` (Tier 1 with EXP-rm-swar RMSP), `data/k3/summary-r1.md` (K3
  decode + KEM tables).
- Archived: `~/Thesis/archive/rs-msg-only-raw-2026-12-11.tar.gz`, the whole `data/` tree as of
  session r1 (244 files: `k3/raw-r1` 240 CSVs + `campaign-rsmo.log`, and the three summaries).
- Archived (session d1): `~/Thesis/archive/rs-msg-only-raw-dudect-2026-12-11.tar.gz`, the
  whole `data/` tree after d1 (76 files: `k3/raw-dudect` 36 per-batch dudect CSVs +
  `campaign-rsmo-dudect.log`, the 36 tracked logs and the three summaries).
- Tracked (d1): `data/k3/dudect/*.txt` (36 dudect logs).
- Regenerate the K3 tables:
  `tar xzf ~/Thesis/archive/rs-msg-only-raw-2026-12-11.tar.gz -C experiments` then
  `scripts/experiments/summarize_k3.py experiments/EXP-rs-msg-only/data/k3/raw-r1 --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED`.
  The Spike summaries are regenerated by the `run_sim.sh` commands they list (non-SHIPPED tags
  on a worktree of the commit before the promotion, see `run_sim.sh`).
