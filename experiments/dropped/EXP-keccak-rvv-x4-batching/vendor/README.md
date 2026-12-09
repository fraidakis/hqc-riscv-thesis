`rvv-keccak/` is the PQRV (CHES 2025) hybrid-x4 Keccak-f[1600] assembly that
`../fips202_rvv_x4.c` wraps. It was `vendor/rvv-keccak/` at the repository root
until the vector Keccak was dropped; nothing in the default build uses it.
