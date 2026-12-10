# perf stat, T1R vs SHIPPED (= T1LRni), session promo-comba, 2026-12-09

K3 X100 (cloudv), core 3, `perf stat -e cycles:u,instructions:u,L1-dcache-loads:u,L1-dcache-stores:u`
on the whole mul bench (build-opt/<TAG>/bench_hw_mul_hqc<L>_scalar_zb, N_ITER=1000), 3 interleaved
runs per binary, median. The bench holds its own counters, so these counts are multiplexed and scaled
(35-51% coverage): use the ratios for direction. Raw perf outputs: archived (see notes.md, Data).

| Config | L | cycles | instructions | IPC | L1D loads | L1D stores |
|---|---|---|---|---|---|---|
| T1R | 128 | 192.8M | 564.7M | 2.93 | 155.5M | 123.6M |
| SHIPPED | 128 | 142.3M | 441.1M | 3.10 | 85.5M | 51.5M |
| T1R / SHIPPED | 128 | 1.35x | 1.28x | | 1.82x | 2.40x |
| T1R | 192 | 606.9M | 1757.9M | 2.90 | 479.2M | 375.7M |
| SHIPPED | 192 | 435.5M | 1341.6M | 3.08 | 263.6M | 158.6M |
| T1R / SHIPPED | 192 | 1.39x | 1.31x | | 1.82x | 2.37x |
| T1R | 256 | 1563.3M | 4621.9M | 2.96 | 1462.5M | 971.3M |
| SHIPPED | 256 | 909.7M | 3047.4M | 3.35 | 534.0M | 358.4M |
| T1R / SHIPPED | 256 | 1.72x | 1.52x | | 2.74x | 2.71x |
