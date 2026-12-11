# EXP-rs-msg-only Spike session s1 (2026-12-11)

Tree: HEAD 5b65cde3 + uncommitted KWS Keccak promotion (src/common/fips202_zbb.c etc.), same for all tags.
Command: `EQ=1 CT=1 experiments/EXP-rs-msg-only/run_sim.sh TAG` for TAG in SHIPPED MO00 MO MOV (Spike, GCC toolchain, N_ITER=1).
Deterministic: rerunning the command regenerates these lines.

```
SHIPPED scalar_zb L128: KAT PASS, vect_mul instret 147540
SHIPPED scalar_zb L128: keypair instret 524335
SHIPPED scalar_zb L128: encaps instret 964457
SHIPPED scalar_zb L128: decaps instret 2171692
SHIPPED scalar_zb L192: KAT PASS, vect_mul instret 455710
SHIPPED scalar_zb L192: keypair instret 1366499
SHIPPED scalar_zb L192: encaps instret 2537814
SHIPPED scalar_zb L192: decaps instret 4775580
SHIPPED scalar_zb L256: KAT PASS, vect_mul instret 1014312
SHIPPED scalar_zb L256: keypair instret 2730656
SHIPPED scalar_zb L256: encaps instret 5074854
SHIPPED scalar_zb L256: decaps instret 9302382
SHIPPED scalar_zb L128: decode instret 686750
SHIPPED scalar_zb L192: decode instret 961776
SHIPPED scalar_zb L256: decode instret 1771590
SHIPPED scalar_zb L128: CT trace PASS
SHIPPED scalar_zb L192: CT trace PASS
SHIPPED scalar_zb L256: CT trace PASS
SHIPPED vector_rvv L128: KAT PASS, vect_mul instret 149127
SHIPPED vector_rvv L128: keypair instret 269502
SHIPPED vector_rvv L128: encaps instret 527341
SHIPPED vector_rvv L128: decaps instret 1022971
SHIPPED vector_rvv L192: KAT PASS, vect_mul instret 449802
SHIPPED vector_rvv L192: keypair instret 671085
SHIPPED vector_rvv L192: encaps instret 1327315
SHIPPED vector_rvv L192: decaps instret 2354966
SHIPPED vector_rvv L256: KAT PASS, vect_mul instret 1039817
SHIPPED vector_rvv L256: keypair instret 1405282
SHIPPED vector_rvv L256: encaps instret 2794847
SHIPPED vector_rvv L256: decaps instret 4921275
SHIPPED vector_rvv L128: decode instret 149270
SHIPPED vector_rvv L192: decode instret 189214
SHIPPED vector_rvv L256: decode instret 452779
SHIPPED vector_rvv L128: CT trace PASS
SHIPPED vector_rvv L192: CT trace PASS
SHIPPED vector_rvv L256: CT trace PASS
SHIPPED vector_zvk L128: KAT PASS, vect_mul instret 69547
SHIPPED vector_zvk L128: keypair instret 189922
SHIPPED vector_zvk L128: encaps instret 368181
SHIPPED vector_zvk L128: decaps instret 721700
SHIPPED vector_zvk L192: KAT PASS, vect_mul instret 205530
SHIPPED vector_zvk L192: keypair instret 426813
SHIPPED vector_zvk L192: encaps instret 838771
SHIPPED vector_zvk L192: decaps instret 1539193
SHIPPED vector_zvk L256: KAT PASS, vect_mul instret 318067
SHIPPED vector_zvk L256: keypair instret 683532
SHIPPED vector_zvk L256: encaps instret 1351347
SHIPPED vector_zvk L256: decaps instret 2558719
SHIPPED vector_zvk L128: decode instret 86739
SHIPPED vector_zvk L192: decode instret 106257
SHIPPED vector_zvk L256: decode instret 255473
SHIPPED vector_zvk L128: CT trace PASS
SHIPPED vector_zvk L192: CT trace PASS
SHIPPED vector_zvk L256: CT trace PASS
exit 0
MO00 scalar_zb L128: KAT PASS, vect_mul instret 147540
MO00 scalar_zb L128: keypair instret 524335
MO00 scalar_zb L128: encaps instret 964457
MO00 scalar_zb L128: decaps instret 2171694
MO00 scalar_zb L192: KAT PASS, vect_mul instret 455710
MO00 scalar_zb L192: keypair instret 1366499
MO00 scalar_zb L192: encaps instret 2537814
MO00 scalar_zb L192: decaps instret 4775582
MO00 scalar_zb L256: KAT PASS, vect_mul instret 1014312
MO00 scalar_zb L256: keypair instret 2730656
MO00 scalar_zb L256: encaps instret 5074854
MO00 scalar_zb L256: decaps instret 9302384
MO00 scalar_zb L128: decode instret 686752
MO00 scalar_zb L192: decode instret 961778
MO00 scalar_zb L256: decode instret 1771592
MO00 scalar_zb L128: CT trace PASS
MO00 scalar_zb L192: CT trace PASS
MO00 scalar_zb L256: CT trace PASS
MO00 vector_rvv L128: KAT PASS, vect_mul instret 149127
MO00 vector_rvv L128: keypair instret 269502
MO00 vector_rvv L128: encaps instret 527341
MO00 vector_rvv L128: decaps instret 1022973
MO00 vector_rvv L192: KAT PASS, vect_mul instret 449802
MO00 vector_rvv L192: keypair instret 671085
MO00 vector_rvv L192: encaps instret 1327315
MO00 vector_rvv L192: decaps instret 2354968
MO00 vector_rvv L256: KAT PASS, vect_mul instret 1039817
MO00 vector_rvv L256: keypair instret 1405282
MO00 vector_rvv L256: encaps instret 2794847
MO00 vector_rvv L256: decaps instret 4921277
MO00 vector_rvv L128: decode instret 149272
MO00 vector_rvv L192: decode instret 189216
MO00 vector_rvv L256: decode instret 452781
MO00 vector_rvv L128: CT trace PASS
MO00 vector_rvv L192: CT trace PASS
MO00 vector_rvv L256: CT trace PASS
MO00 vector_zvk L128: KAT PASS, vect_mul instret 69547
MO00 vector_zvk L128: keypair instret 189922
MO00 vector_zvk L128: encaps instret 368181
MO00 vector_zvk L128: decaps instret 721702
MO00 vector_zvk L192: KAT PASS, vect_mul instret 205530
MO00 vector_zvk L192: keypair instret 426813
MO00 vector_zvk L192: encaps instret 838771
MO00 vector_zvk L192: decaps instret 1539195
MO00 vector_zvk L256: KAT PASS, vect_mul instret 318067
MO00 vector_zvk L256: keypair instret 683532
MO00 vector_zvk L256: encaps instret 1351347
MO00 vector_zvk L256: decaps instret 2558721
MO00 vector_zvk L128: decode instret 86741
MO00 vector_zvk L192: decode instret 106259
MO00 vector_zvk L256: decode instret 255475
MO00 vector_zvk L128: CT trace PASS
MO00 vector_zvk L192: CT trace PASS
MO00 vector_zvk L256: CT trace PASS
MO00 scalar_zb: EQ L128 OK within-capacity 640/640 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
MO00 scalar_zb: EQ L192 OK within-capacity 680/680 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
MO00 scalar_zb: EQ L256 OK within-capacity 1200/1200 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
MO00 vector_rvv: EQ L128 OK within-capacity 640/640 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
MO00 vector_rvv: EQ L192 OK within-capacity 680/680 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
MO00 vector_rvv: EQ L256 OK within-capacity 1200/1200 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
MO00 vector_zvk: EQ L128 OK within-capacity 640/640 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
MO00 vector_zvk: EQ L192 OK within-capacity 680/680 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
MO00 vector_zvk: EQ L256 OK within-capacity 1200/1200 | beyond: equal 240/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 40/40
exit 0
MO scalar_zb L128: KAT PASS, vect_mul instret 147540
MO scalar_zb L128: keypair instret 524335
MO scalar_zb L128: encaps instret 964457
MO scalar_zb L128: decaps instret 2084306
MO scalar_zb L192: KAT PASS, vect_mul instret 455710
MO scalar_zb L192: keypair instret 1366499
MO scalar_zb L192: encaps instret 2537814
MO scalar_zb L192: decaps instret 4662391
MO scalar_zb L256: KAT PASS, vect_mul instret 1014312
MO scalar_zb L256: keypair instret 2730656
MO scalar_zb L256: encaps instret 5074854
MO scalar_zb L256: decaps instret 9077861
MO scalar_zb L128: decode instret 614638
MO scalar_zb L192: decode instret 874099
MO scalar_zb L256: decode instret 1573369
MO scalar_zb L128: CT trace PASS
MO scalar_zb L192: CT trace PASS
MO scalar_zb L256: CT trace PASS
MO vector_rvv L128: KAT PASS, vect_mul instret 149127
MO vector_rvv L128: keypair instret 269502
MO vector_rvv L128: encaps instret 527341
MO vector_rvv L128: decaps instret 950896
MO vector_rvv L192: KAT PASS, vect_mul instret 449802
MO vector_rvv L192: keypair instret 671085
MO vector_rvv L192: encaps instret 1327315
MO vector_rvv L192: decaps instret 2266816
MO vector_rvv L256: KAT PASS, vect_mul instret 1039817
MO vector_rvv L256: keypair instret 1405282
MO vector_rvv L256: encaps instret 2794847
MO vector_rvv L256: decaps instret 4721550
MO vector_rvv L128: decode instret 77195
MO vector_rvv L192: decode instret 101064
MO vector_rvv L256: decode instret 253054
MO vector_rvv L128: CT trace PASS
MO vector_rvv L192: CT trace PASS
MO vector_rvv L256: CT trace PASS
MO vector_zvk L128: KAT PASS, vect_mul instret 69547
MO vector_zvk L128: keypair instret 189922
MO vector_zvk L128: encaps instret 368181
MO vector_zvk L128: decaps instret 684476
MO vector_zvk L192: KAT PASS, vect_mul instret 205530
MO vector_zvk L192: keypair instret 426813
MO vector_zvk L192: encaps instret 838771
MO vector_zvk L192: decaps instret 1502248
MO vector_zvk L256: KAT PASS, vect_mul instret 318067
MO vector_zvk L256: keypair instret 683532
MO vector_zvk L256: encaps instret 1351347
MO vector_zvk L256: decaps instret 2447101
MO vector_zvk L128: decode instret 49515
MO vector_zvk L192: decode instret 69312
MO vector_zvk L256: decode instret 143855
MO vector_zvk L128: CT trace PASS
MO vector_zvk L192: CT trace PASS
MO vector_zvk L256: CT trace PASS
MO scalar_zb: EQ L128 OK within-capacity 640/640 | beyond: equal 231/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 37/40
MO scalar_zb: EQ L192 OK within-capacity 680/680 | beyond: equal 223/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 38/40
MO scalar_zb: EQ L256 OK within-capacity 1200/1200 | beyond: equal 209/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 34/40
MO vector_rvv: EQ L128 OK within-capacity 640/640 | beyond: equal 231/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 37/40
MO vector_rvv: EQ L192 OK within-capacity 680/680 | beyond: equal 223/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 38/40
MO vector_rvv: EQ L256 OK within-capacity 1200/1200 | beyond: equal 209/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 34/40
MO vector_zvk: EQ L128 OK within-capacity 640/640 | beyond: equal 231/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 37/40
MO vector_zvk: EQ L192 OK within-capacity 680/680 | beyond: equal 223/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 38/40
MO vector_zvk: EQ L256 OK within-capacity 1200/1200 | beyond: equal 209/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 34/40
exit 0
MOV vector_rvv L128: KAT PASS, vect_mul instret 149127
MOV vector_rvv L128: keypair instret 269502
MOV vector_rvv L128: encaps instret 527341
MOV vector_rvv L128: decaps instret 935953
MOV vector_rvv L192: KAT PASS, vect_mul instret 449802
MOV vector_rvv L192: keypair instret 671085
MOV vector_rvv L192: encaps instret 1327315
MOV vector_rvv L192: decaps instret 2241913
MOV vector_rvv L256: KAT PASS, vect_mul instret 1039817
MOV vector_rvv L256: keypair instret 1405282
MOV vector_rvv L256: encaps instret 2794847
MOV vector_rvv L256: decaps instret 4661716
MOV vector_rvv L128: decode instret 62253
MOV vector_rvv L192: decode instret 76162
MOV vector_rvv L256: decode instret 193221
MOV vector_rvv L128: CT trace PASS
MOV vector_rvv L192: CT trace PASS
MOV vector_rvv L256: CT trace PASS
MOV vector_zvk L128: KAT PASS, vect_mul instret 69547
MOV vector_zvk L128: keypair instret 189922
MOV vector_zvk L128: encaps instret 368181
MOV vector_zvk L128: decaps instret 669532
MOV vector_zvk L192: KAT PASS, vect_mul instret 205530
MOV vector_zvk L192: keypair instret 426813
MOV vector_zvk L192: encaps instret 838771
MOV vector_zvk L192: decaps instret 1477344
MOV vector_zvk L256: KAT PASS, vect_mul instret 318067
MOV vector_zvk L256: keypair instret 683532
MOV vector_zvk L256: encaps instret 1351347
MOV vector_zvk L256: decaps instret 2387266
MOV vector_zvk L128: decode instret 34571
MOV vector_zvk L192: decode instret 44408
MOV vector_zvk L256: decode instret 84020
MOV vector_zvk L128: CT trace PASS
MOV vector_zvk L192: CT trace PASS
MOV vector_zvk L256: CT trace PASS
MOV vector_rvv: EQ L128 OK within-capacity 640/640 | beyond: equal 231/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 37/40
MOV vector_rvv: EQ L192 OK within-capacity 680/680 | beyond: equal 223/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 38/40
MOV vector_rvv: EQ L256 OK within-capacity 1200/1200 | beyond: equal 209/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 34/40
MOV vector_zvk: EQ L128 OK within-capacity 640/640 | beyond: equal 231/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 37/40
MOV vector_zvk: EQ L192 OK within-capacity 680/680 | beyond: equal 223/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 38/40
MOV vector_zvk: EQ L256 OK within-capacity 1200/1200 | beyond: equal 209/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 34/40
exit 0
```

check_zvkt.py --scalar on hqc{128,192,256}_<variant>.elf: MO (scalar_zb, vector_rvv, vector_zvk) PASS, MOV (vector_rvv, vector_zvk) PASS.
