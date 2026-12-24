/* harden.h — switches of EXP-ct-hardening. With both 0 the files compile to the shipped code.
 *   HARDEN_BAR  value barrier on the secret masks that src/ builds without one
 *   HARDEN_CLR  clear the secret stack buffers that src/ leaves behind
 */
#ifndef EXP_CT_HARDENING_H
#define EXP_CT_HARDENING_H

#include <stdint.h>
#include "crypto_memset.h"

#if !defined(HARDEN_BAR) || !defined(HARDEN_CLR)
#error "Define HARDEN_BAR and HARDEN_CLR (0 or 1)"
#endif

#if HARDEN_BAR
static inline uint64_t harden_barrier_u64(uint64_t x) {
    __asm__ volatile("" : "+r"(x));
    return x;
}
#define HARDEN_MASK16(m) ((uint16_t)harden_barrier_u64((uint64_t)(int64_t)(m)))
#define HARDEN_MASK32(m) ct_barrier_u32(m)
/* A constant mask (swar_set with keep = 1) is public and stays foldable. */
#define HARDEN_MASK64(m) (__builtin_constant_p(m) ? (m) : harden_barrier_u64(m))
#else
#define HARDEN_MASK16(m) (m)
#define HARDEN_MASK32(m) (m)
#define HARDEN_MASK64(m) (m)
#endif

#if HARDEN_CLR
#define HARDEN_CLEAR(buf) memset_zero((buf), sizeof(buf))
#else
#define HARDEN_CLEAR(buf) ((void)0)
#endif

#endif
