/* experiments/EXP-rs-lazy-vec/eq_tu.c — one Tier 2/3 RS decoder file (RS_FILE) as a TU of
 * the eqcheck, with its static stages exposed under PFX (syn_, zpoly_, evals_<PFX>). The
 * experiment file maps the stage names to rs_lazy_* per RS_LAZY bit, so the same names
 * reach the shipped or the lazy stage. run_eqcheck.sh renames the external symbols
 * (reed_solomon_decode/encode, compute_generator_poly) per TU with -D. */
#include RS_FILE

#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)

#ifdef EQ_SCALAR   /* src/decode/reed_solomon_scalar.c (the promoted decoder) */
#define EQ_SYN compute_syndromes
#else
#define EQ_SYN compute_syndromes_rvv
#endif
void CAT(syn_, PFX)(uint16_t *syndromes, uint8_t *cdw) { EQ_SYN(syndromes, cdw); }
void CAT(zpoly_, PFX)(uint16_t *z, const uint16_t *sigma, uint16_t degree, const uint16_t *syndromes) {
    compute_z_poly(z, sigma, degree, syndromes);
}
void CAT(evals_, PFX)(uint8_t *s_all, uint8_t *s_odd, uint8_t *z_val, const uint16_t *sigma, const uint16_t *z) {
    compute_msg_evals(s_all, s_odd, z_val, sigma, z);
}
