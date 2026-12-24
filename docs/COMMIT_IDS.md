# Commit ids before 2026-12-24

The history was rewritten on 2026-12-24 to remove literature notes that did not belong in
the repository. No source, result or thesis file changed, but every commit since
2026-05-20 got a new id. Result files, notes and file names keep the id that was current
when they were written. This table maps the ids they cite.

| Cited id | Id now | Date | Commit |
|---|---|---|---|
| `d7d06c64` | `6d27125c` | 2026-12-06 | fix(vector): make vect_write_support_to_vector constant-time |
| `403ab31a` | `66887063` | 2026-12-10 | fix(ct): drop vcpop.m from the support duplicate check |
| `9af8fd1a` | `cfffcaa1` | 2026-12-10 | fix(vector): run the vclmul leaf's first-row strips top-down |
| `eb18ddab` | `0c9a7e89` | 2026-12-10 | build(toolchain): record tool versions and pin the Spike commit |
| `5b65cde3` | `2b98c641` | 2026-12-11 | ci(ct): allowlist GCC 16 constant-offset Zba address arithmetic |
| `53cd2b89` | `e1d4a1e2` | 2026-12-11 | perf(decode): message-only RS correction on all tracks and SWAR RM on scalar_zb |
| `39340ce8` | `9519506c` | 2026-12-11 | perf(vector): Comba leaf and refined combine in vector_rvv |
| `60be7762` | `fd6f14b7` | 2026-12-11 | perf(decode): batch the RVV Reed-Muller decoder across codewords |
| `d528a486` | `cd3099f9` | 2026-12-11 | docs(experiments): record EXP-t1t2-support session s2 on the shipped tree |
| `2b158043` | `7e84c41b` | 2026-12-12 | docs(experiments): separate the LTO effect from the EXP-rs-ibm KEM gap |
| `57e8bbee` | `3ad73da2` | 2026-12-12 | perf(decode): lazy-reduction clmul in the Tier 1 RS stages (EXP-rs-lazy) |
| `30dda476` | `3b4bcca4` | 2026-12-12 | feat(experiments): wait for remote runs on a status file |
| `9588b234` | `dc7cb20e` | 2026-12-12 | perf(results): regenerate K3 KEM, polymul and Keccak benchmarks at 57e8bbe |
| `aa7132a6` | `0dcd74f4` | 2026-12-12 | perf(vector): scalar duplicate check in rejection sampling (EXP-sample-scalar) |
| `5c0014f2` | `348531e7` | 2026-12-12 | perf(decode): Tier 1 RS decoder on Tiers 2/3 (EXP-rs-lazy-vec) |
| `645f8b55` | `8ba417e5` | 2026-12-12 | docs(experiments): gem5 rerun of the T3/T2 attribution on 9588b23 (EXP-t3t2-attrib) |
| `47c9fb64` | `813bde81` | 2026-12-12 | feat(experiments): add EXP-support-rvv, shared lane compare in the RVV support write |
| `f1e0686a` | `906a9530` | 2026-12-12 | docs(experiments): promotion checks for EXP-support-rvv SC2 |
| `98a2f5a0` | `ccf59bd9` | 2026-12-12 | perf(vector): shared lane compare in the RVV support write (EXP-support-rvv) |
| `2687688c` | `764937ac` | 2026-12-12 | perf(results): regenerate K3 benchmarks at 98a2f5a |
| `28122fb3` | `77a36a70` | 2026-12-12 | perf(scalar): XOR-prefix support write (EXP-support-scalar) |
| `f395e9c5` | `6fd9db7c` | 2026-12-12 | perf(vector): fused Zvbc/Comba bottom nodes in the Tier 3 polymul (EXP-zvbc-comba) |
| `3de879d8` | `78cffdf8` | 2026-12-12 | perf(results): regenerate K3 benchmarks at f395e9c |
| `61a1117d` | `3aa9f40d` | 2026-12-13 | docs(experiments): drop EXP-cosched-write-keccak, scalar Keccak beside the support write |
| `12865318` | `5270484c` | 2026-12-13 | perf(results): regenerate K3 benchmarks at 61a1117 |
| `5163962a` | `c59bdbb3` | 2026-12-15 | build: remove LTO and PGO (EXP-lto) |
| `1a7f95f8` | `b0bc3086` | 2026-12-15 | fix(experiments): build the kem_split without FFT wrappers for message-only RS |
| `2ad16574` | `1ba8f18f` | 2026-12-18 | chore(experiments): re-measure tooling for the paper (Zkt cost, row-wise leaf on gem5) |
| `035d354a` | `109508fc` | 2026-12-18 | fix(bench): drop stale decode ablations from the full analysis |
| `bf17d730` | `855c49e5` | 2026-12-18 | perf(results): Spike refresh at the final sources |
| `874a94cb` | `3f3f7c3e` | 2026-12-20 | fix(literature): keep long PDF slugs unique and convert without OCR when Tesseract is missing (dropped; this is its parent) |
| `652d0961` | `1a8db752` | 2026-12-22 | test(kat): compare pk, sk and ct too, and run the KATs natively on the K3 |
