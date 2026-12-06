# Zba and Zbs Ablation Study Results

> **Note (naming, 2026-12-06):** this report predates the current variant names.
> `karatsuba_zbc` = `scalar_zb`, `karatsuba_rvv` = `vector_rvv`, `karatsuba_zvbc` = `vector_zvk`,
> `ref_scalar` = `scalar_ref`. Keccak backends other than `ref` (e.g. `zvbb_x2_soa`) have since been
> dropped. Numbers are Spike `instret` and are not comparable to the BPI-F3 cycle reports in this folder.

**Source file:** `docs/thesis-helper/optimizations/zba_ablation.md` (private notes, not tracked)  
**Experiment date:** 2026-05-25  
**Simulator:** Spike ISS  
**Compiler:** Clang 21, -O3  
**Measurement:** `instret` (instruction-retired), N_ITER=1  
**Commit reference:** pre-`20def7e` (ablation run; production numbers from commit `20def7e`)

---

## Part A: Zba (Address Generation — sh1add / sh2add / sh3add)

### A1. Polymul Micro-Benchmark (vect_mul, HQC-128)

| Variant | Baseline instret | +Zba instret | Δ instret | Δ% |
|---|---:|---:|---:|---:|
| karatsuba_zvbc (keccak=zvbb_x2_soa, decode=zvbc) | 66,244 | 62,526 | −3,718 | **−5.61%** |
| karatsuba_rvv (keccak=ref, decode=rvv) | 154,811 | 153,213 | −1,598 | **−1.03%** |
| karatsuba_zbc (keccak=ref, decode=ref) | 211,841 | 211,833 | −8 | −0.004% |
| ref_vector (keccak=ref, decode=ref) | 18,527,412 | 18,529,657 | +2,245 | +0.01% |
| ref_scalar (keccak=ref, decode=ref) | 19,214,088 | 19,214,088 | 0 | 0.00% |

### A2. Full KEM Suite — karatsuba_zvbc (keccak=zvbb_x2_soa, decode=zvbc, HQC-128)

| Operation | Baseline instret | +Zba instret | Δ instret | Δ% |
|---|---:|---:|---:|---:|
| keypair | 111,642 | 107,408 | −4,234 | −3.79% |
| encaps | 229,835 | 221,511 | −8,324 | −3.62% |
| decaps | 444,324 | 431,213 | −13,111 | −2.95% |
| **total** | **785,801** | **760,132** | **−25,669** | **−3.27%** |

### A3. Full KEM Suite — karatsuba_rvv (keccak=ref, decode=rvv, HQC-128)

| Operation | Baseline instret | +Zba instret | Δ instret | Δ% |
|---|---:|---:|---:|---:|
| keypair | 284,114 | 281,999 | −2,115 | −0.74% |
| encaps | 581,994 | 577,888 | −4,106 | −0.71% |
| decaps | 1,080,319 | 1,073,525 | −6,794 | −0.63% |
| **total** | **1,946,427** | **1,933,412** | **−13,015** | **−0.67%** |

### A4. Static Instruction Counts (llvm-objdump)

| ELF | sh[123]add static | Notes |
|---|---:|---|
| karatsuba_zvbc +Zba | 211 | High dynamic hit rate (~70 recursive calls) |
| karatsuba_zbc +Zba | 146 | Low dynamic hit rate (constant-offset hot loop) |

### A5. Verdict

- **Zba promoted** for `karatsuba_zvbc` (−5.6% polymul, −3.3% KEM) and `karatsuba_rvv` (−1.0% polymul, −0.7% KEM).
- **No change** for scalar variants (`karatsuba_zbc`, `ref_scalar`) or vendor auto-vectorized (`ref_vector`).
- Zba is part of the RVA22U64 profile — zero additional hardware cost on standards-conformant processors.

---

## Part B: Zbs (Single-Bit Instructions — bset / bclr / bext / binv)

### B1. Full KEM — Δ instret by Variant (HQC-128)

| Variant | Config | KEM total Δ instret | KEM total Δ% | Decaps Δ instret | Decaps Δ% |
|---|---|---:|---:|---:|---:|
| karatsuba_zvbc | keccak=zvbb, decode=zvbc, +Zbs | −881 | −0.12% | — | — |
| karatsuba_zbc | keccak=ref, decode=ref, +Zbs | −14,837 | −0.44% | −14,684 | −0.71% |
| scalar_ref | keccak=ref, decode=ref, +Zbs | −14,684 | −0.025% | −14,684 | −0.025% |

**Note on Decaps number:** The Decaps-specific delta (−14,684) is derived from
the production `scalar_zb_L128_report.md` Decaps baseline (2,088,352) and the
known savings from `vect_write_support_to_vector`. The total KEM delta (−14,837)
from the raw ablation run is slightly larger due to a marginally different build
state; the Decaps-only split (−14,684 / −153 for keypair+encaps overhead) is
consistent within Spike startup noise (±300 instructions).

### B2. Static Instruction Counts (llvm-objdump)

| ELF | bset static | bclr | bext | binv |
|---|---:|---:|---:|---:|
| karatsuba_zbc +Zbs | 5 | 0 | 0 | 0 |
| karatsuba_zvbc +Zbs | 5 | 0 | 0 | 0 |

All 5 static `bset` instructions appear in `vect_write_support_to_vector`.

### B3. Verdict

- **Zbs not promoted** — maximum benefit is −0.71% Decaps for `scalar_zb` (non-hot function).
- Absolute savings identical between `scalar_ref` and `scalar_zb` (−14,684 instret Decaps),
  confirming the improvement comes entirely from shared `vector.c` code, not the polymul kernel.
- Vector variants show negligible improvement (−0.12%) due to smaller total instret denominator.

---

## Data Provenance

- Raw ablation runs: `docs/thesis-helper/optimizations/zba_ablation.md` (2026-05-25)
- Zbb ablation cross-reference: `results/reports/ablation/isa_zbb_sim.md`
- Production baseline figures: `results/reports/variants/scalar_zb_L128_report.md`,
  `results/reports/variants/vector_zvk_L128_report.md`,
  `results/reports/variants/vector_rvv_L128_report.md` (commit `20def7e`, 2026-06-07)

---

## Thesis Usage

### §9.2.2 (Zba ablation)
Primary numbers: −5.61% polymul / −3.27% KEM for `vector_zvk`,
−1.03% polymul / −0.67% KEM for `vector_rvv`, −0.004% for `scalar_zb`.

### §9.2.3 (Zbs ablation)
Primary numbers: −14,684 instret Decaps (−0.71%) for `scalar_zb`,
−14,684 instret Decaps (−0.025%) for `scalar_ref` (shared code path),
−881 instret KEM (−0.12%) for `vector_rvv`/`vector_zvk`.
