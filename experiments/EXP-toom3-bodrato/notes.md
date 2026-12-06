# EXP-toom3-bodrato

## Hypothesis

The vendor AVX2 polymul (`vendor/hqc-ref/src/x86_64/common/hqc-*/gf2x.c`,
Robert & Véron) puts one Toom-Cook 3-way level on top of Karatsuba. It uses
Bodrato's points {0, 1, x, x+1, ∞} with x = X^64. Multiplying by x is a
one-word offset and dividing by (x+1) is a word-level prefix XOR, so
evaluation and interpolation are just XOR passes. One Toom-3 level does
5 products of size n/3, versus 3 of size n/2 for one Karatsuba level. That is
≈ 0.875× the leaf work at equal leaf size.

This is not what EXP-toomcook3-gf2x-zbc tested. Its notes describe GF(4)
points, but the code it benchmarked was a recursive 6-product 3-way
Karatsuba (asymptotically worse than 2-way).

## Implementation

- `tc3_bodrato.h`: a generic Toom-3 layer (scalar C) that uses the vendor's
  interpolation sequence. It was checked against a Python model before
  writing the C. P0 is written straight to r[0,2k) and P∞ to r[4k,2n).
  C2 is assigned into the gap, then C1 and C3 are XORed in. Control flow and
  addresses depend only on n.
- Split: k = ceil(n/3), l = n−2k, m = max(k+1, l+2).
  Sub-product sizes: L128 {93, 94, 91}, L192 {187, 189}, L256 {301, 302, 299}.
- `gf2x_clmul_tc3_zbc.c` / `gf2x_vclmul_tc3_zvbc.c` are copies of the
  `scalar_zb` / `vector_zvk` champions with `vect_mul` replaced. The Zbc copy
  adds a generic fixed-size `clmul_leaf`, the champion's n=9 leaf generalized
  to any n, because the Toom trees end in 10/11/12-word leaves.
- `karatsuba_tc3_*_gen.h` are generated with the new `--roots` option of
  `scripts/gen/gen_karatsuba_specialized.py`:
  `--mode zbc|zvbc --roots 91,93,94,187,189,299,301,302 [--threshold 8]`.
- Control (`-DTC3_CONTROL=1`, `--control`): no Toom level. It uses the
  champion's 277/561/901 trees regenerated at T=8 with the same generic leaf.
  This separates the Toom gain from the gain of a smaller leaf.

## Results (2026-12-06)

Spike, clang via toolchain.env, `rv64gcv_zbc_zbb_zba_zbs_zvbc_zvbb_zvl256b`,
`run_sim.sh` (bench_polymul, N_ITER=1). KAT 100/100 at every level for every
configuration below.

vect_mul instret:

| config                          | L128             | L192             | L256               |
|---------------------------------|------------------|------------------|--------------------|
| scalar_zb champion (T=16)       | 182,726          | 570,293          | 1,262,888          |
| control: champion trees, T=8    | 165,757 (−9.3%)  | 513,107 (−10.0%) | 1,193,646 (−5.5%)  |
| Toom-3 + T=16                   | 175,754 (−3.8%)  | 532,575 (−6.6%)  | 1,128,990 (−10.6%) |
| Toom-3 + T=8                    | 169,632 (−7.2%)  | 513,674 (−9.9%)  | 996,555 (−21.1%)   |
| vector_zvk champion (T=16)      | 70,070           | 207,443          | 318,972            |
| Toom-3 + T=16 (zvbc)            | 70,908 (+1.2%)   | 195,742 (−5.6%)  | 434,452 (+36.2%)   |
| Toom-3 + T=8 (zvbc)             | 107,983          | 307,257          | 717,196            |

KEM instret at L256 (scalar_zb, constant-time vector.c):

| config            | keypair   | encaps    | decaps     | total               |
|-------------------|-----------|-----------|------------|---------------------|
| champion          | 3,092,357 | 5,828,177 | 10,346,321 | 19,266,855          |
| control T=8       | 3,023,115 | 5,689,693 | 10,138,594 | 18,851,402 (−2.2%)  |
| Toom-3 + T=8      | 2,826,024 | 5,295,511 | 9,547,321  | 17,668,856 (−8.3%)  |

## Verdict

- **scalar_zb, HQC-256: win.** Toom-3 + T=8 polymul is −21.1% vs the
  champion and −16.5% vs the equally tuned control, about −8.3% KEM instret.
  This is the only case where Toom-3 itself helps.
- **scalar_zb, HQC-128/192: no Toom gain.** All of the improvement comes from
  the smaller leaf. The control beats Toom-3 at L128 (165,757 vs 169,632) and
  ties at L192. This contradicts the earlier T=16 threshold sweep, but that
  sweep chose T=16 on X60 hardware, where instret does not capture I-cache or
  branch behaviour. Needs X60 cycles before acting on it.
- **vector_zvk: lose.** The Toom layer's scalar XOR/prefix-XOR passes are
  large relative to a 70k-instret polymul. At L256 the 302-word trees end in
  9/10-word vclmul leaves instead of the champion's 14/15, which is worse for
  VLEN=256.

## Not done

- X60 (BPI-F3) cycles for Toom-3 + T=8 at L256 and for the T=8 control at
  L128/192. Promotion depends on these.
- dudect. The layer has no secret-dependent branches or addresses (all loop
  bounds and ternaries are on public sizes).
- Possible follow-ups: Toom-3 with the EXP-zvbc-leaf-regacc mode-C leaf;
  RVV for the evaluation/recomposition passes (the prefix XOR stays serial).

## Reproduce

```bash
W=/tmp/exp-toom3        # scratch; the script copies the tree there
bash experiments/EXP-toom3-bodrato/run_sim.sh --variant scalar_zb  --threshold 8  --work $W
bash experiments/EXP-toom3-bodrato/run_sim.sh --variant scalar_zb  --control      --work $W
bash experiments/EXP-toom3-bodrato/run_sim.sh --variant vector_zvk --threshold 16 --work $W
# add --kem for keypair/encaps/decaps, --no-kat to skip KATs, --level 256 for one level
```
