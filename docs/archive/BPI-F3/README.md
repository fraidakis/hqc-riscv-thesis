> **Historical (archived 2026-12-09).** Kept for provenance; it is out of date. Variant names, paths, flags and platforms may no longer exist, and relative links may be broken. For the current layout and commands see the top-level `README.md`.

# Working with the BPI-F3

Operational notes for the Banana Pi BPI-F3 (SpacemiT X60) lab board used for the hardware
benchmarks (`scripts/bench/run_bench.sh --platform hw`, `Makefile.hw`).

## Board-side workflow

- **Repo location**: `/home/banana/hqc-riscv`, owned by the `banana` user. You SSH in as
  `root` (needed for `nice`, `taskset`, `chrt` and the CPU governor), so run repo commands as
  `banana`:
  ```bash
  ssh root@192.168.1.50 "su - banana -c 'cd /home/banana/hqc-riscv && git pull'"
  ```
- **The board cannot push.** It pulls through a read-only ed25519 deploy key
  (`/home/banana/.ssh/id_ed25519_hqc`, scoped to this repo only, routed via
  `/home/banana/.ssh/config`). Code goes host → push → board pull. Results come back
  board → host with `scp` only. Don't put personal SSH keys on the board (shared lab).
- **Iteration presets**: `Makefile.hw` takes `MODE=dev` (default: N_ITER=100, N_WARMUP=10)
  or `MODE=publish` (N_ITER=10000, N_WARMUP=100). The dev median is within 1–2% of publish.
  Warmup mainly affects max/stddev (cold i-cache), not the median. Use `publish` for numbers
  that go in the thesis.
- **Package audit trail**: record every package installed on the board in
  [installed_packages.md](installed_packages.md) (shared lab board, the professor requires it).

## SSH access from the host

### Connection parameters

When `--remote` is not given, the scripts read the target from
`docs/archive/BPI-F3/bpi-f3-credentials.env` (gitignored; copy
`bpi-f3-credentials.env.example` to create it):

| Variable | Default |
|----------|---------|
| `BPI_HOST` | 192.168.1.50 |
| `BPI_USER` | root |
| `BPI_PASS` | (only needed for the `sshpass` fallback) |

The effective remote is `${BPI_USER}@${BPI_HOST}`, so changing the board's IP only means
editing the credentials file.

### Key-based authentication (one-time setup)

```bash
ssh-copy-id root@192.168.1.50            # prompts for the password once
ssh -o BatchMode=yes root@192.168.1.50 echo ok   # should print "ok" with no prompt
```

### Fallback

`run_bench.sh`, `run_profile.sh` and `run_compiler_compare.sh` try key auth first. If it
fails, they fall back to `sshpass` with `BPI_PASS` (requires `sshpass` installed) and print a
reminder to run `ssh-copy-id`. `sshpass` exposes the password in `/proc/<pid>/cmdline`, which
is acceptable only for this lab board. `run_sweep.sh` has no fallback and requires keys.
