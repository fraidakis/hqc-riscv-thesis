# PQRV scalar Keccak-f[1600] (RV64 + Zbb)

Copied verbatim from <https://github.com/Ji-Peng/PQRV> (main branch, commit
`005d55dcafa95cefd4d2463c06d3d7591a258113`, 2025-07-15), `sha3/`:

- `fips202_rv64imb.S`: Keccak-f[1600] for RV64IM + Zbb (`rori`, `andn`), all 25
  lanes in registers, one round per loop iteration.
- `fips202_rv64imb_unroll.S`: despite the name, the same loop and the same
  instructions (identical Spike instret), in a different order inside the
  load/store and round macros. It is a scheduling variant, so only cycles on
  hardware can tell the two apart.

Both export `KeccakF1600_StatePermute_RV64ASM(uint64_t state[25])`. They use
`gp` and `tp` as scratch registers and restore them before returning, so no
signal handler that touches TLS may run during the call. This is fine for the
bare-metal and benchmark builds, but has to be settled before promotion.

Paper: J. Zhang, Y. Yan, J. Huang, Ç. K. Koç, "Optimized Software
Implementation of Keccak, Kyber, and Dilithium on RV{32,64}IM{B}{V}", IACR
TCHES 2025(1), pp. 632–655.

License: MIT (`LICENSE`, unchanged).

`../../gen_asm_header.py` turns each `.S` file into a C header holding the code
as one top-level `__asm__` block, so `fips202_opt.c` needs no build-system
change. The header's text is part of the preprocessed source, so
`hw_build_fast.sh`'s object cache also sees edits to the assembly.
