/* uses: src/core/base.c src/core/box.c src/core/flow.c src/core/panel.c src/core/panel_paint.c src/core/panel_input.c src/core/win_core.c src/mod/capture.c src/mod/keys.c src/mod/uia.c tests/rec_port.c */
/* RFC-0004: a program that describes random boxes and gets random input, over the platform-free layers in the
 * order win.c calls them. ASan and UBSan are the judges: each buffer has exactly its size and is freed after the
 * describe that drops its box, as the public header allows. usage: test_random [seed [rounds]] */
#include "t.h"
#include "rec_port.h"
#include "../src/core/win_core.h"
#include "../src/core/mod_api.h"
#include <stdlib.h>
#include <string.h>

const slit__capture_ops *slit__capture_ops_get(void);
int slit__keys_feed(slit__panel *p, unsigned vk, unsigned ch, unsigned mods, slit__event *e);
int slit__uia_name(const slit__panel *p, int i, wchar_t *o, int cap);
int slit__uia_value(const slit__panel *p, int i, wchar_t *o, int cap);
int slit__uia_place(const slit__panel *p, int i, int *count);

static unsigned seed = 1;
static unsigned rnd(unsigned n) { seed = seed * 1103515245u + 12345u; return (seed >> 8 & 0x7FFFFFu) % n; }
static int extreme(void) { static const int v[] = { 0, 1, -1, 5, 100, 0x7FFFFFFF, -0x7FFFFFFF - 1, 0x40000000 }; return v[rnd(8)]; }

enum { MAXB = 24, TEXTS = 40 };
static wchar_t *bufs[2][MAXB]; static int gen;           /* the program's buffers: this describe's and the last one's */
static rec_port rp; static slit__port P; static slit__panel p; static slit__win_arena_plan pl;
static wchar_t *text; static int text_used, full;

static wchar_t *random_text(int units) {
    static const wchar_t some[] = L"ab c&&d&e \r\nW\xD55C\xD83D\xDE00\xD83D";
    wchar_t *s = malloc(((size_t)units + 1) * sizeof *s);
    for (int i = 0; i < units; i++) s[i] = some[rnd(sizeof some / sizeof *some - 1)];
    s[units] = 0;
    return s;
}
static void (*closes)(void *);
static void close_and_paint(void *ctx) { closes(ctx); slit__panel_paint(&p, &P); }   /* as a program's focus handler may */
static void put(slit__box b) {                           /* as win.c's put */
    if (full || p.n >= pl.max_boxes || b.len > pl.text_cap - text_used) { full = 1; return; }
    if (b.text && b.len > 0) {
        for (int i = 0; i < b.len; i++) text[text_used + i] = b.text[i];
        b.text = text + text_used; text_used += b.len;
    }
    p.box[p.n++] = b;
}
static void describe(void) {
    static const wchar_t *const choices[] = { L"one", L"two, a longer one", L"", L"4" };
    slit__box was = { 0 }; int open = p.editing >= 0 && p.editing < p.n;
    if (open) was = p.box[p.editing];
    gen ^= 1; p.n = 0; text_used = 0; full = 0;
    int n = (int)rnd(MAXB), nb = 0;
    for (int i = 0; i < n; i++) {
        unsigned r = rnd(12);
        if (r == 0) { put((slit__box){ .kind = SLIT__BREAK }); continue; }
        if (r == 1) { put((slit__box){ .kind = SLIT__FILL }); continue; }
        wchar_t *t = random_text(rnd(30) ? (int)rnd(12) : 300);
        slit__box b = { .id = 1 + (int)rnd(6), .index = (int)rnd(2), .text = t, .kind = SLIT__BOX, .behaviour = (unsigned char)rnd(9),
                        .form = (unsigned char)rnd(3), .style = (unsigned char)(rnd(7) | (rnd(4) ? 0 : SLIT__S_BOLD)),
                        .value = extreme(), .min = extreme(), .max = extreme(), .step = extreme(), .group = (int)rnd(2) };
        while (t[b.len]) b.len++;
        if (!rnd(3)) b.flags = rnd(0x4000);
        if (!rnd(4)) b.width = rnd(6) ? (int)rnd(400) : extreme();
        if (b.behaviour == SLIT__B_PICK && b.form == SLIT__PICK_CHOICE) { b.choices = choices; b.min = 0; b.max = (int)rnd(4); b.value = (int)rnd(5); }
        if (b.behaviour == SLIT__B_EDIT || b.behaviour == SLIT__B_KEYS) {
            b.cap = 1 + (int)(rnd(8) ? rnd(20) : rnd(400));
            b.buf = bufs[gen][nb++] = random_text(b.cap - 1);
        }
        if (slit__box_validate(b.behaviour, b.form, b.style, b.flags, b.min, b.max, b.choices != 0, b.buf != 0, b.cap, b.width) == 0) put(b);
        free(t);
    }
    slit__event e;
    slit__edit_commit_if_gone(&p, &was, open, &P, &e);
    for (int i = 0; i < MAXB; i++) { free(bufs[gen ^ 1][i]); bufs[gen ^ 1][i] = 0; }
}
static void lay(void) {
    static const int sizes[] = { 0, 1, 7, 60, 200, 640, 2000 };
    slit__panel_layout(&p, &P, (slit__rect){ 0, 0, sizes[rnd(7)], sizes[rnd(7)] });
}
static void check(void) {                                /* no index points outside the boxes */
    CHECK(p.focus < p.n && p.editing < p.n && p.capturing < p.n && p.keys_live < p.n && p.hover < p.n && p.pressed < p.n,
          "an index past the %d boxes: focus %d editing %d capturing %d keys %d hover %d pressed %d", p.n, p.focus, p.editing, p.capturing, p.keys_live, p.hover, p.pressed);
    CHECK((p.editing >= 0) == rp.edit_open, "the native box is open while a box is edited: %d %d", p.editing, rp.edit_open);
    CHECK(p.editing < 0 || p.box[p.editing].behaviour == SLIT__B_EDIT, "only an EDIT box is edited");
}
static void act(void) {
    static const unsigned keys[] = { 0x08, 0x09, 0x0D, 0x1B, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x71, 'A', '1', 0x11, 0xA5 };
    slit__event e = { 0 }; wchar_t name[40];
    int x = (int)rnd(700) - 20, y = (int)rnd(700) - 20; unsigned m = rnd(3) ? 0 : rnd(16), vk = keys[rnd(18)];
    switch (rnd(14)) {
    case 0: case 1: case 2: slit__panel_key(&p, &P, vk, m, &e); break;
    case 3: slit__panel_down(&p, &P, x, y, &e); break;
    case 4: slit__panel_down(&p, &P, (int)rnd(60), (int)rnd(60), &e); break;
    case 5: case 6: slit__panel_move(&p, &P, x, y, &e); break;
    case 7: slit__panel_up(&p, &P, x, y, &e); break;
    case 8: slit__panel_wheel(&p, extreme()); slit__panel_hwheel(&p, extreme()); break;
    case 9: slit__panel_alt(&p, (int)rnd(2)); slit__panel_hover_leave(&p); break;
    case 10: rp.edit[rnd(255)] = (wchar_t)(rnd(2) ? 0 : L'z'); slit__panel_edit_live(&p, rp.edit, -1, &e); break;
    case 11: slit__keys_feed(&p, rnd(2) ? vk : 0, rnd(2) ? L'q' : 0xD83D, 0, &e); break;
    case 12: slit__panel_capture_key(&p, vk, m, (int)rnd(2), (int)rnd(2), &e); break;
    default: if (p.n) slit__panel_edit_open(&p, &P, (int)rnd((unsigned)p.n)); break;
    }
    if (p.n > 0) {
        int at = (int)rnd((unsigned)p.n), all;
        slit__uia_name(&p, at, name, (int)rnd(41)); slit__uia_value(&p, at, name, (int)rnd(41)); slit__uia_place(&p, at, &all);
    }
    if (!rnd(6)) slit__panel_cancel_press(&p);
}
static void program(int boxes, int units) {
    CHECK(slit__win_arena_calc(sizeof(int), boxes, units, &pl) == 0, "plan");
    void *mem = calloc(1, pl.total_bytes); slit__arena a; slit__width *widths;
    slit__arena_init(&a, mem, pl.total_bytes);
    memset(&p, 0, sizeof p); P = rec_port_make(&rp, 8, 16); closes = P.edit_close; P.edit_close = close_and_paint;
    CHECK(slit__win_arena_bind(&a, sizeof(int), &pl, &p, &text, &widths) != 0, "bind");
    slit__panel_init(&p);
    p.look = &slit__look_light; p.cap_ops = rnd(4) ? slit__capture_ops_get() : 0;
    p.edit_lines = (int)rnd(3); p.multi_lines = (int)rnd(8); p.unicode = (int)rnd(2); p.no_wrap = !rnd(3);
    p.tight = (int)rnd(2); p.framed = (int)rnd(2); p.docked_edit = (int)rnd(2);
    slit__panel_metrics(&p, 16, 8, 96 + 48 * (int)rnd(3), (int)rnd(2));
    for (int k = 0; k < 40 && !t_fails; k++) {
        if (rnd(3)) describe();
        lay(); check();
        for (int i = 0; i < 12 && !t_fails; i++) { rec_port_clear(&rp); act(); check(); if (!rnd(3)) slit__panel_paint(&p, &P); }
        rec_port_clear(&rp); slit__panel_paint(&p, &P);
    }
    for (int i = 0; i < MAXB; i++) { free(bufs[0][i]); free(bufs[1][i]); bufs[0][i] = bufs[1][i] = 0; }
    free(mem);
}
int main(int argc, char **argv) {
    unsigned first = argc > 1 ? (unsigned)atoi(argv[1]) : 1; int rounds = argc > 2 ? atoi(argv[2]) : 400;
    for (int r = 0; r < rounds && !t_fails; r++) {
        seed = first + (unsigned)r;
        program(1 + (int)rnd(MAXB), 1 + (int)rnd(600));
        if (t_fails) printf("seed %u\n", first + (unsigned)r);
    }
    return T_END("test_random");
}
