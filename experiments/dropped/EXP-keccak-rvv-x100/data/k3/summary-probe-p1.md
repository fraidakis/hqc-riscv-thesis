## Permutation kernels (K3 X100, core 7, median of 3 rounds, best of 9 x 4000 calls)

| Kernel | vl | States | Cycles/call | Cycles/state | vs scalar per state | Instr/call | Spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| S1 | 0 | 1 | 1111 | 1111 | 1.00x | 3784 | 0.1% |
| S2 | 0 | 2 | 2222 | 1111 | 1.00x | 7566 | 0.1% |
| SG1 | 0 | 1 | 1102 | 1102 | 0.99x | 3773 | 0.3% |
| V1 | 1 | 1 | 6213 | 6213 | 5.59x | 8019 | 0.0% |
| V2 | 2 | 2 | 6213 | 3106 | 2.80x | 8019 | 0.0% |
| V4 | 4 | 4 | 6213 | 1553 | 1.40x | 8019 | 0.0% |
| Vn1 | 1 | 1 | 6512 | 6512 | 5.86x | 5728 | 0.0% |
| Vn2 | 2 | 2 | 6513 | 3256 | 2.93x | 5728 | 0.0% |
| Vn4 | 4 | 4 | 6513 | 1628 | 1.47x | 5728 | 0.0% |
| H1 | 1 | 2 | 6711 | 3356 | 3.02x | 10173 | 0.1% |
| H2 | 2 | 3 | 6711 | 2237 | 2.01x | 10173 | 0.1% |
| Hs1 | 1 | 2 | 6766 | 3383 | 3.04x | 14785 | 0.1% |
| Hs2 | 2 | 3 | 6768 | 2256 | 2.03x | 14785 | 0.1% |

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

## Gate

Best two-state kernel: V2 = 6213 cycles vs S2 = 2222 (2.80x). Gate (<= 0.85x): **FAIL**.
- V4: 6213 cycles vs 2 x S2 = 4444 (1.40x)
- Vn4: 6513 cycles vs 2 x S2 = 4444 (1.47x)
- H2: 6711 cycles vs 1.5 x S2 = 3333 (2.01x)
- Hs2: 6768 cycles vs 1.5 x S2 = 3333 (2.03x)
