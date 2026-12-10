# EXP-zkt-march K3 X100 summary, session z2 (2026-12-10): Keccak wrapper, Zbb on all functions (T1W) vs on the permutation only (T1N)

Tier 1 (scalar_zb, LTO) only; Tiers 2/3 .text is byte-identical between the two wrappers. 5 interleaved rounds x N_ITER=1000, core 7 (raw-z2-t1).
Regenerate: `python3 scripts/experiments/summarize_k3.py experiments/EXP-zkt-march/data/k3/raw-z2-t1 --base T1W`

## keccak: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T1W | rounds |
|---|---|---|---|---|---|
| 128 | T1W | 306,528 [305,360-307,699] | 1,050,091 | 1.000 | 5 |
| 128 | T1N | 311,343 [311,140-311,757] | 1,058,739 | 1.016 | 5 |
| 192 | T1W | 728,047 [726,389-730,109] | 2,365,417 | 1.000 | 5 |
| 192 | T1N | 728,370 [725,462-729,390] | 2,369,484 | 1.000 | 5 |
| 256 | T1W | 1,383,460 [1,377,107-1,387,599] | 4,930,194 | 1.000 | 5 |
| 256 | T1N | 1,403,548 [1,400,028-1,406,009] | 4,988,493 | 1.015 | 5 |

## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T1W | rounds |
|---|---|---|---|---|---|
| 128 | T1W | 1,187,305 [1,182,179-1,189,119] | 3,764,960 | 1.000 | 5 |
| 128 | T1N | 1,201,337 [1,194,639-1,202,667] | 3,764,108 | 1.012 | 5 |
| 192 | T1W | 2,792,868 [2,787,527-2,804,548] | 8,641,720 | 1.000 | 5 |
| 192 | T1N | 2,833,595 [2,829,094-2,845,928] | 8,640,785 | 1.015 | 5 |
| 256 | T1N | 5,517,166 [5,500,239-5,535,606] | 18,423,628 | 0.991 | 5 |
| 256 | T1W | 5,566,664 [5,541,048-5,571,162] | 18,424,422 | 1.000 | 5 |
