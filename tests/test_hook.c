/* uses: src/core/base.c src/core/box.c src/core/flow.c src/core/panel.c src/core/panel_paint.c src/core/panel_input.c src/mod/hook.c tests/rec_port.c */
/* M2 hook module (RFC-0001 D7): platform-free low-level navigation hook decision state machine
 * (injected pass, Ctrl/Alt/Win pass, disjoint key groups, exact key-down/key-up pairing, reset)
 * and digit-key PRESS box activation. */
#include "t.h"
#include "../src/core/mod_api.h"
#include "rec_port.h"
#include <string.h>

typedef struct { unsigned consumed[8]; } slit__hook_state;
enum { SLIT__HK_PASS = 0, SLIT__HK_DOWN = 1, SLIT__HK_UP = 2 };
enum {
    HK_ARROWS    = 1,
    HK_PAGE      = 2,
    HK_ENTER_ESC = 4,
    HK_TAB       = 8,
    HK_DIGITS    = 16,
};
void slit__hook_reset(slit__hook_state *st);
int  slit__hook_decide(slit__hook_state *st, unsigned vk, int is_up, int injected, unsigned mods, unsigned mask);
int  slit__hook_digit(slit__panel *p, unsigned vk, slit__event *e);

static void guards_and_injected(void) {
    slit__hook_state st;
    slit__hook_reset(&st);
    unsigned all = HK_ARROWS | HK_PAGE | HK_ENTER_ESC | HK_TAB | HK_DIGITS;
    CHECK(slit__hook_decide(NULL, 0x26, 0, 0, 0, all) == SLIT__HK_PASS, "null state passes");
    CHECK(slit__hook_decide(&st, 256, 0, 0, 0, all) == SLIT__HK_PASS, "vk >= 256 passes");
    CHECK(slit__hook_decide(&st, 0x26, 0, 0, 0, 0) == SLIT__HK_PASS, "mask 0 passes");
    CHECK(slit__hook_decide(&st, 0x26, 0, 1, 0, all) == SLIT__HK_PASS, "injected down passes");
    CHECK(slit__hook_decide(&st, 0x26, 1, 1, 0, all) == SLIT__HK_PASS, "injected up passes");
    CHECK(slit__hook_decide(&st, 0x26, 1, 0, 0, all) == SLIT__HK_PASS, "injected down did not set consumed bit");
}

static void modifiers_and_groups(void) {
    slit__hook_state st;
    slit__hook_reset(&st);
    unsigned all = HK_ARROWS | HK_PAGE | HK_ENTER_ESC | HK_TAB | HK_DIGITS;

    CHECK(slit__hook_decide(&st, 0x26, 0, 0, SLIT__M_CTRL, all) == SLIT__HK_PASS, "Ctrl+Up passes");
    CHECK(slit__hook_decide(&st, 0x26, 0, 0, SLIT__M_ALT, all) == SLIT__HK_PASS, "Alt+Up passes");
    CHECK(slit__hook_decide(&st, 0x26, 0, 0, SLIT__M_WIN, all) == SLIT__HK_PASS, "Win+Up passes");
    CHECK(slit__hook_decide(&st, 0x09, 0, 0, SLIT__M_SHIFT, HK_TAB) == SLIT__HK_DOWN, "Shift+Tab consumed");
    CHECK(slit__hook_decide(&st, 0x09, 1, 0, SLIT__M_SHIFT, HK_TAB) == SLIT__HK_UP, "Shift+Tab up consumed");

    slit__hook_reset(&st);
    for (unsigned vk = 0x25; vk <= 0x28; vk++)
        CHECK(slit__hook_decide(&st, vk, 0, 0, 0, HK_ARROWS) == SLIT__HK_DOWN, "ARROWS consumes 0x%x", vk);
    CHECK(slit__hook_decide(&st, 0x21, 0, 0, 0, HK_ARROWS) == SLIT__HK_PASS, "ARROWS skips PgUp");
    CHECK(slit__hook_decide(&st, 0x0D, 0, 0, 0, HK_ARROWS) == SLIT__HK_PASS, "ARROWS skips Enter");
    CHECK(slit__hook_decide(&st, 'A', 0, 0, 0, HK_ARROWS) == SLIT__HK_PASS, "ARROWS skips 'A'");

    slit__hook_reset(&st);
    for (unsigned vk = 0x21; vk <= 0x24; vk++)
        CHECK(slit__hook_decide(&st, vk, 0, 0, 0, HK_PAGE) == SLIT__HK_DOWN, "PAGE consumes 0x%x", vk);
    CHECK(slit__hook_decide(&st, 0x26, 0, 0, 0, HK_PAGE) == SLIT__HK_PASS, "PAGE skips Up");

    slit__hook_reset(&st);
    CHECK(slit__hook_decide(&st, 0x0D, 0, 0, 0, HK_ENTER_ESC) == SLIT__HK_DOWN, "ENTER_ESC consumes Enter");
    CHECK(slit__hook_decide(&st, 0x1B, 0, 0, 0, HK_ENTER_ESC) == SLIT__HK_DOWN, "ENTER_ESC consumes Esc");
    CHECK(slit__hook_decide(&st, 0x20, 0, 0, 0, HK_ENTER_ESC) == SLIT__HK_PASS, "ENTER_ESC skips Space");

    slit__hook_reset(&st);
    CHECK(slit__hook_decide(&st, 0x09, 0, 0, 0, HK_TAB) == SLIT__HK_DOWN, "TAB consumes Tab");
    CHECK(slit__hook_decide(&st, 0x0D, 0, 0, 0, HK_TAB) == SLIT__HK_PASS, "TAB skips Enter");

    slit__hook_reset(&st);
    for (unsigned vk = '0'; vk <= '9'; vk++)
        CHECK(slit__hook_decide(&st, vk, 0, 0, 0, HK_DIGITS) == SLIT__HK_DOWN, "DIGITS consumes '%c'", (int)vk);
    for (unsigned vk = 0x60; vk <= 0x69; vk++)
        CHECK(slit__hook_decide(&st, vk, 0, 0, 0, HK_DIGITS) == SLIT__HK_DOWN, "DIGITS consumes numpad 0x%x", vk);
    CHECK(slit__hook_decide(&st, 'A', 0, 0, 0, HK_DIGITS) == SLIT__HK_PASS, "DIGITS skips 'A'");
    CHECK(slit__hook_decide(&st, 0x20, 0, 0, 0, HK_DIGITS) == SLIT__HK_PASS, "DIGITS skips Space");
}

static void pairing_and_reset(void) {
    slit__hook_state st;
    slit__hook_reset(&st);

    CHECK(slit__hook_decide(&st, 0x28, 1, 0, 0, HK_ARROWS) == SLIT__HK_PASS, "unconsumed up passes");
    CHECK(slit__hook_decide(&st, 0x28, 0, 0, 0, HK_ARROWS) == SLIT__HK_DOWN, "down consumed");
    CHECK(slit__hook_decide(&st, 0x28, 0, 0, 0, HK_ARROWS) == SLIT__HK_DOWN, "repeat down consumed");
    CHECK(slit__hook_decide(&st, 0x28, 1, 0, SLIT__M_CTRL, 0) == SLIT__HK_UP,
          "matching up consumed even if mod held and mask cleared");
    CHECK(slit__hook_decide(&st, 0x28, 1, 0, 0, HK_ARROWS) == SLIT__HK_PASS, "second stale up passes");

    CHECK(slit__hook_decide(&st, 0x26, 0, 0, 0, HK_ARROWS) == SLIT__HK_DOWN, "hold Up");
    slit__hook_reset(&st);
    CHECK(slit__hook_decide(&st, 0x26, 1, 0, 0, HK_ARROWS) == SLIT__HK_PASS, "reset clears held bit");
}

static void digit_routing(void) {
    rec_port rp;
    slit__port P = rec_port_make(&rp, 8, 20);
    slit__item it[4]; wchar_t lbl[128]; slit__frag fr[16];
    slit__panel p;
    slit__event e;

    slit__box b1[3] = {
        { .id = 10, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"&1 One", .len = 6 },
        { .id = 11, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"&2 Two", .len = 6 },
        { .id = 12, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"&3 Three", .len = 8, .flags = SLIT__BF_DISABLED },
    };
    memset(&p, 0, sizeof p);
    p.box = b1; p.n = 3; p.items = it; p.labels = lbl; p.label_cap = 128; p.frags = fr; p.frag_cap = 16;
    slit__panel_metrics(&p, 16, 8, 96, 0);
    p.look = &slit__look_light;
    slit__panel_init(&p);
    CHECK((slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 320, 120 }), p.nfrag > 0), "layout mnemonics");

    CHECK(slit__hook_digit(&p, '1', &e) == 1 && e.kind == SLIT__B_PRESS && e.id == 10 && p.focus == 0,
          "digit '1' triggers &1");
    CHECK(slit__hook_digit(&p, 0x62, &e) == 1 && e.kind == SLIT__B_PRESS && e.id == 11 && p.focus == 1,
          "numpad 2 triggers &2");
    CHECK(slit__hook_digit(&p, '3', &e) == 0, "disabled &3 ignored");
    CHECK(slit__hook_digit(&p, 'A', &e) == 0, "non-digit ignored");

    slit__box b2[3] = {
        { .id = 100, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"1 韓", .len = 3 },
        { .id = 101, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"2 漢", .len = 3 },
        { .id = 102, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"3 寒", .len = 3 },
    };
    memset(&p, 0, sizeof p);
    p.box = b2; p.n = 3; p.items = it; p.labels = lbl; p.label_cap = 128; p.frags = fr; p.frag_cap = 16;
    slit__panel_metrics(&p, 16, 8, 96, 0);
    p.look = &slit__look_light;
    slit__panel_init(&p);
    CHECK((slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 320, 120 }), p.nfrag > 0), "layout plain");

    CHECK(slit__hook_digit(&p, '2', &e) == 1 && e.kind == SLIT__B_PRESS && e.id == 101 && p.focus == 1,
          "positional digit '2' hits 2nd PRESS box");
    CHECK(slit__hook_digit(&p, '9', &e) == 0, "out-of-range digit '9' ignored");
}

int main(void) {
    guards_and_injected();
    modifiers_and_groups();
    pairing_and_reset();
    digit_routing();
    return T_END("test_hook");
}
