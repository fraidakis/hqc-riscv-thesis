/* experiments/EXP-rs-ibm/eq_tu.c — one RS decoder file (RS_FILE) as a TU of the
 * eqcheck, with its static Berlekamp-Massey and syndromes exposed under PFX
 * (elp_<PFX>, syn_<PFX>). run_eqcheck.sh renames the file's external symbols
 * (reed_solomon_decode/encode, compute_generator_poly) per TU with -D. */
#include RS_FILE

#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)

#if RS_TRACK == 0
#define ELP_FN compute_elp
#define SYN_FN compute_syndromes
#elif RS_TRACK == 1
#define ELP_FN compute_elp
#define SYN_FN compute_syndromes_rvv
#else
#define ELP_FN compute_elp_zvbc
#define SYN_FN compute_syndromes_rvv
#endif

/* promoted decoders (src/decode since EXP-rs-ibm) call compute_elp_zbc */
#if !defined(RS_ELP) && defined(RS_ELP_ZBC_H)
#define RS_ELP compute_elp_zbc
#endif
#ifdef RS_ELP   /* the BM the decoder calls (EXP-rs-ibm sources) */
#undef ELP_FN
#define ELP_FN RS_ELP
#endif

uint16_t CAT(elp_, PFX)(uint16_t *sigma, const uint16_t *syndromes) { return ELP_FN(sigma, syndromes); }
void CAT(syn_, PFX)(uint16_t *syndromes, uint8_t *cdw) { SYN_FN(syndromes, cdw); }
