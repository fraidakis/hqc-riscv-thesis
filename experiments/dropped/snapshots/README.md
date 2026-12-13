# Pre-change snapshots

Each folder here is a copy of a shipped source file taken just before a
change replaced it. They are not experiments. They exist so the speedup of
each promoted step can be traced back to the code it replaced.

| Folder | Snapshot of | Taken before |
|---|---|---|
| `karatsuba_zbc_pre_nomemset` | `src/mult/karatsuba_zbc/gf2x_clmul.c` | memset-free output assembly (Target 1) |
| `karatsuba_zbc_pre_target2` | `gf2x_clmul.c`, `src/vector.c` | Target 2 bit-manip scatter |
| `karatsuba_zbc_pre_target4` | `gf2x_clmul.c` | Target 4 Track A |
| `karatsuba_zbc_pre_scalarsweep` | `gf2x_clmul.c` | Target 3 scalar sweep |
| `karatsuba_zbc_pre_leaffixed` | `gf2x_clmul.c` | EXP-karatsuba-zbc-leaf-fixed |
| `karatsuba_zbc_pre_ap2` | `gf2x_clmul.c` | AP-2 fixed-tree specialization |
| `karatsuba_zbc_pre_comba` | `gf2x_clmul.c` (row-wise leaf + refined combine, EXP-zbc-regleaf T1R) | product-scanning (Comba) leaf, EXP-zbc-regleaf T1LRni |
| `karatsuba_zbc_pre_leafmerge` | `src/mult/karatsuba_zbc/clmul_leaf_specialized.h` (four hand-written row-wise leaves, last row peeled) | one generic row-wise leaf with the last row folded into the loop (changes `vector_rvv` and `scalar_zb_ACB` codegen; Spike instret within +0.9%/−0.4%) |
| `karatsuba_rvv_pre_comba` | `src/mult/karatsuba_rvv/gf2x_clmul.c` + `karatsuba_rvv_specialized_gen.h`, with the row-wise `karatsuba_zbc/clmul_leaf_specialized.h` they include (kept in the `src/mult` layout so the relative includes resolve; EXP-zbc-regleaf's `gf2x_rvv_regleaf.c` builds its T2* tags from it) | Comba leaf + refined combine in `vector_rvv`, EXP-zbc-regleaf T2LRv |
| `karatsuba_zvbc_pre_ap2` | `src/mult/karatsuba_zvbc/gf2x_vclmul.c` | AP-2 fixed-tree specialization (see `notes.md`) |
| `fips202_zbb_pre_kws` | `src/common/fips202_zbb.c` (wrapper around the vendor `fips202.c`) | word-wise absorb/squeeze + permutation flags, EXP-keccak-scalar-opt KWS |
| `reed_solomon_pre_msgonly` | `src/decode/reed_solomon_{scalar,rvv,zvbc}.c` and `src/decode/fft_zvbc.c` (additive FFT root finding + Forney over all n1 positions) | message-only correction, EXP-rs-msg-only (MO on `scalar_zb`, MOV on `vector_rvv`/`vector_zvk`); `fft_zvbc.c` was removed from `src/` |
| `reed_muller_scalar_pre_swar` | `src/decode/reed_muller_scalar.c` (vendor `expand_and_sum`/`hadamard` + barriered `find_peaks`) | SWAR Hadamard + one-key peak search, EXP-rm-swar RMSP |
| `reed_muller_rvv_pre_batch` | `src/decode/reed_muller_rvv.c` (per-codeword RVV decoder: strided-load Hadamard passes, key peak search with a `vslidedown` tree) | decoder batched across codewords, EXP-rm-rvv-batch RMB (`vector_rvv`, `vector_zvk`) |
| `vector_pre_sample_scalar` | `src/vector.c` (RVV `support_contains_value`: LMUL=8 `vmseq`/`vor`, `vslidedown` fold, `vse32`; scalar loop with a `uint32_t` accumulator on Tier 1) | scalar duplicate check on every tier, EXP-sample-scalar SCAL |
| `reed_solomon_pre_lazy_vec` | `src/decode/reed_solomon_{rvv,zvbc}.c` (bit-sliced RVV / Zvbc `vclmul` Horner syndromes, bit-sliced RVV message evaluations, `gf_mul` z poly; `rs_elp_zbc.h` include points to `src/decode/`) | Tier 1 RS decoder (`reed_solomon_scalar.c`) on `vector_rvv`/`vector_zvk`, EXP-rs-lazy-vec; both files were removed from `src/` |
| `vector_pre_support_sc` | `src/vector.c` (RVV `vect_write_support_to_vector`: one m8 strip at a time, `vmseq.vx` + masked `vor.vx` per entry) | shared lane compare over 12 m2 strips per pass, EXP-support-rvv SC2 (`vector_rvv`, `vector_zvk`) |
| `vector_pre_support_prefix` | `src/vector.c` (scalar `vect_write_support_to_vector`: 8 words per pass, xor + sltiu + sll + or per word and entry with the word bases in registers) | XOR-prefix scan over 20-word passes (sltiu + sll + xor), EXP-support-scalar P20s (`scalar_zb`; `scalar_ref` keeps the 8-word loop) |
| `karatsuba_zvbc_pre_comba` | `src/mult/karatsuba_zvbc/gf2x_vclmul.c` + `karatsuba_zvbc_specialized_gen.h` (4x-unrolled row-wise `vclmul_leaf` with a vector load/xor/store of `r` per row strip, overlap-save three-loop recomposition; the header is reproduced by `gen_karatsuba_specialized.py --mode zvbc_rowleaf`) | Tier 2 tree with fused bottom nodes (Zvbc z2 rows + Comba z0/zmid columns), EXP-zvbc-comba T3_FC (`vector_zvk`) |
| `vector_pre_sample_swar` | `src/vector.c` (both samplers' duplicate check one entry at a time, `support_contains_value`: lw, xor, seqz, or per pair) | packed 16-bit duplicate check, four entries per word, EXP-sample-swar (`scalar_zb`, `vector_rvv`, `vector_zvk`; `scalar_ref` keeps the one-entry loop) |
| `karatsuba_zvbc_prototypes` | `gf2x_vclmul.c` v0–v2 | blocked leaf, memset fix, C-3 leaf assign |

Paths inside the files' header comments use the old `src/poly_mul/...` layout.
Real abandoned experiments live next to this folder as `../EXP-*`.
