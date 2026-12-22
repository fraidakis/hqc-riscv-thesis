# cmake/options.cmake
# Three orthogonal CMake cache variables that independently control which
# implementation is compiled for each of the three optimizable HQC components.
#
# Usage:
#   cmake -B build -DHQC_KECCAK_IMPL=ref -DHQC_DECODE_IMPL=rvv  # Track B
#   cmake -B build -DHQC_KECCAK_IMPL=ref -DHQC_DECODE_IMPL=zvbc # Track C
#
# All five POLYMUL_VARIANTS are always built regardless of these flags.
# The flags control which Keccak and Decoder sources are linked into every target.

# ── Phase 2 flag: Keccak / SHAKE implementation ───────────────────────────────
# The vectorized Keccak backends (zvbb_x2_soa, rvv_soa) were experimentally
# evaluated and found slower than scalar+Zbb on VLEN=256 in-order cores.
# They are archived under experiments/dropped/.
#
# The only stable Keccak implementation is the vendor scalar fips202.
# The ref-vs-opt distinction is now handled purely via ISA flags (Zbb for
# rori/andn idiom recognition): scalar_ref has none (HQC_SCALAR_MARCH), the
# optimized tracks from src/common/fips202_zbb.c (HQC_KECCAK_ZBB, below).
set(HQC_KECCAK_IMPL "ref" CACHE STRING
    "Keccak/SHAKE backend: ref (only stable option; vectorized paths archived)")
set_property(CACHE HQC_KECCAK_IMPL PROPERTY STRINGS "ref")

# ── Phase 3 flag: RM/RS concatenated decoder ─────────────────────────────────
# ref : vendor scalar reed_muller.c + reed_solomon.c (default)
# rvv : RVV RM decoder (reed_muller_rvv.c) + the Tier 1 RS (reed_solomon_scalar.c)
# zvbc : same decoder as rvv (kept as the vector_zvk track's name)
# rs_zvbc_exp : legacy alias of zvbc (kept for backward compatibility)
set(HQC_DECODE_IMPL "ref" CACHE STRING
    "RM/RS decoder backend: ref | rvv | zvbc | zvbc_BD | rm_rvv_E | rm_rvv_EH | rm_rvv_EHP")
set_property(CACHE HQC_DECODE_IMPL PROPERTY STRINGS "ref" "rvv" "zvbc" "zvbc_BD" "rm_rvv_E" "rm_rvv_EH" "rm_rvv_EHP")

# ── ISA strings: Zkt-safe base + Zbb only for Keccak ─────────────────────────
# The optimized tracks are built without Zbb and Zbs: Zbc's clmul/clmulh are the
# only bit-manipulation instructions the compiler may then pick, and both are on
# the Zkt data-independent-latency list. With Zbb/Zbs enabled globally, GCC put
# sext.h, max, minu, bexti, bext, binvi (not on the Zkt list) on secret data in
# the decoders, samplers and Keccak. Keccak gets Zbb (rori, andn, both on the
# Zkt list) through src/common/fips202_zbb.c, which adds Zbb per function; see
# its header. The K3 X100 has no Zbkb, so -march=..._zbkb is not an option.
# Checked by scripts/ci/check_zvkt.py --scalar (KAT workflow).
#
# HQC_SCALAR_MARCH: the vendor baseline scalar_ref only. The base ISA, so that the
# baseline uses none of the extensions under study (EXP-ref-official).
set(HQC_SCALAR_MARCH "rv64gc" CACHE STRING
    "ISA march for scalar_ref (base ISA)")
# HQC_SCALAR_CT_MARCH: the scalar_zb track (Tier 1) and its ablations.
set(HQC_SCALAR_CT_MARCH "rv64gc_zbc" CACHE STRING
    "ISA march for scalar_zb* (no Zbb/Zbs: Zkt-listed bitmanip only)")

# Vector variants. Zba (address generation: sh1add/sh2add/sh3add) was promoted
# on 2026-05-25 after ablation showed −5.6% polymul improvement on vector_zvk
# and −2.6% on vector_rvv (see docs/thesis-helper/optimizations/zba_ablation.md).
# Zba is not on the Zkt list either; in these builds it only computes addresses
# with public inputs (tests/ct/zkt_allowlist.txt).
set(HQC_VECTOR_MARCH "rv64gcv_zbc_zba" CACHE STRING
    "ISA march for vector_rvv* (no Zbb/Zbs; Keccak adds Zbb itself)")
set(HQC_VECTOR_ZVK_MARCH "rv64gcv_zbc_zba_zvbc_zvbb" CACHE STRING
    "ISA march for vector_zvk (no Zbb/Zbs; Keccak adds Zbb itself)")
# Build dirs configured before 2026-12-11 (vector) or 2026-12-22 (scalar_ref) cache
# the old defaults; move those (and only those) to the new defaults.
foreach(_pair
        "HQC_SCALAR_MARCH|rv64gc_zbc_zbb_zbs|rv64gc"
        "HQC_VECTOR_MARCH|rv64gcv_zbc_zbb_zba|rv64gcv_zbc_zba"
        "HQC_VECTOR_ZVK_MARCH|rv64gcv_zbc_zbb_zba_zvbc_zvbb|rv64gcv_zbc_zba_zvbc_zvbb")
    string(REPLACE "|" ";" _pair "${_pair}")
    list(GET _pair 0 _var)
    list(GET _pair 1 _old)
    list(GET _pair 2 _new)
    if("${${_var}}" STREQUAL "${_old}")
        get_property(_doc CACHE ${_var} PROPERTY HELPSTRING)
        set(${_var} "${_new}" CACHE STRING "${_doc}" FORCE)
        message(STATUS "[options] ${_var}: old default ${_old} -> ${_new}")
    endif()
endforeach()

# HQC_KECCAK_ZBB: ON builds the optimized tracks' Keccak from
# src/common/fips202_zbb.c (word-wise absorb/squeeze, Zbb for the permutation
# only); OFF from the vendor file at the track's base march (Keccak ablation).
# scalar_ref always uses the vendor file.
option(HQC_KECCAK_ZBB "Optimized tracks: compile Keccak with Zbb (fips202_zbb.c)" ON)

# ── Keccak bench ISA override ────────────────────────────────────────────────
# Controls the -march for the keccak micro-benchmark target (bench_keccak_hqcN).
# Default rv64gc_zbc_zbb: compiles the optimized tracks' src/common/fips202_zbb.c
# (Zbb on the whole file there, so the length min() may become minu; the KEM
# gives Zbb to the permutation only). A march without Zbb compiles the vendor
# fips202.c instead.
#
# Usage from scripts:
#   --keccak opt → HQC_KECCAK_BENCH_MARCH = rv64gc_zbc_zbb (with Zbb)
#   --keccak ref → HQC_KECCAK_BENCH_MARCH = rv64gc_zbc_zbs (without Zbb)
set(HQC_KECCAK_BENCH_MARCH "rv64gc_zbc_zbb" CACHE STRING
    "ISA march for keccak bench target (ref: rv64gc_zbc_zbs, opt: rv64gc_zbc_zbb)")

# ── Decode bench ISA override ─────────────────────────────────────────────────
# Controls the -march for the decode micro-benchmark target (bench_decode_hqcN).
# The optimized decoders are measured at their track's Zkt-safe base march
# (no Zbb/Zbs), as in the KEM; ref is the vendor decoder at the scalar_ref march.
#
# Usage from scripts (lib_bench.sh):
#   --decode ref       → HQC_DECODE_BENCH_MARCH = rv64gc (vendor decoder)
#   --decode scalar_zb → HQC_DECODE_BENCH_MARCH = rv64gcv_zbc_zvbc_zvbb (with Zbc)
#   --decode rvv/zvbc  → HQC_DECODE_BENCH_MARCH = rv64gcv_zbc_zba_zvbc_zvbb (default)
set(HQC_DECODE_BENCH_MARCH "rv64gcv_zbc_zba_zvbc_zvbb" CACHE STRING
    "ISA march for decode bench target (ref: rv64gc, vendor decoder)")

# ── Diagnostic messages ───────────────────────────────────────────────────────
message(STATUS "HQC configuration:")
message(STATUS "  POLYMUL  : matrix includes scalar_ref baseline and optimized variants")
message(STATUS "  KECCAK   : ${HQC_KECCAK_IMPL}")
message(STATUS "  DECODE   : ${HQC_DECODE_IMPL}")
if(HQC_KECCAK_IMPL STREQUAL "ref" AND HQC_DECODE_IMPL STREQUAL "ref")
    message(STATUS "  → Phase 1 build: polynomial multiplication head-to-head comparison")
elseif(HQC_KECCAK_IMPL STREQUAL "ref" AND HQC_DECODE_IMPL STREQUAL "rvv")
    message(STATUS "  → Track B build: RVV polymul/decoder with scalar reference Keccak")
elseif(HQC_KECCAK_IMPL STREQUAL "ref" AND (HQC_DECODE_IMPL STREQUAL "zvbc" OR HQC_DECODE_IMPL STREQUAL "rs_zvbc_exp"))
    message(STATUS "  → Track B+ build: RVV polymul with Zvbc RS decode backend")
endif()

# ── RVV vector-bits assumption ────────────────────────────────────────────────
# HQC_VECTOR_BITS controls the -mrvv-vector-bits=N Clang flag applied to all
# RVV-compiled sources (decode rvv/zvbc).
# Default is 256 (matches the reference hardware VLEN and the full-KEM build).
# The VLEN sweep sets this to the target VLEN per build dir so the same
# pairings (vector_rvv+ref+rvv, vector_zvk+ref+zvbc) produce correct
# results at every VLEN without sacrificing performance at VLEN=256.
set(HQC_VECTOR_BITS "256" CACHE STRING
    "RVV vector register width assumed by -mrvv-vector-bits= (default: 256)")
message(STATUS "  HQC_VECTOR_BITS: ${HQC_VECTOR_BITS}")

# ── Multi-VLEN build matrix (P-02) ───────────────────────────────────────────
# VLEN_LIST: semicolon-separated VLEN values for which vector-variant bench
# targets are generated.  Each entry produces a distinct ELF compiled with
# -mvscale-min=N -mvscale-max=N (N = VLEN/64) so the compiler can use the
# guaranteed register width for constant-folding and vectorization decisions.
# Non-vector variants are always built once without a VLEN suffix.
#
# Example:  cmake -B build -DVLEN_LIST="128;256;512"
set(VLEN_LIST "256" CACHE STRING
    "VLEN values for vector-variant build matrix (semicolon-separated, e.g. 128;256;512)")
message(STATUS "  VLEN matrix: ${VLEN_LIST}")

# Variants that participate in the per-VLEN matrix.  These are the polymul
# strategies that contain RVV code whose performance is VLEN-sensitive.
set(VECTOR_POLYMUL_VARIANTS vector_zvk vector_rvv)

# ── Validation ────────────────────────────────────────────────────────────────
if(NOT HQC_KECCAK_IMPL STREQUAL "ref")
    message(FATAL_ERROR
        "HQC_KECCAK_IMPL must be 'ref' (vectorized backends archived to experiments/dropped/). "
        "Got '${HQC_KECCAK_IMPL}'")
endif()

if(NOT HQC_DECODE_IMPL STREQUAL "ref"         AND
   NOT HQC_DECODE_IMPL STREQUAL "rvv"         AND
   NOT HQC_DECODE_IMPL STREQUAL "zvbc"        AND
   NOT HQC_DECODE_IMPL STREQUAL "zvbc_BD"     AND
   NOT HQC_DECODE_IMPL STREQUAL "rs_zvbc_exp" AND
   NOT HQC_DECODE_IMPL STREQUAL "rm_rvv_E"    AND
   NOT HQC_DECODE_IMPL STREQUAL "rm_rvv_EH"   AND
   NOT HQC_DECODE_IMPL STREQUAL "rm_rvv_EHP")
    message(FATAL_ERROR
    "HQC_DECODE_IMPL must be one of: ref | rvv | zvbc | rm_rvv_E | rm_rvv_EH | rm_rvv_EHP, "
        "got '${HQC_DECODE_IMPL}'")
endif()
