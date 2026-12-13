/* memset, memcpy, memmove for CRT-free Windows builds.
 * The compiler must not turn these loops back into calls to themselves. */
#include <stddef.h>
#include <stdint.h>

#if defined(__clang__)
#define NO_BUILTIN __attribute__((no_builtin))
#else
#define NO_BUILTIN __attribute__((optimize("no-tree-loop-distribute-patterns")))
#endif

NO_BUILTIN void *memset(void *d, int c, size_t n) {
    unsigned char *p = d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}
NO_BUILTIN void *memcpy(void *restrict d, const void *restrict s, size_t n) {
    unsigned char *p = d; const unsigned char *q = s;
    while (n--) *p++ = *q++;
    return d;
}
NO_BUILTIN void *memmove(void *d, const void *s, size_t n) {
    unsigned char *p = d; const unsigned char *q = s;
    if ((uintptr_t)p < (uintptr_t)q) while (n--) *p++ = *q++;
    else { p += n; q += n; while (n--) *--p = *--q; }
    return d;
}
