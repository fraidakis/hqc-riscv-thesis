# EXP-zvbc-comba K3 screen s1 (2026-12-12 22:13-22:15 Athens)

Tree: 28122fb3 + EXP-zvbc-comba, synced to cloudv ~/hqc-zvbccomba. GCC 15.2 (Makefile.hw via hw_build_fast.sh), N_ITER=1000, 4 rounds on cores 3/7. eqcheck vs scalar_zb: OK 1000/1000 for T3_R/T3_CR/T3_FC at every level.

## mul: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / T3_SHIPPED | / T2_SHIPPED | rounds |
|---|---|---|---|---|---|---|
| 128 | T3_FC | 37,538 [37,438-37,689] | 92,748 | 0.325 | 0.866 | 4 (2 cores) |
| 128 | T2_SHIPPED | 43,331 [43,273-43,479] | 123,688 | 0.375 | 1.000 | 4 (2 cores) |
| 128 | T3_CR | 68,280 [67,993-68,669] | 47,745 | 0.591 | 1.576 | 4 (2 cores) |
| 128 | T3_SHIPPED | 115,606 [115,417-115,662] | 70,338 | 1.000 | 2.666 | 4 (2 cores) |
| 128 | T3_R | 123,178 [122,738-123,464] | 69,448 | 1.065 | 2.840 | 4 (2 cores) |
| 192 | T3_FC | 113,064 [112,947-113,247] | 276,788 | 0.323 | 0.869 | 4 (2 cores) |
| 192 | T2_SHIPPED | 130,128 [129,964-130,474] | 371,816 | 0.372 | 1.000 | 4 (2 cores) |
| 192 | T3_CR | 205,050 [204,478-205,745] | 141,501 | 0.586 | 1.575 | 4 (2 cores) |
| 192 | T3_SHIPPED | 350,132 [349,526-350,425] | 208,514 | 1.000 | 2.689 | 4 (2 cores) |
| 192 | T3_R | 370,735 [370,468-371,388] | 205,688 | 1.059 | 2.849 | 4 (2 cores) |
| 256 | T3_FC | 239,015 [237,800-239,597] | 631,655 | 0.428 | 0.903 | 4 (2 cores) |
| 256 | T2_SHIPPED | 264,494 [264,190-264,655] | 823,801 | 0.474 | 1.000 | 4 (2 cores) |
| 256 | T3_CR | 319,538 [319,095-320,051] | 214,045 | 0.573 | 1.208 | 4 (2 cores) |
| 256 | T3_SHIPPED | 557,600 [557,159-557,699] | 325,161 | 1.000 | 2.108 | 4 (2 cores) |
| 256 | T3_R | 588,202 [587,324-589,133] | 315,384 | 1.055 | 2.224 | 4 (2 cores) |

### mul: screen verdict (threshold 1%)
| L | TAG | vs | delta | verdict | per core |
|---|---|---|---|---|---|
| 128 | T3_CR | T3_SHIPPED | -40.90% | faster | c3 -40.95%, c7 -40.85% |
| 128 | T3_FC | T3_SHIPPED | -67.51% | faster | c3 -67.54%, c7 -67.48% |
| 128 | T3_R | T3_SHIPPED | +6.55% | slower | c3 +6.66%, c7 +6.43% |
| 192 | T3_CR | T3_SHIPPED | -41.41% | faster | c3 -41.29%, c7 -41.53% |
| 192 | T3_FC | T3_SHIPPED | -67.70% | faster | c3 -67.72%, c7 -67.68% |
| 192 | T3_R | T3_SHIPPED | +5.94% | slower | c3 +5.88%, c7 +5.99% |
| 256 | T3_CR | T3_SHIPPED | -42.68% | faster | c3 -42.67%, c7 -42.70% |
| 256 | T3_FC | T3_SHIPPED | -57.16% | faster | c3 -57.18%, c7 -57.14% |
| 256 | T3_R | T3_SHIPPED | +5.51% | slower | c3 +5.61%, c7 +5.40% |
