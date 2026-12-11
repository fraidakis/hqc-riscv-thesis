/* experiments/EXP-rs-msg-only/reed_solomon_msgonly.c
 *
 * Message-only RS error correction for the v5.0 decoder (idea from the HQC
 * v5.1.0 reference, which ships it in place of the additive FFT).
 *
 * The decoder returns only the PARAM_K message bytes, which sit at codeword
 * positions p = PARAM_N1 - PARAM_K .. PARAM_N1 - 1. So instead of
 *   C: additive FFT, sigma at all 2^8 field elements, and
 *   D: Forney over all PARAM_N1 positions (compaction of the roots into
 *      beta_j, O(delta^2) products, scatter back),
 * evaluate, at the PARAM_K message points x_p = alpha^{-p} only:
 *   sigma_even(x), sigma_odd(x) (Chien: error at p iff their XOR is 0) and z(x),
 * and take e_p = z(x_p) / sigma_odd(x_p), with one shared field inversion
 * for all PARAM_K denominators (batch inversion).
 *
 * Why the values match v5.0: with sigma(x) = prod_k (1 + X_k x),
 * sigma_odd(x) = x sigma'(x), so at x = X_j^{-1}
 *   sigma_odd(X_j^{-1}) = prod_{k != j} (1 + X_k X_j^{-1}),
 * which is the v5.0 denominator. Equal whenever decoding succeeds
 * (deg sigma = number of roots <= delta); beyond capacity the two decoders
 * may return different wrong messages (eqcheck reports how often).
 *
 * Usage: a stub replaces the track's src/decode/reed_solomon_<track>.c and
 * defines RS_SHIPPED_SRC (path of the original file), RS_TRACK
 * (0 = scalar, 1 = rvv, 2 = zvbc) and RS_MSGONLY:
 *   0  this wrapper, decode = shipped (control, must equal SHIPPED)
 *   1  message-only, scalar gf_mul evaluation (all tracks)
 *   2  message-only, RVV evaluation (bit-sliced Horner, as Axis A of
 *      reed_solomon_rvv.c; rvv/zvbc tracks)
 * RS_SHIPPED_SRC defaults to the track's pre-promotion file in
 * experiments/dropped/snapshots/reed_solomon_pre_msgonly/ (relative to this
 * file; src/decode/ has carried the promoted message-only decoder since
 * 2026-12-11), so builds that list this file directly (K3, build_spec.sh)
 * need only -DRS_TRACK.
 * RS_KEEP_SHIPPED (default 1): the shipped decoder stays available as the
 * external reed_solomon_decode_shipped (eqcheck.c). With 0 it is static and,
 * for RS_MSGONLY != 0, unused, so GCC drops it together with its Stage C/D
 * helpers and the link needs no FFT source: the layout a promotion would
 * ship (K3 timing builds). Syndromes, Berlekamp-Massey and z(x) are the
 * track's own shipped functions.
 */
#ifndef RS_TRACK
#error "define RS_TRACK (0 scalar, 1 rvv, 2 zvbc)"
#endif
#ifndef RS_SHIPPED_SRC
#if RS_TRACK == 0
#define RS_SHIPPED_SRC "../dropped/snapshots/reed_solomon_pre_msgonly/reed_solomon_scalar.c"
#elif RS_TRACK == 1
#define RS_SHIPPED_SRC "../dropped/snapshots/reed_solomon_pre_msgonly/reed_solomon_rvv.c"
#else
#define RS_SHIPPED_SRC "../dropped/snapshots/reed_solomon_pre_msgonly/reed_solomon_zvbc.c"
#endif
#endif
#ifndef RS_MSGONLY
#define RS_MSGONLY 1
#endif
#ifndef RS_KEEP_SHIPPED
#define RS_KEEP_SHIPPED 1
#endif

#if RS_KEEP_SHIPPED
#define reed_solomon_decode reed_solomon_decode_shipped
#else
#define reed_solomon_decode static reed_solomon_decode_shipped
#endif
#include RS_SHIPPED_SRC
#undef reed_solomon_decode

#include "ct_barrier.h"

#if RS_KEEP_SHIPPED
void reed_solomon_decode_shipped(uint64_t *msg, uint64_t *cdw);
#endif
void reed_solomon_decode(uint64_t *msg, uint64_t *cdw);

#if RS_TRACK == 0
#define RSM_SYNDROMES compute_syndromes
#define RSM_ELP       compute_elp
#elif RS_TRACK == 1
#define RSM_SYNDROMES compute_syndromes_rvv
#define RSM_ELP       compute_elp
#elif RS_TRACK == 2
#define RSM_SYNDROMES compute_syndromes_rvv
#define RSM_ELP       compute_elp_zvbc
#else
#error "bad RS_TRACK"
#endif

#if RS_MSGONLY == 2 && !defined(__riscv_vector)
#error "RS_MSGONLY=2 needs RVV"
#endif

/* Highest even / odd coefficient index of sigma (degree <= PARAM_DELTA). */
#define RSM_EVEN_TOP (PARAM_DELTA & ~1)
#define RSM_ODD_TOP  ((PARAM_DELTA - 1) | 1)
/* First message position in the codeword. */
#define RSM_P0       (PARAM_N1 - PARAM_K)

#if RS_MSGONLY == 1
/* Scalar evaluation. x = alpha^{-p} and y = x^2 are public; the coefficients
 * are secret and only go through gf_mul / XOR. */
static void rsm_eval_msg(uint8_t *s_all, uint8_t *s_odd, uint8_t *z_val,
                         const uint16_t *sigma, const uint16_t *z)
{
    for (size_t i = 0; i < PARAM_K; ++i) {
        const uint16_t x = gf_exp[PARAM_GF_MUL_ORDER - (RSM_P0 + i)];
        const uint16_t y = gf_mul(x, x);
        uint16_t e = sigma[RSM_EVEN_TOP];
        for (int j = RSM_EVEN_TOP - 2; j >= 0; j -= 2)
            e = gf_mul(e, y) ^ sigma[j];
        uint16_t o = sigma[RSM_ODD_TOP];
        for (int j = RSM_ODD_TOP - 2; j >= 1; j -= 2)
            o = gf_mul(o, y) ^ sigma[j];
        o = gf_mul(o, x);
        uint16_t zz = z[PARAM_DELTA];
        for (int j = PARAM_DELTA - 1; j >= 0; --j)
            zz = gf_mul(zz, x) ^ z[j];
        s_all[i] = (uint8_t)(e ^ o);
        s_odd[i] = (uint8_t)o;
        z_val[i] = (uint8_t)zz;
    }
}
#elif RS_MSGONLY == 2
#include <riscv_vector.h>

/* acc * P per lane, P public: XOR_k bit_k(acc) & (P * alpha^k), with the
 * eight per-lane constants P##0..P##7. Same Zvkt-only instructions as
 * Axis A of reed_solomon_rvv.c (vsll/vsra by immediates, vand, vxor). */
#define RSM_BIT(acc, k, Pk, vl)                                               \
    __riscv_vand_vv_u8m1(                                                     \
        __riscv_vreinterpret_v_i8m1_u8m1(__riscv_vsra_vx_i8m1(                \
            __riscv_vreinterpret_v_u8m1_i8m1(                                 \
                __riscv_vsll_vx_u8m1((acc), 7 - (k), (vl))), 7, (vl))),       \
        (Pk), (vl))
#define RSM_X2(a, b, vl) __riscv_vxor_vv_u8m1((a), (b), (vl))
#define RSM_MUL(acc, P, vl)                                                   \
    RSM_X2(RSM_X2(RSM_X2(RSM_BIT(acc, 0, P##0, vl), RSM_BIT(acc, 1, P##1, vl), vl), \
                  RSM_X2(RSM_BIT(acc, 2, P##2, vl), RSM_BIT(acc, 3, P##3, vl), vl), vl), \
           RSM_X2(RSM_X2(RSM_BIT(acc, 4, P##4, vl), RSM_BIT(acc, 5, P##5, vl), vl), \
                  RSM_X2(RSM_BIT(acc, 6, P##6, vl), RSM_BIT(acc, 7, P##7, vl), vl), vl), vl)
/* xtime on PUBLIC data: P * alpha mod PARAM_GF_POLY */
#define RSM_XTIME(P, vl)                                                      \
    __riscv_vxor_vv_u8m1(__riscv_vsll_vx_u8m1((P), 1, (vl)),                  \
        __riscv_vmul_vx_u8m1(__riscv_vsrl_vx_u8m1((P), 7, (vl)),              \
                             (uint8_t)(PARAM_GF_POLY & 0xFFu), (vl)), (vl))
#define RSM_POWERS(P, vl)                                                     \
    vuint8m1_t P##1 = RSM_XTIME(P##0, vl), P##2 = RSM_XTIME(P##1, vl),        \
               P##3 = RSM_XTIME(P##2, vl), P##4 = RSM_XTIME(P##3, vl),        \
               P##5 = RSM_XTIME(P##4, vl), P##6 = RSM_XTIME(P##5, vl),        \
               P##7 = RSM_XTIME(P##6, vl)

static void rsm_eval_msg(uint8_t *s_all, uint8_t *s_odd, uint8_t *z_val,
                         const uint16_t *sigma, const uint16_t *z)
{
    uint8_t xs[PARAM_K], ys[PARAM_K];
    for (size_t i = 0; i < PARAM_K; ++i) {   /* public evaluation points */
        xs[i] = (uint8_t)gf_exp[PARAM_GF_MUL_ORDER - (RSM_P0 + i)];
        ys[i] = (uint8_t)gf_mul(xs[i], xs[i]);
    }
    for (size_t i = 0, vl; i < PARAM_K; i += vl) {
        vl = __riscv_vsetvl_e8m1(PARAM_K - i);
        vuint8m1_t X0 = __riscv_vle8_v_u8m1(xs + i, vl);
        vuint8m1_t Y0 = __riscv_vle8_v_u8m1(ys + i, vl);
        RSM_POWERS(X, vl);
        RSM_POWERS(Y, vl);
        vuint8m1_t e = __riscv_vmv_v_x_u8m1((uint8_t)sigma[RSM_EVEN_TOP], vl);
        for (int j = RSM_EVEN_TOP - 2; j >= 0; j -= 2)
            e = __riscv_vxor_vx_u8m1(RSM_MUL(e, Y, vl), (uint8_t)sigma[j], vl);
        vuint8m1_t o = __riscv_vmv_v_x_u8m1((uint8_t)sigma[RSM_ODD_TOP], vl);
        for (int j = RSM_ODD_TOP - 2; j >= 1; j -= 2)
            o = __riscv_vxor_vx_u8m1(RSM_MUL(o, Y, vl), (uint8_t)sigma[j], vl);
        o = RSM_MUL(o, X, vl);
        vuint8m1_t zz = __riscv_vmv_v_x_u8m1((uint8_t)z[PARAM_DELTA], vl);
        for (int j = PARAM_DELTA - 1; j >= 0; --j)
            zz = __riscv_vxor_vx_u8m1(RSM_MUL(zz, X, vl), (uint8_t)z[j], vl);
        __riscv_vse8_v_u8m1(s_all + i, __riscv_vxor_vv_u8m1(e, o, vl), vl);
        __riscv_vse8_v_u8m1(s_odd + i, o, vl);
        __riscv_vse8_v_u8m1(z_val + i, zz, vl);
    }
}
#endif

#if RS_MSGONLY != 0
/* Batch inversion of the denominators (zeros replaced by 1), error values
 * e = z / sigma_odd where sigma vanishes and sigma_odd != 0, correction of
 * the message bytes. Masks only, no secret branches or addresses. */
static void rsm_correct(uint8_t *out, const uint8_t *cdw_bytes, const uint8_t *s_all,
                        const uint8_t *s_odd, const uint8_t *z_val)
{
    uint8_t prefix[PARAM_K];
    uint16_t acc = 1;
    for (size_t i = 0; i < PARAM_K; ++i) {
        uint16_t nz = (uint16_t)ct_mask_nonzero_u32(s_odd[i]);
        uint16_t safe = (uint16_t)(s_odd[i] | (~nz & 1u));
        prefix[i] = (uint8_t)acc;
        acc = gf_mul(acc, safe);
    }
    const uint16_t inv_all = gf_inverse(acc);
    uint16_t suffix = 1;
    for (size_t i = PARAM_K; i-- > 0;) {
        uint16_t nz = (uint16_t)ct_mask_nonzero_u32(s_odd[i]);
        uint16_t safe = (uint16_t)(s_odd[i] | (~nz & 1u));
        uint16_t inv = gf_mul(gf_mul(prefix[i], suffix), inv_all);
        suffix = gf_mul(suffix, safe);
        uint16_t root = (uint16_t)~ct_mask_nonzero_u32(s_all[i]);
        uint16_t mag = gf_mul(z_val[i], inv);
        out[i] = cdw_bytes[RSM_P0 + i] ^ (uint8_t)(root & nz & mag);
    }
}
#endif

void reed_solomon_decode(uint64_t *msg, uint64_t *cdw)
{
#if RS_MSGONLY == 0
    reed_solomon_decode_shipped(msg, cdw);
#else
    uint8_t  cdw_bytes[PARAM_N1]        = {0};
    uint16_t syndromes[2 * PARAM_DELTA] = {0};
    uint16_t sigma[1 << PARAM_FFT]      = {0};
    uint16_t z[PARAM_DELTA + 1]         = {0};
    uint8_t  s_all[PARAM_K], s_odd[PARAM_K], z_val[PARAM_K], out[PARAM_K];
    uint16_t deg;

    memcpy(cdw_bytes, cdw, PARAM_N1);
    RSM_SYNDROMES(syndromes, cdw_bytes);
    deg = RSM_ELP(sigma, syndromes);
    compute_z_poly(z, sigma, deg, syndromes);
    rsm_eval_msg(s_all, s_odd, z_val, sigma, z);
    rsm_correct(out, cdw_bytes, s_all, s_odd, z_val);
    memcpy(msg, out, PARAM_K);

    /* Same zeroization as the shipped decoder (cdw_bytes), plus the
     * corrected message copy; other stack temporaries are left as shipped
     * leaves its syndromes/sigma/z. */
    memset_zero(cdw_bytes, sizeof cdw_bytes);
    memset_zero(out, sizeof out);
#endif
}
