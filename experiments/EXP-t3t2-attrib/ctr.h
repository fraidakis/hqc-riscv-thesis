/* experiments/EXP-t3t2-attrib/ctr.h
 *
 * Low-overhead user-mode cycle / instret counters for Linux on RISC-V
 * (perf_event_open + mmap'd page, rdpmc-style csrr when the kernel grants it
 * via kernel.perf_user_access=1; read() fallback otherwise), and gem5 m5ops.
 */
#ifndef T3T2_CTR_H
#define T3T2_CTR_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* gem5 RISC-V m5ops: opcode 0x7b, func in bits 31:25 */
#define M5OP(enc)                                                        \
    do {                                                                 \
        register uint64_t a0_ __asm__("a0") = 0;                         \
        register uint64_t a1_ __asm__("a1") = 0;                         \
        __asm__ volatile(".word " #enc : "+r"(a0_) : "r"(a1_) : "memory"); \
    } while (0)
#define m5_reset_stats() M5OP(0x8000007b)      /* func 0x40 */
#define m5_dump_reset_stats() M5OP(0x8400007b) /* func 0x42 */

#ifndef T3T2_NO_PERF
#include <linux/perf_event.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

typedef struct {
    int fd;
    volatile struct perf_event_mmap_page *pg;
    int fast;
} ctr_t;

static int ctr_open(ctr_t *c, uint64_t config)
{
    struct perf_event_attr pe;
    memset(&pe, 0, sizeof(pe));
    pe.type = PERF_TYPE_HARDWARE;
    pe.size = sizeof(pe);
    pe.config = config;
    pe.exclude_kernel = 1;
    pe.exclude_hv = 1;
    c->fd = (int)syscall(SYS_perf_event_open, &pe, 0, -1, -1, 0);
    if (c->fd < 0) {
        perror("perf_event_open");
        return -1;
    }
    void *p = mmap(NULL, (size_t)sysconf(_SC_PAGESIZE), PROT_READ, MAP_SHARED, c->fd, 0);
    c->pg = (p == MAP_FAILED) ? NULL : (volatile struct perf_event_mmap_page *)p;
    c->fast = c->pg && c->pg->cap_user_rdpmc && c->pg->index;
    return 0;
}

#define CTR_CSRR_CASE(n) \
    case n: __asm__ volatile("csrr %0, %1" : "=r"(v) : "i"(0xC00 + n)); break;
static inline uint64_t ctr_csrr_idx(uint32_t idx)
{
    uint64_t v = 0;
    switch (idx) {
        CTR_CSRR_CASE(0) CTR_CSRR_CASE(2) CTR_CSRR_CASE(3) CTR_CSRR_CASE(4)
        CTR_CSRR_CASE(5) CTR_CSRR_CASE(6) CTR_CSRR_CASE(7) CTR_CSRR_CASE(8)
        CTR_CSRR_CASE(9) CTR_CSRR_CASE(10) CTR_CSRR_CASE(11) CTR_CSRR_CASE(12)
        CTR_CSRR_CASE(13) CTR_CSRR_CASE(14) CTR_CSRR_CASE(15) CTR_CSRR_CASE(16)
        CTR_CSRR_CASE(17) CTR_CSRR_CASE(18) CTR_CSRR_CASE(19) CTR_CSRR_CASE(20)
        CTR_CSRR_CASE(21) CTR_CSRR_CASE(22) CTR_CSRR_CASE(23) CTR_CSRR_CASE(24)
        CTR_CSRR_CASE(25) CTR_CSRR_CASE(26) CTR_CSRR_CASE(27) CTR_CSRR_CASE(28)
        CTR_CSRR_CASE(29) CTR_CSRR_CASE(30) CTR_CSRR_CASE(31)
    default: break;
    }
    return v;
}

static inline uint64_t ctr_read(ctr_t *c)
{
    if (c->fast) {
        volatile struct perf_event_mmap_page *pg = c->pg;
        uint32_t seq, idx;
        int64_t val, pmc;
        do {
            seq = pg->lock;
            __asm__ volatile("" ::: "memory");
            idx = pg->index;
            val = pg->offset;
            if (pg->cap_user_rdpmc && idx) {
                uint16_t w = pg->pmc_width;
                pmc = (int64_t)ctr_csrr_idx(idx - 1);
                pmc <<= 64 - w;
                pmc >>= 64 - w;
                val += pmc;
            }
            __asm__ volatile("" ::: "memory");
        } while (pg->lock != seq);
        return (uint64_t)val;
    }
    uint64_t v = 0;
    if (read(c->fd, &v, sizeof(v)) != (ssize_t)sizeof(v))
        v = 0;
    return v;
}
#endif /* T3T2_NO_PERF */

#endif
