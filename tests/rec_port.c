#include "rec_port.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static void put(rec_port *r, const char *fmt, ...) {
    va_list a; va_start(a, fmt);
    int n = vsnprintf(r->log + r->len, sizeof r->log - (size_t)r->len, fmt, a);
    va_end(a);
    if (n > 0 && r->len + n < (int)sizeof r->log) r->len += n;
}
static int units(const wchar_t *s, int n) {   /* characters, a surrogate pair counted once */
    int c = 0;
    for (int i = 0; i < n; i++) { c++; if ((unsigned short)s[i] >= 0xD800 && (unsigned short)s[i] <= 0xDBFF && i + 1 < n) i++; }
    return c;
}
static void fill(void *ctx, slit__rect q, unsigned rgb) { put(ctx, "fill %d %d %d %d #%06x\n", q.l, q.t, q.r, q.b, rgb); }
static void text(void *ctx, slit__rect q, const wchar_t *s, int n, int font, unsigned rgb, unsigned flags) {
    char u[512]; int k = slit__utf8_from16(u, sizeof u, s, n);
    put(ctx, "text %d %d %d %d f%d #%06x %u \"%s\"\n", q.l, q.t, q.r, q.b, font, rgb, flags, k < 0 ? "?" : u);
}
/* content: 20 px before the text; the content "whole" paints its text too. */
static int content(void *ctx, const void *c, slit__rect *q, const wchar_t *s, int n, unsigned rgb, unsigned flags) {
    int whole = *(const char *)c == 'w'; (void)s;
    if (!q) return whole ? 0 : 20;
    put(ctx, "content %d %d %d %d #%06x %u %d\n", q->l, q->t, q->r, q->b, rgb, flags, n);
    if (!whole) q->l += 20;
    return whole;
}
static void clip(void *ctx, const slit__rect *q) { if (q) put(ctx, "clip %d %d %d %d\n", q->l, q->t, q->r, q->b); else put(ctx, "clip none\n"); }
static int measure(void *ctx, const wchar_t *s, int n, int font, int *lh) {
    rec_port *r = ctx; if (lh) *lh = r->line;
    return units(s, n) * (r->unit + (font == SLIT__FONT_BOLD));
}
static int fit(void *ctx, const wchar_t *s, int n, int font, int max_px) {
    rec_port *r = ctx; int w = r->unit + (font == SLIT__FONT_BOLD), used = 0, i = 0;
    while (i < n) {
        int step = ((unsigned short)s[i] >= 0xD800 && (unsigned short)s[i] <= 0xDBFF && i + 1 < n) ? 2 : 1;
        if (used + w > max_px) break;
        used += w; i += step;
    }
    return i;
}
static unsigned clock_ms(void *ctx) { return ((rec_port *)ctx)->now; }
static void timer(void *ctx, int id, unsigned ms) { rec_port *r = ctx; r->timer_id = id; r->timer_ms = ms; put(ctx, "timer %d %u\n", id, ms); }

static void edit_open(void *ctx, slit__rect q, const wchar_t *s, int n, unsigned flags) {
    rec_port *r = ctx; char u[512]; int k = 0; u[0] = 0;
    if (s) {
        k = slit__utf8_from16(u, sizeof u, s, n);
        if (n > 255) n = 255;
        memcpy(r->edit, s, (size_t)n * sizeof *s); r->edit[n] = 0;
    }
    r->edit_open = 1;
    put(ctx, "edit %d %d %d %d %u \"%s\"\n", q.l, q.t, q.r, q.b, flags, k < 0 ? "?" : u);
}
static int edit_text(void *ctx, wchar_t *buf, int cap) {
    rec_port *r = ctx; int n = 0;
    while (r->edit[n] && n < cap - 1) { buf[n] = r->edit[n]; n++; }
    buf[n] = 0; return n;
}
static void edit_close(void *ctx) { ((rec_port *)ctx)->edit_open = 0; put(ctx, "edit close\n"); }

slit__port rec_port_make(rec_port *r, int unit, int line) {
    memset(r, 0, sizeof *r); r->unit = unit; r->line = line;
    return (slit__port){ r, fill, text, content, clip, measure, fit, clock_ms, timer, edit_open, edit_text, edit_close };
}
void rec_port_clear(rec_port *r) { r->len = 0; r->log[0] = 0; }
