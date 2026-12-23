/* experiments/EXP-ref-official/spike_split.c
 *
 * Bare-metal (Spike) driver for ../EXP-t3t2-attrib/kem_split.c: instret of
 * every KEM component, with the same --wrap boundaries as on the K3. Seeding
 * and call order follow tests/bench/bench_kem.c (one untimed KEM, then one
 * measured), so the totals can be checked against sim_kem_*_latest.csv.
 * Built and run by spike_keccak.sh. */
#include <stdint.h>

/* replaces ctr.h (Linux perf_event) */
#define T3T2_CTR_H
typedef struct { int fd, fast; } ctr_t;
static inline uint64_t ctr_read(ctr_t *c)
{
    uint64_t v;
    (void)c;
    __asm__ volatile("csrr %0, minstret" : "=r"(v));
    return v;
}
#define ctr_open(c, x) 0
#define ioctl(...) ((void)0)

#define main kem_split_linux_main /* unused, dropped by --gc-sections */
#include "../EXP-t3t2-attrib/kem_split.c"
#undef main
#include "bench.h" /* HTIF console; the bare-metal printf is a stub */

static void put_u(uint64_t v, const char *end)
{
    hqc_htif_putu64(v);
    hqc_htif_puts(end);
}

int main(void)
{
    static const uint8_t seed[48] = {0};
    prng_init((uint8_t *)seed, NULL, 48, 0);
    for (int it = 0; it < 2; it++) {
        for (int op = 0; op < NOP; op++) {
            memset(acc_ins, 0, sizeof acc_ins);
            memset(ncalls[op], 0, sizeof ncalls[op]);
            cur_op = op;
            sp = 0;
            stk[0] = C_OTHER;
            last_ins = ctr_read(&ctr_ins);
            run_op(op);
            boundary();
            cur_op = -1;
            for (int c = 0; it == 1 && c < NC; c++) {
                put_u(SECURITY_LEVEL, ",");
                hqc_htif_puts(SPLIT_TAG ",");
                hqc_htif_puts(opname[op]);
                hqc_htif_puts(",");
                hqc_htif_puts(cname[c]);
                hqc_htif_puts(",");
                put_u(ncalls[op][c], ",");
                put_u(acc_ins[c], "\n");
            }
        }
    }
    return memcmp(ss_e, ss_d, CRYPTO_BYTES) != 0;
}
