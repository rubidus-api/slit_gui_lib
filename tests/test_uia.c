/* uses: src/core/base.c src/core/box.c src/core/flow.c src/core/panel.c src/core/panel_paint.c src/core/panel_input.c src/mod/uia.c tests/rec_port.c */
/* uia module (RFC-0001 D12): what each box is called, what it holds and its place, as a screen reader gets them. Does not
 * link src/mod/capture.c: no module needs another. */
#include "t.h"
#include "../src/core/mod_api.h"
#include "rec_port.h"
#include <string.h>
#include <stdlib.h>

int slit__uia_told(const slit__box *b);
int slit__uia_name(const slit__panel *p, int i, wchar_t *o, int cap);
int slit__uia_value(const slit__panel *p, int i, wchar_t *o, int cap);
int slit__uia_place(const slit__panel *p, int i, int *count);
int slit__uia_rect(const slit__panel *p, int i, slit__rect *out);
int slit__uia_at(const slit__panel *p, int x, int y);

static const char *u8(const wchar_t *s) {
    static char b[512]; int n = 0; while (s[n]) n++;
    slit__utf8_from16(b, sizeof b, s, n); return b;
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


static wchar_t out[256];
static int is(int n, const wchar_t *want) {
    int k = 0; while (want[k]) k++;
    if (n >= 0 && n < 256) out[n] = 0;
    return n == k && memcmp(out, want, (unsigned)k * sizeof *want) == 0;
}
#define NAME(i, want) CHECK(is(slit__uia_name(&p, i, out, 255), want), "name of box %d: %s", i, u8(out))
#define VALUE(i, want) CHECK(is(slit__uia_value(&p, i, out, 255), want), "value of box %d: %s", i, u8(out))
#define TEXT(s) .text = s, .len = (int)(sizeof s / sizeof(wchar_t)) - 1
#define B(b) .kind = SLIT__BOX, .behaviour = SLIT__B_##b

/* A name from the program, else the label before, else the box's own text; else none (the panel marks it). */
static void names(void) {
    wchar_t buf[16] = L"abc";
    slit__box b[12] = {
        { .id = 1, B(PRESS), .name = L"Mute", .name_len = 4 },
        { .id = 2, B(RANGE), TEXT(L"60%"), .value = 60, .max = 100, .name = L"Volume", .name_len = 6 },
        { B(NONE), TEXT(L"Gain") },
        { .id = 3, B(RANGE), TEXT(L"7 dB"), .value = 7, .max = 9 },
        { .id = 4, B(PICK), .form = SLIT__PICK_CHOICE },
        { .id = 5, B(EDIT), .buf = buf, .cap = 16, .name = L"City", .name_len = 4 },
        { .id = 7, B(PRESS), TEXT(L"X"), .name = L"Close", .name_len = 5 },
        { B(NONE), TEXT(L"Row 1") }, { .kind = SLIT__FILL }, { .id = 8, B(TOGGLE) },
        { .kind = SLIT__BREAK }, { .id = 9, B(TOGGLE) },
    };
    setup(b, 12);
    NAME(0, L"Mute"); NAME(1, L"Volume"); NAME(2, L"Gain"); NAME(3, L"Gain"); NAME(4, L""); NAME(5, L"City"); NAME(6, L"Close");
    NAME(9, L"Row 1");                                       /* over a fill, */
    NAME(11, L"");                                           /* not over the end of the line */
    CHECK(slit__uia_told(&bx[2]) && slit__uia_told(&bx[4]) && !slit__uia_told(&bx[8]) && !slit__uia_told(&bx[10]), "told");
    bx[2].len = 0; CHECK(!slit__uia_told(&bx[2]), "an empty text is not told");
    bx[2].name = L"A cat"; bx[2].name_len = 5; CHECK(slit__uia_told(&bx[2]), "a picture with a name is"); NAME(2, L"A cat");
}

/* "&" marks an access key only in the text of what can have one; everywhere else it is seen, so it is told. */
static void ampersands(void) {
    wchar_t buf[8] = L"P&L";
    const wchar_t *const ch[] = { L"B&B", L"&x" };
    slit__box b[11] = {
        { .id = 1, B(PRESS), TEXT(L"&Save") }, { .id = 2, B(PRESS), TEXT(L"A&&B") }, { .id = 3, B(TOGGLE), TEXT(L"&Wrap") },
        { .id = 4, B(PICK), .form = SLIT__PICK_TAB, TEXT(L"&Keys") }, { .id = 5, B(PRESS), TEXT(L"&Off"), .flags = SLIT__BF_DISABLED },
        { .id = 6, B(PRESS), TEXT(L"&X"), .name = L"Q&A", .name_len = 3 },
        { B(NONE), TEXT(L"R&D") }, { .id = 7, B(EDIT), .buf = buf, .cap = 8 },
        { .id = 8, B(PICK), .form = SLIT__PICK_CHOICE, .choices = ch, .max = 1, .name = L"Stay", .name_len = 4 },
        { .id = 9, B(PRESS), TEXT(L"End&") }, { .id = 10, B(RANGE), TEXT(L"1&2"), .max = 1, .name = L"r", .name_len = 1 },
    };
    setup(b, 11);
    NAME(0, L"Save"); NAME(1, L"A&B"); NAME(2, L"Wrap"); NAME(3, L"Keys"); NAME(4, L"Off"); NAME(5, L"Q&A");
    p.plain = 1; NAME(1, L"A&&B"); p.plain = 0;              /* the list of a choice: its texts are the program's words */
    NAME(6, L"R&D"); NAME(7, L"R&D"); VALUE(7, L"P&L"); VALUE(8, L"B&B"); NAME(9, L"End"); VALUE(10, L"1&2");
}

static void values(void) {
    const wchar_t *const ch[] = { L"2-set", L"3-set 390", L"3-set Final" };
    wchar_t lines[32] = L"hello\r\nworld\n!", hex[8] = L"D55C", none[4] = { 0 };
    slit__box b[7] = {
        { .id = 1, B(PICK), .form = SLIT__PICK_CHOICE, .choices = ch, .min = -5, .max = -3, .value = -4 },
        { .id = 2, B(RANGE), .min = -10, .max = 10, .value = -3 }, { .id = 3, B(RANGE), TEXT(L"60%"), .max = 100, .value = 60 },
        { .id = 4, B(EDIT), TEXT(L"Hint"), .buf = lines, .cap = 32 }, { .id = 5, B(EDIT), TEXT(L"Hint"), .buf = none, .cap = 4 },
        { .id = 6, B(KEYS), .buf = hex, .cap = 8 }, { .id = 7, B(CAPTURE), TEXT(L"Hotkey"), .value = 0x78 },
    };
    setup(b, 7);
    VALUE(0, L"3-set 390"); VALUE(1, L"-3"); VALUE(2, L"60%"); VALUE(3, L"hello world !"); VALUE(5, L"D55C"); VALUE(6, L"Hotkey");
    NAME(4, L"Hint"); VALUE(4, L"");                         /* a hint is the name, never what is in the box */
    bx[0].value = 7; VALUE(0, L""); bx[0].choices = 0; VALUE(0, L"");
    p.cap_ops = &stub_cap_ops; p.capturing = -1; VALUE(6, L"Ctrl+F9");
    p.capturing = 6; VALUE(6, L"Press key...");
}

static void places(void) {
    slit__box b[6] = {
        { .id = 1, B(PICK), .form = SLIT__PICK_RADIO, .group = 1 }, { .id = 2, B(PICK), .form = SLIT__PICK_TAB, .group = 1 },
        { .id = 3, B(PICK), .form = SLIT__PICK_RADIO, .group = 1 }, { .id = 4, B(PICK), .form = SLIT__PICK_RADIO, .group = 2 },
        { .id = 5, B(PICK), .form = SLIT__PICK_CHOICE, .group = 1 }, { .id = 6, B(PRESS), TEXT(L"OK") },
    };
    static const int want[6][2] = { { 1, 2 }, { 1, 1 }, { 2, 2 }, { 1, 1 }, { 0, 0 }, { 0, 0 } };
    setup(b, 6);
    for (int i = 0; i < 6; i++) { int n = -1, k = slit__uia_place(&p, i, &n); CHECK(k == want[i][0] && n == want[i][1], "place of box %d: %d of %d", i, k, n); }
}

static void a_masked_box_tells_nothing(void) {
    wchar_t secret[32] = L"S3cr3t!Pass99";
    slit__box b[1] = { { .id = 1, B(EDIT), TEXT(L"Password"), .buf = secret, .cap = 32, .flags = SLIT__BF_EDIT_MASKED } };
    setup(b, 1);
    NAME(0, L"Password"); VALUE(0, L"");
    p.editing = 0; VALUE(0, L"");
    bx[0].buf = 0; bx[0].cap = 0; VALUE(0, L"");
}

/* No more than cap, and a buffer no further than its own cap (RFC-0008 B05): ASan watches both. */
static void ends(void) {
    wchar_t *buf = malloc(4 * sizeof *buf), *o = malloc(8 * sizeof *o);
    for (int i = 0; i < 4; i++) buf[i] = L'z';
    slit__box b[2] = { { .id = 1, B(PRESS), TEXT(L"Very long button label here") }, { .id = 2, B(EDIT), .buf = buf, .cap = 4 } };
    setup(b, 2);
    CHECK(slit__uia_name(&p, 0, o, 8) == 8 && o[7] == L'n' && slit__uia_name(&p, 0, o, 0) == 0, "a name cut at cap");
    VALUE(1, L"zzzz");
    free(buf); free(o);
}

/* A text over three lines, the last one below the window; a button after it on its second line. */
static void rects(void) {
    static slit__box b[2]; static slit__panel p; slit__rect r;
    static slit__frag f[4] = { { 0, 0, 4, 0, { 60, 0, 100, 20 } }, { 0, 4, 2, 1, { 0, 20, 30, 40 } }, { 1, 0, 1, 1, { 40, 20, 70, 40 } }, { 0, 6, 2, 2, { 0, 40, 50, 60 } } };
    b[0] = (slit__box){ TEXT(L"a long text") }; b[1] = (slit__box){ .id = 1, B(PRESS), TEXT(L"b") };
    p = (slit__panel){ .box = b, .n = 2, .frags = f, .nfrag = 4, .visible = 2, .content = { 0, 0, 100, 40 }, .m = { .line_h = 20 } };
    CHECK(slit__uia_rect(&p, 0, &r) && r.l == 0 && r.t == 0 && r.r == 100 && r.b == 40, "all lines in sight: %d %d %d %d", r.l, r.t, r.r, r.b);
    CHECK(slit__uia_rect(&p, 1, &r) && r.l == 40 && r.t == 20 && r.r == 70 && r.b == 40, "the button");
    CHECK(slit__uia_at(&p, 80, 10) == 0 && slit__uia_at(&p, 10, 30) == 0, "each line is the text");
    CHECK(slit__uia_at(&p, 50, 30) == 1, "the button beside its line is the button: %d", slit__uia_at(&p, 50, 30));
    CHECK(slit__uia_at(&p, 20, 10) == -1 && slit__uia_at(&p, 10, 50) == -1, "beside the text, below the window: nothing");
    p.visible = 0; CHECK(!slit__uia_rect(&p, 0, &r), "not in sight");
}

int main(void) {
    names();
    ampersands();
    values();
    places();
    a_masked_box_tells_nothing();
    ends();
    rects(); return T_END("test_uia");
}
