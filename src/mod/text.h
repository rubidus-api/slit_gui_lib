/* Numbers and colours in words, for the modules. Internal. */
#ifndef SLIT_GUI_TEXT_H
#define SLIT_GUI_TEXT_H
#include <wchar.h>

/* v in digits, 0-terminated; returns the length. */
static inline int slit__int_text(int v, wchar_t out[12]) {
    wchar_t d[12]; int k = 12, n = 0; unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;
    do d[--k] = (wchar_t)(L'0' + u % 10u); while (u /= 10u);
    if (v < 0) out[n++] = L'-';
    while (k < 12) out[n++] = d[k++];
    out[n] = 0;
    return n;
}
/* A COLORREF as #rrggbb, and six hex digits as a COLORREF (-1: they are not; reads no further than the first that is not). */
static inline void slit__rgb_text(unsigned c, wchar_t out[8]) {
    out[0] = L'#'; out[7] = 0;
    for (int k = 0; k < 6; k++) out[k + 1] = L"0123456789abcdef"[c >> (k / 2 * 8 + (k % 2 ? 0 : 4)) & 15u];
}
static inline int slit__rgb_parse(const wchar_t *s) {
    int c = 0;
    for (int k = 0; k < 6; k++, s++) {
        int x = *s | 32, h = *s >= L'0' && *s <= L'9' ? *s - L'0' : x >= L'a' && x <= L'f' ? x - L'a' + 10 : -1;
        if (h < 0) return -1;
        c |= h << (k / 2 * 8 + (k % 2 ? 0 : 4));
    }
    return c;
}

/* A text that may be longer than its room: n counts on past the end, so that the caller learns the length it needs. */
typedef struct { wchar_t *o; int cap, n; } slit__out;
static inline void slit__out_put(slit__out *d, wchar_t c) { if (d->n < d->cap - 1) d->o[d->n] = c; d->n++; }
static inline void slit__out_add(slit__out *d, const wchar_t *s) { for (; s && *s; s++) slit__out_put(d, *s); }
static inline void slit__out_int(slit__out *d, int v) { wchar_t s[12]; slit__int_text(v, s); slit__out_add(d, s); }
static inline int slit__out_end(slit__out *d) {   /* the length, or -1: it did not fit (what did is there, ended) */
    if (d->cap < 1) return -1;
    d->o[d->n < d->cap ? d->n : d->cap - 1] = 0;
    return d->n < d->cap ? d->n : -1;
}

#endif
