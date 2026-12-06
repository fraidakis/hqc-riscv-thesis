/**
 * @file reed_muller_rvv.c
 * @brief RVV implementation of Reed-Muller code RM(1,7)
 */

#include "reed_muller.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <riscv_vector.h>
#include "data_structures.h"
#include "parameters.h"

#define MULTIPLICITY CEIL_DIVIDE(PARAM_N2, 128)

typedef int16_t rm_expanded_cdw[128];

// clang-format off
#define BIT0MASK(x) (int32_t)(-((x) & 1))
// clang-format on

static void hadamard_rvv(rm_expanded_cdw *src, rm_expanded_cdw *dst) {
    rm_expanded_cdw *p1 = src;
    rm_expanded_cdw *p2 = dst;

    // With VLEN=256, SEW=16, LMUL=4: vl = 256*4/16 = 64 elements (covers all
    // 64 butterfly pairs in a single vector instruction).
    size_t vl = __riscv_vsetvl_e16m4(64);

    for (int32_t pass = 0; pass < 7; pass++) {
        int16_t *in  = (int16_t *)(*p1);
        int16_t *out = (int16_t *)(*p2);

        // Load 64 even-indexed elements: p1[0], p1[2], ..., p1[126]
        // stride = 2 * sizeof(int16_t) = 4 bytes
        vint16m4_t even = __riscv_vlse16_v_i16m4(in,     (ptrdiff_t)(2 * sizeof(int16_t)), vl);
        // Load 64 odd-indexed elements: p1[1], p1[3], ..., p1[127]
        vint16m4_t odd  = __riscv_vlse16_v_i16m4(in + 1, (ptrdiff_t)(2 * sizeof(int16_t)), vl);

        // p2[0..63]   = even + odd  (butterfly sum)
        // p2[64..127] = even - odd  (butterfly difference)
        __riscv_vse16_v_i16m4(out,      __riscv_vadd_vv_i16m4(even, odd, vl), vl);
        __riscv_vse16_v_i16m4(out + 64, __riscv_vsub_vv_i16m4(even, odd, vl), vl);

        rm_expanded_cdw *p3 = p1;
        p1 = p2;
        p2 = p3;
    }
}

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

static int32_t find_peaks_rvv(rm_expanded_cdw *transform) {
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

static void expand_and_sum(rm_expanded_cdw *dest, rm_codeword_t src[]) {
    // SEW=32, LMUL=4, vl=32: process all 32 bits of one uint32_t word in a
    // single vector pass.  shift_amounts = [0, 1, 2, ..., 31].
    size_t vl32 = __riscv_vsetvl_e32m4(32);
    vuint32m4_t shift_amounts = __riscv_vid_v_u32m4(vl32);

    // copy 0: assign (overwrite dest rather than accumulate).
    for (int32_t part = 0; part < 4; part++) {
        vuint32m4_t vword = __riscv_vmv_v_x_u32m4(src[0].u32[part], vl32);
        vuint32m4_t bits32 = __riscv_vand_vx_u32m4(
            __riscv_vsrl_vv_u32m4(vword, shift_amounts, vl32), 1, vl32);
        // Narrow uint32→uint16: values are 0 or 1, truncation is exact.
        vuint16m2_t bits16 = __riscv_vncvt_x_x_w_u16m2(bits32, vl32);
        __riscv_vse16_v_u16m2(
            (uint16_t *)&(*dest)[part * 32], bits16, vl32);
    }

    // copies 1..MULTIPLICITY-1: accumulate.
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
        hadamard_rvv(&expanded, &transform);
        transform[0] -= 64 * MULTIPLICITY;

        message_array[i] = (uint8_t)find_peaks_rvv(&transform);
    }
}
