/* uses: src/core/base.c src/core/box.c */
/* RFC-0001 D1, D10 on RFC-0002: the text a box shows (glyph table), the state's look, and the
 * look table's contrast in light and dark. */
#include "t.h"
#include "../src/core/box.h"
#include "../src/core/flow.h"
#include <string.h>

static wchar_t o[64];
static int eq(const wchar_t *a, const wchar_t *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static const char *u8(const wchar_t *s) { static char b[256]; int n = 0; while (s[n]) n++; slit__utf8_from16(b, sizeof b, s, n); return b; }

static slit__box mk(int beh, const wchar_t *t) {
    slit__box b; memset(&b, 0, sizeof b);
    b.kind = SLIT__BOX; b.behaviour = (unsigned char)beh; b.text = t;
    while (t && t[b.len]) b.len++;
    return b;
}

static void labels(void) {
    slit__box b = mk(SLIT__B_TOGGLE, L"Mute");
    slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"\x25A1 Mute"), "off: %s", u8(o));
    b.value = 1; slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"\x25A0 Mute"), "on: %s", u8(o));
    slit__box_label(&b, 1, o, 64); CHECK(eq(o, L"\x2611 Mute"), "unicode on: %s", u8(o));
    b = mk(SLIT__B_PICK, L"A"); b.form = SLIT__PICK_RADIO; b.value = 1;
    slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"\x25CF A"), "radio: %s", u8(o));
    static const wchar_t *const ch[] = { L"2-set", L"3-set" };
    b = mk(SLIT__B_PICK, L"Layout"); b.form = SLIT__PICK_CHOICE; b.choices = ch; b.min = 0; b.max = 1; b.value = 1;
    int n = slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"< 3-set >") && n == 9, "choice: %s", u8(o));
    b.form = SLIT__PICK_TAB; slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"Layout"), "tab: %s", u8(o));
    b = mk(SLIT__B_RANGE, L"60%"); b.min = 0; b.max = 100; b.value = 60;
    n = slit__box_label(&b, 0, o, 64); CHECK(n == 3 && eq(o, L"60%") && slit__box_focusable(&b), "range caller text focusable: %s", u8(o));
    b = mk(SLIT__B_RANGE, 0); b.min = -50; b.max = 50; b.value = 0;
    n = slit__box_label(&b, 0, o, 64); CHECK(n == 0 && eq(o, L""), "range NULL text -> empty: %s", u8(o));
    wchar_t buf[16] = L"one\r\ntwo";
    b = mk(SLIT__B_EDIT, L"ignored"); b.buf = buf; b.cap = 16;
    n = slit__box_label(&b, 0, o, 64); CHECK(n == 3 && eq(o, L"one"), "edit shows the first line: %s", u8(o));
    buf[0] = 0;
    b = mk(SLIT__B_EDIT, L"Hint..."); b.buf = buf; b.cap = 16;
    n = slit__box_label(&b, 0, o, 64); CHECK(n == 7 && eq(o, L"Hint..."), "empty edit shows placeholder: %s", u8(o));
    b = mk(SLIT__B_METER, L"42%"); b.value = 42; b.max = 100;
    n = slit__box_label(&b, 0, o, 64); CHECK(n == 3 && eq(o, L"42%") && !slit__box_focusable(&b), "meter label non-focusable: %s", u8(o));
    b = mk(SLIT__B_TOGGLE, L"Mute");
    CHECK(slit__box_label(&b, 0, o, 6) == -1 && slit__box_label(&b, 0, o, 7) == 6, "cap: 6 units need 7");
    b = mk(SLIT__B_TOGGLE, 0);
    slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"\x25A1"), "empty toggle off: %s", u8(o));
    b.value = 1; slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"\x25A0"), "empty toggle on: %s", u8(o));
    slit__box_label(&b, 1, o, 64); CHECK(eq(o, L"\x2611"), "empty unicode toggle on: %s", u8(o));
    b = mk(SLIT__B_TOGGLE, L""); b.value = 0;
    slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"\x25A1"), "zero-len toggle off: %s", u8(o));
    b = mk(SLIT__B_PICK, 0); b.form = SLIT__PICK_RADIO;
    slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"\x25CB"), "empty radio off: %s", u8(o));
    b.value = 1; b.text = L"";
    slit__box_label(&b, 0, o, 64); CHECK(eq(o, L"\x25CF"), "empty radio on: %s", u8(o));
}

/* High contrast has one highlight colour for accent and select (win.c, slit__system_look). */
static void high_contrast(void) {
    slit__look h; for (int i = 0; i < SLIT__C_COUNT; i++) h.c[i] = 0xFFFFFF;
    h.c[SLIT__C_BG] = h.c[SLIT__C_BG2] = h.c[SLIT__C_BG3] = h.c[SLIT__C_EDIT_BG] = 0x202020;
    h.c[SLIT__C_ACCENT] = h.c[SLIT__C_SELECT] = h.c[SLIT__C_RING] = 0x8EE3F0; h.c[SLIT__C_ON_ACCENT] = 0x263B50;
    slit__box b = mk(SLIT__B_PICK, L"Tab"); b.form = SLIT__PICK_TAB; b.value = 1;
    CHECK(slit__box_paint(&b, 0, &h).fg == 0x263B50, "high contrast: the chosen tab is readable");
    b = mk(SLIT__B_PRESS, L"OK");
    CHECK(slit__box_paint(&b, 0, &h).fg == 0xFFFFFF, "high contrast: a button at rest");
    CHECK(slit__box_paint(&b, SLIT__ST_HOVER, &h).fg == 0x263B50 && slit__box_paint(&b, SLIT__ST_PRESSED, &h).fg == 0x263B50,
          "high contrast: a hovered and a pressed button are readable");
    b = mk(SLIT__B_RANGE, L"5"); b.max = 9;
    CHECK(slit__box_paint(&b, SLIT__ST_PRESSED, &h).fill == 0x202020, "high contrast: a dragged slider still shows its value");
}

static void paints(void) {
    const slit__look *L = &slit__look_light;
    slit__box b = mk(SLIT__B_PRESS, L"OK");
    slit__paint p = slit__box_paint(&b, 0, L);
    CHECK(p.has_fill && p.fill == L->c[SLIT__C_BG3] && p.fg == L->c[SLIT__C_FG], "press: bg3 fill");
    b.flags = SLIT__BF_DEFAULT; p = slit__box_paint(&b, 0, L);
    CHECK(p.fill == L->c[SLIT__C_ACCENT] && p.fg == L->c[SLIT__C_ON_ACCENT], "default: the accent pair");
    p = slit__box_paint(&b, SLIT__ST_PRESSED, L);
    CHECK(p.fill == L->c[SLIT__C_SELECT] && p.fg == L->c[SLIT__C_FG], "pressed: select");
    b.flags = SLIT__BF_DEFAULT | SLIT__BF_DISABLED; p = slit__box_paint(&b, 0, L);
    CHECK(p.fill == L->c[SLIT__C_BG3] && p.fg == L->c[SLIT__C_LINE] && !slit__box_focusable(&b), "disabled default: no accent");
    b = mk(SLIT__B_NONE, L"x"); b.flags = SLIT__BF_RGB; b.rgb = 0x202020;
    p = slit__box_paint(&b, 0, L); CHECK(p.has_fill && p.fill == 0x202020 && p.fg == 0xFFFFFF, "dark swatch: white text");
    b.rgb = 0xF0F0A0; p = slit__box_paint(&b, 0, L); CHECK(p.fg == 0x000000, "light swatch: black text");
    b = mk(SLIT__B_NONE, L"note"); b.style = SLIT__S_MUTED; p = slit__box_paint(&b, 0, L);
    CHECK(!p.has_fill && p.fg == L->c[SLIT__C_MUTED] && !slit__box_focusable(&b), "muted note: no fill, not focusable");
    b.style = SLIT__S_HEADING; CHECK(slit__box_paint(&b, 0, L).font == SLIT__FONT_BOLD, "heading: bold");
    b.style = SLIT__S_KEY | SLIT__S_BOLD; CHECK(slit__box_paint(&b, 0, L).font == SLIT__FONT_BOLD, "bold wins over key");
    b = mk(SLIT__B_PICK, L"Tab"); b.form = SLIT__PICK_TAB; b.value = 1; p = slit__box_paint(&b, 0, L);
    CHECK(p.fill == L->c[SLIT__C_SELECT] && p.font == SLIT__FONT_BOLD, "chosen tab: select, bold");
    b = mk(SLIT__B_EDIT, 0); CHECK(slit__box_paint(&b, 0, L).fill == L->c[SLIT__C_BG2], "edit: bg2 field");
    CHECK(slit__box_paint(&b, SLIT__ST_HOVER, L).fill == L->c[SLIT__C_BG3], "hover edit: bg3 field");
    wchar_t eempty[8] = L"", enonempty[8] = L"abc";
    b = mk(SLIT__B_EDIT, L"Type here"); b.buf = eempty; b.cap = 8;
    CHECK(slit__box_paint(&b, 0, L).fg == L->c[SLIT__C_MUTED], "empty edit uses MUTED placeholder fg");
    b.buf = enonempty;
    CHECK(slit__box_paint(&b, 0, L).fg == L->c[SLIT__C_FG], "non-empty edit uses normal FG");
    b = mk(SLIT__B_METER, L"50%");
    p = slit__box_paint(&b, 0, L); CHECK(p.has_fill && p.fill == L->c[SLIT__C_BG2] && p.fg == L->c[SLIT__C_FG], "meter: bg2 track");
    b = mk(SLIT__B_RANGE, L"50%");
    p = slit__box_paint(&b, 0, L); CHECK(p.has_fill && p.fill == L->c[SLIT__C_BG2] && p.fg == L->c[SLIT__C_FG], "range: bg2 track");
    CHECK(slit__box_paint(&b, SLIT__ST_HOVER, L).fill == L->c[SLIT__C_BG3], "hover range: bg3 track");
    CHECK(slit__box_paint(&b, SLIT__ST_PRESSED, L).fill == L->c[SLIT__C_SELECT], "pressed range: select track");
    b.flags = SLIT__BF_DISABLED;
    CHECK(slit__box_paint(&b, 0, L).fg == L->c[SLIT__C_LINE] && !slit__box_focusable(&b), "disabled range: line fg, non-focusable");
    b = mk(SLIT__B_NONE, L"ok"); b.style = SLIT__S_SUCCESS;
    CHECK(slit__box_paint(&b, 0, L).fg == L->c[SLIT__C_SUCCESS], "success style color");
    b.style = SLIT__S_WARN;
    CHECK(slit__box_paint(&b, 0, L).fg == L->c[SLIT__C_WARN], "warn style color");
    b = mk(SLIT__B_TOGGLE, L"Mute");
    p = slit__box_paint(&b, SLIT__ST_HOVER, L);
    CHECK(p.has_fill && p.fill == L->c[SLIT__C_BG2] && p.fg == L->c[SLIT__C_FG], "hover toggle: bg2 tint");
    b = mk(SLIT__B_PRESS, L"Run");
    CHECK(slit__box_paint(&b, SLIT__ST_HOVER, L).fill == L->c[SLIT__C_SELECT], "hover press: select");
    CHECK(slit__box_paint(&b, SLIT__ST_HOVER | SLIT__ST_PRESSED, L).fill == L->c[SLIT__C_SELECT], "pressed wins over hover");
    b.flags = SLIT__BF_DEFAULT;
    CHECK(slit__box_paint(&b, SLIT__ST_HOVER, L).fill == L->c[SLIT__C_ACCENT], "hover default keeps accent");
    b.flags = SLIT__BF_DISABLED;
    CHECK(slit__box_paint(&b, SLIT__ST_HOVER, L).fg == L->c[SLIT__C_LINE], "disabled ignores hover");
    b = mk(SLIT__B_NONE, L"s"); b.flags = SLIT__BF_RGB; b.rgb = 0x202020;
    CHECK(slit__box_paint(&b, SLIT__ST_HOVER, L).fill == 0x202020, "swatch ignores hover");
}

static void contrast(void) {
    static const char *const pn[SLIT__P_COUNT] = { "inanis", "plain", "document", "contrast", "tile", "catppuccin", "gruvbox" };
    for (int q = 0; q < 2 * SLIT__P_COUNT; q++) {
        int i = q % 2;
        const unsigned *c = slit__looks[q / 2][i].c;
        char nm[32]; snprintf(nm, sizeof nm, "%s %s", pn[q / 2], i ? "dark" : "light");
        /* N-C3: body and muted text 7:1 on bg, accent and state colours 4.5:1, accent button text 7:1 */
        CHECK(slit__contrast100(c[SLIT__C_FG], c[SLIT__C_BG]) >= 700 && slit__contrast100(c[SLIT__C_MUTED], c[SLIT__C_BG]) >= 700,
              "%s N-C3 fg %d muted %d", nm, slit__contrast100(c[SLIT__C_FG], c[SLIT__C_BG]), slit__contrast100(c[SLIT__C_MUTED], c[SLIT__C_BG]));
        CHECK(slit__contrast100(c[SLIT__C_ACCENT], c[SLIT__C_BG]) >= 450 && slit__contrast100(c[SLIT__C_ON_ACCENT], c[SLIT__C_ACCENT]) >= 700,
              "%s N-C3 accent %d, on accent %d", nm, slit__contrast100(c[SLIT__C_ACCENT], c[SLIT__C_BG]), slit__contrast100(c[SLIT__C_ON_ACCENT], c[SLIT__C_ACCENT]));
        CHECK(slit__contrast100(c[SLIT__C_LINE], c[SLIT__C_BG]) >= 300, "%s N-C3 line-strong %d", nm, slit__contrast100(c[SLIT__C_LINE], c[SLIT__C_BG]));
        if (q / 2 == SLIT__P_CONTRAST) {         /* N-C10 */
            const int strong[] = { SLIT__C_ACCENT, SLIT__C_RING, SLIT__C_DANGER, SLIT__C_SUCCESS, SLIT__C_WARN };
            for (int k = 0; k < 5; k++) CHECK(slit__contrast100(c[strong[k]], c[SLIT__C_BG]) >= 700, "%s N-C10 role %d", nm, strong[k]);
            CHECK(slit__contrast100(c[SLIT__C_LINE], c[SLIT__C_BG]) >= 450 && c[SLIT__C_BG] != 0xFFFFFF && c[SLIT__C_BG] != 0, "%s N-C10 line, page", nm);
        }
        const int text_on[] = { SLIT__C_BG, SLIT__C_BG2, SLIT__C_BG3, SLIT__C_EDIT_BG, SLIT__C_SELECT };
        for (int k = 0; k < 5; k++)
            CHECK(slit__contrast100(c[SLIT__C_FG], c[text_on[k]]) >= 450, "%s fg on role %d: %d", nm, text_on[k], slit__contrast100(c[SLIT__C_FG], c[text_on[k]]));
        CHECK(slit__contrast100(c[SLIT__C_MUTED], c[SLIT__C_BG]) >= 450 && slit__contrast100(c[SLIT__C_MUTED], c[SLIT__C_BG2]) >= 450, "%s muted text", nm);
        CHECK(slit__contrast100(c[SLIT__C_ON_ACCENT], c[SLIT__C_ACCENT]) >= 450, "%s accent pair", nm);
        CHECK(slit__contrast100(c[SLIT__C_ON_ACCENT], c[SLIT__C_RING]) >= 450, "%s key badge on ring: %d", nm, slit__contrast100(c[SLIT__C_ON_ACCENT], c[SLIT__C_RING]));
        CHECK(slit__contrast100(c[SLIT__C_ACCENT], c[SLIT__C_BG2]) >= 300, "%s hover thumb on track: %d", nm, slit__contrast100(c[SLIT__C_ACCENT], c[SLIT__C_BG2]));
        CHECK(slit__contrast100(c[SLIT__C_DANGER], c[SLIT__C_BG]) >= 450, "%s danger text", nm);
        CHECK(slit__contrast100(c[SLIT__C_SUCCESS], c[SLIT__C_BG]) >= 450 && slit__contrast100(c[SLIT__C_SUCCESS], c[SLIT__C_BG2]) >= 450,
              "%s success contrast: %d", nm, slit__contrast100(c[SLIT__C_SUCCESS], c[SLIT__C_BG2]));
        CHECK(slit__contrast100(c[SLIT__C_WARN], c[SLIT__C_BG]) >= 450 && slit__contrast100(c[SLIT__C_WARN], c[SLIT__C_BG2]) >= 450,
              "%s warn contrast: %d", nm, slit__contrast100(c[SLIT__C_WARN], c[SLIT__C_BG2]));
        CHECK(slit__contrast100(c[SLIT__C_RING], c[SLIT__C_BG]) >= 300, "%s ring cue: %d", nm, slit__contrast100(c[SLIT__C_RING], c[SLIT__C_BG]));
        CHECK(slit__contrast100(c[SLIT__C_RING], c[SLIT__C_EDIT_BG]) >= 300, "%s ring cue on active edit bar: %d", nm, slit__contrast100(c[SLIT__C_RING], c[SLIT__C_EDIT_BG]));
        CHECK(c[SLIT__C_EDIT_BG] == c[SLIT__C_BG] && c[SLIT__C_EDIT_BG] != c[SLIT__C_BG2],
              "%s active edit field uses bg and differs from bg2 (N-C3)", nm);
        CHECK(slit__contrast100(c[SLIT__C_LINE], c[SLIT__C_BG2]) >= 300, "%s thumb cue on the track: %d", nm, slit__contrast100(c[SLIT__C_LINE], c[SLIT__C_BG2]));
    }
}

static void audit_l2_box(void) {
    wchar_t out[64];
    int fl = -1, fr = -1;
    CHECK(slit__bar_fill_px(0, 0, 100, 160, 0, &fl, &fr) == 0 && fl == 0 && fr == 0, "slider 0%% empty");
    CHECK(slit__bar_fill_px(-50, -100, 0, 160, 0, &fl, &fr) == 1 && fl == 0 && fr == 80, "slider -100..0 mid: %d..%d", fl, fr);
    CHECK(slit__bar_fill_px(-10, -20, -5, 150, 0, &fl, &fr) == 1 && fl == 0 && fr == 100, "slider -20..-5: %d..%d", fl, fr);
    CHECK(slit__bar_fill_px(5, 5, 5, 160, 0, &fl, &fr) == 0 && fl == 0 && fr == 0, "slider lo==hi empty");
    CHECK(slit__bar_fill_px(0, (-0x7FFFFFFF - 1), 0x7FFFFFFF, 160, 0, &fl, &fr) == 1 && fl == 0 && fr == 80,
          "slider INT_MIN..INT_MAX mid: %d..%d", fl, fr);

    CHECK(slit__bar_value_at(-10, 100, 0, 100, 1) == 0, "val_at left clamp");
    CHECK(slit__bar_value_at(0, 100, 0, 100, 1) == 0, "val_at 0");
    CHECK(slit__bar_value_at(50, 100, 0, 100, 1) == 50, "val_at mid");
    CHECK(slit__bar_value_at(100, 100, 0, 100, 1) == 100, "val_at max");
    CHECK(slit__bar_value_at(140, 100, 0, 100, 1) == 100, "val_at right clamp");
    CHECK(slit__bar_value_at(50, 100, 10, 10, 1) == 10, "val_at lo==hi");
    CHECK(slit__bar_value_at(50, 100, -100, 0, 10) == -50, "val_at negative range");
    CHECK(slit__bar_value_at(18, 100, 0, 100, 10) == 20, "val_at step 10 round up");
    CHECK(slit__bar_value_at(12, 100, 0, 100, 10) == 10, "val_at step 10 round down");
    CHECK(slit__bar_value_at(50, 100, (-0x7FFFFFFF - 1), 0x7FFFFFFF, 1) == 0, "val_at INT_MIN..INT_MAX mid");
    CHECK(slit__bar_value_at(100, 100, (-0x7FFFFFFF - 1), 0x7FFFFFFF, 1) == 0x7FFFFFFF, "val_at INT_MIN..INT_MAX max");
    CHECK(slit__bar_value_at(29, 100, 0, 100, 30) == 30, "val_at step 30 snap");

    static const wchar_t *const ch[] = { L"lo", L"hi" };
    slit__box c = mk(SLIT__B_PICK, 0);
    c.form = SLIT__PICK_CHOICE; c.choices = ch; c.min = 0x7FFFFFFE; c.max = 0x7FFFFFFF; c.value = 0x7FFFFFFF;
    CHECK(slit__box_label(&c, 0, out, 64) > 0 && eq(out, L"< hi >"), "choice at INT_MAX: %s", u8(out));

    CHECK(slit__bar_fill_px(0, 0, 100, 160, 1, &fl, &fr) == 0 && fl == 0 && fr == 0, "meter 0%% empty");
    CHECK(slit__bar_fill_px(50, 0, 100, 160, 1, &fl, &fr) == 1 && fl == 0 && fr == 80, "meter 50%%: %d..%d", fl, fr);
    CHECK(slit__bar_fill_px(100, 0, 100, 160, 1, &fl, &fr) == 1 && fl == 0 && fr == 160, "meter 100%%: %d..%d", fl, fr);
    CHECK(slit__bar_fill_px(0, (-0x7FFFFFFF - 1), 0x7FFFFFFF, 160, 1, &fl, &fr) == 1 && fl == 0 && fr == 80,
          "meter INT_MIN..INT_MAX midpoint: %d..%d", fl, fr);
    CHECK(slit__bar_fill_px(25, 0, 0, 160, 1, &fl, &fr) == 1 && fl > 0 && (fr - fl) == 40 && fr <= 160,
          "meter indeterminate segment: %d..%d", fl, fr);

    /* Masked EDIT box shows bullets (U+2022) in both ASCII and Unicode modes while keeping buf plain;
     * when empty it shows its placeholder unmasked in MUTED style. */
    wchar_t secret[16] = L"s3cr3t", empty[16] = L"";
    slit__box m = mk(SLIT__B_EDIT, 0);
    m.flags = SLIT__BF_EDIT_MASKED; m.buf = secret; m.cap = 16; m.text = L"Password"; m.len = 8;
    CHECK(slit__box_label(&m, 0, out, 64) == 6 && eq(out, L"\x2022\x2022\x2022\x2022\x2022\x2022") && eq(secret, L"s3cr3t"),
          "masked EDIT ASCII mode: %s", u8(out));
    CHECK(slit__box_label(&m, 1, out, 64) == 6 && eq(out, L"\x2022\x2022\x2022\x2022\x2022\x2022") && eq(secret, L"s3cr3t"),
          "masked EDIT Unicode mode: %s", u8(out));
    m.buf = empty;
    CHECK(slit__box_label(&m, 0, out, 64) == 8 && eq(out, L"Password"), "empty masked EDIT shows placeholder: %s", u8(out));
    CHECK(slit__box_paint(&m, 0, &slit__look_light).fg == slit__look_light.c[SLIT__C_MUTED],
          "empty masked EDIT placeholder uses MUTED");
}

int main(void) { labels(); paints(); high_contrast(); contrast(); audit_l2_box(); return T_END("test_box"); }
