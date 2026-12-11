/**
 * @file reed_muller_rvv.c
 * @brief RVV implementation of Reed-Muller code RM(1,7), decoder batched across codewords
 *
 * The decoder vectorizes across codewords: one vector lane is one codeword and
 * one register is one transform coefficient, for vl = VLMAX(e16, m1) codewords
 * at a time (16 at VLEN=256), strip-mined over the PARAM_N1 codewords. The
 * scratch buffer T holds coefficient i of the strip in row i:
 * T[i * vl + j] = coefficient i of codeword j0 + j.
 *
 *  1. Expand + WHT index bits 0..3. Coefficient 16g + b (g = 2 part + half,
 *     b = 0..15) is bit b of 16-bit half `half` of word `part`. One strided
 *     e16 load per copy gathers that half for all vl codewords. The copies are
 *     summed nibble-wise: acc_r = sum_c (w_c >> r) & 0x1111, so nibble q of
 *     acc_r is the count for b = 4q + r (<= M <= 5, no carry out of the
 *     nibble). The 16 coefficients of the group are then in 16 registers, the
 *     four WHT stages on index bits 0..3 are register add/sub, and the group
 *     is stored to rows 16g .. 16g + 15.
 *  2. WHT index bits 4..6: for each low index l, rows l + 16k (k = 0..7) are
 *     loaded, transformed in registers and stored back.
 *  3. Peak search, rows in increasing index order, per lane:
 *     a = |t| (vsra/vxor/vsub), m = a > best_a (signed compare),
 *     best_a/best_t/best_i = vmerge(.., m). Strict '>' in increasing i gives
 *     the vendor tie-break (smallest index). Row 0 first gets -= 64 M.
 *     out = best_i | [best_t > 0] << 7, narrowed to bytes.
 *
 * The WHT acts on each index bit separately, so the order of the stages does
 * not change the result (natural-order output, as the vendor constant-geometry
 * passes). |coefficient| <= 128 M = 640 fits int16. Outputs equal the vendor
 * decoder's for every received word. VLEN-agnostic; RM_MAX_LANES bounds the
 * scratch (all lanes up to VLEN=1024, vl capped above that).
 *
 * Constant time: loop bounds, strides, shift amounts, the merged index i and
 * all addresses are public. Secret data only goes through vlse/vle/vse,
 * vsrl/vsra/vsll (immediate), vand, vadd, vsub, vxor, vrsub, vmsgt, vmerge,
 * vor, vnsrl: all on the Zvkt list. No reductions, vmv.x.s, vcpop or vmax.
 *
 * Experiment: experiments/EXP-rm-rvv-batch (the previous per-codeword RVV
 * decoder is in experiments/dropped/snapshots/reed_muller_rvv_pre_batch/).
 */

#include "reed_muller.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <riscv_vector.h>
#include "data_structures.h"
#include "parameters.h"

#define MULTIPLICITY CEIL_DIVIDE(PARAM_N2, 128)

#ifndef RM_MAX_LANES
#define RM_MAX_LANES 64
#endif

// clang-format off
#define BIT0MASK(x) (int32_t)(-((x) & 1))
// clang-format on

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

#define RM_CW_BYTES ((ptrdiff_t)(16 * MULTIPLICITY))

/* Butterfly on two int16 registers. */
#define RM_BF(a, b)                                                           \
    do {                                                                      \
        vint16m1_t _u = (a);                                                  \
        (a) = __riscv_vadd_vv_i16m1(_u, (b), vl);                             \
        (b) = __riscv_vsub_vv_i16m1(_u, (b), vl);                             \
    } while (0)

/* Count of nibble q of acc as int16 (values 0..M). */
#define RM_NIB(acc, q)                                                        \
    __riscv_vreinterpret_v_u16m1_i16m1(                                       \
        (q) == 0 ? __riscv_vand_vx_u16m1((acc), 0xF, vl)                      \
      : (q) == 3 ? __riscv_vsrl_vx_u16m1((acc), 12, vl)                       \
                 : __riscv_vand_vx_u16m1(__riscv_vsrl_vx_u16m1((acc), 4 * (q), vl), 0xF, vl))

/* Stage 1 for group g: coefficients 16g .. 16g+15 of vl codewords. */
static inline void rm_expand_wht_lo(int16_t *T, const uint8_t *base, int g, size_t vl) {
    const uint8_t *p = base + 4 * (g >> 1) + 2 * (g & 1);
    vuint16m1_t a0, a1, a2, a3;
    {
        vuint16m1_t w = __riscv_vlse16_v_u16m1((const uint16_t *)p, RM_CW_BYTES, vl);
        a0 = __riscv_vand_vx_u16m1(w, 0x1111, vl);
        a1 = __riscv_vand_vx_u16m1(__riscv_vsrl_vx_u16m1(w, 1, vl), 0x1111, vl);
        a2 = __riscv_vand_vx_u16m1(__riscv_vsrl_vx_u16m1(w, 2, vl), 0x1111, vl);
        a3 = __riscv_vand_vx_u16m1(__riscv_vsrl_vx_u16m1(w, 3, vl), 0x1111, vl);
    }
    for (int c = 1; c < MULTIPLICITY; c++) {
        vuint16m1_t w = __riscv_vlse16_v_u16m1((const uint16_t *)(p + 16 * c), RM_CW_BYTES, vl);
        a0 = __riscv_vadd_vv_u16m1(a0, __riscv_vand_vx_u16m1(w, 0x1111, vl), vl);
        a1 = __riscv_vadd_vv_u16m1(a1, __riscv_vand_vx_u16m1(__riscv_vsrl_vx_u16m1(w, 1, vl), 0x1111, vl), vl);
        a2 = __riscv_vadd_vv_u16m1(a2, __riscv_vand_vx_u16m1(__riscv_vsrl_vx_u16m1(w, 2, vl), 0x1111, vl), vl);
        a3 = __riscv_vadd_vv_u16m1(a3, __riscv_vand_vx_u16m1(__riscv_vsrl_vx_u16m1(w, 3, vl), 0x1111, vl), vl);
    }
    /* x_b = count for bit b = 4q + r = nibble q of a_r */
    vint16m1_t x0 = RM_NIB(a0, 0), x1 = RM_NIB(a1, 0), x2 = RM_NIB(a2, 0), x3 = RM_NIB(a3, 0);
    vint16m1_t x4 = RM_NIB(a0, 1), x5 = RM_NIB(a1, 1), x6 = RM_NIB(a2, 1), x7 = RM_NIB(a3, 1);
    vint16m1_t x8 = RM_NIB(a0, 2), x9 = RM_NIB(a1, 2), x10 = RM_NIB(a2, 2), x11 = RM_NIB(a3, 2);
    vint16m1_t x12 = RM_NIB(a0, 3), x13 = RM_NIB(a1, 3), x14 = RM_NIB(a2, 3), x15 = RM_NIB(a3, 3);
    /* index bit 0 */
    RM_BF(x0, x1); RM_BF(x2, x3); RM_BF(x4, x5); RM_BF(x6, x7);
    RM_BF(x8, x9); RM_BF(x10, x11); RM_BF(x12, x13); RM_BF(x14, x15);
    /* index bit 1 */
    RM_BF(x0, x2); RM_BF(x1, x3); RM_BF(x4, x6); RM_BF(x5, x7);
    RM_BF(x8, x10); RM_BF(x9, x11); RM_BF(x12, x14); RM_BF(x13, x15);
    /* index bit 2 */
    RM_BF(x0, x4); RM_BF(x1, x5); RM_BF(x2, x6); RM_BF(x3, x7);
    RM_BF(x8, x12); RM_BF(x9, x13); RM_BF(x10, x14); RM_BF(x11, x15);
    /* index bit 3 */
    RM_BF(x0, x8); RM_BF(x1, x9); RM_BF(x2, x10); RM_BF(x3, x11);
    RM_BF(x4, x12); RM_BF(x5, x13); RM_BF(x6, x14); RM_BF(x7, x15);
    int16_t *r = T + (size_t)16 * g * vl;
    __riscv_vse16_v_i16m1(r + 0 * vl, x0, vl);   __riscv_vse16_v_i16m1(r + 1 * vl, x1, vl);
    __riscv_vse16_v_i16m1(r + 2 * vl, x2, vl);   __riscv_vse16_v_i16m1(r + 3 * vl, x3, vl);
    __riscv_vse16_v_i16m1(r + 4 * vl, x4, vl);   __riscv_vse16_v_i16m1(r + 5 * vl, x5, vl);
    __riscv_vse16_v_i16m1(r + 6 * vl, x6, vl);   __riscv_vse16_v_i16m1(r + 7 * vl, x7, vl);
    __riscv_vse16_v_i16m1(r + 8 * vl, x8, vl);   __riscv_vse16_v_i16m1(r + 9 * vl, x9, vl);
    __riscv_vse16_v_i16m1(r + 10 * vl, x10, vl); __riscv_vse16_v_i16m1(r + 11 * vl, x11, vl);
    __riscv_vse16_v_i16m1(r + 12 * vl, x12, vl); __riscv_vse16_v_i16m1(r + 13 * vl, x13, vl);
    __riscv_vse16_v_i16m1(r + 14 * vl, x14, vl); __riscv_vse16_v_i16m1(r + 15 * vl, x15, vl);
}

/* Stage 2 for low index l: rows l + 16k, k = 0..7 (index bits 4..6). */
static inline void rm_wht_hi(int16_t *T, int l, size_t vl) {
    int16_t *r = T + (size_t)l * vl;
    const size_t s = 16 * vl;
    vint16m1_t y0 = __riscv_vle16_v_i16m1(r + 0 * s, vl), y1 = __riscv_vle16_v_i16m1(r + 1 * s, vl);
    vint16m1_t y2 = __riscv_vle16_v_i16m1(r + 2 * s, vl), y3 = __riscv_vle16_v_i16m1(r + 3 * s, vl);
    vint16m1_t y4 = __riscv_vle16_v_i16m1(r + 4 * s, vl), y5 = __riscv_vle16_v_i16m1(r + 5 * s, vl);
    vint16m1_t y6 = __riscv_vle16_v_i16m1(r + 6 * s, vl), y7 = __riscv_vle16_v_i16m1(r + 7 * s, vl);
    RM_BF(y0, y1); RM_BF(y2, y3); RM_BF(y4, y5); RM_BF(y6, y7);
    RM_BF(y0, y2); RM_BF(y1, y3); RM_BF(y4, y6); RM_BF(y5, y7);
    RM_BF(y0, y4); RM_BF(y1, y5); RM_BF(y2, y6); RM_BF(y3, y7);
    __riscv_vse16_v_i16m1(r + 0 * s, y0, vl); __riscv_vse16_v_i16m1(r + 1 * s, y1, vl);
    __riscv_vse16_v_i16m1(r + 2 * s, y2, vl); __riscv_vse16_v_i16m1(r + 3 * s, y3, vl);
    __riscv_vse16_v_i16m1(r + 4 * s, y4, vl); __riscv_vse16_v_i16m1(r + 5 * s, y5, vl);
    __riscv_vse16_v_i16m1(r + 6 * s, y6, vl); __riscv_vse16_v_i16m1(r + 7 * s, y7, vl);
}

/* Stage 3: per-lane peak search over rows 0..127 in increasing order. */
static inline void rm_peaks(uint8_t *out, const int16_t *T, size_t vl) {
    vint16m1_t best_a = __riscv_vmv_v_x_i16m1(0, vl);
    vint16m1_t best_t = __riscv_vmv_v_x_i16m1(0, vl);
    vint16m1_t best_i = __riscv_vmv_v_x_i16m1(0, vl);
    for (int i = 0; i < 128; i++) {
        vint16m1_t t = __riscv_vle16_v_i16m1(T + (size_t)i * vl, vl);
        if (i == 0) t = __riscv_vsub_vx_i16m1(t, 64 * MULTIPLICITY, vl);
        vint16m1_t s = __riscv_vsra_vx_i16m1(t, 15, vl);
        vint16m1_t a = __riscv_vsub_vv_i16m1(__riscv_vxor_vv_i16m1(t, s, vl), s, vl);
        vbool16_t m = __riscv_vmsgt_vv_i16m1_b16(a, best_a, vl);
        best_a = __riscv_vmerge_vvm_i16m1(best_a, a, m, vl);
        best_t = __riscv_vmerge_vvm_i16m1(best_t, t, m, vl);
        best_i = __riscv_vmerge_vxm_i16m1(best_i, i, m, vl);
    }
    /* [best_t > 0] = sign bit of -best_t (|best_t| <= 640, no overflow) */
    vuint16m1_t pos = __riscv_vsrl_vx_u16m1(
        __riscv_vreinterpret_v_i16m1_u16m1(__riscv_vrsub_vx_i16m1(best_t, 0, vl)), 15, vl);
    vuint16m1_t res = __riscv_vor_vv_u16m1(
        __riscv_vreinterpret_v_i16m1_u16m1(best_i), __riscv_vsll_vx_u16m1(pos, 7, vl), vl);
    __riscv_vse8_v_u8mf2(out, __riscv_vncvt_x_x_w_u8mf2(res, vl), vl);
}

void reed_muller_decode(uint64_t *msg, const uint64_t *cdw) {
    uint8_t *out = (uint8_t *)msg;
    const uint8_t *in = (const uint8_t *)cdw;
    int16_t T[128 * RM_MAX_LANES];
    size_t lanes = __riscv_vsetvlmax_e16m1();
    if (lanes > RM_MAX_LANES) lanes = RM_MAX_LANES;     /* public, VLEN-dependent */

    for (size_t j0 = 0; j0 < VEC_N1_SIZE_BYTES;) {
        size_t rem = VEC_N1_SIZE_BYTES - j0;
        size_t vl = __riscv_vsetvl_e16m1(rem < lanes ? rem : lanes);
        const uint8_t *base = in + j0 * (size_t)RM_CW_BYTES;
        for (int g = 0; g < 8; g++) rm_expand_wht_lo(T, base, g, vl);
        for (int l = 0; l < 16; l++) rm_wht_hi(T, l, vl);
        rm_peaks(out + j0, T, vl);
        j0 += vl;
    }
}

#undef RM_BF
#undef RM_NIB
