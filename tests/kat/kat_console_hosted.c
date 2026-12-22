/* tests/kat/kat_console_hosted.c
 *
 * Linux userspace versions of the console/exit helpers kat_gen.c uses
 * (src/common/bench.h), so that the KAT runner builds natively on the board:
 *   make -f Makefile.hw SUITE=kat ...
 * The bare-metal builds take them from src/common/bench.c instead.
 */

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "bench.h"

void hqc_htif_puts(const char *s) { fputs(s, stdout); }

void hqc_htif_write(const char *buf, size_t len) { fwrite(buf, 1, len, stdout); }

void hqc_htif_putu64(uint64_t v) { printf("%" PRIu64, v); }

void hqc_htif_exit(int code)
{
    /* a full disk must not look like a passing run */
    if (fflush(stdout) != 0 || ferror(stdout)) {
        code = 1;
    }
    exit(code);
}
