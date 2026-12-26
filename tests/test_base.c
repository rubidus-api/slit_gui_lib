/* uses: src/core/base.c */
/* L0 (RFC-0001 D11, D13, section 6): the one DIP conversion, rectangles by their edges, borders by
 * their width, the arena, UTF-16 and UTF-8. Expected values come from spike U18. */
#include "t.h"
#include <stdlib.h>
#include "../src/core/base.h"
#include <string.h>
#include <math.h>

static const int dpis[] = { 96, 120, 144, 168, 192, 288 };

static void dip_to_px(void) {
    /* floor((dip * dpi + 48) / 96) */
    CHECK(slit__px(1, 96) == 1 && slit__px(1, 120) == 1 && slit__px(1, 144) == 2, "1 DIP");
    CHECK(slit__px(1, 168) == 2 && slit__px(1, 192) == 2 && slit__px(1, 288) == 3, "1 DIP high");
    CHECK(slit__px(2, 120) == 3 && slit__px(2, 168) == 4, "2 DIPs (U18 rule W)");
    CHECK(slit__px(0, 144) == 0, "zero");
    CHECK(slit__px(-1, 144) == -1 && slit__px(-3, 120) == -4 && slit__px(-2, 168) == -3, "negative: floor, not truncation");
    for (int i = 0; i < 6; i++)                       /* the same rule on both sides of zero */
        for (int d = -500; d <= 500; d++) {
            int n = d * dpis[i] + 48, want = n >= 0 ? n / 96 : -((-n + 95) / 96);
            if (slit__px(d, dpis[i]) != want) { CHECK(0, "px(%d, %d) = %d, want %d", d, dpis[i], slit__px(d, dpis[i]), want); return; }
        }
    CHECK(slit__px(1000000, 960) == 10000000, "large");
}

static slit__rect rect_px(slit__rect r, int dpi) { return (slit__rect){ slit__px(r.l, dpi), slit__px(r.t, dpi), slit__px(r.r, dpi), slit__px(r.b, dpi) }; }
static void edges(void) {
    /* boxes that touch in DIPs touch in pixels, and none vanish (U18: rule E edges) */
    for (int i = 0; i < 6; i++)
        for (int x = -40; x < 40; x++) {
            slit__rect a = rect_px((slit__rect){ x, 0, x + 1, 1 }, dpis[i]);
            slit__rect b = rect_px((slit__rect){ x + 1, 0, x + 2, 1 }, dpis[i]);
            if (a.r != b.l || a.r <= a.l) { CHECK(0, "touch at %d dpi x %d", dpis[i], x); return; }
        }
    slit__rect r = rect_px((slit__rect){ 10, 20, 30, 25 }, 120);
    CHECK(r.l == 13 && r.t == 25 && r.r == 38 && r.b == 31, "rect at 120: %d %d %d %d", r.l, r.t, r.r, r.b);
}

static void borders(void) {
    /* U18 rule W: thickness max(1, px(width)), the same on every side, at every phase */
    static const int w1[] = { 1, 1, 2, 2, 2, 3 }, w2[] = { 2, 3, 3, 4, 4, 6 };
    for (int i = 0; i < 6; i++) {
        CHECK(slit__border_px(1, dpis[i]) == w1[i], "1-DIP border at %d: %d", dpis[i], slit__border_px(1, dpis[i]));
        CHECK(slit__border_px(2, dpis[i]) == w2[i], "2-DIP border at %d: %d", dpis[i], slit__border_px(2, dpis[i]));
    }
    CHECK(slit__border_px(0, 144) == 0, "no border");
}

static void arena(void) {
    _Alignas(8) unsigned char mem[256]; slit__arena a; slit__arena_init(&a, mem, sizeof mem);
    void *p = slit__arena_items(&a, 24), *q = slit__arena_items(&a, 10), *r = slit__arena_items(&a, 8);
    CHECK(p == mem && q == mem + 24 && r == mem + 40, "items grow up, 8-aligned");
    CHECK(a.used == 48, "used %zu", a.used);
    CHECK(slit__arena_items(&a, 300) == NULL && a.used == 48, "full is NULL, and takes nothing");
    CHECK(slit__arena_items(&a, 208) == mem + 48 && slit__arena_items(&a, 1) == NULL, "to the last byte");
}

static void utf(void) {
    const wchar_t w[] = L"Aé한\U0001F600";   /* A é 한 😀 */
    char u[32]; int n = slit__utf8_from16(u, sizeof u, w, (int)(sizeof w / sizeof *w - 1));
    CHECK(n == 1 + 2 + 3 + 4 && !memcmp(u, "A\xc3\xa9\xed\x95\x9c\xf0\x9f\x98\x80", 10) && u[n] == 0, "to UTF-8: %d", n);
    wchar_t back[16]; int m = slit__utf16_from8(back, 16, u, n);
    CHECK(m == 5 && !memcmp(back, w, 5 * sizeof *w) && back[m] == 0, "back to UTF-16: %d", m);
    const wchar_t lone[] = { 0xD800, 'x' }; n = slit__utf8_from16(u, sizeof u, lone, 2);
    CHECK(n == 4 && !memcmp(u, "\xef\xbf\xbdx", 4), "a lone surrogate becomes U+FFFD");
    m = slit__utf16_from8(back, 16, "\xff\xc3", 2);
    CHECK(m == 2 && back[0] == 0xFFFD && back[1] == 0xFFFD, "bad UTF-8 becomes U+FFFD");
    CHECK(slit__utf8_from16(u, 3, w, 3) == -1, "too small: -1");
    CHECK(slit__utf16_from8(back, 2, "abc", 3) == -1, "too small: -1");
}

static double ref_lin(int i) { double c = i / 255.0; return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4); }
static double ref_ratio(unsigned a, unsigned b) {
    double la = 0.2126 * ref_lin((a >> 16) & 255) + 0.7152 * ref_lin((a >> 8) & 255) + 0.0722 * ref_lin(a & 255);
    double lb = 0.2126 * ref_lin((b >> 16) & 255) + 0.7152 * ref_lin((b >> 8) & 255) + 0.0722 * ref_lin(b & 255);
    if (la < lb) { double t = la; la = lb; lb = t; }
    return (la + 0.05) / (lb + 0.05);
}
static void contrast(void) {
    CHECK(slit__contrast100(0x000000, 0xFFFFFF) == 2100, "black on white 21:1: %d", slit__contrast100(0x000000, 0xFFFFFF));
    CHECK(slit__contrast100(0x777777, 0x777777) == 100, "same colour 1:1");
    /* against the WCAG formula in floating point: off by at most 0.01 of a ratio */
    unsigned seed = 12345; int worst = 0;
    for (int i = 0; i < 20000; i++) {
        seed = seed * 1103515245u + 12345u; unsigned a = seed & 0xFFFFFF;
        seed = seed * 1103515245u + 12345u; unsigned b = seed & 0xFFFFFF;
        int d = abs(slit__contrast100(a, b) - (int)(ref_ratio(a, b) * 100));
        if (d > worst) worst = d;
    }
    CHECK(worst <= 1, "worst difference from WCAG x100: %d", worst);
    /* a known pair near the line: #767676 on white is 4.54:1, the lightest grey that passes AA */
    CHECK(slit__contrast100(0x767676, 0xFFFFFF) >= 450 && slit__contrast100(0x777777, 0xFFFFFF) < 450, "AA edge: %d %d",
          slit__contrast100(0x767676, 0xFFFFFF), slit__contrast100(0x777777, 0xFFFFFF));
    CHECK(slit__text_on(0xFFFF00) == 0 && slit__text_on(0x000080) == 0xFFFFFF && slit__text_on(0x584576) == 0xFFFFFF, "text on swatches");
}

static int eq_rect(slit__rect a, slit__rect b) { return a.l == b.l && a.t == b.t && a.r == b.r && a.b == b.b; }

static void popup_place(void) {
    slit__rect work = { 0, 0, 800, 600 };
    CHECK(eq_rect(slit__place_popup((slit__rect){ 100, 100, 200, 120 }, 150, 80, work),
                  (slit__rect){ 100, 120, 250, 200 }), "fits below");
    CHECK(eq_rect(slit__place_popup((slit__rect){ 100, 540, 200, 560 }, 150, 80, work),
                  (slit__rect){ 100, 460, 250, 540 }), "bottom overflow flips above");
    CHECK(eq_rect(slit__place_popup((slit__rect){ 700, 100, 780, 120 }, 150, 80, work),
                  (slit__rect){ 650, 120, 800, 200 }), "right overflow shifts left");
    CHECK(eq_rect(slit__place_popup((slit__rect){ -40, 100, 20, 120 }, 150, 80, work),
                  (slit__rect){ 0, 120, 150, 200 }), "left overflow clamps to work.l");
    /* tight work area: neither side fits, pick larger side */
    CHECK(eq_rect(slit__place_popup((slit__rect){ 100, 80, 200, 100 }, 100, 120, (slit__rect){ 0, 0, 800, 180 }),
                  (slit__rect){ 100, 60, 200, 180 }), "tight: below wins when tied (80 vs 80)");
    CHECK(eq_rect(slit__place_popup((slit__rect){ 100, 100, 200, 120 }, 100, 120, (slit__rect){ 0, 0, 800, 180 }),
                  (slit__rect){ 100, 0, 200, 120 }), "tight: above wins when larger (100 vs 60)");
    /* larger than work area: top/left win */
    CHECK(eq_rect(slit__place_popup((slit__rect){ 50, 50, 100, 70 }, 900, 700, work),
                  (slit__rect){ 0, 0, 900, 700 }), "oversized pins to work.l, work.t");
    /* an anchor at the ends of the number range (RFC-0005 A04) */
    enum { BIG = 0x7FFFFFFF, SMALL = -0x7FFFFFFF - 1 };
    CHECK(eq_rect(slit__place_popup((slit__rect){ BIG - 1, BIG - 1, BIG, BIG }, 150, 80, work), (slit__rect){ 650, 520, 800, 600 }), "far right and down");
    CHECK(eq_rect(slit__place_popup((slit__rect){ SMALL, SMALL, SMALL, SMALL }, 150, 80, work), (slit__rect){ 0, 0, 150, 80 }), "far left and up");
    /* negative monitor coordinates */
    slit__rect neg = { -1920, -1080, 0, 0 };
    CHECK(eq_rect(slit__place_popup((slit__rect){ -100, -100, -20, -80 }, 200, 150, neg),
                  (slit__rect){ -200, -250, 0, -100 }), "negative monitor flips and clamps");
}

static void audit_l0(void) {
    CHECK(slit__px(0x7FFFFFFF, 144) == 0x7FFFFFFF && slit__px((-0x7FFFFFFF - 1), 144) == (-0x7FFFFFFF - 1), "px clamps extremes without UB");
    CHECK(slit__px(10, 0) == 10 && slit__px(10, 20000) == 1000, "dpi <= 0 and huge dpi guarded");
    CHECK(slit__scale_u32(5u, 100u, 10u, 0) == 50u && slit__scale_u32(1u, 100u, 3u, 1) == 33u, "scale_u32 small");
    CHECK(slit__scale_u32(0x40000000u, 160u, 0x7FFFFFFFu, 0) == 80u, "scale_u32 huge denominator without overflow or 64-bit div");
    CHECK(slit__scale_u32(10u, 100u, 0u, 0) == 0u, "scale_u32 d==0 safe");
    CHECK(slit__align_up(0, 12) == 0 && slit__align_up(-5, 12) == -5 && slit__align_up(24, 12) == 24 && slit__align_up(25, 12) == 36, "align_up normal");
    CHECK(slit__align_up(0x7FFFFFFD, 8) == 0x7FFFFFFF && slit__align_up(10, 0) == 10, "align_up saturates and handles u<=0");
    slit__rect hr = { 10, 20, 30, 40 };
    CHECK(slit__rect_has(hr, 10, 20) && slit__rect_has(hr, 29, 39) && !slit__rect_has(hr, 30, 20) && !slit__rect_has(hr, 10, 40) && !slit__rect_has(hr, 9, 25), "rect_has half-open bounds");

    _Alignas(8) unsigned char mem[64]; slit__arena a; slit__arena_init(&a, mem, sizeof mem);
    CHECK(slit__arena_items(&a, ~(size_t)0) == NULL && a.used == 0, "arena_items huge size safe");

    char u8[4]; wchar_t u16[4];
    CHECK(slit__utf8_from16(NULL, 4, L"a", 1) == -1 && slit__utf8_from16(u8, 0, L"a", 1) == -1, "utf8 bad dst/cap");
    CHECK(slit__utf8_from16(u8, 4, NULL, 1) == -1 && slit__utf8_from16(u8, 4, L"a", -1) == -1, "utf8 bad src/n");
    CHECK(slit__utf8_from16(u8, 4, NULL, 0) == 0 && u8[0] == 0, "utf8 zero len");
    CHECK(slit__utf16_from8(NULL, 4, "a", 1) == -1 && slit__utf16_from8(u16, 0, "a", 1) == -1, "utf16 bad dst/cap");
    CHECK(slit__utf16_from8(u16, 4, NULL, 1) == -1 && slit__utf16_from8(u16, 4, "a", -1) == -1, "utf16 bad src/n");
    CHECK(slit__utf16_from8(u16, 4, NULL, 0) == 0 && u16[0] == 0, "utf16 zero len");
}

int main(void) { contrast(); dip_to_px(); edges(); borders(); arena(); utf(); popup_place(); audit_l0(); return T_END("test_base"); }
