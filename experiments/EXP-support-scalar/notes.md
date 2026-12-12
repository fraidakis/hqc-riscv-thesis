# EXP-support-scalar — XOR-prefix scalar support write (Tier 1)

## Question

The scalar branch of `vect_write_support_to_vector` (src/vector.c) is the constant-time
O(n·w) scan: for every 8-word pass and support entry s, word k gets
`((s ^ (b + 64k)) < 64) << s` (xor, sltiu, sll, or), with the 8 values b + 64k held in
registers. GCC 15.2 emits 36 instructions per entry per pass, 4.5 per (word, entry) pair.
It is 29.5 / 35.1 / 37.4% of the Tier 1 KEM on the K3 (EXP-t1t2-support s3), the largest
Tier 1 item after the polymul. The RVV trick of EXP-support-rvv (one lane compare shared by
12 strips) needs vector lanes and does not carry over.

## Idea

Both samplers return distinct entries, so within a word OR = XOR = ADD. On the pass offset
e = s - 64·base (64-bit; entries below the pass wrap to huge values):

- **Prefix (P<K>):** acc[k] ^= (e < 64(k+1)) << s, so acc[k] is the XOR of the entries in
  words 0..k of the pass and word k = acc[k] ^ acc[k-1]. That's 3 ops per pair (sltiu with an
  immediate, sll, xor). With no constant registers a pass can hold 20 words before GCC
  spills in the entry loop.
- **Block only (B<K>):** the same equality test as SHIPPED, but on e (addi + sltiu + sll + or,
  immediates). This tag isolates the larger pass from the 3-op prefix.

The last pass has VEC_N_SIZE_64 mod K words (compile-time). sll uses only s[5:0], and the
(int32_t) cast of s (< PARAM_N < 2^31) lets GCC skip the zero extension. All instructions
are on the Zkt list. The prefix variants need a distinct support (a repeated entry would
cancel); the vendor function does not. `eqcheck.c` therefore tests distinct supports only,
with edge positions at every pass boundary for K = 1..32.

GCC 15.2 (`-O3 -march=rv64gc_zbc`, non-LTO object), entry loop:

| tag | words/pass | entry-loop insns | per pair | spills in loop |
|---|---:|---:|---:|---:|
| SHIPPED | 8 | 36 | 4.50 | 0 |
| B20 | 20 | 84 | 4.20 | 0 |
| P8 | 8 | 29 | 3.63 | 0 |
| P16 | 16 | 53 | 3.31 | 0 |
| P20 | 20 | 65 | 3.25 | 0 |
| P24 | 24 | 83 | 3.46 | 6 |

`SUPPORT_MODE=0` compiles to the same object code as src/vector.c.

## Stage 1 screen

Spike (`CT=0 run_sim.sh TAG 128`, scalar_zb): KAT PASS and `check_zvkt.py --scalar` PASS for
B20, P8, P16, P20, P24. KEM instret at L128 (keypair + encaps + decaps):

| tag | keypair | encaps | decaps | KEM | vs SHIPPED |
|---|---:|---:|---:|---:|---:|
| SHIPPED | 524,335 | 964,457 | 1,683,648 | 3,172,440 | — |
| B20 | 512,837 | 944,969 | 1,658,411 | 3,116,217 | −1.8% |
| P8 | 490,905 | 907,481 | 1,609,957 | 3,008,343 | −5.2% |
| P16 | 479,553 | 888,158 | 1,584,958 | 2,952,669 | −6.9% |
| P20 | 476,965 | 883,736 | 1,579,242 | 2,939,943 | −7.3% |
| P24 | 484,467 | 896,501 | 1,595,758 | 2,976,726 | −6.2% |

Also P12, P12s, P16s, P20s: KAT PASS, zvkt PASS (P20s KEM 2,939,952 instret, as P20).

K3 (`k3_screen.sh … kem`, three screens of 4 rounds, `data/k3/summary-screen.md`), KEM vs
T1_SHIPPED:

| tag | HQC-128 | HQC-192 | HQC-256 |
|---|---:|---:|---:|
| P8 | −8.9% | −6.6% | −8.6% |
| P12 | −8.8% | −7.6% | −9.6% |
| P16 / P20 | +7.6 / +14.0% | +7.8 / +24.3% | +4.7 / +30.8% |
| B20 | +12.3% | +20.3% | +22.8% |
| P16s | −10.0% | −8.7% | −11.1% |
| P20s | −10.2% | −8.6% | −11.4% |
| P24s | −9.6% | −9.2% | −11.3% |

- The K3's GCC (Bianbu 15.2, `-mtune=spacemit-x100` by default) spills acc[] to the stack in
  the entry loop from K = 16 on (P20: 68 stack accesses per entry and pass). Pre-RA
  scheduling does this, not inlining: `noinline` alone (P16n/P20n) does not help, but
  turning off sched1 for the write (`s`) gives the local-GCC loop (P20s: 65 insns, no
  spills). The dev machine's riscv64-unknown-elf GCC 15.2 does not spill, because it does
  not default to the X100 tuning.
- B20 (larger pass, 4-op test) is slower even before spills count: the 3-op prefix is the gain.
- Support write alone (probe): P20s 0.75 / 0.74 / 0.74x SHIPPED cycles at IPC ~3.0 (SHIPPED
  3.16). The X100 retires ~3 scalar ALU ops per cycle here, so instructions per pair (4.5 ->
  3.25) translate almost directly into cycles.
- Expected from the shares (29.5 / 35.1 / 37.4% of the T1 KEM x 0.26): −7.7 / −9.1 / −9.7%;
  measured −10.2 / −8.6 / −11.4% (L128/L256 also lose the shipped loop's in-situ spills).
- Stage 2 candidates: P20s and P16s. P24s is within noise of them, but its entry loop
  spills even with sched1 off (6 stack accesses, local GCC), so it has no headroom.

## Stage 2 confirm (campaign c1, `data/k3/summary-c1.md`)

`k3_run.sh 5 "T1_SHIPPED T1_P16s T1_P20s" "probe kem"`, cores 3/7, 20:27 Athens, host otherwise idle.

| L | SHIPPED KEM | P16s | P20s | support write alone, P20s / SHIPPED |
|---|---:|---:|---:|---:|
| 128 | 926,942 | 840,759 (−9.2%) | 837,013 (−9.5%) | 201,723 / 269,298 = 0.749 |
| 192 | 2,333,023 | 2,133,363 (−8.6%) | 2,130,812 (−8.7%) | 608,625 / 823,566 = 0.739 |
| 256 | 4,674,470 | 4,155,157 (−11.0%) | 4,146,297 (−11.4%) | 1,266,939 / 1,719,261 = 0.737 |

Both cores agree within 0.4 points; SHIPPED ranges are disjoint from both finalists. P16s and
P20s overlap; P20s is ahead at every level with fewer instructions. **Promotion candidate:
P20s.**

## Promotion checks (P20s)

- **Spike** (`run_sim.sh P20s "128 192 256"`, scalar_zb): KAT, `check_zvkt.py --scalar` and CT
  trace PASS at all three levels, no new allowlist entries. VLEN runs do not apply (scalar code).
- **dudect on the K3** (`k3_dudect.sh`, dev, n = 100,000, cores 3/7, 20:31–20:35 Athens,
  `data/k3/dudect/`). No leakage in 9/9 (threshold |t| 4.5):

  | target | classes | tags × levels | max \|t\| |
  |---|---|---|---:|
  | `sup`: the write alone (EXP-support-rvv `dudect_support_shim.c` through `dudect_polymul.c`, weight omega_r) | support: fixed vs random | T1_P20s, T1_SHIPPED × 128/192/256 | 1.70 (SHIPPED L128); P20s 0.46 |
  | `kemfsk`: `crypto_kem_dec` with a fixed sk (the re-encryption writes the secret r1, r2, e supports) | ciphertext: fixed vs random | T1_P20s × 128/192/256 | 1.95 (L128) |

## Promotion (2026-12-12)

`src/vector.c`: the scalar branch is P20s written out (SUPPORT_PASS = 20, `support_pass`, the
`no-schedule-insns` attribute on the write under GCC), with the distinct-entry precondition in
the function comment. `scalar_ref` keeps the 8-word loop through `-DHQC_REF_SUPPORT_WRITE=1`
(CMake `VARIANT_COMPILE_OPTIONS` and `Makefile.hw` `EXTRA_CFLAGS` of scalar_ref), so the vendor
baseline does not move. The `scalar_zb_*` polymul ablations use the new write like scalar_zb.
Pre-change file: `experiments/dropped/snapshots/vector_pre_support_prefix/vector.c`. This
experiment's SHIPPED tags (`build_spec.sh`, `run_sim.sh`, `k3_dudect.sh`) now point to that
snapshot, and PROM is the plain build.

Checks on the promoted tree:
- Same code: with the dev GCC, `vect_write_support_to_vector` disassembles identically
  (registers included) to the P20s object for scalar_zb, and to the pre-change file for
  scalar_ref (Zbb/Zbs march + the define) and vector_rvv, at all three levels. On the K3,
  the T1_PROM KEM binaries are byte-identical to the timed T1_P20s binaries (and to `make -B`),
  so campaign c1 measures the promoted build and no re-timing is needed; the scalar_ref KEM
  binaries are byte-identical before and after; eqcheck on PROM OK (72,000 cases per level).
- Spike on the promoted tree (`run_sim.sh PROM "128 192 256"`): KAT, `check_zvkt.py --scalar` and CT
  trace PASS 18/18 (scalar_zb, vector_rvv, vector_zvk × 128/192/256), no new allowlist entries;
  scalar_ref KAT PASS 3/3.

## Files

| file | purpose |
|---|---|
| `src/vector.c` | src/vector.c at 98a2f5a0, scalar write selected by SUPPORT_MODE / SUP_K / SUP_NOINLINE / SUP_NOSCHED |
| `build_spec.sh` | hw_build_fast spec (tags T1_SHIPPED, S/B<K>/P<K> with n/s suffixes) + eqcheck + probe |
| `eqcheck.c` | native check against v[s>>6] \|= 1<<(s&63), distinct supports |
| `k3_run.sh` | interleaved timing, kinds kem, probe |
| `run_sim.sh` | Spike KAT + zvkt (+ CT trace with CT=1) on a scratch tree |

## Data

Tracked: `data/k3/summary-screen.md`, `data/k3/summary-c1.md`, `data/k3/dudect/*.txt` (9 logs; the per-sample CSVs stay on cloudv in `~/hqc-supportscalar/data-dudect/`).

Archived (not tracked): the per-round CSVs, status files and logs of the three screens, the
probe run (`raw-screen/`, 354 files) and campaign c1 (`raw-c1/`, 92 files), with the whole
`data/` tree in `~/Thesis/archive/support-scalar-raw-2026-12-12.tar.gz`. To regenerate:

```bash
tar xzf ~/Thesis/archive/support-scalar-raw-2026-12-12.tar.gz -C experiments
python3 scripts/experiments/summarize_k3.py experiments/EXP-support-scalar/data/k3/raw-screen/data-screen3 --base T1_SHIPPED --verdict 1
python3 scripts/experiments/summarize_k3.py experiments/EXP-support-scalar/data/k3/raw-c1/data-c1 --base T1_SHIPPED --verdict 1
python3 experiments/EXP-support-rvv/summarize_probe.py experiments/EXP-support-scalar/data/k3/raw-c1/data-c1 T1_SHIPPED
```

## Reproduce (cloudv)

```bash
bash scripts/experiments/k3_screen.sh experiments/EXP-support-scalar/build_spec.sh "T1_SHIPPED T1_P8s T1_P12s T1_P16s T1_P20s T1_P24s" kem
bash experiments/EXP-support-scalar/k3_run.sh 5 "T1_SHIPPED T1_P16s T1_P20s" "probe kem" data-c1
```
