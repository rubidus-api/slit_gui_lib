/* uses: src/core/base.c src/core/box.c src/core/flow.c src/core/panel.c src/core/panel_paint.c src/core/panel_input.c src/mod/uia.c tests/rec_port.c */
/* M2 uia module (RFC-0001 D12): platform-free name builder and password flag for the single
 * IRawElementProviderSimple. Does not link src/mod/capture.c, proving zero cross-module coupling. */
#include "t.h"
#include "../src/core/mod_api.h"
#include "rec_port.h"
#include <string.h>
#include <stdlib.h>

int slit__uia_name(const slit__panel *p, wchar_t *out, int cap);
int slit__uia_is_password(const slit__panel *p);

static const char *u8(const wchar_t *s) {
    static char b[512]; int n = 0; while (s[n]) n++;
    slit__utf8_from16(b, sizeof b, s, n); return b;
}
static int has(const wchar_t *s, const wchar_t *sub) {
    if (!s || !sub) return 0;
    for (int i = 0; s[i]; i++) {
        int k = 0;
        while (sub[k] && s[i + k] == sub[k]) k++;
        if (!sub[k]) return 1;
    }
    return 0;
}

static rec_port rp; static slit__port P;
static slit__box bx[12]; static slit__item it[12]; static wchar_t lbl[512]; static slit__frag fr[32];
static slit__panel p;

static void setup(slit__box *boxes, int n) {
    P = rec_port_make(&rp, 8, 20);
    memcpy(bx, boxes, sizeof(slit__box) * (unsigned)n);
    memset(&p, 0, sizeof p);
    p.box = bx; p.n = n; p.items = it; p.labels = lbl; p.label_cap = 512; p.frags = fr; p.frag_cap = 32;
    slit__panel_metrics(&p, 16, 8, 96, 0);
    p.look = &slit__look_light;
    slit__panel_init(&p);
    CHECK((slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 480, 240 }), p.nfrag > 0), "layout");
}

static int stub_cap_label(const slit__box *b, int active, wchar_t *out, int cap) {
    (void)b;
    const wchar_t *s = active ? L"Press key..." : L"Ctrl+F9";
    int n = 0;
    while (s[n] && n < cap - 1) { out[n] = s[n]; n++; }
    out[n] = 0;
    return n;
}
static const slit__capture_ops stub_cap_ops = { .label = stub_cap_label };

static void guards_and_empty(void) {
    wchar_t out[64] = L"xxx";
    slit__box b[1] = { { .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Heading", .len = 7, .style = SLIT__S_HEADING } };
    setup(b, 1);
    CHECK(slit__uia_name(&p, NULL, 16) == -1, "null out -> -1");
    CHECK(slit__uia_name(&p, out, 0) == -1, "cap 0 -> -1");
    CHECK(slit__uia_name(NULL, out, 64) == 0 && out[0] == 0, "null panel -> empty");
    CHECK(slit__uia_is_password(NULL) == 0, "null panel is_password 0");
    CHECK(slit__uia_name(&p, out, 64) == 0 && out[0] == 0, "no focus -> empty: %s", u8(out));
    CHECK(slit__uia_is_password(&p) == 0, "no focus is_password 0");
}

static void roles_and_states(void) {
    wchar_t out[256];
    const wchar_t *const choices[] = { L"2-set", L"3-set 390", L"3-set Final" };
    wchar_t edit_buf[64] = L"hello\r\nworld";
    wchar_t keys_buf[16] = L"D55C";
    wchar_t empty_buf[8] = { 0 };
    slit__box b[11] = {
        { .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"&Save", .len = 5 },
        { .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"A&&B", .len = 4 },
        { .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE, .text = L"Dark mode", .len = 9, .value = 0 },
        { .id = 4, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_RADIO, .group = 1, .text = L"One", .len = 3, .value = 1 },
        { .id = 5, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_RADIO, .group = 1, .text = L"Two", .len = 3, .value = 0 },
        { .id = 6, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_TAB, .group = 2, .text = L"Input", .len = 5, .value = 1 },
        { .id = 7, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_TAB, .group = 2, .text = L"Keys", .len = 4, .value = 0 },
        { .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Layout", .len = 6 },
        { .id = 8, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_CHOICE, .choices = choices, .min = 0, .max = 2, .value = 1 },
        { .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Gain", .len = 4 },
        { .id = 9, .kind = SLIT__BOX, .behaviour = SLIT__B_RANGE, .min = -10, .max = 10, .step = 1, .value = -3 },
    };
    setup(b, 11);

    p.focus = 0;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Save") && !has(out, L"&Save") &&
          has(out, L"button") && has(out, L"1 of 9"), "press &Save: %s", u8(out));
    p.focus = 1;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"A&B") && has(out, L"button") && has(out, L"2 of 9"),
          "press A&&B: %s", u8(out));
    p.focus = 2;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Dark mode") && has(out, L"check box, not checked"),
          "toggle off: %s", u8(out));
    bx[2].value = 1;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"check box, checked") && !has(out, L"not checked"),
          "toggle on: %s", u8(out));
    p.focus = 3;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"One") && has(out, L"radio button, selected") && has(out, L"1 of 2"),
          "radio selected: %s", u8(out));
    p.focus = 4;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Two") && has(out, L"radio button, not selected") && has(out, L"2 of 2"),
          "radio unselected: %s", u8(out));
    p.focus = 5;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Input") && has(out, L"tab, selected") && has(out, L"1 of 2"),
          "tab selected: %s", u8(out));
    p.focus = 6;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Keys") && has(out, L"tab") && !has(out, L"selected") && has(out, L"2 of 2"),
          "tab unselected: %s", u8(out));
    p.focus = 8;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Layout") && has(out, L"3-set 390") && has(out, L"combo box") && has(out, L"2 of 3"),
          "choice: %s", u8(out));
    p.focus = 10;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Gain") && has(out, L"-3") && has(out, L"slider"),
          "range negative: %s", u8(out));

    /* Negative min choice bounds check */
    bx[8].min = -5; bx[8].max = -3; bx[8].value = -4;
    p.focus = 8;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"3-set 390") && has(out, L"2 of 3"),
          "choice negative min: %s", u8(out));

    /* Edit unmasked, capture, keys, disabled */
    slit__box b2[6] = {
        { .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Note", .len = 4 },
        { .id = 10, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .text = L"Hint", .len = 4, .buf = edit_buf, .cap = 64 },
        { .id = 11, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .text = L"Empty hint", .len = 10, .buf = empty_buf, .cap = 8 },
        { .id = 12, .kind = SLIT__BOX, .behaviour = SLIT__B_CAPTURE, .text = L"Hotkey", .len = 6, .value = 0x78 },
        { .id = 13, .kind = SLIT__BOX, .behaviour = SLIT__B_KEYS, .text = L"hex", .len = 3, .buf = keys_buf, .cap = 16 },
        { .id = 14, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Apply", .len = 5, .flags = SLIT__BF_DISABLED },
    };
    setup(b2, 6);
    p.focus = 1;
    CHECK(slit__uia_is_password(&p) == 0, "unmasked edit is_password 0");
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Note") && has(out, L"hello world") && has(out, L"edit"),
          "edit text flattened: %s", u8(out));
    p.focus = 2;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Empty hint") && has(out, L"edit"),
          "edit placeholder: %s", u8(out));
    p.focus = 3;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Hotkey") && has(out, L"hotkey"),
          "capture without cap_ops: %s", u8(out));
    p.cap_ops = &stub_cap_ops;
    p.capturing = -1;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Ctrl+F9") && has(out, L"hotkey"),
          "capture with cap_ops: %s", u8(out));
    p.capturing = 3;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Press key...") && has(out, L"key capture"),
          "capture active: %s", u8(out));
    p.capturing = -1;
    p.focus = 4;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"D55C") && has(out, L"key input"),
          "keys box: %s", u8(out));
    p.focus = 5;
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Apply") && has(out, L"disabled"),
          "disabled box: %s", u8(out));
}

/* A name from the program, else the label before, else the box's own text; else it says so. */
static void names(void) {
    wchar_t out[256], buf[16] = L"abc", none[4] = { 0 };
    const wchar_t *const ch[] = { L"Red", L"Blue" };
    slit__box b[9] = {
        { .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .name = L"Mute", .name_len = 4 },
        { .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_RANGE, .text = L"60%", .len = 3, .value = 60, .max = 100, .name = L"Volume", .name_len = 6 },
        { .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Gain", .len = 4 },
        { .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_RANGE, .text = L"7 dB", .len = 4, .value = 7, .max = 9 },
        { .id = 4, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_CHOICE, .choices = ch, .max = 1, .value = 1 },
        { .id = 5, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = buf, .cap = 16, .name = L"City", .name_len = 4 },
        { .id = 6, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = none, .cap = 4 },
        { .id = 7, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"X", .len = 1, .name = L"Close", .name_len = 5 },
        { .id = 8, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS },
    };
    setup(b, 9);
    static const struct { int f; const wchar_t *want; } t[] = {
        { 0, L"Mute, button, 1 of 8" }, { 1, L"Volume, 60%, slider, 2 of 8" }, { 3, L"Gain, 7 dB, slider, 3 of 8" },
        { 4, L"unnamed, Blue, combo box, 2 of 2" }, { 5, L"City, abc, edit, 5 of 8" }, { 6, L"unnamed, edit, 6 of 8" },
        { 7, L"Close, button, 7 of 8" }, { 8, L"unnamed, button, 8 of 8" } };
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++) {
        p.focus = t[i].f; int n = 0; slit__uia_name(&p, out, 256);
        while (t[i].want[n]) n++;
        CHECK(memcmp(out, t[i].want, ((unsigned)n + 1) * sizeof *out) == 0, "name of box %d: %s", t[i].f, u8(out));
    }
}

/* "Row 1 ........ [ ]": the label counts over a fill, but not over the end of the line. */
static void label_over_fill(void) {
    wchar_t out[64];
    slit__box b[3] = { { .kind = SLIT__BOX, .text = L"Row 1", .len = 5 }, { .kind = SLIT__FILL }, { .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE } };
    setup(b, 3); p.focus = 2; slit__uia_name(&p, out, 64);
    CHECK(has(out, L"Row 1, check box"), "label over a fill: %s", u8(out));
    b[1].kind = SLIT__BREAK; setup(b, 3); p.focus = 2; slit__uia_name(&p, out, 64);
    CHECK(has(out, L"unnamed, check box"), "not over a break: %s", u8(out));
}

static void masked_edit_privacy(void) {
    wchar_t out[256];
    wchar_t sec1[32] = L"S3cr3t!Pass99";
    wchar_t sec2[16] = L"987654";
    slit__box b[4] = {
        { .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .text = L"Password", .len = 8,
          .buf = sec1, .cap = 32, .flags = SLIT__BF_EDIT_MASKED },
        { .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"PIN", .len = 3 },
        { .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .text = L"", .len = 0,
          .buf = sec2, .cap = 16, .flags = SLIT__BF_EDIT_MASKED },
        { .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .text = L"", .len = 0,
          .buf = NULL, .cap = 0, .flags = SLIT__BF_EDIT_MASKED },
    };
    setup(b, 4);

    p.focus = 0;
    CHECK(slit__uia_is_password(&p) == 1, "masked edit is_password 1");
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"Password") && has(out, L"password edit") &&
          !has(out, L"S3cr3t") && !has(out, L"Pass99") && !has(out, L"\x2022"),
          "masked edit no secret/bullet leak: %s", u8(out));

    p.focus = 2;
    CHECK(slit__uia_is_password(&p) == 1, "masked PIN is_password 1");
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"PIN") && has(out, L"password edit") &&
          !has(out, L"987654") && !has(out, L"\x2022"),
          "masked PIN no leak: %s", u8(out));

    p.focus = 3;
    CHECK(slit__uia_is_password(&p) == 1, "masked NULL buf is_password 1");
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"password edit"),
          "masked NULL buf safe: %s", u8(out));
}

static void truncation(void) {
    wchar_t out[16];
    slit__box b[1] = {
        { .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Very long button label here", .len = 27 },
    };
    setup(b, 1);
    p.focus = 0;
    CHECK(slit__uia_name(&p, out, 1) == 0 && out[0] == 0, "cap 1");
    CHECK(slit__uia_name(&p, out, 8) == 7 && out[7] == 0, "cap 8");
    CHECK(slit__uia_name(&p, out, 16) == 15 && out[15] == 0, "cap 16");
}

/* The core reads a buffer no further than its cap; so does the name (RFC-0008 B05). */
static void a_buffer_without_its_end(void) {
    wchar_t out[256], *buf = malloc(4 * sizeof *buf);
    for (int i = 0; i < 4; i++) buf[i] = L'z';
    slit__box b[1] = { { .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = buf, .cap = 4 } };
    setup(b, 1);
    CHECK(slit__uia_name(&p, out, 256) > 0 && has(out, L"zzzz, edit"), "cap units: %s", u8(out));
    free(buf);
}

int main(void) {
    guards_and_empty();
    roles_and_states();
    names();
    label_over_fill();
    masked_edit_privacy();
    truncation();
    a_buffer_without_its_end();
    return T_END("test_uia");
}
