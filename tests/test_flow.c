/* uses: src/core/base.c src/core/flow.c tests/rec_port.c */
/* RFC-0002: the flow of equal-height boxes, breaks and fills, long text cut at word boundaries,
 * scrolling by whole lines and the scroll bar with both arrows at the bottom. The recording L1
 * measures 8 px a character; boxes get 4 px padding each side and 4 px gaps. */
#include "t.h"
#include "rec_port.h"
#include "../src/core/flow.h"
#include <string.h>

static rec_port rp; static slit__port P;
static slit__item B(const wchar_t *s) { int n = 0; while (s[n]) n++; return (slit__item){ .text = s, .len = n, .kind = SLIT__BOX }; }
static const slit__item BRK = { .kind = SLIT__BREAK }, FIL = { .kind = SLIT__FILL };
static slit__frag F[64]; static int L;
static int run(const slit__item *it, int n, int width) {
    slit__flow_metrics m = { width, 20, 4, 4, 0, 0 };
    return slit__flow(&P, it, n, &m, 0, F, 64, &L);
}
static void far_right(void) {        /* RFC-0005 A01: no sum of widths leaves an int */
    slit__item it[4] = { B(L"a"), B(L"b"), B(L"c"), B(L"d") }; slit__flow_metrics m = { 100, 20, 4, 4, 8, 32 };
    for (int i = 0; i < 4; i++) it[i].width = 0x7FFFFFFF;
    int n = slit__flow(&P, it, 4, &m, 1, F, 64, &L);
    CHECK(n == 4 && L == 1 && F[0].r.r == 0x00FFFFFF && F[3].r.l > 0 && F[3].r.r > F[3].r.l, "endless boxes on one line: %d..%d", F[3].r.l, F[3].r.r);
}
static int is(int k, int item, int l, int t, int r, int b) {
    return F[k].item == item && F[k].r.l == l && F[k].r.t == t && F[k].r.r == r && F[k].r.b == b;
}
#define SHOW(k) "frag %d: item %d [%d %d %d %d] line %d", k, F[k].item, F[k].r.l, F[k].r.t, F[k].r.r, F[k].r.b, F[k].line

static void wraps(void) {
    /* "ab" = 16 + 8 = 24 px; "abcd" = 40 px; width 70: ab(0-24) gap abcd(28-68) | ab next line */
    slit__item it[] = { B(L"ab"), B(L"abcd"), B(L"ab") };
    int n = run(it, 3, 70);
    CHECK(n == 3 && L == 2, "n %d lines %d", n, L);
    CHECK(is(0, 0, 0, 0, 24, 20), SHOW(0));
    CHECK(is(1, 1, 28, 0, 68, 20), SHOW(1));
    CHECK(is(2, 2, 0, 20, 24, 40) && F[2].line == 1, SHOW(2));
    n = run(it, 3, 200);
    CHECK(n == 3 && L == 1 && is(2, 2, 72, 0, 96, 20), SHOW(2));
}

static void breaks(void) {
    slit__item it[] = { B(L"a"), BRK, B(L"b"), BRK, BRK, B(L"c") };
    int n = run(it, 6, 200);
    CHECK(n == 3 && L == 4, "a | b | (blank) | c: n %d lines %d", n, L);
    CHECK(F[0].line == 0 && F[1].line == 1 && F[2].line == 3, "lines %d %d %d", F[0].line, F[1].line, F[2].line);
    slit__item lead[] = { BRK, B(L"a") };
    n = run(lead, 2, 200);
    CHECK(n == 1 && L == 2 && F[0].line == 1, "a leading break makes a blank line");
}

static void fills(void) {
    /* menu row: "Open" (40) fill "Ctrl+O" (56) in 200: the shortcut ends at the right edge */
    slit__item it[] = { B(L"Open"), FIL, B(L"Ctrl+O") };
    int n = run(it, 3, 200);
    CHECK(n == 3 && L == 1, "n %d", n);
    CHECK(is(0, 0, 0, 0, 40, 20), SHOW(0));
    CHECK(is(2, 2, 144, 0, 200, 20), SHOW(2));
    CHECK(F[1].item == 1 && F[1].r.l == 44 && F[1].r.r == 140, SHOW(1));
    /* two fills share the rest; a full-width row is a box then a fill */
    slit__item two[] = { FIL, B(L"ab"), FIL };
    n = run(two, 3, 100);
    CHECK(n == 3 && F[1].r.l == 38 && F[1].r.r == 62, SHOW(1));
    slit__item row[] = { B(L"ab"), FIL, B(L"x") };
    n = run(row, 3, 30);
    CHECK(L == 2 && F[1].line == 0 && F[1].r.r == 30 && F[2].line == 1, SHOW(1));
}

static void fixed_width(void) {
    slit__item it[] = { B(L"a"), B(L"x"), BRK, B(L"abcdef"), B(L"x") };
    it[0].width = it[3].width = 80;
    int n = run(it, 5, 200);
    CHECK(n == 4 && F[1].r.l == F[3].r.l && F[1].r.l == 84, "columns line up: %d %d", F[1].r.l, F[3].r.l);
}

static void long_text(void) {
    /* "one two three four" (18 chars, 152 px) in 100 px: cut at spaces, each piece a frag */
    slit__item it[] = { B(L"ab"), B(L"one two three four") };
    int n = run(it, 2, 100);
    CHECK(n >= 3, "cut into pieces: %d", n);
    int total = 0; for (int k = 1; k < n; k++) total += F[k].len;
    CHECK(total == 18, "the pieces hold every character: %d", total);
    CHECK(F[1].item == 1 && F[1].line == 0 && F[1].r.l == 28 && F[1].r.r <= 100, SHOW(1));
    for (int k = 1; k < n; k++) {
        CHECK(F[k].r.r <= 100 && F[k].r.b - F[k].r.t == 20, SHOW(k));
        if (F[k].len && k + 1 < n) CHECK(it[1].text[F[k].start + F[k].len - 1] == L' ' || it[1].text[F[k].start + F[k].len] == L' ',
                                        "piece %d ends at a space", k);
    }
    /* no space: cut where it stops fitting, never inside a pair */
    slit__item w[] = { B(L"\U0001F600\U0001F600\U0001F600\U0001F600\U0001F600") };   /* 5 chars, 10 units */
    n = run(w, 1, 30);   /* 30 - 8 = 22 px: two characters a line */
    CHECK(n == 3 && F[0].len == 4 && F[1].start == 4 && F[2].len == 2, "pairs kept: n %d, %d/%d/%d", n, F[0].len, F[1].len, n > 2 ? F[2].len : -1);
    /* a box narrower than one character still advances */
    slit__item one[] = { B(L"abc") };
    n = run(one, 1, 5);
    CHECK(n == 3 && L == 3, "one character a line when nothing fits: n %d lines %d", n, L);
}

static void capacity(void) {
    slit__item it[] = { B(L"a"), B(L"b"), B(L"c") };
    slit__flow_metrics m = { 100, 20, 4, 4, 0, 0 };
    CHECK(slit__flow(&P, it, 3, &m, 0, F, 2, &L) == 2 && L == 1, "too small a frag array: what fits");
    CHECK(slit__flow(&P, it, 0, &m, 0, F, 2, &L) == 0 && L == 0, "nothing: no lines");
}

static void scrolling(void) {
    CHECK(slit__scroll_clamp(-3, 10, 4) == 0 && slit__scroll_clamp(9, 10, 4) == 6 && slit__scroll_clamp(2, 10, 4) == 2, "clamp");
    CHECK(slit__scroll_clamp(5, 3, 4) == 0, "everything fits: top 0");
    slit__scrollbar sb;
    CHECK(slit__scrollbar_layout((slit__rect){ 0, 0, 200, 80 }, 16, 16, 8, 4, 4, 0, &sb) == 0, "no bar when it fits");
    CHECK(slit__scrollbar_layout((slit__rect){ 0, 0, 200, 200 }, 16, 16, 8, 20, 10, 0, &sb) == 1, "a bar");
    CHECK(sb.bar.l == 184 && sb.bar.r == 200 && sb.bar.t == 0 && sb.bar.b == 200, "bar at the right");
    CHECK(sb.down.b == 200 && sb.down.t == 184 && sb.up.b == 184 && sb.up.t == 168, "both arrows at the bottom, up above down");
    CHECK(sb.track.t == 0 && sb.track.b == 168, "track above the arrows");
    CHECK(sb.thumb.t == 0 && sb.thumb.b == 84, "thumb is the visible share: %d-%d", sb.thumb.t, sb.thumb.b);
    slit__scrollbar_layout((slit__rect){ 0, 0, 200, 200 }, 16, 16, 8, 20, 10, 10, &sb);
    CHECK(sb.thumb.b == 168 && sb.thumb.t == 84, "at the end the thumb meets the arrows: %d-%d", sb.thumb.t, sb.thumb.b);
    slit__scrollbar_layout((slit__rect){ 0, 0, 200, 200 }, 16, 16, 8, 100000, 10, 0, &sb);
    CHECK(sb.thumb.b - sb.thumb.t == 8, "a minimum thumb");
    slit__scrollbar_layout((slit__rect){ 0, 0, 200, 200 }, 16, 16, 8, 20, 10, 5, &sb);
    CHECK(slit__scrollbar_hit(&sb, 190, 190) == SLIT__HIT_DOWN && slit__scrollbar_hit(&sb, 190, 170) == SLIT__HIT_UP, "arrows");
    CHECK(slit__scrollbar_hit(&sb, 190, (sb.thumb.t + sb.thumb.b) / 2) == SLIT__HIT_THUMB, "thumb");
    CHECK(slit__scrollbar_hit(&sb, 190, sb.thumb.t - 1) == SLIT__HIT_PAGE_UP && slit__scrollbar_hit(&sb, 190, sb.thumb.b) == SLIT__HIT_PAGE_DOWN, "pages");
    CHECK(slit__scrollbar_hit(&sb, 100, 100) == SLIT__HIT_NONE, "outside");
}

static void hits(void) {
    slit__item it[] = { B(L"ab"), B(L"abcd"), B(L"ab") };
    int n = run(it, 3, 70);
    CHECK(slit__flow_hit(F, n, 10, 10) == 0 && slit__flow_hit(F, n, 30, 5) == 1 && slit__flow_hit(F, n, 5, 25) == 2, "hits");
    CHECK(slit__flow_hit(F, n, 25, 10) == -1 && slit__flow_hit(F, n, 50, 30) == -1, "gaps and empty space hit nothing");
}

static void grid_tabs(void) {
    /* cell = 12, tab = 48, gap = 8; rec_port measures 8 px/char + 8 px pad:
     * "Name" = 40 -> 48; next starts at align_up(48 + 8, 48) = 96.
     * "Volume" = 56 -> 60; next starts at align_up(60 + 8, 48) = 96. */
    slit__flow_metrics m = { 240, 24, 4, 8, 12, 48 };
    slit__item it[] = { B(L"Name"), B(L"abc"), BRK, B(L"Volume"), B(L"x"), BRK, B(L"Row"), FIL, B(L"end") };
    int n = slit__flow(&P, it, 9, &m, 0, F, 64, &L);
    CHECK(n == 7 && L == 3, "grid_tabs lines: %d frags %d", L, n);
    CHECK(F[0].r.r == 48 && F[1].r.l == 96, "Name rounds to 48, next snaps to 96: r=%d l=%d", F[0].r.r, F[1].r.l);
    CHECK(F[2].r.r == 60 && F[3].r.l == 96, "Volume rounds to 60, next snaps to 96: r=%d l=%d", F[2].r.r, F[3].r.l);
    CHECK(F[1].r.r - F[1].r.l == 36, "auto box width 32 rounds up to 36: %d", F[1].r.r - F[1].r.l);
    CHECK(F[6].r.r == 240 && F[5].r.r + 8 == F[6].r.l, "after fill stays flush right, no tab snap");
    /* fixed width preserved verbatim; wrapping respects tab stop */
    slit__item fx = B(L"a"); fx.width = 25;
    slit__item wrap_it[] = { fx, B(L"123456789012") };   /* fx=25 -> tab 48; 104 px fits in 240-48, fails in 120-48 */
    n = slit__flow(&P, wrap_it, 2, &(slit__flow_metrics){ 120, 24, 4, 8, 12, 48 }, 0, F, 64, &L);
    CHECK(n == 2 && L == 2 && F[0].r.r == 25 && F[1].r.l == 0 && F[1].line == 1, "fixed width kept, wrap resets to x=0");
    /* near-width auto box clamps at m.width instead of overflowing past width */
    slit__item full = B(L"1234567890123");   /* 13*8+8 = 112 in width 116 -> align_up(112,12)=120 -> clamped to 116 */
    n = slit__flow(&P, &full, 1, &(slit__flow_metrics){ 116, 24, 4, 8, 12, 48 }, 0, F, 64, &L);
    CHECK(n == 1 && L == 1 && F[0].r.r == 116, "near-width clamps to m.width: %d", F[0].r.r);
}

static void audit_l2_flow(void) {
    /* Oversized fixed box before fill must clamp left >= 0 and never shift following boxes backward */
    slit__item wide = B(L"w"); wide.width = 250;
    slit__item it[] = { wide, FIL, B(L"after") };
    int n = run(it, 3, 200);
    CHECK(n >= 2 && F[0].r.r == 250 && F[1].r.l >= 250 && F[1].r.r >= F[1].r.l,
          "oversized fixed box fill stays non-negative: %d..%d", F[1].r.l, F[1].r.r);

    /* Huge line counts & tiny scrollbar viewport stay within track bounds without UB */
    slit__scrollbar sb;
    CHECK(slit__scrollbar_layout((slit__rect){ 0, 0, 200, 200 }, 16, 16, 8, 100000000, 10, 50000000, &sb) == 1,
          "huge line count scrollbar");
    CHECK(sb.thumb.t >= sb.track.t && sb.thumb.b <= sb.track.b && sb.thumb.b - sb.thumb.t == 8,
          "huge line thumb inside track: %d..%d in %d..%d", sb.thumb.t, sb.thumb.b, sb.track.t, sb.track.b);
    CHECK(slit__scrollbar_layout((slit__rect){ 0, 0, 200, 20 }, 16, 16, 8, 50, 5, 10, &sb) == 1,
          "tiny viewport scrollbar");
    CHECK(sb.thumb.t == sb.track.t && sb.thumb.b == sb.track.t, "clamped track height yields empty thumb without negative span");
    CHECK(slit__scrollbar_layout((slit__rect){ 0, 0, 200, 22 }, 16, 16, 12, 3, 1, 0, &sb) == 1 &&
          sb.up.l == 184 && sb.up.t == 0 && sb.up.r == 200 && sb.up.b == 11 &&
          sb.down.l == 184 && sb.down.t == 11 && sb.down.r == 200 && sb.down.b == 22 &&
          sb.track.t == sb.track.b && sb.thumb.t == sb.thumb.b,
          "1-row vertical scrollbar splits up/down arrows cleanly: up %d..%d down %d..%d",
          sb.up.t, sb.up.b, sb.down.t, sb.down.b);
    CHECK(slit__scrollbar_hit(&sb, 190, 5) == SLIT__HIT_UP &&
          slit__scrollbar_hit(&sb, 190, 16) == SLIT__HIT_DOWN, "1-row vertical arrow hits");
}

static void no_wrap_and_hbar(void) {
    slit__flow_metrics m = { 80, 20, 4, 4, 12, 0 };
    slit__item it[] = { B(L"alpha"), B(L"beta"), FIL, B(L"gamma"), BRK, B(L"longwordoutsideview") };
    int n = slit__flow(&P, it, 6, &m, 1, F, 64, &L);
    CHECK(n == 5 && L == 2, "no_wrap preserves explicit lines: n %d lines %d", n, L);
    CHECK(F[0].line == 0 && F[1].line == 0 && F[3].line == 0 && F[3].r.r > 80, "line 0 stays unwrapped: right %d", F[3].r.r);
    CHECK(F[2].r.l == F[2].r.r, "fill collapses to zero on overflowing line: %d..%d", F[2].r.l, F[2].r.r);
    CHECK(F[4].line == 1 && F[4].r.l == 0 && F[4].r.r > 120, "line 1 single wide box unwrapped: %d", F[4].r.r);

    slit__hscrollbar hb;
    CHECK(slit__hscrollbar_layout((slit__rect){ 0, 0, 200, 100 }, 16, 16, 12, 200, 200, 0, &hb) == 0, "no hbar when it fits");
    CHECK(slit__hscrollbar_layout((slit__rect){ 0, 0, 200, 100 }, 16, 16, 12, 400, 200, 0, &hb) == 1, "hbar on overflow");
    CHECK(hb.bar.t == 84 && hb.bar.b == 100 && hb.bar.l == 0 && hb.bar.r == 200, "hbar at bottom");
    CHECK(hb.right.l == 184 && hb.right.r == 200 && hb.left.l == 168 && hb.left.r == 184, "left/right arrows at right end");
    CHECK(hb.track.l == 0 && hb.track.r == 168 && hb.thumb.l == 0 && hb.thumb.r == 84, "track and 50%% thumb");
    slit__hscrollbar_layout((slit__rect){ 0, 0, 200, 100 }, 16, 16, 12, 400, 200, 200, &hb);
    CHECK(hb.thumb.r == 168 && hb.thumb.l == 84, "at max scroll thumb meets left arrow");
    CHECK(slit__hscrollbar_hit(&hb, 175, 92) == SLIT__HIT_UP && slit__hscrollbar_hit(&hb, 190, 92) == SLIT__HIT_DOWN, "hbar arrow hits");
    CHECK(slit__hscrollbar_hit(&hb, 100, 92) == SLIT__HIT_THUMB && slit__hscrollbar_hit(&hb, 10, 92) == SLIT__HIT_PAGE_UP, "hbar thumb & page-left");
    CHECK(slit__hscrollbar_hit(&hb, 100, 10) == SLIT__HIT_NONE, "outside hbar");
    slit__hscrollbar_layout((slit__rect){ 0, 0, 200, 100 }, 16, 16, 12, 400, 200, 0, &hb);
    CHECK(slit__hscrollbar_hit(&hb, 140, 92) == SLIT__HIT_PAGE_DOWN, "hbar page-right");
    CHECK(slit__hscrollbar_layout((slit__rect){ 0, 0, 200, 100 }, 16, 16, 12, 100000000, 50, 50000000, &hb) == 1 &&
          hb.thumb.r - hb.thumb.l == 12 && hb.thumb.r <= hb.track.r, "huge content_w keeps min_thumb inside track");
    CHECK(slit__hscrollbar_layout((slit__rect){ 0, 0, 20, 100 }, 16, 16, 12, 100, 20, 0, &hb) == 1 &&
          hb.left.l == 0 && hb.left.r == 10 && hb.right.l == 10 && hb.right.r == 20 &&
          hb.track.l == hb.track.r && hb.thumb.l == hb.thumb.r,
          "narrow hbar splits left/right arrows cleanly");
    CHECK(slit__hscrollbar_hit(&hb, 5, 92) == SLIT__HIT_UP &&
          slit__hscrollbar_hit(&hb, 15, 92) == SLIT__HIT_DOWN, "narrow hbar arrow hits");
}

int main(void) {
    P = rec_port_make(&rp, 8, 16);
    wraps(); breaks(); fills(); fixed_width(); long_text(); capacity(); scrolling(); hits(); grid_tabs(); audit_l2_flow(); no_wrap_and_hbar(); far_right();
    return T_END("test_flow");
}
