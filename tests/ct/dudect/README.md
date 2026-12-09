# dudect timing test (K3 X100)

Statistical timing-leakage test after Reparaz et al. (2016), run natively on
the SpacemiT K3 (X100 cores, cloudv).

**Why it is kept next to the trace check.** The Spike trace check
(`tests/ct/trace/`) proves that control flow, loop bounds, `vl` and memory
addresses do not depend on secrets. It cannot see whether an instruction's
latency depends on its operand values (e.g. `clmul`, `vclmul`, `vcpop.m`) on a
real core. dudect measures exactly that, so it is the hardware-latency half of
the constant-time evidence.

## Method

- Two input classes, interleaved at random: fixed (class A) and fresh random
  (class B) secret inputs. All inputs of a batch are generated before the timed
  loop (prepare-then-measure), so both classes see the same cache state.
- One warm-up batch is discarded.
- Timing: `perf_event_open` cycle counter around each call.
- Two Welch t-tests: on all samples, and on samples below the batch's 95th
  percentile (removes interrupt/OS outliers).
- Verdict: LEAKAGE as soon as |t| > 4.5, PASS once `N_MAX` samples are in.
  A PASS means no leak was detected at that sample count, not a proof.

| Harness | Target | Classes |
|---|---|---|
| `dudect_polymul.c` | `vect_mul` | fixed vs random operands |
| `dudect_kem.c` | `crypto_kem_dec` | fixed vs fresh (sk, ct) pairs |

## Build and run (on cloudv)

```bash
make -f Makefile.hw SUITE=dudect TARGET=polymul LEVEL=128 POLYMUL=vector_zvk
make -f Makefile.hw SUITE=dudect TARGET=polymul LEVEL=128 POLYMUL=vector_zvk run   # taskset -c 7

# KEM: pass the decoder of the variant's track (default DECODE=ref is the scalar track)
make -f Makefile.hw SUITE=dudect TARGET=kem LEVEL=128 POLYMUL=vector_zvk DECODE=zvbc
make -f Makefile.hw SUITE=dudect TARGET=kem LEVEL=128 POLYMUL=vector_rvv DECODE=rvv
```

Binaries go to `build-hw/dudect_<target>_hqc<L>_<variant>`; experiments override
`POLYMUL_SRC`, `EXTRA_CFLAGS` and `OUTDIR` (see `experiments/EXP-rvv-t2-opt/k3_dudect.sh`).
Do not build while a timing run is active on the host.

| Knob | Values | Default |
|---|---|---|
| `MODE` | `dev` (N_MAX 100k, batch 5k) · `publish` (N_MAX 10M, batch 10k) | `dev` |
| `T_THRESH` | t threshold | 4.5 |
| `SEED` | fixed PRNG seed for a reproducible run | `/dev/urandom` |

The seed is always printed to stderr, so any run can be replayed with `SEED=`.

## Output

Progress and the verdict go to stderr:

```
[dudect] batch 20: n= 100000  t1=  1.627  t2=  0.995
[dudect] RESULT: no leakage detected (target=vect_mul variant=scalar_zb level=128 n=100000 t1=1.627 t2=0.995)
```

A per-batch CSV (`batch,n_measurements,t_statistic_first_order,t_statistic_second_order`)
is written to `results/ct_verify/dudect/` (override with `--outdir DIR`).
Experiments keep the stderr logs under `experiments/EXP-*/data/k3/dudect/`.

## Known limitations

- The host is shared and runs without root, so there is no `nice -20` and the
  governor is not `performance`; noise lowers the test's power.
- There is no positive control yet (a variant with a deliberate k-cycle leak),
  so a PASS does not state the smallest leak the setup would detect.
