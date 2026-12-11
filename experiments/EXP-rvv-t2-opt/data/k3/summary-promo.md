<!-- Promotion check of T2VPIPE + T2RED on the shipped vector_rvv, K3 X100, 2026-12-11 17:36-17:39 Athens, load 3.3-4.6.
     Tags as built then: OLD = shipped src; VPIPE (built as VP29) = pipelined combine + RVV reduce, tree threshold 29;
     VPIPE+h27 (built as VP) = also hybrid threshold 27 (differs from VPIPE only at HQC-256; one binary at 128/192, timed once). -->


## mul: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / OLD | rounds |
|---|---|---|---|---|---|
| 128 | VPIPE+h27 | 42,996 [42,933-43,173] | 120,927 | 0.993 | 5 |
| 128 | OLD | 43,294 [43,205-43,754] | 123,688 | 1.000 | 5 |
| 192 | OLD | 130,106 [129,933-130,155] | 371,816 | 1.000 | 5 |
| 192 | VPIPE+h27 | 130,852 [130,116-131,047] | 366,185 | 1.006 | 5 |
| 256 | VPIPE | 262,462 [262,118-262,909] | 816,042 | 0.992 | 5 |
| 256 | VPIPE+h27 | 262,767 [262,299-263,062] | 766,177 | 0.993 | 5 |
| 256 | OLD | 264,497 [264,036-264,894] | 823,801 | 1.000 | 5 |

## kem: median cycles over rounds [min-max]
| L | TAG | cycles | instret | / OLD | rounds |
|---|---|---|---|---|---|
| 128 | VPIPE+h27 | 871,220 [870,069-872,098] | 1,543,348 | 1.000 | 5 |
| 128 | OLD | 871,293 [870,711-872,448] | 1,559,915 | 1.000 | 5 |
| 192 | VPIPE+h27 | 1,953,303 [1,952,389-1,956,105] | 3,731,716 | 0.999 | 5 |
| 192 | OLD | 1,956,158 [1,955,970-1,956,753] | 3,765,506 | 1.000 | 5 |
| 256 | VPIPE+h27 | 3,578,326 [3,578,251-3,578,543] | 7,141,068 | 0.994 | 5 |
| 256 | VPIPE | 3,587,103 [3,586,250-3,587,957] | 7,440,249 | 0.996 | 5 |
| 256 | OLD | 3,601,016 [3,598,005-3,603,349] | 7,486,802 | 1.000 | 5 |
