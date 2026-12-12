# EXP-rs-ibm: RS decoder stage split on the K3, inversion-free Berlekamp-Massey

Date: 2026-12-11. Platform: SpacemiT K3 X100 (cloudv, cores 3/7, GCC 15.2), Spike. Follows the
"Next steps" of EXP-rm-rvv-batch: after the batched RM decoder, RS is 65-71% of the Tier 2/3
decode bench. **Promoted 2026-12-11** (RS_IBM=2 on every tier; see Promotion).

## Hypothesis

1. Spike instret cannot show where the RS time goes (the RM batch changed IPC, not instret), so
   time the RS stages on the K3 first: syndromes, Berlekamp-Massey (`compute_elp`),
   `compute_z_poly`, `compute_msg_evals`, `correct_msg_errors`.
2. Inversion-free Berlekamp-Massey (all tiers). `compute_elp` runs 2·delta iterations
   (30 / 32 / 58), each with a `gf_inverse(d_p)` of 11 dependent multiplies/squarings.

## Harness

- `time_rs_stages.c`: `#include`s one track's RS file (`RS_SRC`, `RS_TRACK` 0 scalar / 1 rvv /
  2 zvbc) and times each static stage in its own noinline wrapper, on a received word with
  delta symbol errors, plus the whole `reed_solomon_decode` and an empty wrapper. Samples of 16
  back-to-back calls (perf_event), 301 samples, median. The staged pipeline and the full decode
  must both return the message (checked before timing). `PROBE_NOINV=1` makes `gf_inverse` a
  no-op that keeps the dependency (upper bound of removing the inversions; output check skipped).
- `run_rs_stages.sh` (K3, repo-copy root): builds per level x track x variant off the timing
  cores with the Makefile.hw decode marches, then ROUNDS shuffled rounds on core 7.
  `VARS="ship=<dir> ibm2=experiments/EXP-rs-ibm/src"` + `CFG_ibm2=-DRS_IBM=2` interleaves
  variants in the same rounds (default ship dir: the pre-promotion snapshot); `EXTRA=-flto`
  builds as the scalar KEM does. Aborts if the host is busy, rechecked before every round.
- `summarize_stages.py [--compare[-only] BASE] split.csv...`: markdown tables.
- `eqcheck.c` + `eq_tu.c` + `run_eqcheck.sh ["TRACKS"] ["LEVELS"]`: each decoder file is built as
  its own TU with its static `compute_elp`/syndromes exposed; the experiment BM against the
  shipped one on the same syndromes (sigma array and degree must be equal: all-zero, each single
  nonzero position, leading-zero runs, uniform random, and the syndromes of real received words
  with 0..delta+6 errors), and the full decode (equal outputs; equal to the message up to delta
  errors). Reference: `SHIP` (default the pre-promotion snapshot,
  `experiments/dropped/snapshots/reed_solomon_pre_ibm/`). Scalar runs on x86 too (through the
  software clmul fallback); rvv/zvbc on the K3.
- `run_sim.sh [RS_IBM] [LEVELS]` (Spike, scratch tree): KAT, `check_zvkt.py --scalar`, KEM and
  decode instret, CT trace, per variant and level. RS_IBM=0 = src/ as is (the promoted code).
- `build_spec.sh` (`hw_build_fast.sh`; tags T1_SHIPPED T1_IBM2 T2_SHIPPED T2_IBM2 T3_SHIPPED
  T3_IBM1 T3_IBM2, SHIPPED = the snapshot), `k3_run.sh` (shared `exp_k3_time`),
  `k3_dudect.sh` (TGT=rs through EXP-rs-msg-only's `dudect_rs_shim.c`, TGT=kemfsk).

## Implementation (`src/reed_solomon_{scalar,rvv,zvbc}.c`, copies of `src/decode/`)

`RS_IBM` selects the BM (default 1). RS_IBM=2 is `compute_elp_zbc` in `src/rs_elp_zbc.h`, shared
by the three files (each names its BM in `RS_ELP`):

| RS_IBM | sigma update | discrepancy | inversions |
|---|---|---|---|
| 0 | shipped: `sigma[i] ^= (d / d_p) · X_sigma_p[i]`, i ≥ 1 | `S[mu+1] + Σ gf_mul(sigma[i], S[mu+1-i])` | one per iteration |
| 1 | `sigma[i] = d_p·sigma[i] + d·X_sigma_p[i]`, i ≥ 0, `gf_mul` | the sum now includes `sigma[0]·S[mu+1]` | one at the end |
| 2 | as 1, Zbc `clmul` of both products, one reduction | XOR of unreduced `clmul` products, one reduction | one at the end |
| 3 | shipped (with the inversion) | as 2 (control: lazy reduction without iBM) | one per iteration |

The zvbc file has 0/1/2: for 1, the `vclmul.vx` SAXPY takes both products and one Barrett
reduction, `sigma[0]` is scaled by a scalar `gf_mul`, the normalization is one more vector pass;
2 is the shared scalar `compute_elp_zbc`.

Without Zbc (only the software-`gf_mul` decode-bench baseline, `run_bench.sh --decode ref`, and
host builds), `rs_elp_zbc.h` uses a 16-step masked software carry-less multiply; a Zbc build
never sees it, so the timed binaries do not depend on it.

Why the output is bit-exact: with c = the product of the d_p saved so far (all nonzero; d_p
starts at 1 and only takes nonzero d), the iBM keeps Λ = c·σ at every step (same masks, same
degree bookkeeping), so `sigma *= sigma[0]^-1` at the end gives the shipped sigma for every input,
not only decodable ones. Everything after `compute_elp` is unchanged.

Lazy reduction: a product of two field elements, and any XOR of such products, has degree ≤ 14;
the Zvbc decoder's single-pass Barrett with μ = 0x11D (`q = clmul(clmul(x >> 8, P) >> 8, P)`,
`r = (x ^ q) & 0xFF`) is exact for all 32,768 15-bit inputs (checked exhaustively). All operands
are reduced elements (< 256), so no masking before `clmul`.

Constant time: loop bounds depend only on mu (public); the masks and the `volatile` mask12 are the
shipped ones; `clmul` is in Zkt. Checked: Spike CT trace, `check_zvkt.py --scalar`, dudect on
the K3 (below).

## Results

### Correctness

`run_eqcheck.sh`, EQ_N=1000 on the K3 (2026-12-11 19:35:58-19:36:52 and 19:40:51-19:42:19
Athens): RS_IBM 1, 2 and 3 for scalar and rvv, RS_IBM 1 for zvbc, all at 128/192/256: 0
mismatches in 24,061 / 25,065 / 38,117 BM cases and 22,000 / 23,000 / 36,000 decodes per track
and level. EQ_N=2000 on x86 (scalar, RS_IBM 1): 0 mismatches. Negative control (`-Dgf_inverse=
gf_square` in the experiment TU): mismatches reported from the first single-syndrome case.

### K3, session s1 (`data/k3/summary-s1.md`)

All runs 3 shuffled rounds, round-to-round spread ≤ 2% in most cells (≤ 5.3% in a few scalar
L192/L256 cells). Stage sums match the full decode within 0.5% (2.5% for scalar L256 without LTO), and the shipped full-RS cycles
match EXP-rm-rvv-batch's `run_split.sh` (25.0k / 29.2k / 72.0k vs 25.8k / 29.2k / 72.5k on rvv).

**Stage split, shipped decoders** (cycles per call; IPC in parentheses). Tier 1 as its KEM is
built (LTO), Tiers 2/3 without LTO:

| L | track | syndromes | BM | z poly | msg evals | correct | RS |
|---|---|---|---|---|---|---|---|
| 128 | scalar (T1) | 12,204 (3.23) | 13,852 (2.44) | 1,118 | 7,364 (1.73) | 1,150 | 35,711 |
| 128 | rvv (T2) | 3,782 (0.43) | **16,443** (2.27) | 1,378 | 1,873 (0.93) | 1,453 | 25,010 |
| 128 | zvbc (T3) | 2,942 (0.18) | **11,023** (1.11) | 1,376 | 1,875 | 1,471 | 18,728 |
| 192 | scalar (T1) | 15,906 (3.23) | 15,477 (2.45) | 1,264 | 11,043 (1.84) | 1,691 | 45,454 |
| 192 | rvv (T2) | 4,582 (0.44) | **18,874** (2.22) | 1,541 | 2,066 (1.01) | 2,030 | 29,176 |
| 192 | zvbc (T3) | 3,582 (0.18) | **11,848** (1.09) | 1,543 | 2,073 | 2,058 | 21,245 |
| 256 | scalar (T1) | 46,630 (3.22) | 42,161 (2.61) | 4,048 | 33,899 (1.46) | 2,158 | 129,096 |
| 256 | rvv (T2) | 7,311 (0.44) | **53,500** (2.40) | 4,921 | 3,526 (0.93) | 2,636 | 72,031 |
| 256 | zvbc (T3) | 11,527 (0.18) | **25,957** (0.99) | 4,956 | 3,520 | 2,665 | 48,716 |

- BM is 65 / 65 / 74% of the Tier 2 RS and 59 / 56 / 53% of the Tier 3 RS.
- The Tier 1/2 BM is **not latency-bound**: IPC 2.2-2.6, 1,250 (L128) to 2,200 (L256) instructions
  per iteration, ~25 per out-of-line `gf_mul` (call, clmul, two-round shift/XOR reduction). The
  Zvbc BM runs at IPC ~1.
- The vector syndromes are latency-bound (IPC 0.43 rvv, 0.18 zvbc: one Horner chain over n1).
  The Tier 3 syndromes at L256 (11.5k) take two sequential LMUL=8 strips.
- `-flto` (the scalar KEM build) inlines `gf_mul` into the RS file: −11 to −25% on every
  scalar-code stage. The vector KEMs and every decode bench (also `DECODE=scalar_zb`) are built
  without it.

**Inversion share** (PROBE_NOINV): ~165 cycles per inversion on every track; at most
4.3-5.5k (L128/192) and 7.7-10.3k (L256) cycles per RS, 18-40% of the BM.

**Variants, BM cycles and full-RS change against the shipped decoder** (same rounds; Tier 1 LTO,
Tiers 2/3 without):

| L | T1 ibm1 | T1 ibm2 | T1 ibm3 | T2 ibm1 | T2 ibm2 | T2 ibm3 | T3 ibm1 |
|---|---|---|---|---|---|---|---|
| 128 BM | 12,249 | **4,692** | 11,227 | 17,275 | **4,557** | 12,400 | **7,005** |
| 128 RS | −1,688 | **−9,170** | −2,702 | +846 | **−11,820** | −4,000 | **−3,990** |
| 192 BM | 13,802 | **5,175** | 12,301 | 19,633 | **5,244** | 13,276 | **7,513** |
| 192 RS | −1,470 | **−10,245** | −1,467 | +752 | **−13,608** | −5,473 | **−4,378** |
| 256 BM | 44,477 | **17,909** | 32,808 | 60,833 | **20,120** | 43,331 | **18,698** |
| 256 RS | +2,250 | **−24,372** | −9,056 | +7,332 | **−33,246** | −10,121 | **−7,227** |

(shipped BM: T1 13,859 / 15,444 / 42,254; T2 16,507 / 18,874 / 53,477; T3 11,022 / 11,870 / 25,934)

- **iBM alone (ibm1) pays only on Tier 3.** There the second product is one more `vclmul.vx` in
  the SAXPY and the inversion was on the critical path: BM −36 / −37 / −28%. On Tiers 1/2 the
  n+1 extra scalar `gf_mul`s per iteration cost as much as the inversion (T2 +0.8k / +0.8k /
  +7.3k cycles per RS).
- **iBM + lazy clmul (ibm2) wins on Tiers 1/2:** BM 2.4-3.6x faster; RS 13.1k / 15.6k / 38.8k on
  Tier 2 (was 25.0k / 29.3k / 72.0k), 26.6k / 35.1k / 104.7k on Tier 1 (was 35.7k / 45.4k / 129.0k).
  ibm3 (lazy reduction, inversion kept) gets only a third of that: once the multiplies are
  cheap, the inversion chain is what is left, so both parts are needed.
- The scalar ibm2 BM (4.6k / 5.2k / 20.1k) is faster than the Zvbc iBM (7.0k / 7.5k / 18.7k) at
  L128/192. The vector_zvk march has Zbc, so Tier 3 can use it too.

## Tier 3 BM choice (`data/k3/summary-s1.md`, last section)

zvbc decoder with RS_IBM 0 / 1 / 2, 3 rounds, 19:54:52-19:55:01 Athens. BM cycles:
11,022 / 7,005 / **3,902** (L128), 11,850 / 7,508 / **4,483** (L192), 25,928 / 18,749 /
**18,442** (L256); RS −7.1k / −7.3k / −7.6k with RS_IBM=2. The scalar Zbc BM beats the Zvbc iBM at
every level (the Zvbc one is latency-bound at IPC 0.8), so all three tiers share
`compute_elp_zbc`.

## Promotion gate

- **eqcheck (K3):** RS_IBM=2 on scalar, rvv and zvbc (and RS_IBM=3 on scalar, rvv), EQ_N=1000,
  all levels, 0 mismatches, `-Wall -Wextra` clean (19:53:18-19:54:42 Athens); again in every
  IBM tag's `spec_post` (EQ_N=200). x86: the promoted scalar decoder and RS_IBM=2, both through
  the software clmul, against the snapshot: 0 mismatches.
- **Spike (`run_sim.sh 2`):** KAT, `check_zvkt.py --scalar` and the CT trace pass for scalar_zb,
  vector_rvv and vector_zvk at 128/192/256 (18/18).
- **dudect (K3, dev, n = 100,000, 20:18-20:33 Athens, cores 3/7; `data/k3/dudect/`):** no leakage
  in 18/18: `rs` (RS decoder alone, fixed vs random error pattern) and `kemfsk` (decaps with a
  fixed sk) for T1_IBM2, T2_IBM2, T3_IBM2 at all levels; max |t| 3.03 (kemfsk T3 L128).
- **hw_build_fast:** T1_SHIPPED, T1_IBM2, T2_IBM2, T3_IBM2 byte-identical to `make -B`.

### K3 campaign c1 (`data/k3/summary-c1.md`; 5 rounds, cores 3/7, 19:58:45-20:03:35 Athens)

Decode bench (RM + RS), median cycles; spread ≤ 0.5% for T2/T3, ≤ 4% for T1. All tiers are built
without LTO, including T1, whose KEM uses LTO (see below):

| L | T1 SHIPPED → IBM2 | T2 SHIPPED → IBM2 | T3 SHIPPED → IBM2 (IBM1) |
|---|---|---|---|
| 128 | 124,680 → 113,627 (−8.9%) | 39,140 → **26,682 (−31.8%)** | 33,173 → **25,763 (−22.3%)** (29,383) |
| 192 | 167,154 → 149,762 (−10.4%) | 49,236 → **38,047 (−22.7%)** | 41,759 → **37,162 (−11.0%)** (37,887) |
| 256 | 330,136 → 297,090 (−10.0%) | 101,554 → **66,210 (−34.8%)** | 78,786 → **70,456 (−10.6%)** (72,657) |

KEM (keypair + encaps + decaps), median cycles:

| L | T1 SHIPPED → IBM2 | T2 SHIPPED → IBM2 (HEAD tree) | T3 SHIPPED → IBM2 |
|---|---|---|---|
| 128 | 957,931 → 946,703 (−1.2%) | 792,370 → 780,273 (−1.5%) | 1,215,466 → 1,211,506 (−0.3%) |
| 192 | 2,381,634 → 2,378,709 (−0.1%, ranges overlap) | 1,840,103 → 1,830,254 (−0.5%) | 3,153,693 → 3,149,249 (−0.1%) |
| 256 | 4,863,743 → 4,843,293 (−0.4%, ranges overlap) | 3,408,706 → 3,372,451 (−1.1%) | 5,140,903 → 5,133,757 (−0.1%) |

- The Tier 2 KEM saving equals the decode-bench saving (−12.1k / −9.8k / −36.3k on the HEAD tree;
  −14.0k / −11.2k / −35.4k in c1).
- **Tier 1 decode bench vs KEM: different builds.** The decode bench builds Tier 1 without LTO,
  the KEM with it (−11 to −25% on every scalar RS stage), so the bench overstates Tier 1's RS and
  its saving (−11.1k / −17.4k / −33.0k). The right prediction for the Tier 1 KEM is the LTO stage
  split: −9.2k / −10.2k / −24.4k. Against that, L128 (−11.2k) and L256 (−20.5k) roughly match;
  only L192 (−2.9k) stays low, and its ranges overlap. Compare Tier 1 KEM numbers only with LTO
  RS numbers.
- Tier 3 (no LTO on either side) still saves less in the KEM than in the bench (L128: −4.0k vs
  −7.4k). Not explained yet; in decaps the RS decoder runs once between polymul and Keccak,
  cold, while the benches call it in a warm loop.
- Tier 2 decode is now faster than Tier 3 at L256 (66.2k vs 70.5k): its bit-sliced syndromes
  (7.3k) are cheaper than the Zvbc ones (11.5k, two sequential LMUL=8 strips).
- **Tier 2 KEM and the cloudv tree:** `~/hqc-tier1-opt` held an uncommitted Tier 2 polymul (the
  `HQC_RVV_VPIPE` software-pipelining candidate with threshold 27, mtime 17:18 Athens, not in
  any commit), so c1's T2 KEM rows use it for both tags. The T2 KEM was re-timed on a HEAD copy
  (`~/hqc-rsibm-promoted` = HEAD d528a486 + the promoted `src/decode`; 5 rounds, 21:09:15-21:10:17
  Athens; `data/k3/summary-t2head.md`); the table above uses those numbers. Every T1 and T3
  binary of c1 and the T2 decode benches are byte-identical to plain Makefile.hw builds of that
  HEAD copy.

## Promotion (2026-12-11)

- `src/decode/rs_elp_zbc.h` (new): `compute_elp_zbc` (RS_IBM=2), `rs_clmul`, `rs_reduce`, the
  software fallback.
- `src/decode/reed_solomon_{scalar,rvv,zvbc}.c` call `compute_elp_zbc`; their own BM is gone
  (scalar/rvv `compute_elp`; zvbc `compute_elp_zvbc` with `gf_reduce_vec_u64m4` and the
  `ct_xor_acc_*` helpers, which only it used). Pre-change copies:
  `experiments/dropped/snapshots/reed_solomon_pre_ibm/`; this experiment's SHIPPED tags, eqcheck
  reference and `run_rs_stages.sh` default take them from there, so the tags keep their meaning.
- Promoted code = timed code: plain Makefile.hw builds of HEAD + the promotion are byte-identical
  to the timed T1_IBM2, T3_IBM2 (decode + KEM) and T2_IBM2 (decode) binaries, all levels; the T2
  KEM differs only through the cloudv polymul above and was re-timed.
- Spike on the promoted tree (`run_sim.sh 0`, the `src/` files as they are): KAT, `check_zvkt.py
  --scalar` and CT trace pass for scalar_zb, vector_rvv and vector_zvk at all levels (18/18).

## Next steps

1. **Close-out:** thesis text (`07-kernel-optimization.tex` §"Vector-Crypto Path: Zvbc RS",
   stages B+D, and `10-conclusions.tex` describe the Zvbc BM); regenerate
   `results/hardware/k3/benchmarks/components/decode/*_latest.csv`; dudect publish mode.
2. **Why Tier 3 gains less in the KEM than in the decode bench** (cold-code effect in decaps?):
   a decaps-only split would tell. Tier 1's gap is mostly the LTO mismatch (see c1). Any
   Tier 1 RS work (item 4) should be timed with `EXTRA=-flto`.
3. **RS syndromes (plan item 4):** latency-bound (IPC 0.43 rvv, 0.18 zvbc). After this change they
   are the second-largest Tier 2/3 RS stage after the BM at L128 (3.8k / 2.9k of 13.1k / 11.6k;
   BM 4.6k / 3.9k) and, on Tier 3 at L256, 11.5k of 41k. Split the Horner chain into independent chains; on Tier 3 interleave the
   two LMUL=8 strips at L256. **Superseded by EXP-rs-lazy-vec** (promoted 2026-12-12): Tiers 2/3 now
   use the Tier 1 packed-clmul syndromes (decode −17 to −24%).
4. **Lazy-reduction clmul elsewhere:** `compute_z_poly` (all tiers, 1.1-4.9k), and on Tier 1 the
   syndromes (12.2k / 15.9k / 46.6k, IPC 3.2, one `gf_mul` per term) and message evaluations
   (7.4k / 11.0k / 33.9k): likely larger for Tier 1 than this change. **Done for Tier 1 in
   EXP-rs-lazy** (promoted 2026-12-12: KEM −2.1 / −1.3 / −1.9%); Tiers 2/3 in EXP-rs-lazy-vec.
5. **Vectorizing the BM updates on Tier 2 (plan item 3): dropped.** The scalar Zbc BM beats the
   Zvbc-vectorized one at every level; a bit-sliced RVV version would be slower still.
6. **RM e8 stages + fused peak search (plan item 5):** a few thousand cycles at most; after 3/4.

## Host overlap

The eqcheck of 19:35:58-19:36:52 (Athens; builds and runs on CPUs 0-6) overlapped a
`k3_probe_cores.sh 3 core-check` job of another session that started after the busy check of the
timing runs; the timing runs themselves (listed in `summary-s1.md`) started on an idle host.
The probe's script was not found on the host afterwards.

## Data

Tracked: `data/k3/summary-s1.md` (stage split, noinv probe, variants, Tier 3 BM choice),
`data/k3/summary-c1.md` (campaign), `data/k3/summary-t2head.md` (T2 KEM on HEAD),
`data/k3/dudect/*.txt`. Archived:
- session s1 (17 files: `raw-split1`, `raw-split1-lto`, `raw-split1-noinv`, `raw-split1-noinv-lto`,
  `raw-ibm1`, `raw-ibm1-lto`, `raw-ibm2`, `raw-ibm2-lto`; `raw-ibm1*` is superseded by
  `raw-ibm2*`, which measures ibm1 again): `~/Thesis/archive/rs-ibm-raw-2026-12-11.tar.gz`;
- `raw-t3`, `raw-c1` (210 CSVs + `campaign-rsibm.log`), `raw-t2head` (243 files in all):
  `~/Thesis/archive/rs-ibm-raw-2026-12-11-b.tar.gz`.

Regenerate: `tar xzf <archive> -C experiments`, then
`experiments/EXP-rs-ibm/summarize_stages.py --compare ship experiments/EXP-rs-ibm/data/k3/raw-*/split.csv`,
`scripts/experiments/summarize_k3.py experiments/EXP-rs-ibm/data/k3/raw-c1 --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED`
and `scripts/experiments/summarize_k3.py experiments/EXP-rs-ibm/data/k3/raw-t2head --base T2_SHIPPED`.
