# EXP-rs-msg-only Spike session s2 (2026-12-11): combined with EXP-rm-swar RMSP

Tree: HEAD 5b65cde3 + uncommitted KWS Keccak promotion (identical to session s1), scalar_zb only.
Commands (`VARIANTS=scalar_zb CT=1`): `run_sim.sh SHIPPED`, `RM_TAG=RMSP run_sim.sh SHIPPED`, `EQ=1 run_sim.sh MO`, `EQ=1 RM_TAG=RMSP run_sim.sh MO`.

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
exit 0
SHIPPED+RMSP scalar_zb L128: KAT PASS, vect_mul instret 147540
SHIPPED+RMSP scalar_zb L128: keypair instret 524335
SHIPPED+RMSP scalar_zb L128: encaps instret 964457
SHIPPED+RMSP scalar_zb L128: decaps instret 1857222
SHIPPED+RMSP scalar_zb L192: KAT PASS, vect_mul instret 455710
SHIPPED+RMSP scalar_zb L192: keypair instret 1366499
SHIPPED+RMSP scalar_zb L192: encaps instret 2537814
SHIPPED+RMSP scalar_zb L192: decaps instret 4298042
SHIPPED+RMSP scalar_zb L256: KAT PASS, vect_mul instret 1014312
SHIPPED+RMSP scalar_zb L256: keypair instret 2730656
SHIPPED+RMSP scalar_zb L256: encaps instret 5074854
SHIPPED+RMSP scalar_zb L256: decaps instret 8534892
SHIPPED+RMSP scalar_zb L128: decode instret 362758
SHIPPED+RMSP scalar_zb L192: decode instret 464918
SHIPPED+RMSP scalar_zb L256: decode instret 973050
SHIPPED+RMSP scalar_zb L128: CT trace PASS
SHIPPED+RMSP scalar_zb L192: CT trace PASS
SHIPPED+RMSP scalar_zb L256: CT trace PASS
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
MO scalar_zb: EQ L128 OK within-capacity 640/640 | beyond: equal 231/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 37/40
MO scalar_zb: EQ L192 OK within-capacity 680/680 | beyond: equal 223/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 38/40
MO scalar_zb: EQ L256 OK within-capacity 1200/1200 | beyond: equal 209/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 34/40
exit 0
MO+RMSP scalar_zb L128: KAT PASS, vect_mul instret 147540
MO+RMSP scalar_zb L128: keypair instret 524335
MO+RMSP scalar_zb L128: encaps instret 964457
MO+RMSP scalar_zb L128: decaps instret 1769836
MO+RMSP scalar_zb L192: KAT PASS, vect_mul instret 455710
MO+RMSP scalar_zb L192: keypair instret 1366499
MO+RMSP scalar_zb L192: encaps instret 2537814
MO+RMSP scalar_zb L192: decaps instret 4184853
MO+RMSP scalar_zb L256: KAT PASS, vect_mul instret 1014312
MO+RMSP scalar_zb L256: keypair instret 2730656
MO+RMSP scalar_zb L256: encaps instret 5074854
MO+RMSP scalar_zb L256: decaps instret 8310371
MO+RMSP scalar_zb L128: decode instret 290646
MO+RMSP scalar_zb L192: decode instret 377241
MO+RMSP scalar_zb L256: decode instret 774829
MO+RMSP scalar_zb L128: CT trace PASS
MO+RMSP scalar_zb L192: CT trace PASS
MO+RMSP scalar_zb L256: CT trace PASS
MO+RMSP scalar_zb: EQ L128 OK within-capacity 640/640 | beyond: equal 231/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 37/40
MO+RMSP scalar_zb: EQ L192 OK within-capacity 680/680 | beyond: equal 223/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 38/40
MO+RMSP scalar_zb: EQ L256 OK within-capacity 1200/1200 | beyond: equal 209/240, shipped_ok 0, new_ok 0, exactly_one_ok 0 | random words: equal 34/40
exit 0
```
