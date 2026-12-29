/* uses: src/core/base.c src/core/box.c src/core/flow.c src/core/panel.c src/core/panel_paint.c src/core/panel_input.c src/mod/capture.c tests/rec_port.c */
/* M2 capture module (RFC-0001 D6): key naming, capture activation, chords, standalone R-Ctrl/R-Alt, cancel, and rebuilds. */
#include "t.h"
#include "../src/core/mod_api.h"
#include "rec_port.h"
#include <string.h>

enum { SLIT_GUI_MOD_SHIFT = 0x00010000u, SLIT_GUI_MOD_CTRL = 0x00020000u,
       SLIT_GUI_MOD_ALT   = 0x00040000u, SLIT_GUI_MOD_WIN  = 0x00080000u };
#define KEY_CODE(vk, mods) (((unsigned)(vk) & 0xFFFFu) | ((unsigned)(mods) & 0xFFFF0000u))

int slit_gui_key_name(unsigned vk_mods, wchar_t *out, int cap);
const slit__capture_ops *slit__capture_ops_get(void);

static int weq(const wchar_t *a, const wchar_t *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static const char *u8(const wchar_t *s) {
    static char b[256]; int n = 0; while (s[n]) n++;
    slit__utf8_from16(b, sizeof b, s, n); return b;
}

static void key_names(void) {
    wchar_t o[64];
    CHECK(slit_gui_key_name(0, o, 64) == 6 && weq(o, L"(None)"), "none: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE('U', SLIT_GUI_MOD_CTRL | SLIT_GUI_MOD_SHIFT), o, 64) == 12 &&
          weq(o, L"Ctrl+Shift+U"), "chord: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0x20, SLIT_GUI_MOD_SHIFT), o, 64) == 11 &&
          weq(o, L"Shift+Space"), "shift+space: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0x78, 0), o, 64) == 2 && weq(o, L"F9"), "F9: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0x15, 0), o, 7) == 6 && weq(o, L"Hangul"), "just fits: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0x15, 0), o, 6) == -1 && weq(o, L"Hangu"), "one short: cut, and told: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0x15, 0), o, 64) == 6 && weq(o, L"Hangul"), "Hangul: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0x19, 0), o, 64) == 5 && weq(o, L"Hanja"), "Hanja: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0xA3, SLIT_GUI_MOD_CTRL), o, 64) == 10 &&
          weq(o, L"Right Ctrl"), "no dup Ctrl+: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0xA5, SLIT_GUI_MOD_ALT), o, 64) == 9 &&
          weq(o, L"Right Alt"), "no dup Alt+: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE(0xFF, 0), o, 64) == 7 && weq(o, L"VK_0xFF"), "hex fallback: %s", u8(o));
    CHECK(slit_gui_key_name(KEY_CODE('A', SLIT_GUI_MOD_CTRL), o, 4) == -1 && o[3] == 0,
          "small cap returns -1 with safe null terminator");
}

static void capture_flow(void) {
    rec_port rp; slit__port P = rec_port_make(&rp, 8, 20);
    slit__box bx[4]; slit__item it[4]; wchar_t lbl[256]; slit__frag fr[16];
    memset(bx, 0, sizeof bx);
    bx[0] = (slit__box){ .id = 30, .kind = SLIT__BOX, .behaviour = SLIT__B_CAPTURE,
                         .value = (int)KEY_CODE(0x20, SLIT_GUI_MOD_SHIFT) };
    bx[1] = (slit__box){ .kind = SLIT__BREAK };
    bx[2] = (slit__box){ .id = 31, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Reset", .len = 5 };

    slit__panel p; memset(&p, 0, sizeof p);
    p.box = bx; p.n = 3; p.items = it; p.labels = lbl; p.label_cap = 256; p.frags = fr; p.frag_cap = 16;
    p.cap_ops = slit__capture_ops_get();
    slit__panel_metrics(&p, 16, 8, 96, 1);
    p.look = &slit__look_light;
    slit__panel_init(&p);
    CHECK((slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 320, 200 }), p.nfrag > 0), "capture layout ok");
    CHECK(weq(it[0].text, L"Shift+Space"), "initial formatted label: %s", u8(it[0].text));

    /* 1. Enter starts capture, rebuild shows "Press key..." and EDIT_BG + RING paint */
    slit__event E;
    CHECK(slit__panel_key(&p, &P, SLIT__K_ENTER, 0, &E) == 1 && E.kind == 0 && p.capturing == 0,
          "Enter enters capture mode");
    CHECK((slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 320, 200 }), p.nfrag > 0) && weq(it[0].text, L"Press key..."),
          "active capture shows prompt: %s", u8(it[0].text));
    rec_port_clear(&rp);
    slit__panel_paint(&p, &P);
    char edit_bg[16], ring_col[16];
    snprintf(edit_bg, sizeof edit_bg, "#%06x", slit__look_light.c[SLIT__C_EDIT_BG]);
    snprintf(ring_col, sizeof ring_col, "#%06x", slit__look_light.c[SLIT__C_RING]);
    CHECK(strstr(rp.log, edit_bg) != 0 && strstr(rp.log, ring_col) != 0 && strstr(rp.log, "\"Press key...\"") != 0,
          "capturing box paints EDIT_BG + RING + prompt");

    /* 2. Esc cancels cleanly without emitting an event or changing value */
    CHECK(slit__panel_key(&p, &P, SLIT__K_ESC, 0, &E) == 1 && E.kind == 0 && p.capturing < 0 &&
          bx[0].value == (int)KEY_CODE(0x20, SLIT_GUI_MOD_SHIFT), "Esc cancels capture");

    /* 3. Capture chord Ctrl+Shift+U */
    CHECK(slit__panel_key(&p, &P, SLIT__K_SPACE, 0, &E) == 1 && p.capturing == 0, "Space starts capture");
    CHECK(slit__panel_capture_key(&p, 0x11, SLIT__M_CTRL, 0, 0, &E) == 1 && E.kind == 0 && p.capturing == 0,
          "Ctrl down keeps capturing");
    CHECK(slit__panel_capture_key(&p, 0x10, SLIT__M_CTRL | SLIT__M_SHIFT, 0, 0, &E) == 1 && E.kind == 0 && p.capturing == 0,
          "Shift down keeps capturing");
    CHECK(slit__panel_capture_key(&p, 'U', SLIT__M_CTRL | SLIT__M_SHIFT, 0, 0, &E) == 1 &&
          E.kind == SLIT__B_CAPTURE && E.id == 30 &&
          (unsigned)E.value == KEY_CODE('U', SLIT_GUI_MOD_CTRL | SLIT_GUI_MOD_SHIFT) &&
          weq(E.text, L"Ctrl+Shift+U") && p.capturing < 0,
          "chord committed: %s", E.text ? u8(E.text) : "null");

    /* 4. Standalone Right Ctrl commits on keyup, while Right Ctrl + C commits Ctrl+C not R-Ctrl */
    CHECK(slit__panel_key(&p, &P, SLIT__K_ENTER, 0, &E) == 1 && p.capturing == 0, "re-enter capture");
    CHECK(slit__panel_capture_key(&p, 0x11, SLIT__M_CTRL, 0, 1, &E) == 1 && E.kind == 0 && p.capturing == 0,
          "extended R-Ctrl down armed");
    CHECK(slit__panel_capture_key(&p, 0x11, 0, 1, 1, &E) == 1 && E.kind == SLIT__B_CAPTURE &&
          (unsigned)E.value == 0xA3u && weq(E.text, L"Right Ctrl") && p.capturing < 0,
          "standalone R-Ctrl commits on keyup: %s", E.text ? u8(E.text) : "null");

    CHECK(slit__panel_key(&p, &P, SLIT__K_ENTER, 0, &E) == 1 && p.capturing == 0, "enter capture for R-Ctrl+C");
    slit__panel_capture_key(&p, 0x11, SLIT__M_CTRL, 0, 1, &E);
    CHECK(slit__panel_capture_key(&p, 'C', SLIT__M_CTRL, 0, 0, &E) == 1 &&
          E.kind == SLIT__B_CAPTURE && (unsigned)E.value == KEY_CODE('C', SLIT_GUI_MOD_CTRL) && p.capturing < 0,
          "R-Ctrl+C disarms standalone pending mod and commits Ctrl+C");

    /* 5. Click elsewhere or disappearing on rebuild cancels capture without activating other buttons */
    CHECK(slit__panel_key(&p, &P, SLIT__K_ENTER, 0, &E) == 1 && p.capturing == 0, "enter capture");
    CHECK(slit__panel_down(&p, &P, 10, 30, &E) == 1 && E.kind == 0 && p.capturing < 0 && p.pressed < 0,
          "pointer down elsewhere cancels capture cleanly");

    CHECK(slit__panel_key(&p, &P, SLIT__K_ENTER, 0, &E) == 1 && p.capturing == 0, "enter capture before rebuild");
    bx[0].behaviour = SLIT__B_NONE;
    CHECK((slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 320, 200 }), p.nfrag > 0) && p.capturing < 0,
          "rebuild removing capture box cancels capturing");
}

int main(void) { key_names(); capture_flow(); return T_END("test_capture"); }
