# Spike trace-equivalence check

A deterministic constant-time check that runs on Spike and covers every variant,
including RVV and Zvbc code at any VLEN.

`ct_trace.c` calls each operation several times on different secret inputs:

| Op | Trials | What varies |
|---|---|---|
| `polymul` | 8 | secret operand: sparse w=ω_r, zero, all-ones, x^0, x^(n-1), sparse w=ω, 2× dense; public operand random |
| `keypair` | 4 | PRNG seed |
| `encaps` | 4 | PRNG seed (m, salt); public key fixed |
| `decaps` | 6 | key pair and ciphertext; trial 4 has a tampered ciphertext, trial 5 a random one (implicit rejection) |

Each call is bracketed by `ct_trace_begin()` / `ct_trace_end()`. All buffers are
static and every call uses the same call site, so constant-time code gives
identical traces. `scripts/test/ct_trace_check.py` runs the ELF under
`spike --log-commits`, cuts the log at the markers and requires every trial of
an op to have the same sequence of PCs and memory addresses. Spike logs one
address per element for vector loads and stores, so vector addressing and `vl`
are covered too.

A difference means secret-dependent control flow, loop bounds, `vl`, or
addresses, whether in the source or introduced by the compiler. The report
gives the first divergence (symbol, source line, both next PCs or both
addresses) and every function whose trace differs.

**Not covered:** operand-dependent instruction latency (e.g. a `clmul` or
`vclmul` whose timing depends on its values). That is a property of the
hardware; it needs dudect on the K3 (`tests/ct/dudect/`) or the Zvkt guarantee.
`scripts/ci/check_zvkt.py` (run by the KAT workflow on the vector ELFs) checks
statically that every vector instruction is on the Zvkt list. With `--scalar`
it also checks every scalar instruction against the Zkt list (Zba, Zbs, the
Zbb ops outside Zbkb, `clmulr`, div/rem, ... fail). Accepted exceptions, each
with a reason why its operands are public, are in `tests/ct/zkt_allowlist.txt`.

## Running

```bash
source toolchain/toolchain.env
scripts/test/run_ct_trace.sh --variant vector_zvk --level 128
scripts/test/run_ct_trace.sh --variant scalar_zb --level all
scripts/test/run_ct_trace.sh --variant vector_zvk --level 128 --vlen 512        # built for and run at VLEN 512
scripts/test/run_ct_trace.sh --variant vector_zvk --level 128 --no-allowlist   # show allowed divergences too
```

The ELF is `ct_trace_hqc<L>_<variant>` in the variant's KAT build dir
(`build/spike/kat_kopt_d<decode>`, plus `_vlen<N>` for `--vlen` other than 256), so the decoder follows the variant's track.
One level of an optimized variant takes about 20–60 s. `scalar_ref` runs the
bit-serial vendor multiplication and takes minutes per level.

## Allowlist

`allowlist.txt` lists functions whose internal divergence is accepted, each with
the argument for why it is safe. Each call to them (callees included) is cut
out of both traces up to the return address before comparing, so everything
outside them is still checked exactly. Keep the list short; a new entry needs
the same kind of argument as the existing one.
