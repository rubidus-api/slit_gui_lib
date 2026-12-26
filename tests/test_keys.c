/* uses: src/core/base.c src/core/box.c src/core/flow.c src/core/panel.c src/core/panel_paint.c src/core/panel_input.c src/mod/keys.c tests/rec_port.c */
/* M2 keys module (RFC-0001 D1, D6a, D7): a KEYS box fed by the program, filtered by its accept
 * set; Backspace, Enter (commit) and Esc (cancel, text kept); Ctrl/Alt/Win and other keys pass. */
#include "t.h"
#include "../src/core/mod_api.h"
#include "rec_port.h"
#include <string.h>

int slit__keys_feed(slit__panel *p, unsigned vk, unsigned ch, unsigned mods, slit__event *e);

static int weq(const wchar_t *a, const wchar_t *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static const char *u8(const wchar_t *s) {
    static char b[256]; int n = 0; while (s[n]) n++;
    slit__utf8_from16(b, sizeof b, s, n); return b;
}

static rec_port rp; static slit__port P;
static slit__box bx[4]; static slit__item it[4]; static wchar_t lbl[256]; static slit__frag fr[16];
static slit__panel p;

static void setup(slit__box *boxes, int n) {
    P = rec_port_make(&rp, 8, 20);
    memcpy(bx, boxes, sizeof(slit__box) * (unsigned)n);
    memset(&p, 0, sizeof p);
    p.box = bx; p.n = n; p.items = it; p.labels = lbl; p.label_cap = 256; p.frags = fr; p.frag_cap = 16;
    slit__panel_metrics(&p, 16, 8, 96, 0);
    p.look = &slit__look_light;
    slit__panel_init(&p);
}
static int layout(void) { slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 320, 120 }); return p.nfrag > 0; }
static int ch(wchar_t c, slit__event *e) { return slit__keys_feed(&p, 0, c, 0, e); }
static int key(unsigned vk, unsigned mods, slit__event *e) { return slit__keys_feed(&p, vk, 0, mods, e); }

static void hex_entry(void) {
    wchar_t buf[5] = { 0 };
    slit__box b[2] = {
        { .kind = SLIT__BOX, .text = L"U+", .len = 2, .style = SLIT__S_KEY },
        { .id = 7, .kind = SLIT__BOX, .behaviour = SLIT__B_KEYS, .text = L"hex", .len = 3,
          .buf = buf, .cap = 5, .accept = L"0123456789ABCDEF", .flags = SLIT__BF_KEYS_UPPER },
    };
    setup(b, 2);
    CHECK(layout(), "layout");
    CHECK(weq(it[1].text, L"hex"), "empty KEYS shows its placeholder: %s", u8(it[1].text));
    CHECK(!slit__box_focusable(&bx[1]), "KEYS is not a Tab stop");

    rec_port_clear(&rp);
    slit__panel_paint(&p, &P);
    char muted[16], ring[16], edit_bg[16];
    snprintf(muted, sizeof muted, "#%06x", slit__look_light.c[SLIT__C_MUTED]);
    snprintf(ring, sizeof ring, "#%06x", slit__look_light.c[SLIT__C_RING]);
    snprintf(edit_bg, sizeof edit_bg, "#%06x", slit__look_light.c[SLIT__C_EDIT_BG]);
    CHECK(strstr(rp.log, muted) && strstr(rp.log, ring) && strstr(rp.log, edit_bg),
          "live KEYS box paints EDIT_BG + RING, placeholder muted");

    slit__event E;
    CHECK(ch(L'd', &E) == 1 && E.kind == SLIT__B_KEYS && E.id == 7 && E.value == 0 && weq(buf, L"D"),
          "d folds to D and reports a change: %s", u8(buf));
    ch(L'5', &E); ch(L'5', &E);
    CHECK(ch(L'c', &E) == 1 && weq(buf, L"D55C") && weq(E.text, L"D55C"), "D55C typed: %s", u8(buf));
    CHECK(ch(L'0', &E) == 1 && E.kind == 0 && weq(buf, L"D55C"), "full buffer: consumed, unchanged");
    CHECK(layout() && weq(it[1].text, L"D55C"), "the box shows the buffer: %s", u8(it[1].text));

    CHECK(key(0x08, 0, &E) == 1 && E.kind == SLIT__B_KEYS && E.value == 0 && weq(buf, L"D55"),
          "Backspace deletes one: %s", u8(buf));
    CHECK(ch(L'G', &E) == 1 && E.kind == 0 && weq(buf, L"D55"), "refused G: consumed, no event");
    CHECK(ch(L'c', &E) == 1 && weq(buf, L"D55C"), "C again");

    CHECK(key(0x0D, 0, &E) == 1 && E.kind == SLIT__B_KEYS && E.value == 1 && weq(E.text, L"D55C"),
          "Enter commits (value 1)");
    CHECK(key(0x1B, 0, &E) == 1 && E.kind == SLIT__B_KEYS && E.value == 2 && weq(buf, L"D55C"),
          "Esc cancels (value 2) and keeps the text");

    CHECK(key('C', SLIT__M_CTRL, &E) == 0 && E.kind == 0, "Ctrl+C passes");
    CHECK(key(0x0D, SLIT__M_ALT, &E) == 0, "Alt+Enter passes");
    CHECK(key(0x08, SLIT__M_WIN, &E) == 0, "Win+Backspace passes");
    CHECK(key(0x25, 0, &E) == 0 && E.kind == 0, "Left passes (not a KEYS key)");
    CHECK(ch(0x01, &E) == 0 && ch(0x7F, &E) == 0, "control characters pass");

    buf[0] = 0;
    CHECK(key(0x08, 0, &E) == 1 && E.kind == 0, "Backspace on empty: consumed, no event");
}

static void any_printable(void) {
    wchar_t buf[8] = { 0 };
    slit__box b[1] = { { .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_KEYS, .buf = buf, .cap = 8 } };
    setup(b, 1);
    CHECK(layout(), "layout");
    slit__event E;
    CHECK(ch(L'한', &E) == 1 && ch(L' ', &E) == 1 && ch(L'a', &E) == 1 && weq(buf, L"한 a"),
          "no accept set: any printable, no fold: %s", u8(buf));
}

static void surrogates(void) {
    wchar_t buf[4] = { 0 };                                 /* room for 3 units */
    slit__box b[1] = { { .id = 4, .kind = SLIT__BOX, .behaviour = SLIT__B_KEYS, .buf = buf, .cap = 4 } };
    setup(b, 1);
    CHECK(layout(), "layout");
    slit__event E;
    ch(0xD840, &E); ch(0xDC0B, &E);                          /* U+2000B, a CJK Ext-B hanja */
    CHECK(buf[0] == 0xD840 && buf[1] == 0xDC0B && buf[2] == 0, "a pair is stored");
    CHECK(ch(0xD840, &E) == 1 && E.kind == 0 && buf[2] == 0, "a high surrogate with no room for its pair: eaten");
    CHECK(ch(0xDC0B, &E) == 1 && E.kind == 0 && buf[2] == 0, "and its second half too, not half a character (RFC-0005 A23)");
    CHECK(key(0x08, 0, &E) == 1 && E.kind == SLIT__B_KEYS && buf[0] == 0, "Backspace removes the whole pair");
}

static void targets(void) {
    wchar_t a[4] = { 0 }, c[4] = { 0 };
    slit__box b[3] = {
        { .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_KEYS, .buf = a, .cap = 4, .flags = SLIT__BF_DISABLED },
        { .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_KEYS, .buf = c, .cap = 4 },
        { .id = 9, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"OK", .len = 2 },
    };
    setup(b, 3);
    CHECK(layout(), "layout");
    slit__event E;
    CHECK(ch(L'x', &E) == 1 && E.id == 2 && weq(c, L"x") && a[0] == 0, "a disabled KEYS box is skipped");

    slit__box none[1] = { { .id = 9, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"OK", .len = 2 } };
    setup(none, 1);
    CHECK(layout(), "layout");
    CHECK(ch(L'x', &E) == 0 && key(0x0D, 0, &E) == 0 && E.kind == 0, "no KEYS box: everything passes");
}

int main(void) {
    hex_entry();
    any_printable();
    surrogates();
    targets();
    return T_END("test_keys");
}
