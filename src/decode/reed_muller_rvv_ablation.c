/* src/decode/reed_muller_rvv_ablation.c
 *
 * Parametric ablation file for the RVV Reed-Muller RM(1,7) decoder.
 *
 * Compile-time flags select which sub-functions use RVV vectorization:
 *
 *   ABLATION_RM_EXPAND_RVV  (E) : 1 = RVV-vectorized expand_and_sum (vid+vsrl)
 *                                 0 = scalar bit-extraction (reference)
 *
 *   ABLATION_RM_HADAMARD_RVV (H) : 1 = RVV-vectorized FHT (strided loads)
 *                                  0 = scalar butterfly loops (reference)
 *
 *   ABLATION_RM_PEAKS_RVV   (P) : 1 = RVV-vectorized find_peaks (constant-time key tree)
 *                                 0 = scalar linear scan (reference)
 *
 * Ablation variants (iresults/simulation/benchmarks/components/decode/sim_decode_scalar-zb_latest.csvn thesis presentation order):
 *   rm_ref       : E=0, H=0, P=0  — full scalar baseline (vendor reference)
 *   rm_rvv_E     : E=1, H=0, P=0  — + vectorized expand_and_sum only
 *   rm_rvv_EH    : E=1, H=1, P=0  — + vectorized FHT hadamard
 *   rm_rvv       : E=1, H=1, P=1  — full RVV (champion) = reed_muller_rvv.c
 *
 * Each variant is KAT-verifiable (identical functional output).
 *
 * Build:
 *   The Makefile.hw / CMakeLists.txt uses DECODE=rm_rvv_E, rm_rvv_EH, etc.
 *   with appropriate -D flags to select the active optimization set.
 *
 * Interface (unchanged from vendor):
 *   void reed_muller_encode(uint64_t *cdw, const uint64_t *msg);
 *   void reed_muller_decode(uint64_t *msg, const uint64_t *cdw);
 */

#include "reed_muller.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "data_structures.h"
#include "parameters.h"

/* No defaults: a build that forgets the flags would silently get the scalar code. */
#if !defined(ABLATION_RM_EXPAND_RVV) || !defined(ABLATION_RM_HADAMARD_RVV) || \
    !defined(ABLATION_RM_PEAKS_RVV)
#error "Define ABLATION_RM_EXPAND_RVV, ABLATION_RM_HADAMARD_RVV and ABLATION_RM_PEAKS_RVV (0 or 1)"
#endif

/* expand_and_sum and hadamard need vl = 32 (e32m4) and 64 (e16m4) in one strip, i.e.
 * VLEN >= 256. Checked here for fixed-VLEN builds and at run time (trap) otherwise. */
#if (ABLATION_RM_EXPAND_RVV || ABLATION_RM_HADAMARD_RVV) && \
    defined(__riscv_v_fixed_vlen) && __riscv_v_fixed_vlen < 256
#error "The RVV expand_and_sum and hadamard ablation steps need VLEN >= 256"
#endif

#if ABLATION_RM_EXPAND_RVV || ABLATION_RM_HADAMARD_RVV || ABLATION_RM_PEAKS_RVV
#include <riscv_vector.h>
#endif

#define MULTIPLICITY CEIL_DIVIDE(PARAM_N2, 128)

typedef int16_t rm_expanded_cdw[128];

// clang-format off
#define BIT0MASK(x) (int32_t)(-((x) & 1))
// clang-format on

/* ═══════════════════════════════════════════════════════════════════════════
 * expand_and_sum — bit extraction from MULTIPLICITY codeword copies
 * ═══════════════════════════════════════════════════════════════════════════*/

#if ABLATION_RM_EXPAND_RVV

/* RVV path: SEW=32, LMUL=4, vl=32.  vid provides shift amounts [0..31],
 * then vsrl+vand extracts all 32 bits of a uint32 word in one pass.
 * Narrow u32→u16 for accumulation into int16_t dest array. */
static void expand_and_sum(rm_expanded_cdw *dest, rm_codeword_t src[]) {
    size_t vl32 = __riscv_vsetvl_e32m4(32);
    if (vl32 != 32) __builtin_trap();       /* VLEN < 256 (public) */
    vuint32m4_t shift_amounts = __riscv_vid_v_u32m4(vl32);

    /* Copy 0: assign (overwrite dest). */
    for (int32_t part = 0; part < 4; part++) {
        vuint32m4_t vword = __riscv_vmv_v_x_u32m4(src[0].u32[part], vl32);
        vuint32m4_t bits32 = __riscv_vand_vx_u32m4(
            __riscv_vsrl_vv_u32m4(vword, shift_amounts, vl32), 1, vl32);
        vuint16m2_t bits16 = __riscv_vncvt_x_x_w_u16m2(bits32, vl32);
        __riscv_vse16_v_u16m2(
            (uint16_t *)&(*dest)[part * 32], bits16, vl32);
    }

    /* Copies 1..MULTIPLICITY-1: accumulate. */
    for (int32_t copy = 1; copy < MULTIPLICITY; copy++) {
        for (int32_t part = 0; part < 4; part++) {
            vuint32m4_t vword = __riscv_vmv_v_x_u32m4(src[copy].u32[part], vl32);
            vuint32m4_t bits32 = __riscv_vand_vx_u32m4(
                __riscv_vsrl_vv_u32m4(vword, shift_amounts, vl32), 1, vl32);
            vuint16m2_t bits16 = __riscv_vncvt_x_x_w_u16m2(bits32, vl32);
            vint16m2_t  acc    = __riscv_vle16_v_i16m2(
                (int16_t *)&(*dest)[part * 32], vl32);
            acc = __riscv_vadd_vv_i16m2(
                acc, __riscv_vreinterpret_v_u16m2_i16m2(bits16), vl32);
            __riscv_vse16_v_i16m2(
                (int16_t *)&(*dest)[part * 32], acc, vl32);
        }
    }
}

#else /* Scalar expand_and_sum (vendor reference) */

static void expand_and_sum(rm_expanded_cdw *dest, rm_codeword_t src[]) {
    for (int32_t part = 0; part < 4; part++) {
        for (int32_t bit = 0; bit < 32; bit++) {
            (*dest)[part * 32 + bit] = src[0].u32[part] >> bit & 1;
        }
    }
    for (int32_t copy = 1; copy < MULTIPLICITY; copy++) {
        for (int32_t part = 0; part < 4; part++) {
            for (int32_t bit = 0; bit < 32; bit++) {
                (*dest)[part * 32 + bit] += src[copy].u32[part] >> bit & 1;
            }
        }
    }
}

#endif /* ABLATION_RM_EXPAND_RVV */

/* ═══════════════════════════════════════════════════════════════════════════
 * hadamard — 7-pass Fast Hadamard Transform on 128 int16 elements
 * ═══════════════════════════════════════════════════════════════════════════*/

#if ABLATION_RM_HADAMARD_RVV

/* RVV path: VLEN=256, SEW=16, LMUL=4 → vl=64.  Each pass loads 64
 * even-indexed and 64 odd-indexed elements via strided loads (stride=4 bytes),
 * performs butterfly (add/sub), stores to contiguous halves. */
static void hadamard(rm_expanded_cdw *src, rm_expanded_cdw *dst) {
    rm_expanded_cdw *p1 = src;
    rm_expanded_cdw *p2 = dst;

    size_t vl = __riscv_vsetvl_e16m4(64);
    if (vl != 64) __builtin_trap();         /* VLEN < 256 (public) */

    for (int32_t pass = 0; pass < 7; pass++) {
        int16_t *in  = (int16_t *)(*p1);
        int16_t *out = (int16_t *)(*p2);

        vint16m4_t even = __riscv_vlse16_v_i16m4(in,     (ptrdiff_t)(2 * sizeof(int16_t)), vl);
        vint16m4_t odd  = __riscv_vlse16_v_i16m4(in + 1, (ptrdiff_t)(2 * sizeof(int16_t)), vl);

        __riscv_vse16_v_i16m4(out,      __riscv_vadd_vv_i16m4(even, odd, vl), vl);
        __riscv_vse16_v_i16m4(out + 64, __riscv_vsub_vv_i16m4(even, odd, vl), vl);

        rm_expanded_cdw *p3 = p1;
        p1 = p2;
        p2 = p3;
    }
}

#else /* Scalar hadamard (vendor reference) */

static void hadamard(rm_expanded_cdw *src, rm_expanded_cdw *dst) {
    rm_expanded_cdw *p1 = src;
    rm_expanded_cdw *p2 = dst;
    for (int32_t pass = 0; pass < 7; pass++) {
        for (int32_t i = 0; i < 64; i++) {
            (*p2)[i] = (*p1)[2 * i] + (*p1)[2 * i + 1];
            (*p2)[i + 64] = (*p1)[2 * i] - (*p1)[2 * i + 1];
        }
        rm_expanded_cdw *p3 = p1;
        p1 = p2;
        p2 = p3;
    }
}

#endif /* ABLATION_RM_HADAMARD_RVV */

/* ═══════════════════════════════════════════════════════════════════════════
 * find_peaks — locate maximum absolute value in the 128-element transform
 * ═══════════════════════════════════════════════════════════════════════════*/

#if ABLATION_RM_PEAKS_RVV

/* RVV path: identical to find_peaks_rvv in reed_muller_rvv.c (constant-time). */
/*
 * Constant-time, VLEN-agnostic peak search (same result as vendor find_peaks).
 *
 * Every coefficient is packed into one 32-bit key
 *     key = |t| << 8  |  (127 - i) << 1  |  (t > 0),
 * so the maximum key gives the largest |t|, ties broken towards the smallest
 * index (vendor semantics: strict '>' while scanning upwards), and carries the
 * sign bit of that coefficient.  The maximum is taken with arithmetic selects,
 *     sel = (B - A) >>arith 31;   max(A, B) = B ^ ((A ^ B) & sel),
 * first across strips and then with an in-register halving tree (vslidedown;
 * the slide amount is a public control operand).  Keys are < 2^19, so B - A
 * never overflows.  Secret data only flows through vsext, vsra/vsrl/vsll
 * (public shift amounts), vxor, vsub, vrsub, vor, vand and vslidedown, all in
 * Zvkt; vid has no data operand; loads and stores use public addresses.
 */
static inline vuint32m8_t peak_keys(const int16_t *t, size_t i, size_t vl) {
    vint32m8_t  v   = __riscv_vsext_vf2_i32m8(__riscv_vle16_v_i16m4(t + i, vl), vl);
    vint32m8_t  s   = __riscv_vsra_vx_i32m8(v, 31, vl);                       /* 0 / -1 */
    vint32m8_t  a   = __riscv_vsub_vv_i32m8(__riscv_vxor_vv_i32m8(v, s, vl), s, vl); /* |t| */
    vuint32m8_t pos = __riscv_vsrl_vx_u32m8(                                  /* t > 0  */
        __riscv_vreinterpret_v_i32m8_u32m8(__riscv_vrsub_vx_i32m8(v, 0, vl)), 31, vl);
    vuint32m8_t idx = __riscv_vrsub_vx_u32m8(                                 /* 2(127-i) */
        __riscv_vsll_vx_u32m8(__riscv_vid_v_u32m8(vl), 1, vl), (uint32_t)(254u - 2u * i), vl);
    vuint32m8_t k = __riscv_vsll_vx_u32m8(__riscv_vreinterpret_v_i32m8_u32m8(a), 8, vl);
    return __riscv_vor_vv_u32m8(__riscv_vor_vv_u32m8(k, idx, vl), pos, vl);
}

static inline vuint32m8_t key_max(vuint32m8_t A, vuint32m8_t B, size_t vl) {
    vuint32m8_t sel = __riscv_vreinterpret_v_i32m8_u32m8(__riscv_vsra_vx_i32m8(
        __riscv_vreinterpret_v_u32m8_i32m8(__riscv_vsub_vv_u32m8(B, A, vl)), 31, vl));
    return __riscv_vxor_vv_u32m8(B,
        __riscv_vand_vv_u32m8(__riscv_vxor_vv_u32m8(A, B, vl), sel, vl), vl);
}

static int32_t find_peaks(rm_expanded_cdw *transform) {
    const int16_t *t = (const int16_t *)(*transform);
    size_t n = __riscv_vsetvlmax_e32m8();          /* power of two */
    if (n > 128) n = 128;                           /* public, VLEN-dependent */

    vuint32m8_t acc = peak_keys(t, 0, n);
    for (size_t i = n; i < 128; i += n)
        acc = key_max(acc, peak_keys(t, i, n), n);
    for (size_t s = n >> 1; s > 0; s >>= 1)
        acc = key_max(acc, __riscv_vslidedown_vx_u32m8(acc, s, s), s);

    uint32_t best;
    __riscv_vse32_v_u32m8(&best, acc, 1);
    int32_t peak_pos = 127 - (int32_t)((best >> 1) & 127u);
    return peak_pos | (int32_t)((best & 1u) << 7);
}

#else /* Scalar find_peaks (vendor reference) */

static int32_t find_peaks(rm_expanded_cdw *transform) {
    int32_t peak_abs_value = 0;
    int32_t peak_value = 0;
    int32_t peak_pos = 0;
    for (int32_t i = 0; i < 128; i++) {
        int32_t t = (*transform)[i];
        int32_t pos_mask = -(t > 0);
        int32_t absolute = (pos_mask & t) | (~pos_mask & -t);
        peak_value = absolute > peak_abs_value ? t : peak_value;
        peak_pos = absolute > peak_abs_value ? i : peak_pos;
        peak_abs_value = absolute > peak_abs_value ? absolute : peak_abs_value;
    }
    peak_pos |= 128 * (peak_value > 0);
    return peak_pos;
}

#endif /* ABLATION_RM_PEAKS_RVV */

/* ═══════════════════════════════════════════════════════════════════════════
 * encode — unchanged from vendor (not on the decode hot-path)
 * ═══════════════════════════════════════════════════════════════════════════*/

static void encode(rm_codeword_t *word, int32_t message) {
    int32_t first_word;

    first_word = BIT0MASK(message >> 7);
    first_word ^= BIT0MASK(message >> 0) & 0xaaaaaaaa;
    first_word ^= BIT0MASK(message >> 1) & 0xcccccccc;
    first_word ^= BIT0MASK(message >> 2) & 0xf0f0f0f0;
    first_word ^= BIT0MASK(message >> 3) & 0xff00ff00;
    first_word ^= BIT0MASK(message >> 4) & 0xffff0000;

    word->u32[0] = first_word;

    first_word ^= BIT0MASK(message >> 5);
    word->u32[1] = first_word;
    first_word ^= BIT0MASK(message >> 6);
    word->u32[3] = first_word;
    first_word ^= BIT0MASK(message >> 5);
    word->u32[2] = first_word;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Public API
 * ═══════════════════════════════════════════════════════════════════════════*/

void reed_muller_encode(uint64_t *cdw, const uint64_t *msg) {
    uint8_t *message_array = (uint8_t *)msg;
    rm_codeword_t *codeArray = (rm_codeword_t *)cdw;

    for (size_t i = 0; i < VEC_N1_SIZE_BYTES; i++) {
        int32_t pos = i * MULTIPLICITY;
        encode(&codeArray[pos], message_array[i]);
        for (size_t copy = 1; copy < MULTIPLICITY; copy++) {
            memcpy(&codeArray[pos + copy], &codeArray[pos], sizeof(rm_codeword_t));
        }
    }
}

void reed_muller_decode(uint64_t *msg, const uint64_t *cdw) {
    uint8_t *message_array = (uint8_t *)msg;
    rm_codeword_t *codeArray = (rm_codeword_t *)cdw;
    rm_expanded_cdw expanded;

    for (size_t i = 0; i < VEC_N1_SIZE_BYTES; i++) {
        expand_and_sum(&expanded, &codeArray[i * MULTIPLICITY]);

        rm_expanded_cdw transform;
        hadamard(&expanded, &transform);
        transform[0] -= 64 * MULTIPLICITY;

        message_array[i] = (uint8_t)find_peaks(&transform);
    }
}
