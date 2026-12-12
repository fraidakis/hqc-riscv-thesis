/* experiments/EXP-rs-lazy/eq_tu.c — one scalar RS decoder file (RS_FILE) as a TU of
 * the eqcheck, with its static stages exposed under PFX (syn_, zpoly_, evals_<PFX>).
 * run_eqcheck.sh renames the file's external symbols (reed_solomon_decode/encode,
 * compute_generator_poly, compute_syndromes) per TU with -D. */
#include RS_FILE

#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)

void CAT(syn_, PFX)(uint16_t *syndromes, uint8_t *cdw) { compute_syndromes(syndromes, cdw); }
void CAT(zpoly_, PFX)(uint16_t *z, const uint16_t *sigma, uint16_t degree, const uint16_t *syndromes) {
    compute_z_poly(z, sigma, degree, syndromes);
}
void CAT(evals_, PFX)(uint8_t *s_all, uint8_t *s_odd, uint8_t *z_val, const uint16_t *sigma, const uint16_t *z) {
    compute_msg_evals(s_all, s_odd, z_val, sigma, z);
}
