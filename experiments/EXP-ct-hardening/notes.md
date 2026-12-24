# EXP-ct-hardening: value barriers and stack clearing (2026-12-24)

Two gaps found in a review of `src/`: secret masks built without `ct_barrier`, and secret stack
buffers that are never cleared. How much would closing them cost on the K3, and does the clearing
remove the secrets?

## Variants (`cfg.sh`)

| Tag | Change |
|---|---|
| SHIPPED | plain Makefile.hw build |
| OFF | the experiment's file copies with both switches off; code and data identical to SHIPPED (18/18 KEM and decode binaries), so its delta is the noise floor |
| BAR | barriers on the masks of `barrett_reduce`, `swar_set`, `compute_z_poly`, `compute_elp_zbc` |
| CLR | `support`, `rand_bytes`/`rand_u32`, `packed` in the samplers and all work arrays of the RS decoder cleared |
| BOTH | BAR + CLR |
| ALL | BOTH + the stack frame of `vect_mul` cleared after every call (all of `tmp_buf`, also its unused part: an upper bound) |

## Cost (K3, cores 3+7, 20 interleaved rounds x N_ITER=100, KEM = keypair + encaps + decaps)

Change against SHIPPED in percent. OFF is within 0.06.

| Track | Level | BAR | CLR | BOTH | ALL |
|---|---|---|---|---|---|
| T1 scalar_zb | 128 | +1.13 | +0.83 | +0.47 | +1.71 |
| | 192 | +0.03 | +0.07 | +0.80 | +1.22 |
| | 256 | +0.13 | -0.14 | +0.28 | +0.37 |
| T2 vector_rvv | 128 | -0.03 | +0.36 | +0.39 | +2.16 |
| | 192 | -0.03 | -0.13 | +0.03 | +1.01 |
| | 256 | -0.11 | +0.77 | +0.59 | +1.97 |
| T3 vector_zvk | 128 | +0.06 | +0.32 | +0.25 | +1.96 |
| | 192 | -0.36 | +0.14 | -0.33 | +1.07 |
| | 256 | +0.25 | +0.72 | +1.27 | +2.51 |

- BAR adds 0.01-0.02% instructions and BOTH at most 0.13%. The deltas are not additive (T1 L128:
  BAR +1.13, BOTH +0.47), so the ~1% differences are mostly code and stack placement.
- `vect_mul` alone with its frame cleared: +2.0 to +4.1%.
- The decode bench stays within its noise (OFF itself moves by up to 1%).

## Does the clearing work? (`residue.c`)

Each KEM call runs on its own zeroed stack, which is then searched. Same result on every track and level:

| Left on the stack | SHIPPED | BOTH | ALL |
|---|---|---|---|
| position lists of y or r2 (32-bit or packed) | none | none | none |
| `h*y` after key generation | complete | complete | none |
| `s*r2` after encapsulation and decapsulation | complete | complete | none |

- The position lists do not survive a KEM call: the frame of the later `vect_mul` overwrites them.
  That depends on the stack layout, but CLR removes nothing that this test can see.
- `unreduced[]` in `vect_mul` does survive. From `h*y`, x = s + h*y and, with h invertible, y: the secret
  key. From `s*r2`, the message and so the shared secret. The vendor `vect_mul` has the same
  uncleared buffer (read in the source, not run).
- The test only looks for these forms. It does not prove that nothing else is left.
- check.txt of session r1 shows 4-7 matching words for ALL after encapsulation. They are words of the
  public ciphertext (v = s*r2 where the codeword and e are zero); the rerun that leaves those words
  out gives 0 (T3, `residue-t3-minus-ciphertext.txt`).

`swar_set`: its mask is the duplicate flag, which the number of sampling iterations reveals anyway, so
only `barrett_reduce` protects a secret in the sampler.

## Checks

Native KATs pass for SHIPPED, BOTH and ALL on all tracks and levels (27/27). `check_zvkt.py --scalar` has
no new findings against SHIPPED except `sh3add` in `vect_mul_inner`, which is the allowlisted `vect_mul` entry
under the wrapper's name. Not done (promotion checks): Spike trace check, dudect, VLEN runs.

## Data

Tracked: `data/k3/summary-r1.md`, `data/k3/residue-r1.txt`, `data/k3/residue-t3-minus-ciphertext.txt`.
Archived: `~/Thesis/archive/ct-hardening-raw-2026-12-24.tar.gz` (2352 files). To regenerate:

    tar xzf ~/Thesis/archive/ct-hardening-raw-2026-12-24.tar.gz -C experiments
    python3 scripts/experiments/summarize_k3.py experiments/EXP-ct-hardening/data/k3/raw-r1 \
        --base T1_SHIPPED --base T2_SHIPPED --base T3_SHIPPED --verdict 0.5
