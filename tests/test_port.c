/* uses: src/core/base.c tests/rec_port.c */
/* The recording L1 itself: what it records and how it measures, so layout tests can trust it. */
#include "t.h"
#include "rec_port.h"
#include <string.h>

int main(void) {
    rec_port r; slit__port p = rec_port_make(&r, 8, 20);
    int lh = 0;
    CHECK(p.measure(p.ctx, L"abc", 3, SLIT__FONT_NORMAL, &lh) == 24 && lh == 20, "measure");
    CHECK(p.measure(p.ctx, L"abc", 3, SLIT__FONT_BOLD, NULL) == 27, "bold is wider");
    CHECK(p.measure(p.ctx, L"a\U0001F600", 3, SLIT__FONT_NORMAL, NULL) == 16, "a pair is one character");
    CHECK(p.fit(p.ctx, L"abcdef", 6, SLIT__FONT_NORMAL, 20) == 2, "fit");
    CHECK(p.fit(p.ctx, L"a\U0001F600b", 4, SLIT__FONT_NORMAL, 16) == 3 && p.fit(p.ctx, L"a\U0001F600b", 4, SLIT__FONT_NORMAL, 15) == 1,
          "fit never splits a pair");
    p.fill(p.ctx, (slit__rect){ 0, 0, 10, 5 }, 0x1e1e20);
    p.text(p.ctx, (slit__rect){ 1, 2, 3, 4 }, L"한글", 2, SLIT__FONT_KEY, 0xffffff, SLIT__TEXT_HIDEPREFIX);
    p.clip(p.ctx, NULL); p.timer(p.ctx, 3, 500);
    CHECK(!strcmp(r.log, "fill 0 0 10 5 #1e1e20\ntext 1 2 3 4 f2 #ffffff 1 \"\xed\x95\x9c\xea\xb8\x80\"\nclip none\ntimer 3 500\n"), "log:\n%s", r.log);
    CHECK(r.timer_id == 3 && r.timer_ms == 500, "timer kept");
    return T_END("test_port");
}
