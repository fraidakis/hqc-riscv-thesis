# EXP-rm-rvv-batch: RVV RM(1,7) decoder batched across codewords (Tiers 2/3)

Date: 2026-12-11. Platforms: SpacemiT K3 X100 (cloudv, core 7, GCC 15.2) and Spike (KAT, CT trace,
check_zvkt).

## Hypothesis

After the RS/RM promotions of 2026-12-11 (EXP-rs-msg-only, EXP-rm-swar), the Tier 2 decoder is no
faster than Tier 1: K3 decode bench (RM + RS) 119.1k / 164.1k / 289.0k cycles for `vector_rvv` vs
126.8k / 163.2k / 326.3k for `scalar_zb` (EXP-rs-msg-only session r1). The vector decoder retires
5x fewer instructions, so it is latency-bound, not instruction-bound.

The shipped `src/decode/reed_muller_rvv.c` vectorizes inside one codeword. Per codeword: seven
Hadamard passes of two strided `vlse16` loads, `vadd`/`vsub` and two stores, each pass depending on
the one before through memory; a 128-key peak search ending in a log2(VLMAX) `vslidedown` tree;
the expansion broadcasts one word at a time. Measured on the K3 (below): 93.5k cycles for 14.7k
instructions at L128, **IPC 0.16**, ~78% of the Tier 2 decode bench.

Vectorizing across codewords instead (one lane = one codeword, one register = one coefficient)
removes every cross-lane operation: the Hadamard stages become register `vadd`/`vsub`, and the peak
search becomes an element-wise compare + `vmerge` scan with no reduction.

## Implementation

`reed_muller_rvv_batch.c` `#include`s the per-codeword decoder (since the promotion, the snapshot
in `experiments/dropped/snapshots/reed_muller_rvv_pre_batch/`; renaming its `reed_muller_decode`
to `reed_muller_decode_shipped`), reuses its encoder and defines a new
`reed_muller_decode`. Strips of vl = VLMAX(e16, m1) codewords (16 at VLEN=256; 3/4/6 strips at
L128/192/256); scratch `T[128][vl]` int16 (row i = coefficient i of the strip).

1. **Expand + WHT index bits 0..3.** Coefficient 16g + b (g = 2·part + half) is bit b of 16-bit
   half `half` of word `part`. One strided `vlse16` per copy (stride 16·M bytes) gathers that
   half for the strip. Copies are summed nibble-wise, acc_r = Σ_c (w_c >> r) & 0x1111, so nibble q
   of acc_r is the count for b = 4q + r (≤ M ≤ 5). The 16 coefficients are extracted into 16
   registers, the four WHT stages on index bits 0..3 run in registers, and the group is stored.
2. **WHT index bits 4..6.** For each low index l: load rows l + 16k (k = 0..7), three stages, store.
3. **Peak search** in increasing row order, per lane: a = |t| (`vsra`/`vxor`/`vsub`),
   m = a > best_a, then `vmerge` of best_a, best_t and the (public) index i. Strict `>` in
   increasing i gives the vendor tie-break (smallest index). Row 0 first gets −64·M.
   out = best_i | [best_t > 0] << 7, `vncvt` to bytes, one `vse8`.

The WHT acts on each index bit separately, so splitting it into bits 0..3 and 4..6 gives the same
natural-order output as the vendor's constant-geometry passes. Every |coefficient| ≤ 128·M = 640.
No spills in the GCC 15.2 code (16 coefficient registers + 4 accumulators). VLEN-agnostic (the
shipped `hadamard_rvv` assumes VLEN ≥ 256); `RM_MAX_LANES` (64) caps the scratch.

Constant time: loop bounds, strides, shift amounts, the merged index and every address are public.
Secret data only goes through unit-stride/strided loads and stores and `vsrl`/`vsra`/`vsll`
(immediates), `vand`, `vadd`, `vsub`, `vrsub`, `vxor`, `vor`, `vmsgt`, `vmerge`, `vnsrl`: all on
the Zvkt list. No reductions, `vmv.x.s`, `vcpop` or `vmax` (not Zvkt).

| Tag | Macro | Notes |
|---|---|---|
| SHIPPED | — | `src/` as-is |
| RMB00 | `RM_BATCH=0` | wrapper calling the shipped decoder (control) |
| RMB | `RM_BATCH=1` | batched decoder |

Scripts: `cfg.sh`; `run_sim.sh TAG [LEVELS]` (Spike scratch-tree overlay on `vector_rvv` and
`vector_zvk`: KAT, polymul/KEM/decode instret, `check_zvkt.py --scalar` on the KAT ELFs, CT trace);
`eqcheck.c` (new vs shipped decoder in one TU, 6002 inputs per level, as EXP-rm-swar's);
`time_split.c` + `run_split.sh` (K3: RM shipped, RM batched and RS timed separately, perf_event);
`build_spec.sh` (`hw_build_fast.sh`; tags T1_SHIPPED, T2_SHIPPED, T2_RMB, T3_SHIPPED, T3_RMB) and
`k3_run.sh` (shared `exp_k3_time`).

## Results

### Correctness

- eqcheck on the K3 (GCC 15.2, `rv64gcv_zbc_zba`, `-fno-tree-vectorize`): **6002/6002** at
  128/192/256 (all-zero, all-one, 2000 random words, 4000 encoded words with 5-50% bit flips),
  in `run_split.sh` and again in `build_spec.sh`'s `spec_post` for T2_RMB and T3_RMB.
- `hw_build_fast.sh`: T2_SHIPPED, T2_RMB, T3_RMB byte-identical to `make -B` (decode and KEM, all
  levels).

### K3 split (run_split.sh, 2026-12-11 17:22:53-17:23:05 Athens, 3 interleaved rounds, N_ITER=1000)

Median cycles per call (instret in parentheses); round-to-round spread < 1%.

| L | RM shipped | RM batched | RM speed-up | RS `rvv` (T2) | RS `zvbc` (T3) |
|---|---|---|---|---|---|
| 128 | 93.5k (14,689) | 13.9k (10,764) | 6.7x | 25.8k (47,771) | 19.4k (21,516) |
| 192 | 134.7k (22,283) | 19.8k (15,145) | 6.8x | 29.3k (59,519) | 22.1k (24,632) |
| 256 | 218.9k (35,713) | 29.6k (22,651) | 7.4x | 72.5k (157,839) | 49.8k (51,292) |

IPC of the RM decoder goes from 0.16 to 0.77. After this change the RS decoder is the larger part of
the Tier 2/3 decode (RS `rvv` at L256: 158k instructions, 2.4x the RM cost).

### K3 decode + KEM (session r1, 2026-12-11 17:26:18-17:31:57 Athens)

`data/k3/summary-r1.md`: 5 interleaved shuffled rounds, N_ITER=1000, core 7, host otherwise idle;
round-to-round spread < 0.5% for every T2/T3 tag. Cloudv tree = HEAD 39340ce8 sources.

Decode bench (RM + RS), median cycles:

| L | T1_SHIPPED | T2_SHIPPED | T2_RMB | T3_SHIPPED | T3_RMB |
|---|---|---|---|---|---|
| 128 | 123,567 | 118,593 | **39,458** (3.01x) | 112,128 | **33,148** (3.38x) |
| 192 | 164,401 | 164,583 | **48,891** (3.37x) | 156,558 | **41,744** (3.75x) |
| 256 | 334,450 | 289,518 | **101,770** (2.84x) | 266,982 | **78,942** (3.38x) |

KEM (keypair + encaps + decaps), median cycles:

| L | T2_SHIPPED | T2_RMB | change | T3_SHIPPED | T3_RMB | change |
|---|---|---|---|---|---|---|
| 128 | 872,258 | 791,824 | **−9.2%** | 1,296,290 | 1,219,840 | **−5.9%** |
| 192 | 1,956,695 | 1,840,328 | **−5.9%** | 3,267,466 | 3,152,263 | **−3.5%** |
| 256 | 3,600,200 | 3,412,343 | **−5.2%** | 5,332,258 | 5,143,316 | **−3.5%** |

- KEM savings (80k / 116k / 188k cycles on T2) match the RM split (79.6k / 114.9k / 189.3k): the
  whole gain is the RM decoder in decaps.
- Tier 2 decode was level with Tier 1 (L192: 164.6k vs 164.4k). It is now 3.1x / 3.4x / 3.3x faster
  than Tier 1.
- Instret barely moves (decode −4.1% / −7.0% / −5.5%): the gain is IPC (0.16 → 0.77 for the RM part), as
  expected for a latency-bound kernel. Spike instret does not show it: decaps −0.2% on Spike.

### Spike (experiment overlay, 2026-12-11)

RMB on `vector_rvv`: KAT 100/100 at 128/192/256, `check_zvkt.py --scalar` PASS (3 ELFs), CT trace
L128 PASS (decaps 8 trials identical). Decaps instret RMB vs SHIPPED: `vector_rvv` 850,536 vs
851,821 (L128), 1,993,866 vs 1,997,449, 4,713,429 vs 4,720,798; `vector_zvk` 668,256 vs 669,541,
1,473,728 vs 1,477,311, 2,379,962 vs 2,387,331. The full check set was then run on the promoted
tree (below).

## Promotion (2026-12-11)

`src/decode/reed_muller_rvv.c` now holds RMB as a standalone file (encoder unchanged, the batched
decoder from `reed_muller_rvv_batch.c` without the wrapper). The per-codeword decoder is in
`experiments/dropped/snapshots/reed_muller_rvv_pre_batch/`; this experiment's wrapper, `run_sim.sh`
(SHIPPED tag), `build_spec.sh` and `k3_dudect.sh` take it from there, so the tags keep their meaning.
`reed_muller_rvv_ablation.c` (the `rm_rvv_*` decode ablations) is unchanged.

## Data

Tracked: `data/k3/summary-r1.md`, `data/k3/dudect/*.txt`. Archived: the per-round CSVs of session r1
(150 files + `campaign.log`) in `~/Thesis/archive/rm-rvv-batch-raw-2026-12-11.tar.gz`. Regenerate the
tables with `tar xzf ~/Thesis/archive/rm-rvv-batch-raw-2026-12-11.tar.gz -C experiments` and
`scripts/experiments/summarize_k3.py experiments/EXP-rm-rvv-batch/data/k3/raw-r1 --base T1_SHIPPED
--base T2_SHIPPED --base T3_SHIPPED`.

## Next steps for the Tier 2 decoder

After this change the Tier 2 decode bench is 39.5k / 48.9k / 101.8k cycles, of which RM is 13.9k /
19.8k / 29.6k and RS 25.8k / 29.3k / 72.5k (`run_split.sh`). **RS is now the larger part (65-71%)**,
and the Tier 2 RS is 1.3-1.5x slower than the Tier 3 (Zvbc) RS.

1. **Measure the RS split on the K3 first.** Extend `time_split.c` to time the four RS stages
   (syndromes, `compute_elp`, `compute_z_poly`, `compute_msg_evals` + `correct_msg_errors`) per
   tier. Spike instret says little here (see the IPC gap above); the target has to be chosen from
   K3 cycles.
2. **Inversion-free Berlekamp-Massey** (all tiers). `compute_elp` runs 2·delta iterations
   (30 / 32 / 58) and each calls `gf_inverse(d_p)` (5 `gf_mul` + 6 `gf_square`, all dependent)
   plus `gf_mul(d, ·)`, all on one dependency chain; the Zvbc decoder does the same. The
   inversion-free form (Reed-Shiozaki-Gross iBM, or RiBM) scales sigma by d_p instead, removes
   every inversion, and gives a sigma that differs by a nonzero scalar, which does not change the
   roots or the Forney quotient z/sigma_odd if z is computed from the same sigma. Must keep the
   constant-time masks of the current `compute_elp` and pass eqcheck against it (EXP-rs-msg-only's
   harness covers 0..delta+6 errors). Expected to help L256 most (delta = 29). Scalar change, so
   Tier 1 gains too.
3. **Vectorize the BM updates on Tier 2.** The sigma update (`sigma[i] ^= dd · X_sigma_p[i]`, up to
   delta+1 terms) and the discrepancy sum are scalar `gf_mul` loops. A broadcast-scalar × vector
   GF(2^8) multiply with the bit-sliced technique `compute_msg_evals` already uses (eight public
   multiples, no tables) puts each update in a few vector ops. Do this after step 2, which
   changes what is in the loop.
4. **RS syndromes on Tier 2.** `compute_syndromes_rvv` is bit-sliced Horner over n1 symbols with
   e8/m2. Check its K3 IPC in step 1 before touching it; batching the 2·delta syndromes into
   fewer, longer vectors is the analogue of this experiment if it is also latency-bound.
5. **RM: e8 for the first four WHT stages.** After index bits 0..3 every |coefficient| ≤ 16·M = 80,
   which fits int8, so stage 1 can run at e8 with twice the lanes (32 codewords per m1 register at
   VLEN=256) and widen with `vwadd`/`vwsub` (Zvkt) in the first stage-2 butterfly. Fusing the
   peak search into stage 2 (it then runs on bits 4..6, so rows must still be scanned in index
   order) would also drop 128 loads + 128 stores per strip. RM is ~35% of the Tier 2 decode now,
   so at most a few thousand cycles per call.
6. **Close-out items for this change:** dudect publish mode; a Spike KAT/CT run at VLEN=128 and 512
   (the new decoder is VLEN-agnostic, the old one assumed VLEN ≥ 256); regenerate
   `results/hardware/k3/benchmarks/components/decode/*_latest.csv` (still 2026-12-06, before the
   RS/RM promotions); update the thesis: `sec:decode-rvv` and `tab:decode-rvv-ablation` in
   `docs/thesis/chapters/07-kernel-optimization.tex` describe the per-codeword decoder (the
   `vslidedown` halving tree), and `figures/ch8-results/microbench-decode-table.tex` holds the old
   decode numbers.

## dudect (K3, 2026-12-11 17:46:57-17:58:56 Athens)

Dev mode (N_MAX 100k, |t| > 4.5 = leakage), core 7, after the host's other jobs had finished
(`k3_dudect.sh` aborts if any timing/dudect/build job runs). Logs: `data/k3/dudect/dudect_<test>_<TAG>_<L>.txt`.

| Test | What varies between the classes | Tags | Result | max \|t\| |
|---|---|---|---|---|
| `rm`: `reed_muller_decode` alone (`dudect_rm_shim.c` through the unchanged `dudect_polymul.c`) | received word: fixed vs random | T2_RMB, T3_RMB, T2_SHIPPED x 128/192/256 | 9/9 no leakage | 2.29 (T2_RMB L128, t1) |
| `kemfsk`: `crypto_kem_dec` with a fixed sk (`-DDUDECT_KEM_FIXED_SK=1`) | ciphertext: fixed vs fresh encapsulations | T2_RMB, T3_RMB x 128/192/256 | 6/6 no leakage | 1.74 (T2_RMB L256, t1) |

## Promoted code = timed code (K3)

Plain `Makefile.hw` builds of the promoted tree (`vector_rvv`/`rvv`, `vector_zvk`/`zvbc`, kem and
decode, 128/192/256) against the timed T2_RMB/T3_RMB binaries: `reed_muller_decode` has the same
instructions, order and registers (345 / 371 / 371 instructions) except two PC-relative `ld`
offsets (layout). The sets of defined functions are the same apart from the wrapper-only
`reed_muller_decode_shipped`, `hadamard_rvv`, `find_peaks_rvv` and `expand_and_sum` (the other
sources are unchanged).

## Spike on the promoted tree (2026-12-11)

HEAD 39340ce8 + this change only: KAT 6/6 (`vector_rvv`, `vector_zvk` x 128/192/256),
`check_zvkt.py --scalar` 6/6, `run_ct_trace.sh` 6/6 (polymul, keypair, encaps, decaps: identical
traces in every trial). The `reed_muller_decode sh?add` entry in `tests/ct/zkt_allowlist.txt`
(written for the per-codeword decoder's spill slots) matched nothing any more and was removed; the
check passes without it.
