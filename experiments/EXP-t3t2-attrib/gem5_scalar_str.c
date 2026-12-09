/*
 * gem5_scalar_str.c: scalar replacements for the glibc string functions that
 * use RVV fault-only-first loads (vle8ff.v), linked into every gem5 SE binary.
 *
 * Why: gem5 v26.0.0.0 keeps the fault-only-first trim state (faultIdx,
 * trimVl) in mutable StaticInst members that are never reset. After one
 * element-0 fault on a vle8ff (e.g. a squashed wrong-path load on O3), every
 * later execution of that instruction loads nothing and sets vl = 0, so
 * glibc's __strlen_vector & co. spin forever. Upstream:
 * https://github.com/gem5/gem5/issues/3847 (open; fix PR #3403 closed
 * unmerged). It hung T2ns_L256 in printf() after the last measured region.
 *
 * glibc 2.44 selects its *_vector variants through IFUNC resolvers when
 * riscv_hwprobe reports V. In a static link, defining these symbols here
 * keeps the libc.a members (and their resolvers) out of the binary, and
 * glibc-internal callers such as printf bind to these definitions too.
 * gem5_build.sh checks that the linked binary has no vle*ff left.
 *
 * The functions in this list are exactly the libc.a users of vle*ff.v
 * (strlen, strcmp, strncmp, strchr, strrchr, strcpy, memchr). HQC code never
 * calls them inside a measured region; they only run in the drivers' setup
 * and output paths.
 *
 * Compile with -fno-builtin -fno-tree-loop-distribute-patterns so GCC does
 * not turn these loops back into calls to themselves.
 */
#include <stddef.h>

size_t strlen(const char *s)
{
    const char *p = s;
    while (*p)
        p++;
    return (size_t)(p - s);
}

int strcmp(const char *a, const char *b)
{
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    while (*x && *x == *y) {
        x++;
        y++;
    }
    return *x - *y;
}

int strncmp(const char *a, const char *b, size_t n)
{
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    for (; n; n--, x++, y++) {
        if (*x != *y || !*x)
            return *x - *y;
    }
    return 0;
}

char *strchr(const char *s, int c)
{
    for (;; s++) {
        if (*s == (char)c)
            return (char *)s;
        if (!*s)
            return NULL;
    }
}

char *strrchr(const char *s, int c)
{
    const char *r = NULL;
    for (;; s++) {
        if (*s == (char)c)
            r = s;
        if (!*s)
            return (char *)r;
    }
}

char *strcpy(char *d, const char *s)
{
    char *r = d;
    while ((*d++ = *s++))
        ;
    return r;
}

void *memchr(const void *s, int c, size_t n)
{
    const unsigned char *p = (const unsigned char *)s;
    for (; n; n--, p++) {
        if (*p == (unsigned char)c)
            return (void *)p;
    }
    return NULL;
}
