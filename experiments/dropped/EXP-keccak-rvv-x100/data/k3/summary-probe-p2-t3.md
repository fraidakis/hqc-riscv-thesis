## Permutation kernels (K3 X100, core 7, median of 3 rounds, best of 9 x 4000 calls)

| Kernel | vl | States | Cycles/call | Cycles/state | vs scalar per state | Instr/call | Spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| S1 | 0 | 1 | 1110 | 1110 | 1.00x | 3784 | 0.0% |
| S2 | 0 | 2 | 2222 | 1111 | 1.00x | 7566 | 0.0% |
| SG1 | 0 | 1 | 1102 | 1102 | 0.99x | 3773 | 0.1% |
| V1 | 1 | 1 | 3559 | 3559 | 3.21x | 3648 | 0.0% |
| V2 | 2 | 2 | 3559 | 1780 | 1.60x | 3648 | 0.1% |
| V4 | 4 | 4 | 3560 | 890 | 0.80x | 3648 | 0.1% |
| Vn1 | 1 | 1 | 3639 | 3639 | 3.28x | 3885 | 0.0% |
| Vn2 | 2 | 2 | 3639 | 1819 | 1.64x | 3885 | 0.0% |
| Vn4 | 4 | 4 | 3639 | 910 | 0.82x | 3885 | 0.0% |
| H1 | 1 | 2 | 3681 | 1840 | 1.66x | 8345 | 0.0% |
| H2 | 2 | 3 | 3681 | 1227 | 1.11x | 8345 | 0.0% |
| Hs1 | 1 | 2 | 3665 | 1833 | 1.65x | 8298 | 0.0% |
| Hs2 | 2 | 3 | 3665 | 1222 | 1.10x | 8298 | 0.0% |

## Pipe micro-benchmarks (LMUL=1, vl=2; cycles per op, 12 ops per iteration unless noted)

| Kernel | Cycles/iter | Cycles/op | Instr/iter |
|---|---:|---:|---:|
| 12 vxor | 12.00 | 1.000 | 14.0 |
| 12 vand | 12.00 | 1.000 | 14.0 |
| 12 vnot | 12.00 | 1.000 | 14.0 |
| 12 vsll.vi | 24.00 | 2.000 | 14.0 |
| 12 vsll.vx | 24.00 | 2.000 | 14.0 |
| 6 vsll+6 vxor | 17.00 | 1.417 | 14.0 |
| 6 vsll+6 vsrl | 24.00 | 2.000 | 14.0 |
| 6 vand+6 vxor | 12.00 | 1.000 | 14.0 |
| 6 vnot+6 vand | 12.00 | 1.000 | 14.0 |
| 4 vsll+4 vsrl+4 vor | 19.00 | 1.583 | 14.0 |
| vxor chain (latency) | 24.00 | 2.000 | 14.0 |
| vsll chain (latency) | 36.00 | 3.000 | 14.0 |
| 24 xor (scalar) | 8.67 | 0.361 | 26.0 |
| 24 rori (scalar) | 8.67 | 0.361 | 26.0 |
| 12 vxor+24 xor | 12.00 | 1.000 | 38.0 |
| 12 vror.vi | 24.00 | 2.000 | 14.0 |
| 12 vandn | 12.00 | 1.000 | 14.0 |
| 6 vror+6 vxor | 17.00 | 1.417 | 14.0 |
| 6 vandn+6 vxor | 12.00 | 1.000 | 14.0 |
| 6 vror+6 vsll | 24.00 | 2.000 | 14.0 |
| vror chain (latency) | 36.00 | 3.000 | 14.0 |

## Gate

Best two-state kernel: V2 = 3559 cycles vs S2 = 2222 (1.60x). Gate (<= 0.85x): **FAIL**.
- V4: 3560 cycles vs 2 x S2 = 4444 (0.80x)
- Vn4: 3639 cycles vs 2 x S2 = 4444 (0.82x)
- H2: 3681 cycles vs 1.5 x S2 = 3333 (1.10x)
- Hs2: 3665 cycles vs 1.5 x S2 = 3333 (1.10x)
