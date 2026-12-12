# EXP-support-scalar stage 1 screen (K3 X100, 2026-12-12)

Tree `~/hqc-supportscalar` on cloudv = `git archive` of 2687688c (+ vendor submodule) + this
directory; GCC 15.2 (Bianbu, default `-mtune=spacemit-x100`), hw_build_fast.sh via
k3_screen.sh, eqcheck OK on every tag and level (72,000 distinct-support cases each). Each
screen: 4 interleaved rounds of `kem` on cores 3/7, T1_SHIPPED in every round, ratios within
a core. Screen 1 20:12–20:14, screen 2 20:16–20:19, screen 3 20:20–20:23, probe 20:23 Athens.
No other job on the host (load 2.2–2.9).

## KEM cycles vs T1_SHIPPED (median, 4 rounds; both cores agree in sign everywhere)

| screen | tag | HQC-128 | HQC-192 | HQC-256 |
|---|---|---:|---:|---:|
| 1 | B20 | +12.26% | +20.27% | +22.76% |
| 1 | P8 | −8.92% | −6.56% | −8.56% |
| 1 | P16 | +7.64% | +7.81% | +4.74% |
| 1 | P20 | +14.02% | +24.29% | +30.78% |
| 1 | P24 | +23.16% | +35.74% | +34.60% |
| 2 | Sn | −3.49% | +0.54% | −1.50% |
| 2 | P8n | −8.84% | −6.43% | −8.51% |
| 2 | P12 | −8.80% | −7.61% | −9.57% |
| 2 | P12n | −9.64% | −7.38% | −9.98% |
| 2 | P16n | −1.91% | +3.26% | +0.42% |
| 2 | P20n | +15.84% | +23.67% | +23.72% |
| 3 | P8s | −7.75% | −6.58% | −8.80% |
| 3 | P12s | −8.87% | −6.62% | −10.35% |
| 3 | P16s | −10.04% | −8.69% | −11.08% |
| 3 | P20s | −10.19% | −8.55% | −11.38% |
| 3 | P24s | −9.56% | −9.19% | −11.32% |

Screen 3 absolute KEM cycles: T1_SHIPPED 925,958 / 2,332,730 / 4,675,148; T1_P20s 837,859 /
2,134,026 / 4,142,481; T1_P16s 840,173 / 2,129,352 / 4,154,303.

## Why the large blocks lose without `s`

Entry loop (one support entry, one pass) in the K3 binaries, HQC-128:

| tag | insns | stack accesses |
|---|---:|---:|
| SHIPPED (inlined) | 45 | 9 |
| P8 (inlined) | 29 | 0 |
| P16 (inlined) | 98 | 45 |
| P20 (inlined) | 133 | 68 |
| P12n / P16n / P20n (out of line) | 43 / 89 / 133 | 2 / 36 / 68 |
| P16 / P20, `-fno-schedule-insns` | 53 / 65 | 0 / 0 |

Pre-RA scheduling under the X100 tuning keeps acc[] in memory from K = 16 on, whether
inlined or not. The `s` tags turn it off for the write only.

## Support write alone (probe, no LTO, 4 rounds)

| L | tag | per KEM cycles | / SHIPPED | IPC |
|---|---|---:|---:|---:|
| 128 | SHIPPED | 269,310 | 1.000 | 3.17 |
| 128 | P8 | 218,121 | 0.810 | 3.06 |
| 128 | P12 | 210,828 | 0.783 | 3.14 |
| 128 | P16s | 200,487 | 0.744 | 3.05 |
| 128 | P20s | 201,728 | 0.749 | 2.97 |
| 128 | P24s | 200,286 | 0.744 | 3.25 |
| 192 | SHIPPED | 823,622 | 1.000 | 3.14 |
| 192 | P16s | 610,827 | 0.742 | 3.04 |
| 192 | P20s | 608,706 | 0.739 | 3.00 |
| 192 | P24s | 606,987 | 0.737 | 3.27 |
| 256 | SHIPPED | 1,719,291 | 1.000 | 3.16 |
| 256 | P16s | 1,278,054 | 0.743 | 3.04 |
| 256 | P20s | 1,266,890 | 0.737 | 3.02 |
| 256 | P24s | 1,264,438 | 0.735 | 3.29 |

Full probe table: `raw-screen/probe-summary.md`.
