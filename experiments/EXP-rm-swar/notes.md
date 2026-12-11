# EXP-rm-swar: SWAR Hadamard transform + one-key peak search for the Tier 1 RM decoder

Date: 2026-12-10. Platforms: Spike (KAT, instret, CT trace) and SpacemiT K3 X100 (cloudv),
core 7, GCC 15.2, Makefile.hw `-O3` (+LTO for the KEM), shared host.

## Hypothesis

After the Comba promotion, polymul is ~23% of Tier 1 (`scalar_zb`) KEM cycles at HQC-128.
The decoder is about as large (252k cycles at L128 on the K3, `hw_decode_scalar-zb_latest.csv`),
and most of it is the RM(1,7) decoder, which is still the vendor code. Spike profile of the
`scalar_zb` KEM at L128 (2026-12-10, commit 9af8fd1a):

| Function | instret | share of KEM |
|---|---|---|
| `hadamard` | 229,586 | 5.8% |
| `find_peaks` | 135,609 | 3.4% |
| `expand_and_sum` | 116,426 | 3.0% |
| RM total | 481,621 | 12.2% (~83% of the decoder) |

That is ~10.5k instructions per codeword (46 codewords at L128). The Hadamard transform does
7 constant-geometry passes of `int16` loads/stores, ~8 instructions per butterfly. The
expansion is one shift/and/add/store per bit and copy.

## Implementation

`reed_muller_swar.c` `#include`s the shipped `src/decode/reed_muller_scalar.c` (renaming its
`reed_muller_decode`), reuses its encode/expand/hadamard/find_peaks, and defines a new
`reed_muller_decode`. Two macros give the 2x2 ablation:

- **`RM_SWAR` (packed transform).** The 128 coefficients sit in 32 words of four 16-bit lanes.
  Word W, lane k holds element `e = (W & 15) | (k & 1) << 4 | (W >> 4) << 5 | (k >> 1) << 6`.
  - **Expand:** with `a = u32[0] | u32[2] << 32` and `b = u32[1] | u32[3] << 32`, word w gets
    `(a >> w) & 0x0001000100010001` (and word w+16 the same from b). That is one shift + AND +
    add per word and copy, instead of 4 bits x (shift, and, add, store).
  - **Word stages:** the five word-index bits are transformed with butterflies between whole
    words, as plain 64-bit `add`/`sub`. No lane masking is needed: add/sub are linear, so a word
    always equals `sum_k v_k 2^(16k) mod 2^64`, whatever the carries between lanes. The lanes
    can be recovered exactly because every `|v_k| <= 32·M <= 160` at that point (M =
    multiplicity, 3 or 5).
  - **Unpack + lane stages:** add 0x8000 to every lane (all lanes then non-negative, so no
    borrows), extract with shift + mask, and do the two remaining stages (element bits 4 and 6)
    on the four scalars. The WHT maps index bits to the same positions, so the output is in
    natural order.
- **`RM_KEYPEAKS` (one-key peak search, as in the Tier 2 RVV decoder).**
  `key_i = |t_i| << 8 | (127 - i) << 1 | [t_i > 0]`; the largest key has the largest `|t_i|`,
  ties to the smallest i, as the shipped strict-`>` loop. Keys are distinct, so four running
  maxima give the same result as one, and they break the dependency chain. The max is a mask
  select through `ct_barrier_u32` (no Zbb `max`, which is not on the Zkt list).

| Tag | RM_SWAR | RM_KEYPEAKS | Notes |
|---|---|---|---|
| SHIPPED | — | — | `src/` as-is |
| RM00 | 0 | 0 | wrapper control (must equal SHIPPED) |
| RMP | 0 | 1 | key peak search only |
| RMS | 1 | 0 | packed transform only |
| RMSP | 1 | 1 | both (candidate) |

Scripts: `cfg.sh` (tags), `run_sim.sh TAG [LEVELS]` (scratch-tree overlay: KAT, decode-bench
and KEM instret; `CT=1` adds `run_ct_trace.sh`), `eqcheck.c` (native, one TU: new vs shipped
decoder on 6,002 inputs per level: all-zero, all-one, 2,000 random words, 4,000 encoded
messages with i.i.d. bit flips at 5–50%), `build_spec.sh` (for `hw_build_fast.sh`; swaps the RM
source in the KEM and decode source lists through Makefile.hw command-line overrides, so
Makefile.hw is unchanged), `k3_run.sh` (shared `exp_k3_time` loop).

## Correctness and constant time

- **eqcheck:** 6002/6002 for all four configs at all levels, natively (x86 GCC) and on the K3
  (GCC 15.2, `-O3 -march=rv64gc_zbc_zbb_zbs`). A mutation (one lane formula sign flipped) is
  caught on the third input.
- **Spike KAT** 100/100 for SHIPPED, RM00, RMP, RMS, RMSP at all levels.
- **Spike CT trace** (`run_ct_trace.sh --variant scalar_zb`) PASS for RMP, RMS, RMSP at all
  levels.
- **Build identity:** `hw_build_fast.sh` binaries are byte-identical to `make -B` for SHIPPED
  and RMSP (decode and kem, all levels).

## Results: Spike instret

GCC toolchain (`build/spike_dref`), N_ITER=1.

| Decode bench (RM + RS) | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| SHIPPED | 674,998 | 945,638 | 1,740,956 |
| RM00 | 674,996 | 945,636 | 1,740,954 |
| RMP | 622,934 | 882,254 | 1,639,084 |
| RMS | 401,141 | 514,184 | 1,047,532 |
| **RMSP** | **361,172 (1.87x)** | **460,932 (2.05x)** | **961,946 (1.81x)** |

| Decaps | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| SHIPPED | 2,306,934 | 5,048,761 | 9,731,653 |
| **RMSP** | **2,019,557 (−12.5%)** | **4,617,814 (−8.5%)** | **9,039,042 (−7.1%)** |

Keypair, encaps and vect_mul are unchanged (identical instret).

- **Most of the gain is the packed transform.** RMS alone is 1.68x / 1.84x / 1.66x on the
  decode bench. The key search adds 1.11x / 1.12x / 1.09x on top.
- At L128 the RM decoder drops from ~481k to ~168k instructions (~3.6k per codeword vs 10.5k).

## Results: K3 X100 cycles

Session `rm1b`: 5 rounds (r3–r5 of session rm1 plus 2 re-run rounds), tag order shuffled per round,
core 7, N_ITER=1000, load 2.2–4.4. Rounds r1–r2 of rm1 were dropped because another job ran perf
on core 7 during them; they were not outliers, and keeping them changes no ratio below by more than
2.5%. Full table: `data/k3/summary-rm1b.md`.

| Decode bench cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| SHIPPED | 234,621 | 359,881 | 613,392 |
| RM00 (wrapper control) | 245,263 | 362,180 | 619,842 |
| RMP (key search) | 219,167 | 351,750 | 559,127 |
| RMS (packed transform) | 174,555 | 225,094 | 433,078 |
| **RMSP** | **147,039 (1.60x)** | **195,847 (1.84x)** | **383,626 (1.60x)** |

| KEM cycles | HQC-128 | HQC-192 | HQC-256 |
|---|---|---|---|
| SHIPPED | 1,206,839 | 2,808,190 | 5,399,531 |
| RMS | 1,137,769 (−5.7%) | 2,643,652 (−5.9%) | 5,192,482 (−3.8%) |
| **RMSP** | **1,104,193 (−8.5%)** | **2,623,082 (−6.6%)** | **5,149,837 (−4.6%)** |

- **The decoder gets 1.60–1.84x faster in cycles, slightly less than in instructions** (1.74x /
  1.87x / 1.69x K3 instret). The KEM gain is −8.5% / −6.6% / −4.6%. It shrinks with the level
  because polymul grows faster than decoding.
- **Both steps pay off on the X100, and the packed transform is most of it.** RMS alone gives
  1.34x / 1.60x / 1.42x. The key search adds 1.19x / 1.15x / 1.13x on top of it, more than it
  gives on top of the vendor transform (RMP: 1.07x / 1.02x / 1.10x), because once the transform
  is cheap the peak search is the largest remaining part.
- **RM00 vs SHIPPED** (same instret, same algorithm) differs by +4.5% / +0.6% / +1.1% in decode
  cycles and ≤1.4% in KEM cycles. That is code layout (the wrapper adds a function), so treat
  differences of a few % in the decode bench as noise. All RMSP gains are far above it.
- **Tier 1 vs Tier 2 decoder:** RMSP's decode is 147k / 196k / 384k cycles; the tracked Tier 2
  (`rvv`) decode is 149k / 203k / 373k (`hw_decode_rvv_latest.csv`, different session, older
  build). On these numbers the scalar decoder reaches about Tier 2's speed at HQC-128/192;
  re-measure both in one session before stating that.

## dudect (K3, 2026-12-10)

Dev mode (N_MAX 100k, batch 5k, |t| > 4.5 = leakage), core 7, `k3_dudect.sh`. Logs in
`data/k3/dudect/<test>/`. Three tests, each on SHIPPED and RMSP:

| Test | What varies between the classes | SHIPPED | RMSP |
|---|---|---|---|
| `rm`: `reed_muller_decode` alone | fixed vs random received word | pass at 128/192/256 (max \|t\| 0.88) | pass at 128/192/256 (max \|t\| 2.80, repeat at 128: 0.48) |
| `kemfsk`: `crypto_kem_dec`, fixed sk | fixed vs fresh ciphertext for the fixed key | pass at 128/192/256 (max \|t\| 2.18) | pass at 128/192/256 (max \|t\| 1.27) |
| `kem`: `crypto_kem_dec`, stock harness | fixed vs fresh (sk, ct) pairs | **flags** 128 (t1 −4.9), 192 (14.7 / 24.4), 256 (−5.2 / −5.7) | **flags** 128 (−5.1), 192 (16.8 / 33.0; repeat 8.9 / 6.5), 256 (−5.5 / −4.7) |

- **The new decoder passes every test that varies only data the decoder sees.** In the RM-only
  test it times exactly the changed code. The fixed-sk KEM test covers the whole decapsulation
  with fresh ciphertexts, and so fresh RM inputs, decoded messages and re-encryption.
- **The stock KEM test flags SHIPPED as much as RMSP, so the flag comes from outside the
  decoder.** Decapsulation re-expands the secret key from its seed
  (`hqc_pke_decrypt` → `hqc_dk_pke_from_string` → `vect_sample_fixed_weight1`), and that sampler
  loops until it has w distinct in-range values. Its iteration count (rejections + duplicates)
  differs per key but is constant for the fixed class, so fixed-vs-random keys differ in mean
  time. Keeping the key fixed (`kemfsk`) removes the signal at every level for both decoders.
  This is the "number of rejected candidates in key generation" that the paper's
  constant-time paragraph already names as the one remaining difference. It does not depend on
  the support finally sampled.
- **The size of the stock-test signal depends on the fixed key, not the code.** The harness
  seeds the HQC PRNG with a zero seed, so the fixed key is the same in every run and for both
  decoders. At HQC-192 it is far from the average iteration count (|t| 9–33 at n = 5k in all four
  runs); at 128/256 it is closer (|t| ≈ 5 at n = 10–15k).
- **Harness change:** `tests/ct/dudect/dudect_kem.c` has an opt-in `-DDUDECT_KEM_FIXED_SK=1`
  (default unchanged) for the `kemfsk` test. The `rm` test reuses `dudect_polymul.c` unchanged
  through `dudect_rm_shim.c` (`-Dvect_mul=rm_dudect_target`).
- **Not done:** publish mode (10M samples).

## Promotion (2026-12-11)

RMSP is now `src/decode/reed_muller_scalar.c` (`scalar_zb`), promoted together with
EXP-rs-msg-only's message-only RS; the checks are in that experiment's notes (K3 `.text` of the
promoted KEM binaries identical to the timed `T1_MORMSP`, Spike KAT/CT/`check_zvkt.py`, native
eqcheck 6002/6002 vs the snapshot). The vendor `expand_and_sum` / `hadamard` / barriered
`find_peaks` are gone from `src/`; the pre-change file is in
`experiments/dropped/snapshots/reed_muller_scalar_pre_swar/`.

- **Harness from this date.** `reed_muller_swar.c` includes the snapshot by default, and
  `build_spec.sh` / `k3_dudect.sh` take the RM and RS sources of every tag (SHIPPED included)
  from the snapshots, so tags keep their rm1b meaning. `run_sim.sh` refuses non-SHIPPED tags on
  the promoted tree (run it from a worktree of the commit before the promotion).
- With MO, the K3 KEM gain on Tier 1 is −11.6 / −9.1 / −6.6% (EXP-rs-msg-only r1).

## Not done

- Fusing the peak search into the unpack (skips 128 `int16` stores and loads per codeword) and a
  K3 perf-stat breakdown of what is left of the RM decoder.
- Tier 2 / Tier 3 are unaffected (they use `reed_muller_rvv.c`).

## Data

Tracked: `data/k3/summary-rm1b.md` (tables from `scripts/experiments/summarize_k3.py`, which now
also reads the `decode` kind). Not tracked, archived outside the repo:

- `~/Thesis/archive/rm-swar-raw-rm1b-2026-12-10.tar.gz`: the `data/` tree with the 150 raw CSVs of
  session rm1b (`data/k3/raw-rm1b/`, the 5 rounds the summary uses). Regenerate with
  `tar xzf <archive> -C experiments` and
  `python3 scripts/experiments/summarize_k3.py experiments/EXP-rm-swar/data/k3/raw-rm1b --base SHIPPED --base RM00`.
- `~/Thesis/archive/rm-swar-raw-2026-12-10.tar.gz`: all 150 CSVs of the original session rm1
  (`raw-rm1/`, including the two dropped rounds).

## Reproduce

```bash
# local (Spike; non-SHIPPED tags need a pre-promotion worktree, see run_sim.sh)
WORK=/tmp/x CT=1 ./experiments/EXP-rm-swar/run_sim.sh RMSP
# native eqcheck, e.g. L128
gcc -O2 -DSECURITY_LEVEL=128 -DHQC_128 -Ivendor/hqc-ref/src/common/hqc-1 -Ivendor/hqc-ref/src/ref/hqc-1 \
    -Ivendor/hqc-ref/src/common -Ivendor/hqc-ref/src/ref -Isrc/common \
    experiments/EXP-rm-swar/eqcheck.c -o /tmp/eq && /tmp/eq
# cloudv (repo copy at ~/hqc-tier1-opt; also copy scripts/experiments/lib_exp.sh)
# never build while a timing or dudect run is active on the host
scripts/bench/hw_build_fast.sh experiments/EXP-rm-swar/build_spec.sh
experiments/EXP-rm-swar/k3_run.sh 5 "SHIPPED RM00 RMP RMS RMSP" "decode kem" data-rm
python3 scripts/experiments/summarize_k3.py data-rm --base SHIPPED
# dudect (dev): RM decoder alone, decaps with fixed sk, stock decaps harness
TGT=rm experiments/EXP-rm-swar/k3_dudect.sh "SHIPPED:128,192,256 RMSP:128,192,256" dev
TGT=kem FIXSK=1 experiments/EXP-rm-swar/k3_dudect.sh "SHIPPED:128,192,256 RMSP:128,192,256" dev
TGT=kem experiments/EXP-rm-swar/k3_dudect.sh "SHIPPED:128,192,256 RMSP:128,192,256" dev
```
