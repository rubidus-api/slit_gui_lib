/* uses: src/core/base.c src/core/box.c src/core/flow.c src/core/panel.c src/core/panel_paint.c src/core/panel_input.c tests/rec_port.c */
/* RFC-0002 on RFC-0001 D3, D6, D7: a settings-like panel of boxes, laid out, painted, and driven
 * by keys, clicks and the wheel; the edit area opened, committed and cancelled. The recording L1
 * measures 8 px a character; lines are 20 px, padding and gaps 4 px, the bar 16 px. */
#include "t.h"
#include "rec_port.h"
#include "../src/core/panel.h"
#include <string.h>
#include <stdlib.h>

static rec_port rp; static slit__port P;
static slit__box bx[24]; static int nb;
static slit__item items[24]; static wchar_t labels[512]; static slit__frag frags[64];
static slit__panel p;
static wchar_t name[32];
static const wchar_t *const layouts[] = { L"2-set", L"3-set" };

static int add(int kind, int beh, int id, const wchar_t *t) {
    slit__box *b = &bx[nb]; memset(b, 0, sizeof *b);
    b->kind = (unsigned char)kind; b->behaviour = (unsigned char)beh; b->id = id; b->text = t;
    while (t && t[b->len]) b->len++;
    return nb++;
}
static void brk(void) { add(SLIT__BREAK, 0, 0, 0); }
/* Input / [ ] Mute / (*) A ( ) B / < 2-set > / [#####-----] 50 / Name abc / fill OK Cancel */
static void describe(void) {
    nb = 0;
    bx[add(SLIT__BOX, SLIT__B_NONE, 0, L"Input")].style = SLIT__S_HEADING; brk();
    add(SLIT__BOX, SLIT__B_TOGGLE, 1, L"Mute"); brk();
    int a = add(SLIT__BOX, SLIT__B_PICK, 2, L"A"), b = add(SLIT__BOX, SLIT__B_PICK, 3, L"B"); brk();
    bx[a].value = 1; bx[a].group = bx[b].group = 1;
    int c = add(SLIT__BOX, SLIT__B_PICK, 4, L"Layout"); brk();
    bx[c].form = SLIT__PICK_CHOICE; bx[c].choices = layouts; bx[c].max = 1;
    int r = add(SLIT__BOX, SLIT__B_RANGE, 5, L"Volume"); brk();
    bx[r].max = 100; bx[r].step = 10; bx[r].value = 50;
    add(SLIT__BOX, SLIT__B_NONE, 0, L"Name");
    int e = add(SLIT__BOX, SLIT__B_EDIT, 6, 0); brk();
    bx[e].buf = name; bx[e].cap = 32;
    add(SLIT__FILL, 0, 0, 0);
    bx[add(SLIT__BOX, SLIT__B_PRESS, 7, L"OK")].flags = SLIT__BF_DEFAULT;
    bx[add(SLIT__BOX, SLIT__B_PRESS, 8, L"Cancel")].flags = SLIT__BF_CANCEL;
}
static void setup(void) {
    P = rec_port_make(&rp, 8, 20);
    memcpy(name, L"abc", 4 * sizeof *name);
    describe();
    memset(&p, 0, sizeof p);
    p.box = bx; p.n = nb; p.items = items; p.labels = labels; p.label_cap = 512;
    p.frags = frags; p.frag_cap = 64;
    p.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 };
    p.bar_w = 16; p.arrow_h = 16; p.min_thumb = 8; p.ring = 2;
    p.edit_lines = 1; p.multi_lines = 4; p.docked_edit = 1; p.look = &slit__look_light;
    p.status = L"ready"; p.status_len = 5;
    slit__panel_init(&p);
}
static int frag_of(int item) { for (int k = 0; k < p.nfrag; k++) if (frags[k].item == item) return k; return -1; }
static slit__event E;
static int key(unsigned vk, unsigned mods) { return slit__panel_key(&p, &P, vk, mods, &E); }
/* As the window does it: down and up at one place; a thumb stays held. e: the event of either. */
static int press_release(slit__panel *q, const slit__port *port, int x, int y, slit__event *e) {
    slit__event up;
    int c = slit__panel_down(q, port, x, y, e);
    if (q->drag == 1 || q->drag == 2) return c;
    c |= slit__panel_up(q, port, x, y, &up);
    if (up.kind) *e = up;
    return c;
}
/* A click in the middle of box b's first frag, in view coordinates. */
static int click_box(int b, int dx) {
    slit__frag *f = &frags[frag_of(b)];
    int x = p.content.l + (dx >= 0 ? f->r.l + dx : (f->r.l + f->r.r) / 2);
    int y = p.content.t + f->r.t - p.top * p.m.line_h + 10;
    return press_release(&p, &P, x, y, &E);
}
static int ev(int kind, int id, int value) { return E.kind == kind && E.id == id && E.value == value; }
#define SHOWE "event kind %d id %d value %d", E.kind, E.id, E.value

static void layout(void) {
    setup();
    slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    CHECK(p.lines == 7 && p.visible == 6 && p.has_bar, "7 lines in 6 visible, a bar: lines %d visible %d bar %d", p.lines, p.visible, p.has_bar);
    CHECK(p.content.b == 120 && p.edit_area.t == 120 && p.edit_area.b == 140, "edit line at the bottom: %d %d", p.content.b, p.edit_area.t);
    CHECK(p.m.width == 184, "flowed beside the bar: %d", p.m.width);
    CHECK(p.focus == 2, "focus starts on the first focusable box: %d", p.focus);
    int k = frag_of(9);
    CHECK(k >= 0 && frags[k].len == 6 && frags[k].r.r - frags[k].r.l == 56,
          "range box shows caller text \"Volume\" (len 6, 56 px): len %d w %d", frags[k].len, frags[k].r.r - frags[k].r.l);
    k = frag_of(16);
    CHECK(frags[k].r.r == 184 && frags[k].line == 6, "Cancel at the right edge of the last line: %d line %d", frags[k].r.r, frags[k].line);
    CHECK((slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 }), p.nfrag > 0) && p.focus == 2, "relayout keeps focus");
    slit__panel q = p; q.label_cap = 10;
    CHECK((slit__panel_layout(&q, &P, (slit__rect){ 0, 0, 200, 140 }), q.nfrag > 0), "labels too small: what fits is shown");
}

static void keys(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    CHECK(key(SLIT__K_SPACE, 0) && ev(SLIT__B_TOGGLE, 1, 1) && bx[2].value == 1, "Space toggles: " SHOWE);
    CHECK(key(SLIT__K_TAB, 0) && p.focus == 4 && E.kind == 0, "Tab to radio A: %d", p.focus);
    CHECK(key(SLIT__K_RIGHT, 0) && ev(SLIT__B_PICK, 3, 1) && p.focus == 5 && bx[4].value == 0 && bx[5].value == 1, "Right picks B: " SHOWE);
    CHECK(key(SLIT__K_DOWN, 0) && p.focus == 7, "Down to the choice: %d", p.focus);
    CHECK(key(SLIT__K_RIGHT, 0) && ev(SLIT__B_PICK, 4, 1), "Right steps the choice: " SHOWE);
    CHECK(key(SLIT__K_RIGHT, 0) && ev(SLIT__B_PICK, 4, 0), "a choice wraps: " SHOWE);
    key(SLIT__K_SPACE, 0); slit__panel_layout(&p, &P, p.view);
    CHECK(frags[frag_of(7)].len == 9 && labels[0] == L'I', "relabelled: < 3-set >");
    key(SLIT__K_DOWN, 0);
    CHECK(p.focus == 9 && key(SLIT__K_RIGHT, 0) && ev(SLIT__B_RANGE, 5, 60), "Right steps the range by its step: " SHOWE);
    CHECK(key(SLIT__K_END, 0) && ev(SLIT__B_RANGE, 5, 100), "End: max");
    CHECK(key(SLIT__K_RIGHT, 0) && E.kind == 0, "at max: no event");
    CHECK(key(SLIT__K_PGUP, 0) && ev(SLIT__B_RANGE, 5, 90), "PgUp: a tenth: " SHOWE);
    CHECK(key(SLIT__K_HOME, 0) && ev(SLIT__B_RANGE, 5, 0), "Home: min");
    CHECK(key(SLIT__K_TAB, SLIT__M_SHIFT) && p.focus == 7, "Shift+Tab back: %d", p.focus);
    CHECK(key(SLIT__K_ENTER, 0) && ev(SLIT__B_PRESS, 7, 0), "Enter off a press box runs the default: " SHOWE);
    CHECK(key(SLIT__K_ESC, 0) && ev(SLIT__B_PRESS, 8, 0), "Esc runs the cancel box: " SHOWE);
    CHECK(!key('A', 0) && !key(SLIT__K_TAB, SLIT__M_CTRL) && !key(SLIT__K_DOWN, SLIT__M_ALT), "other keys pass");
    bx[15].flags |= SLIT__BF_DISABLED; bx[16].flags = 0;
    CHECK(!key(SLIT__K_ENTER, 0) && !key(SLIT__K_ESC, 0), "no default or cancel box: Enter and Esc pass (the window closes)");
}

static void focus_scrolls(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    CHECK(key(SLIT__K_TAB, SLIT__M_SHIFT) && p.focus == 16 && p.top == 1, "Shift+Tab wraps to Cancel, scrolled into view: focus %d top %d", p.focus, p.top);
    CHECK(key(SLIT__K_TAB, 0) && p.focus == 2 && p.top == 1, "Tab wraps to Mute, already visible: top %d", p.top);
    CHECK(key(SLIT__K_HOME, SLIT__M_CTRL) && p.top == 0, "Ctrl+Home");
    CHECK(key(SLIT__K_END, SLIT__M_CTRL) && p.top == 1, "Ctrl+End: the last page");
    CHECK(slit__panel_wheel(&p, 1) && p.top == 0 && slit__panel_wheel(&p, -1) && p.top == 1, "wheel: 3 lines a notch, clamped");
    CHECK(p.sb.thumb.t > 0, "the thumb moved down: %d", p.sb.thumb.t);
}

static void clicks(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    CHECK(click_box(2, -1) && ev(SLIT__B_TOGGLE, 1, 1), "click toggles: " SHOWE);
    CHECK(click_box(5, -1) && ev(SLIT__B_PICK, 3, 1) && bx[4].value == 0, "click picks B");
    CHECK(click_box(7, 2) && ev(SLIT__B_PICK, 4, 1) && p.focus == 7, "click on the choice's left third steps back (wraps): " SHOWE);
    CHECK(click_box(7, 70) && ev(SLIT__B_PICK, 4, 0), "click on its right steps on: " SHOWE);
    /* Unified 2-color slider bar: default width = 12*8 + 2*4 = 104 px; inner track = 102 px from +1 */
    slit__frag *rf0 = &frags[frag_of(9)];
    int rw = rf0->r.r - rf0->r.l;
    CHECK(click_box(9, rw - 1) && ev(SLIT__B_RANGE, 5, 100), "click at right edge -> max: " SHOWE);
    CHECK(click_box(9, 1 + (rw - 2) / 2) && ev(SLIT__B_RANGE, 5, 50), "click at midpoint -> 50: " SHOWE);
    CHECK(click_box(9, 1 + (rw - 2) / 10) && ev(SLIT__B_RANGE, 5, 10), "click at 10%% -> 10: " SHOWE);
    CHECK(click_box(9, 0) && ev(SLIT__B_RANGE, 5, 0), "click at left edge -> min: " SHOWE);
    CHECK(!click_box(0, -1) && p.focus == 9, "a heading takes no click and no focus");
    int down = press_release(&p, &P, p.sb.down.l + 2, p.sb.down.t + 2, &E);
    CHECK(down && p.top == 1 && E.kind == 0, "the down arrow at the bottom scrolls a line: top %d", p.top);
    CHECK(p.sb.up.b == p.sb.down.t && p.sb.down.b == 120, "both arrows at the bar's bottom, up above down");
    press_release(&p, &P, p.sb.up.l + 2, p.sb.up.t + 2, &E);
    CHECK(p.top == 0, "the up arrow");
}

static void thumb_drag(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 100 });
    /* visible = 4, lines = 7, max_top = 3 */
    CHECK(p.has_bar && p.top == 0, "bar shown for thumb drag");
    int tx = p.sb.thumb.l + 2, ty = p.sb.thumb.t + 2;
    CHECK(press_release(&p, &P, tx, ty, &E) && p.drag == 1 && E.kind == 0, "click on thumb starts drag");
    CHECK(slit__panel_drag(&p, p.sb.track.b + 50) && p.top == 3, "drag past bottom clamps to max_top: %d", p.top);
    CHECK(!slit__panel_drag(&p, p.sb.track.b + 60), "no change when still at max_top");
    int mid_y = p.sb.track.t + p.drag_off + ((p.sb.track.b - p.sb.track.t) - (p.sb.thumb.b - p.sb.thumb.t)) / 3;
    CHECK(slit__panel_drag(&p, mid_y) && p.top == 1, "drag to 1/3 sets top 1: %d", p.top);
    CHECK(slit__panel_drag(&p, -20) && p.top == 0, "drag past top clamps to 0");
    slit__panel_cancel_press(&p);
    CHECK(!p.drag && !slit__panel_drag(&p, p.sb.track.b), "drag_end stops dragging");
}

static void editing(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    rec_port_clear(&rp);
    CHECK(click_box(12, -1) && E.kind == 0 && p.editing == 12 && rp.edit_open, "click opens the edit area");
    CHECK(strstr(rp.log, "edit 48 122 196 138 0 \"abc\"") != 0, "the native box after the label 'Name', with the text: %s", rp.log);
    CHECK(!key('X', 0) && !key(SLIT__K_LEFT, 0), "other keys stay in the native box");
    memcpy(rp.edit, L"xyz", 4 * sizeof *rp.edit);
    CHECK(key(SLIT__K_ENTER, 0) && E.kind == SLIT__B_EDIT && E.id == 6 && E.text == name && name[0] == L'x' && name[3] == 0, "Enter commits: " SHOWE);
    CHECK(p.editing < 0 && !rp.edit_open, "and closes");
    CHECK(key(SLIT__K_F2, 0) && p.editing == 12, "F2 opens again");
    memcpy(rp.edit, L"lost", 5 * sizeof *rp.edit);
    CHECK(key(SLIT__K_ESC, 0) && E.kind == 0 && name[0] == L'x' && p.editing < 0, "Esc cancels: the buffer keeps xyz");
    key(SLIT__K_ENTER, 0); memcpy(rp.edit, L"tab", 4 * sizeof *rp.edit);
    CHECK(key(SLIT__K_TAB, 0) && E.kind == SLIT__B_EDIT && name[0] == L't' && p.focus == 15, "Tab commits and moves on: focus %d", p.focus);
    CHECK(key(SLIT__K_TAB, SLIT__M_SHIFT) && p.focus == 12 && p.editing == 12 && rp.edit_open,
          "Shift+Tab back onto the edit box opens it: typing goes straight in");
    CHECK(key(SLIT__K_UP, 0) && E.kind == 0 && p.editing < 0 && p.focus == 9,
          "Up in a one-line box leaves it to the range; unchanged, so no event: focus %d", p.focus);
    CHECK(key(SLIT__K_DOWN, 0) && p.focus == 12 && p.editing == 12, "Down onto it opens it again");
    memcpy(rp.edit, L"dn", 3 * sizeof *rp.edit);
    CHECK(key(SLIT__K_DOWN, 0) && E.kind == SLIT__B_EDIT && name[0] == L'd' && p.editing < 0 && p.focus == 15,
          "Down leaves it changed: an event; focus %d", p.focus);
    CHECK(key(SLIT__K_LEFT, 0) && p.focus == 12 && p.editing == 12, "Left from OK onto it opens it");
    CHECK(key(SLIT__K_ESC, 0) && p.editing < 0 && p.focus == 12, "Esc closes; focus stays");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "\"Enter: edit\"") != 0, "a focused, closed box: the status line says how to open it");
    CHECK(key(SLIT__K_ENTER, 0) && p.editing == 12, "Enter on the edit box opens it");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "Enter: edit") == 0, "no hint while it is open");
    CHECK(key(SLIT__K_ENTER, 0) && E.kind == SLIT__B_EDIT && name[0] == L'd', "Enter commits even unchanged: " SHOWE);
    key(SLIT__K_ENTER, 0);
    CHECK(click_box(2, -1) && E.kind == SLIT__B_TOGGLE && p.editing < 0 && bx[2].value == 1 && !p.click_again,
          "a click elsewhere, unchanged: closes silently and the click acts at once: " SHOWE);
    slit__panel_edit_open(&p, &P, 12); memcpy(rp.edit, L"clk", 4 * sizeof *rp.edit);
    CHECK(click_box(2, -1) && E.kind == SLIT__B_EDIT && name[0] == L'c' && bx[2].value == 1 && p.click_again,
          "changed: the commit's event first, and the click is asked for again");
    p.click_again = 0;
    CHECK(click_box(2, -1) && E.kind == SLIT__B_TOGGLE && bx[2].value == 0, "sent again, the click acts: " SHOWE);
    slit__panel_edit_open(&p, &P, 12);
    CHECK(click_box(12, -1) == 1 && E.kind == 0 && p.editing < 0 && !p.click_again, "a click on the edited box's own place only closes it");
    CHECK(key(SLIT__K_ENTER, 0) && p.editing == 12, "Enter reopens it");
    key(SLIT__K_ESC, 0);
    /* a docked multi-line box is not opened by focus alone */
    bx[12].flags |= SLIT__BF_MULTILINE;
    p.focus = 9;
    CHECK(key(SLIT__K_DOWN, 0) && p.focus == 12 && p.editing < 0 && p.edit_area.t == 120,
          "Down onto a docked multi-line box: focus only, the area keeps its size");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "Enter: edit") != 0, "and the hint shows");
    CHECK(key(SLIT__K_ENTER, 0) && p.editing == 12, "Enter opens it");
    CHECK(!key(SLIT__K_TAB, SLIT__M_CTRL) && p.editing == 12, "Ctrl+Tab stays in the box (a tab character)");
    key(SLIT__K_ESC, 0);
    bx[12].flags &= ~SLIT__BF_MULTILINE;
    p.focus = 12; memcpy(name, L"tab", 4 * sizeof *name);
    /* multi-line: the area grows to 4 lines; Enter is a new line, Ctrl+Enter commits */
    bx[12].flags |= SLIT__BF_MULTILINE;
    rec_port_clear(&rp);
    slit__panel_edit_open(&p, &P, 12);
    CHECK(p.edit_area.t == 60 && p.visible == 3 && strstr(rp.log, " 1 \"tab\"") != 0, "multi-line area 4 lines: %d visible %d", p.edit_area.t, p.visible);
    CHECK(!key(SLIT__K_ENTER, 0) && p.editing == 12, "Enter: a new line in the box");
    CHECK(key(SLIT__K_ENTER, SLIT__M_CTRL) && E.kind == SLIT__B_EDIT && p.edit_area.t == 120, "Ctrl+Enter commits; the area shrinks back");
    /* a rebuild keeps the open box by identity, and moves it without resetting its text */
    slit__panel_edit_open(&p, &P, 12); rec_port_clear(&rp);
    slit__panel_layout(&p, &P, p.view);
    CHECK(p.editing == 12 && strstr(rp.log, "edit 2 83 198 138 ") != 0 && strstr(rp.log, "\"\"") != 0, "moved only: %s", rp.log);
    bx[12].id = 99; slit__panel_layout(&p, &P, p.view);
    CHECK(p.editing < 0 && !rp.edit_open, "its box gone: the area closes");
}

static void rebuild(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    key(SLIT__K_TAB, 0); key(SLIT__K_TAB, 0);     /* focus B (id 3) */
    CHECK(p.focus == 5 && p.fid == 3, "focus on B");
    memmove(bx + 1, bx, (size_t)nb * sizeof *bx); nb++;      /* a new line at the top */
    memset(bx, 0, sizeof *bx); bx[0].kind = SLIT__BREAK; p.n = nb;
    slit__panel_layout(&p, &P, p.view);
    CHECK(p.focus == 6 && p.box[p.focus].id == 3, "focus follows id 3 to its new place: %d", p.focus);
    bx[6].id = 77; slit__panel_layout(&p, &P, p.view);
    CHECK(p.focus == 6 && p.fid == 77, "its box gone: focus stays at the place, on the next box there: %d", p.focus);
    /* the focused box became disabled: focus moves to the next one */
    bx[6].flags |= SLIT__BF_DISABLED; slit__panel_layout(&p, &P, p.view);
    CHECK(p.focus == 8 && p.fid == 4, "disabled on rebuild: focus moves on: %d", p.focus);
    bx[6].flags &= ~SLIT__BF_DISABLED; key(SLIT__K_TAB, SLIT__M_SHIFT);
    /* plain boxes share id 0: a focusable box with id 0 is not found among them */
    bx[6].id = 0; key(SLIT__K_TAB, 0); key(SLIT__K_TAB, SLIT__M_SHIFT);
    CHECK(p.focus == 6 && p.fid == 0, "focus on the id 0 box");
    slit__panel_layout(&p, &P, p.view);
    CHECK(p.focus == 6, "after a rebuild it stays there, not on the heading (id 0): %d", p.focus);
}

static void paint(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strncmp(rp.log, "fill 0 0 200 120 #f8f6fb\nclip 0 0 200 120\n", 41) == 0, "background, then clip: %.60s", rp.log);
    CHECK(strstr(rp.log, "text 4 0 49 20 f1 #221e2c 0 \"Input\"") != 0, "the heading, bold");
    CHECK(strstr(rp.log, "text 4 20 12 40 f0 #937fb0 8 \"\xE2\x96\xA1\"") != 0 &&
          strstr(rp.log, "text 20 20 52 40 f0 #221e2c 0 \"Mute\"") != 0, "the toggle's glyphs");
    CHECK(strstr(rp.log, "fill 0 20 56 22 #96530f\nfill 0 38 56 40 #96530f\nfill 0 22 2 38 #96530f\nfill 54 22 56 38 #96530f\n") != 0, "a 2 px ring of four fills on the focused box");
    CHECK(strstr(rp.log, "\"Cancel\"") == 0, "the 7th line is scrolled out");
    CHECK(strstr(rp.log, "clip none\n") != 0, "clip released");
    CHECK(strstr(rp.log, "text 184 88 200 104 f0 #221e2c 8 \"^\"") == 0 && strstr(rp.log, "text 184 104 200 120 f0 #221e2c 8 \"v\"") == 0,
          "geometric scrollbar emits no text glyphs");
    CHECK(strstr(rp.log, "fill 184 0 185 120 #e0d8ec\n") != 0 &&
          strstr(rp.log, "fill 187 0 197 75 #937fb0\n") != 0 &&
          strstr(rp.log, "fill 184 88 200 104 #e0d8ec\n") != 0 &&
          strstr(rp.log, "fill 192 94 193 95 #221e2c\n") != 0 &&
          strstr(rp.log, "fill 192 113 193 114 #221e2c\n") != 0,
          "geometric scrollbar track divider, inset thumb, and arrow triangles painted via fill");
    CHECK(strstr(rp.log, "fill 0 120 200 140 #eeeaf4\nfill 0 120 200 121 #937fb0\n") != 0 && strstr(rp.log, "\"ready\"") != 0, "the idle edit line shows divider and status");

    /* active edit mode keeps the left label calm on BG2 and frames only the right input box */
    CHECK(slit__panel_edit_open(&p, &P, 12) == 1, "open edit mode for paint check");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "fill 0 120 200 140 #eeeaf4\n") != 0 &&
          strstr(rp.log, "fill 44 120 200 140 #f8f6fb\n") != 0 &&
          strstr(rp.log, "fill 0 120 200 140 #f8f6fb\n") == 0,
          "active edit bar highlights only the framed right input box");
    CHECK(strstr(rp.log, "fill 44 120 200 122 #96530f\nfill 44 138 200 140 #96530f\nfill 44 122 46 138 #96530f\nfill 198 122 200 138 #96530f\n") != 0,
          "active edit bar draws focus ring around input box only");
    CHECK(strstr(rp.log, "text 4 122 40 138 f1 #221e2c 4 \"Name\"") != 0, "active edit prompt draws bold in left label zone");

    /* closing edit mode restores the muted idle bar */
    CHECK(key(SLIT__K_ESC, 0) == 1 && p.editing < 0, "Esc exits edit mode");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "fill 0 120 200 140 #eeeaf4\nfill 0 120 200 121 #937fb0\n") != 0,
          "idle edit bar restored after Esc");
}

/* A focused box filled with the ring's own colour (high contrast, plain): the ring goes inside, in the text's colour. */
static void focus_on_accent(void) {
    static const char *const nm[] = { "high contrast", "plain light", "plain dark" };
    slit__look h; for (int i = 0; i < SLIT__C_COUNT; i++) h.c[i] = 0xFFFFFF;
    h.c[SLIT__C_BG] = h.c[SLIT__C_BG2] = h.c[SLIT__C_BG3] = h.c[SLIT__C_EDIT_BG] = 0x202020;
    h.c[SLIT__C_ACCENT] = h.c[SLIT__C_SELECT] = h.c[SLIT__C_RING] = 0x8EE3F0; h.c[SLIT__C_ON_ACCENT] = 0x263B50;
    const slit__look *k[] = { &h, &slit__looks[SLIT__P_PLAIN][0], &slit__looks[SLIT__P_PLAIN][1] };
    for (int i = 0; i < 3; i++) {
        setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 400 });
        p.look = k[i]; p.editing = -1;
        int f = 15; p.focus = f; p.fid = bx[f].id;
        slit__rect r; char a[96];
        CHECK(slit__panel_box_rect(&p, f, &r), "the button is in sight");
        rec_port_clear(&rp); slit__panel_paint(&p, &P);
        unsigned on = k[i]->c[SLIT__C_ON_ACCENT];
        int seen = 0;
        for (int vy = 0; vy < 3; vy++) {
            snprintf(a, sizeof a, "fill %d %d %d %d #%06x\n", r.l + 1, r.t + vy + 1, r.r - 1, r.t + vy + 1 + p.ring, on);
            seen |= strstr(rp.log, a) != 0;
        }
        CHECK(seen, "%s: the focused default button has a ring that is seen: %s", nm[i], a);
        p.focus = -1; rec_port_clear(&rp); slit__panel_paint(&p, &P);
        CHECK(strstr(rp.log, a) == 0, "%s: no ring without the focus", nm[i]);
    }
}

/* A control that takes the focus and has no name is marked on the screen: a frame and a "?". */
static void nameless(void) {
    static wchar_t buf[8]; static const wchar_t *const ch[] = { L"Red" };
    static const struct { slit__box b; int marked; const char *what; } t[] = {
        { { .id = 1, .behaviour = SLIT__B_PRESS }, 1, "a button without text" },
        { { .id = 1, .behaviour = SLIT__B_PRESS, .name = L"Mute", .name_len = 4 }, 0, "a button with a name" },
        { { .id = 1, .behaviour = SLIT__B_PRESS, .text = L"Go", .len = 2 }, 0, "a button with text" },
        { { .id = 1, .behaviour = SLIT__B_PRESS, .flags = SLIT__BF_DISABLED }, 0, "a disabled button" },
        { { .id = 1, .behaviour = SLIT__B_EDIT, .buf = buf, .cap = 8 }, 1, "an edit box" },
        { { .id = 1, .behaviour = SLIT__B_RANGE, .max = 9, .width = 80 }, 1, "a slider" },
        { { .id = 1, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_CHOICE, .choices = ch }, 1, "a choice" },
        { { .id = 1, .behaviour = SLIT__B_METER, .max = 9, .width = 80 }, 0, "a meter takes no focus" } };
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++) for (int label = 0; label < 2; label++) for (int foc = 0; foc < 2; foc++) {
        setup();
        bx[0] = (slit__box){ .kind = label ? SLIT__BOX : SLIT__BREAK, .text = L"Label", .len = label ? 5 : 0 };
        bx[1] = t[i].b; bx[1].kind = SLIT__BOX; p.n = 2;
        slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 300, 200 });
        p.focus = foc ? 1 : -1; p.editing = -1;
        slit__rect r; char frame[96]; CHECK(slit__panel_box_rect(&p, 1, &r), "in sight");
        rec_port_clear(&rp); slit__panel_paint(&p, &P);
        int want = t[i].marked && !(label && t[i].b.behaviour != SLIT__B_PRESS), got = strstr(rp.log, "\"?\"") != 0, ring = 0;
        CHECK(got == want, "%s, label %d, focus %d: mark %d", t[i].what, label, foc, got);
        for (int vy = 0; vy < 3; vy++) {
            snprintf(frame, sizeof frame, "fill %d %d %d %d #%06x\n", r.l, r.t + vy, r.r, r.t + vy + p.ring, p.look->c[SLIT__C_DANGER]);
            ring |= strstr(rp.log, frame) != 0;
        }
        CHECK(ring == (want && !foc), "%s, label %d, focus %d: frame %d; the focus keeps its own", t[i].what, label, foc, ring);
    }
}

static void metrics(void) {
    slit__panel m; slit__panel_init(&m);
    slit__panel_metrics(&m, 16, 12, 96, 0);
    CHECK(m.m.line_h == 22 && m.m.pad == 6 && m.m.gap == 4 && m.m.cell == 12 && m.m.tab == 48 &&
          m.bar_w == 16 && m.arrow_h == 16 && m.min_thumb == 12 && m.pad_x == 6 && m.pad_y == 4 && m.ring == 2,
          "compact 96 dpi: lh=%d gap=%d bar=%d tab=%d", m.m.line_h, m.m.gap, m.bar_w, m.m.tab);
    slit__panel_metrics(&m, 16, 12, 96, 1);
    CHECK(m.m.line_h == 26 && m.m.pad == 6 && m.m.gap == 6 && m.m.cell == 12 && m.m.tab == 48 &&
          m.bar_w == 22 && m.arrow_h == 22 && m.min_thumb == 18 && m.pad_x == 10 && m.pad_y == 8 && m.ring == 2,
          "touch 96 dpi: lh=%d gap=%d bar=%d tab=%d", m.m.line_h, m.m.gap, m.bar_w, m.m.tab);
    slit__panel_metrics(&m, 30, 16, 96, 1);
    CHECK(m.m.line_h == 36 && m.m.tab == 64, "touch large font keeps 30+6=%d", m.m.line_h);
    slit__panel_metrics(&m, 24, 18, 144, 1);
    CHECK(m.m.line_h == 39 && m.m.gap == 9 && m.m.cell == 18 && m.m.tab == 72 &&
          m.bar_w == 33 && m.min_thumb == 27 && m.pad_x == 15 && m.pad_y == 12 && m.ring == 3,
          "touch 144 dpi: lh=%d gap=%d bar=%d", m.m.line_h, m.m.gap, m.bar_w);
    slit__panel_metrics(&m, 24, 0, 144, 0);
    CHECK(m.m.line_h == 33 && m.m.gap == 6 && m.m.cell == 0 && m.m.tab == 0 &&
          m.bar_w == 24 && m.min_thumb == 18 && m.pad_x == 9 && m.pad_y == 6 && m.ring == 3,
          "compact 144 dpi no grid: lh=%d gap=%d bar=%d", m.m.line_h, m.m.gap, m.bar_w);
}

static int prop_measure(void *ctx, const wchar_t *s, int n, int font, int *lh) {
    (void)ctx; (void)font;
    if (lh) *lh = 16;
    int w = 0;
    for (int i = 0; i < n; i++) {
        wchar_t c = s[i];
        w += (c == L' ') ? 4 : (c == L'x') ? 9 : (c == L'\x25A0' || c == L'\x25A1') ? 10 : (c == L'W') ? 12 : 8;
    }
    return w;
}

static void presize_proportional(void) {
    rec_port rp2; slit__port PP = rec_port_make(&rp2, 8, 16);
    PP.measure = prop_measure;
    slit__box b2[20]; int n2 = 0;
    slit__item it2[20]; wchar_t lbl2[512]; slit__frag fr2[64];
    slit__panel q;
    static const wchar_t *const ch2[] = { L"2-set", L"very-long-choice" };
    static wchar_t ebuf[32] = L"";
    memset(b2, 0, sizeof b2);
    #define ADD2(beh, id_, txt_) do { const wchar_t *t_ = (txt_); b2[n2].kind = SLIT__BOX; b2[n2].behaviour = (beh); b2[n2].id = (id_); b2[n2].text = t_; while (t_ && t_[b2[n2].len]) b2[n2].len++; n2++; } while (0)
    #define BRK2() do { b2[n2++].kind = SLIT__BREAK; } while (0)
    ADD2(SLIT__B_TOGGLE, 1, L"Mute"); BRK2();
    ADD2(SLIT__B_NONE, 0, L"Layout");
    int ic = n2; ADD2(SLIT__B_PICK, 2, 0); b2[ic].form = SLIT__PICK_CHOICE; b2[ic].choices = ch2; b2[ic].max = 1; BRK2();
    ADD2(SLIT__B_NONE, 0, L"Volume");
    int ir = n2; ADD2(SLIT__B_RANGE, 3, 0); b2[ir].max = 100; b2[ir].step = 10; b2[ir].value = 0; BRK2();
    ADD2(SLIT__B_NONE, 0, L"Name");
    int ie = n2; ADD2(SLIT__B_EDIT, 4, 0); b2[ie].buf = ebuf; b2[ie].cap = 32; BRK2();
    ADD2(SLIT__B_NONE, 0, L"Notes");
    ADD2(SLIT__B_EDIT, 5, 0); b2[n2 - 1].buf = ebuf; b2[n2 - 1].cap = 32;
    #undef ADD2
    #undef BRK2

    memset(&q, 0, sizeof q);
    q.box = b2; q.n = n2; q.items = it2; q.labels = lbl2; q.label_cap = 512;
    q.frags = fr2; q.frag_cap = 64; q.look = &slit__look_light;
    slit__panel_init(&q);
    slit__panel_metrics(&q, 16, 12, 96, 1);   /* cell = 12, tab = 48 */
    slit__panel_layout(&q, &PP, (slit__rect){ 0, 0, 420, 260 });

    /* 1. TOGGLE off vs on: identical width and identical "Mute" text x */
    int w_tog_off = fr2[0].r.r - fr2[0].r.l;
    rec_port_clear(&rp2); slit__panel_paint(&q, &PP);
    const char *m_off = strstr(rp2.log, "\"Mute\"");
    CHECK(m_off != 0, "Mute painted off");
    int mute_x_off = 0; if (m_off) { const char *ln = m_off; while (ln > rp2.log && ln[-1] != '\n') ln--; sscanf(ln, "text %d", &mute_x_off); }
    b2[0].value = 1; slit__panel_layout(&q, &PP, q.view);
    int w_tog_on = fr2[0].r.r - fr2[0].r.l;
    rec_port_clear(&rp2); slit__panel_paint(&q, &PP);
    const char *m_on = strstr(rp2.log, "\"Mute\"");
    int mute_x_on = 0; if (m_on) { const char *ln = m_on; while (ln > rp2.log && ln[-1] != '\n') ln--; sscanf(ln, "text %d", &mute_x_on); }
    CHECK(w_tog_off == w_tog_on && mute_x_off == mute_x_on && mute_x_off > 6,
          "toggle off/on keeps width (%d==%d) and label x (%d==%d)", w_tog_off, w_tog_on, mute_x_off, mute_x_on);

    /* 2. CHOICE short vs long option keeps identical width */
    int fc = -1; for (int k = 0; k < q.nfrag; k++) if (fr2[k].item == ic) { fc = k; break; }
    int w_ch0 = fr2[fc].r.r - fr2[fc].r.l;
    b2[ic].value = 1; slit__panel_layout(&q, &PP, q.view);
    int w_ch1 = fr2[fc].r.r - fr2[fc].r.l;
    CHECK(w_ch0 == w_ch1 && w_ch0 > 120, "choice keeps widest width (%d==%d)", w_ch0, w_ch1);

    /* 3. RANGE 0 vs 50 vs 100 keeps identical width, proportional clicks work across the bar */
    int fr_idx = -1; for (int k = 0; k < q.nfrag; k++) if (fr2[k].item == ir) { fr_idx = k; break; }
    int w_r0 = fr2[fr_idx].r.r - fr2[fr_idx].r.l;
    b2[ir].value = 100; slit__panel_layout(&q, &PP, q.view);
    int w_r100 = fr2[fr_idx].r.r - fr2[fr_idx].r.l;
    CHECK(w_r0 == w_r100, "range 0 vs 100 keeps width (%d==%d)", w_r0, w_r100);
    int rix = q.content.l + fr2[fr_idx].r.l + 1, riw = w_r0 - 2;
    int ry = q.content.t + fr2[fr_idx].r.t + 10;
    CHECK(press_release(&q, &PP, rix + riw / 2, ry, &E) && E.value == 50, "prop range mid -> 50: %d", E.value);
    CHECK(press_release(&q, &PP, rix + riw, ry, &E) && E.value == 100, "prop range right -> 100: %d", E.value);
    CHECK(press_release(&q, &PP, rix - 1, ry, &E) && E.value == 0, "prop range left -> 0: %d", E.value);

    /* 4. Empty EDIT preserves pre-sized minimum width (12 * 12 = 144 + 12 pad -> 156 -> ceil 12 = 156) */
    int fe = -1; for (int k = 0; k < q.nfrag; k++) if (fr2[k].item == ie) { fe = k; break; }
    CHECK(fr2[fe].r.r - fr2[fe].r.l >= 144, "empty edit pre-sized: %d", fr2[fe].r.r - fr2[fe].r.l);

    /* 5. Tab-stop alignment across Layout / Volume / Name / Notes */
    int fn = -1; for (int k = 0; k < q.nfrag; k++) if (fr2[k].item == n2 - 1) { fn = k; break; }
    CHECK(fr2[fc].r.l == fr2[fr_idx].r.l && fr2[fr_idx].r.l == fr2[fe].r.l && fr2[fe].r.l == fr2[fn].r.l && fr2[fc].r.l == 96,
          "all 4 row controls align at tab stop 96: %d %d %d %d", fr2[fc].r.l, fr2[fr_idx].r.l, fr2[fe].r.l, fr2[fn].r.l);
}

static void audit_l2_panel_full(void) {
    /* 1. Multi-line edit_open triggers scrollbar & reflows items so nothing overlaps scrollbar */
    rec_port rp2; slit__port P2 = rec_port_make(&rp2, 8, 20);
    slit__box b2[16]; slit__item it2[16]; wchar_t lbl2[512]; slit__frag fr2[32];
    static wchar_t mbuf[32] = L"hello";
    memset(b2, 0, sizeof b2);
    int n2 = 0;
    for (int i = 0; i < 3; i++) {
        b2[n2].kind = SLIT__BOX; b2[n2].behaviour = SLIT__B_PRESS; b2[n2].id = 10 + i;
        b2[n2].text = L"RowBtn"; b2[n2].len = 6; n2++;
        b2[n2++].kind = SLIT__FILL;
        b2[n2].kind = SLIT__BOX; b2[n2].behaviour = SLIT__B_PRESS; b2[n2].id = 20 + i;
        b2[n2].text = L"Right"; b2[n2].len = 5; n2++;
        b2[n2++].kind = SLIT__BREAK;
    }
    int ie = n2; b2[n2].kind = SLIT__BOX; b2[n2].behaviour = SLIT__B_EDIT; b2[n2].id = 30;
    b2[n2].flags = SLIT__BF_MULTILINE; b2[n2].buf = mbuf; b2[n2].cap = 32; n2++;

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = b2; q.n = n2; q.items = it2; q.labels = lbl2; q.label_cap = 512;
    q.frags = fr2; q.frag_cap = 32; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 };
    q.bar_w = 16; q.arrow_h = 16; q.min_thumb = 8; q.ring = 2;
    q.edit_lines = 1; q.multi_lines = 4; q.docked_edit = 1; q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &P2, (slit__rect){ 0, 0, 200, 120 }), q.nfrag > 0), "multiedit panel layout");
    CHECK(!q.has_bar && q.m.width == 200, "before multi edit: 4 lines in 5 visible -> no bar");
    CHECK(slit__panel_edit_open(&q, &P2, ie) == 1, "open multiline edit");
    CHECK(q.visible == 2 && q.has_bar && q.m.width == 184,
          "after multi edit: visible=2, scrollbar shown, reflowed to 184 (got bar=%d w=%d)", q.has_bar, q.m.width);
    for (int k = 0; k < q.nfrag; k++) CHECK(fr2[k].r.r <= 184, "frag %d right %d <= 184", k, fr2[k].r.r);
    CHECK(slit__panel_edit_end(&q, &P2, 0, &E) == 1 && !q.has_bar && q.m.width == 200,
          "closing multiline edit removes bar and reflows back to 200");

    /* 2. Extreme RANGE (INT_MIN..INT_MAX) & CHOICE at INT_MAX without signed overflow/infinite loop */
    static const wchar_t *const ch_edge[] = { L"First", L"Second" };
    memset(b2, 0, sizeof b2);
    n2 = 0;
    b2[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_CHOICE,
                         .choices = ch_edge, .min = 0x7FFFFFFE, .max = 0x7FFFFFFF, .value = 0x7FFFFFFF };
    b2[1] = (slit__box){ .kind = SLIT__BREAK };
    b2[2] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_RANGE,
                         .min = (-0x7FFFFFFF - 1), .max = 0x7FFFFFFF, .step = 100000000, .value = 0 };
    n2 = 3;
    memset(&q, 0, sizeof q);
    q.box = b2; q.n = n2; q.items = it2; q.labels = lbl2; q.label_cap = 512;
    q.frags = fr2; q.frag_cap = 32; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 };
    q.edit_lines = 0; q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &P2, (slit__rect){ 0, 0, 320, 120 }), q.nfrag > 0), "extreme range/choice layout");
    CHECK(slit__panel_key(&q, &P2, SLIT__K_RIGHT, 0, &E) && E.value == 0x7FFFFFFE, "choice wraps INT_MAX -> INT_MAX-1");
    CHECK(slit__panel_key(&q, &P2, SLIT__K_LEFT, 0, &E) && E.value == 0x7FFFFFFF, "choice wraps INT_MAX-1 -> INT_MAX");
    slit__panel_key(&q, &P2, SLIT__K_TAB, 0, &E);
    CHECK(q.focus == 2, "focus on wide range");
    CHECK(slit__panel_key(&q, &P2, SLIT__K_PGDN, 0, &E) && E.value > 0, "wide range PgDn without overflow: %d", E.value);
    CHECK(slit__panel_key(&q, &P2, SLIT__K_END, 0, &E) && E.value == 0x7FFFFFFF, "wide range End -> INT_MAX");
    CHECK(slit__panel_key(&q, &P2, SLIT__K_RIGHT, 0, &E) && E.kind == 0, "wide range Right at INT_MAX clamped");
    CHECK(slit__panel_key(&q, &P2, SLIT__K_HOME, 0, &E) && E.value == (-0x7FFFFFFF - 1), "wide range Home -> INT_MIN");
    CHECK(slit__panel_key(&q, &P2, SLIT__K_LEFT, 0, &E) && E.kind == 0, "wide range Left at INT_MIN clamped");
    int rf = -1; for (int k = 0; k < q.nfrag; k++) if (fr2[k].item == 2) rf = k;
    CHECK(rf >= 0, "range frag present");
    int rix = q.content.l + fr2[rf].r.l + 1, riw = (fr2[rf].r.r - fr2[rf].r.l) - 2, ry = q.content.t + fr2[rf].r.t + 10;
    CHECK(press_release(&q, &P2, rix + riw, ry, &E) && E.value == 0x7FFFFFFF, "wide range click right -> INT_MAX");
    CHECK(press_release(&q, &P2, rix - 1, ry, &E) && E.value == (-0x7FFFFFFF - 1), "wide range click left -> INT_MIN");
}

static void hover_and_press(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    key(SLIT__K_TAB, 0); /* move focus to radio A (box 4) so box 2 (Mute) is unfocused */
    int fx = p.content.l + frags[frag_of(2)].r.l + 8;
    int fy = p.content.t + frags[frag_of(2)].r.t + 8;

    CHECK(slit__panel_hover(&p, fx, fy) == 1 && p.hover == 2, "hover Mute");
    CHECK(slit__panel_hover(&p, fx + 2, fy) == 0, "same box hover returns 0 (no redundant repaint)");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "fill 0 20 56 40 #eeeaf4\n") != 0 &&
          strstr(rp.log, "fill 0 20 56 21 #937fb0\n") != 0 &&
          strstr(rp.log, "fill 0 38 56 40 #584576\n") != 0,
          "hovered box shows BG2 fill, 1px line frame, and 2px accent underline");

    /* Down enters pressed state visually without firing event yet */
    CHECK(slit__panel_down(&p, &P, fx, fy, &E) == 1 && E.kind == 0 && p.pressed == 2 && p.press_inside == 1 && p.focus == 2,
          "down sets pressed state without firing toggle");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "fill 0 20 56 40 #d0c5e0\n") != 0 &&
          strstr(rp.log, "text 20 21 52 41 f0 #221e2c 0 \"Mute\"") != 0 &&
          strstr(rp.log, "fill 0 20 56 22 #584576\n") != 0,
          "pressed box paints SELECT fill, +1px text shift, and ACCENT ring");

    /* Dragging outside hides press highlight and release cancels activation */
    CHECK(slit__panel_move(&p, &P, 10, 5, &E) == 1 && p.press_inside == 0, "drag onto heading clears press_inside");
    CHECK(slit__panel_up(&p, &P, 10, 5, &E) == 1 && E.kind == 0 && bx[2].value == 0 && p.pressed < 0,
          "release outside cancels click without event");

    /* Down + drag out + drag back + Up inside activates */
    CHECK(slit__panel_down(&p, &P, fx, fy, &E) == 1 && slit__panel_move(&p, &P, 10, 5, &E) == 1 && !p.press_inside, "drag off");
    CHECK(slit__panel_move(&p, &P, fx, fy, &E) == 1 && p.press_inside == 1, "drag back inside restores press_inside");
    CHECK(slit__panel_up(&p, &P, fx, fy, &E) == 1 && ev(SLIT__B_TOGGLE, 1, 1) && bx[2].value == 1,
          "release inside toggles: " SHOWE);

    /* Down + cancel_press (capture lost) cancels without firing */
    CHECK(slit__panel_down(&p, &P, fx, fy, &E) == 1 && slit__panel_cancel_press(&p) == 1 && p.pressed < 0 && bx[2].value == 1,
          "cancel_press cancels cleanly");

    /* Scrollbar hover & leave */
    CHECK(slit__panel_hover(&p, p.sb.thumb.l + 2, p.sb.thumb.t + 2) == 1 && p.hover_sb == SLIT__HIT_THUMB, "hover vthumb");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "fill 187 0 197 75 #584576\n") != 0, "hovered vthumb uses ACCENT colour");
    CHECK(slit__panel_hover_leave(&p) == 1 && p.hover < 0 && p.hover_sb == SLIT__HIT_NONE, "hover_leave clears all");

    /* RANGE smooth proportional drag across the 2-color bar */
    slit__frag *rf = &frags[frag_of(9)];
    int rix = p.content.l + rf->r.l + 1;
    int riw = (rf->r.r - rf->r.l) - 2;
    int ry0 = p.content.t + rf->r.t - p.top * p.m.line_h + 8;
    CHECK(slit__panel_down(&p, &P, rix + (riw * 20) / 100, ry0, &E) == 1 && p.drag == 3 && ev(SLIT__B_RANGE, 5, 20), "range down 20%% -> 20");
    CHECK(slit__panel_move(&p, &P, rix + (riw * 80) / 100, ry0, &E) == 1 && ev(SLIT__B_RANGE, 5, 80), "range move 80%% -> 80");
    CHECK(slit__panel_up(&p, &P, rix + (riw * 80) / 100, ry0, &E) == 1 && E.kind == 0 && p.drag == 0 && bx[9].value == 80, "range up ends drag");
}

static void access_keys(void) {
    rec_port rp2; slit__port P2 = rec_port_make(&rp2, 8, 20);
    slit__box b2[16]; slit__item it2[16]; wchar_t lbl2[512]; slit__frag fr2[64];
    static wchar_t eb[16] = L"a";
    memset(b2, 0, sizeof b2);
    int n2 = 0;
    #define ADDK(beh, id_, txt_) do { const wchar_t *t_ = (txt_); b2[n2].kind = SLIT__BOX; b2[n2].behaviour = (beh); b2[n2].id = (id_); b2[n2].text = t_; while (t_ && t_[b2[n2].len]) b2[n2].len++; n2++; } while (0)
    #define BRKK() do { b2[n2++].kind = SLIT__BREAK; } while (0)
    ADDK(SLIT__B_NONE, 0, L"R&D keeps its ampersand."); BRKK();           /* idx 0: plain text, never parses & */
    ADDK(SLIT__B_TOGGLE, 1, L"&Mute"); BRKK();                              /* idx 2: explicit 'M' */
    ADDK(SLIT__B_PRESS, 2, L"Detach && Close"); BRKK();                     /* idx 4: escaped && -> auto '1' */
    ADDK(SLIT__B_PRESS, 3, L"&More"); b2[n2 - 1].flags = SLIT__BF_DEFAULT; BRKK(); /* idx 6: 'M' taken -> auto '2' */
    ADDK(SLIT__B_PRESS, 4, L"&Apply"); BRKK();                              /* idx 8: explicit 'A' */
    ADDK(SLIT__B_EDIT, 5, 0); b2[n2 - 1].buf = eb; b2[n2 - 1].cap = 16; BRKK(); /* idx 10: auto '3' */
    #undef ADDK
    #undef BRKK

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = b2; q.n = n2; q.items = it2; q.labels = lbl2; q.label_cap = 512;
    q.frags = fr2; q.frag_cap = 64; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 12, 0 };
    q.bar_w = 16; q.arrow_h = 16; q.min_thumb = 8; q.ring = 2; q.edit_lines = 1; q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &P2, (slit__rect){ 0, 0, 320, 180 }), q.nfrag > 0), "access_keys layout");

    CHECK(it2[0].key == 0 && it2[0].key_explicit == 0, "plain text preserves R&D without mnemonic");
    CHECK(it2[2].key == 'M' && it2[2].key_explicit == 1, "explicit &Mute claims M");
    CHECK(it2[4].key == '1' && it2[4].key_explicit == 2, "escaped && gets auto '1' and key_explicit=2");
    CHECK(it2[6].key == '2' && it2[6].key_explicit == 2, "duplicate &More falls back to auto '2'");
    CHECK(it2[8].key == 'A' && it2[8].key_explicit == 1, "explicit &Apply claims A");
    CHECK(it2[10].key == '3' && it2[10].key_explicit == 0, "EDIT gets auto '3'");

    /* Normal paint hides prefixes & does not paint keycaps */
    rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, "f0 #221e2c 0 \"R&D keeps its ampersand.\"") != 0, "plain text passes DT_NOPREFIX (0)");
    CHECK(strstr(rp2.log, "f0 #221e2c 1 \"&Mute\"") != 0, "explicit &Mute passes HIDEPREFIX (1) when Alt is up");
    CHECK(strstr(rp2.log, "f0 #221e2c 9 \"Detach && Close\"") != 0, "escaped && button passes HIDEPREFIX | CENTER (9)");
    q.plain = 1; slit__panel_layout(&q, &P2, q.view); rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, "f0 #221e2c 0 \"&Mute\"") != 0, "in the list of a choice \"&\" marks nothing: %s", rp2.log);
    q.plain = 0; b2[2].flags = b2[8].flags = SLIT__BF_DISABLED; slit__panel_layout(&q, &P2, q.view); rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, " 1 \"&Mute\"") != 0 && strstr(rp2.log, " 9 \"&Apply\"") != 0, "a box that is off hides its \"&\" too: %s", rp2.log);
    CHECK(it2[2].key == 0 && it2[2].key_explicit == 2 && it2[6].key == 'M', "and leaves its key to another: %d %d %c", it2[2].key, it2[2].key_explicit, it2[6].key);
    slit__panel_alt(&q, 1); rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, " 1 \"&Mute\"") != 0, "no key is underlined on it: %s", rp2.log); slit__panel_alt(&q, 0);
    b2[2].flags = b2[8].flags = 0; slit__panel_layout(&q, &P2, q.view); rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, " f2 ") == 0, "no SLIT__FONT_KEY badges painted when Alt is up");

    /* Alt held shows underlines + keycap badges */
    CHECK(slit__panel_alt(&q, 1) == 1 && slit__panel_alt(&q, 1) == 0 && q.show_keys == 1, "Alt held toggles show_keys once");
    rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, "f0 #221e2c 2 \"&Mute\"") != 0, "explicit &Mute switches to SHOWPREFIX (2) when Alt is down");
    CHECK(strstr(rp2.log, "f0 #221e2c 9 \"Detach && Close\"") != 0, "escaped && button stays HIDEPREFIX | CENTER (9) when Alt is down");
    CHECK(strstr(rp2.log, "f2 #ffffff 8 \"M\"") != 0 && strstr(rp2.log, "f2 #ffffff 8 \"1\"") != 0 &&
          strstr(rp2.log, "f2 #ffffff 8 \"2\"") != 0 && strstr(rp2.log, "f2 #ffffff 8 \"A\"") != 0,
          "keycap badges painted with SLIT__FONT_KEY on focusable items");

    /* Alt+<key> activates focus move + hides hints */
    CHECK(slit__panel_key(&q, &P2, 'a', SLIT__M_ALT, &E) == 1 && q.focus == 8 && q.show_keys == 0 && E.kind == 0,
          "Alt+A focuses &Apply and clears hints");
    CHECK(slit__panel_key(&q, &P2, '1', SLIT__M_ALT, &E) == 1 && q.focus == 4, "Alt+1 focuses Detach && Close");
    CHECK(slit__panel_key(&q, &P2, 'Z', SLIT__M_ALT, &E) == 0, "unused Alt+Z passes through");
    CHECK(slit__panel_key(&q, &P2, SLIT__K_DOWN, SLIT__M_ALT, &E) == 0, "Alt+Down passes through");

    /* No badges shown while edit area is open */
    CHECK(slit__panel_edit_open(&q, &P2, 10) == 1 && slit__panel_alt(&q, 1) == 0 && q.show_keys == 0,
          "Alt ignored while editing text");
}

static void hscroll_and_both_bars(void) {
    /* 1. Wide fixed box triggers H scrollbar naturally (no_wrap=0) */
    rec_port rp2; slit__port P2 = rec_port_make(&rp2, 8, 20);
    slit__box b2[12]; slit__item it2[12]; wchar_t lbl2[512]; slit__frag fr2[32];
    memset(b2, 0, sizeof b2);
    b2[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"WideFixed", .len = 9, .width = 240 };
    b2[1] = (slit__box){ .kind = SLIT__BREAK };
    b2[2] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Row2", .len = 4, .width = 60 };
    slit__panel q; memset(&q, 0, sizeof q);
    q.box = b2; q.n = 3; q.items = it2; q.labels = lbl2; q.label_cap = 512;
    q.frags = fr2; q.frag_cap = 32; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 8, 0 };
    q.bar_w = 16; q.arrow_h = 16; q.min_thumb = 12; q.ring = 2; q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &P2, (slit__rect){ 0, 0, 200, 80 }), q.nfrag > 0), "wide fixed layout");
    CHECK(!q.has_bar && q.has_hbar && q.content_w == 240 && q.view_w == 200 && q.scroll_x == 0,
          "H bar only: has_bar=%d has_hbar=%d cw=%d vw=%d", q.has_bar, q.has_hbar, q.content_w, q.view_w);
    CHECK(press_release(&q, &P2, q.hsb.right.l + 2, q.hsb.right.t + 2, &E) == 1 && q.scroll_x == 16,
          "H right arrow steps scroll_x to 16: %d", q.scroll_x);
    CHECK(slit__panel_hwheel(&q, 2) == 1 && q.scroll_x == 40, "hwheel maxes scroll_x at 240-200=40: %d", q.scroll_x);
    rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, "text -36 0 196 20 ") != 0 && strstr(rp2.log, "fill 0 64 200 65 #e0d8ec\n") != 0,
          "scrolled content shifted by -40px and geometric H scrollbar divider drawn");
    CHECK(slit__panel_down(&q, &P2, q.hsb.thumb.l + 2, q.hsb.thumb.t + 2, &E) == 1 && q.drag == 2, "H thumb drag start");
    CHECK(slit__panel_move(&q, &P2, 0, q.hsb.thumb.t + 2, &E) == 1 && q.scroll_x == 0, "H thumb drag back to 0");
    CHECK(slit__panel_up(&q, &P2, 0, q.hsb.thumb.t + 2, &E) == 1 && q.drag == 0, "H thumb drag end");

    /* 2. no_wrap=1 with both V and H scrollbars, corner junction fill, and 2D Tab reveal */
    slit__box b3[20]; slit__item it3[20]; wchar_t lbl3[512]; slit__frag fr3[32];
    memset(b3, 0, sizeof b3);
    int k = 0;
    for (int row = 0; row < 5; row++) {
        b3[k++] = (slit__box){ .id = 10 + row, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Left", .len = 4, .width = 120 };
        b3[k++] = (slit__box){ .id = 20 + row, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"RightCol", .len = 8, .width = 160 };
        b3[k++] = (slit__box){ .kind = SLIT__BREAK };
    }
    memset(&q, 0, sizeof q);
    q.box = b3; q.n = k; q.items = it3; q.labels = lbl3; q.label_cap = 512;
    q.frags = fr3; q.frag_cap = 32; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 8, 0 };
    q.bar_w = 16; q.arrow_h = 16; q.min_thumb = 12; q.ring = 2; q.no_wrap = 1; q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &P2, (slit__rect){ 0, 0, 200, 100 }), q.nfrag > 0), "both bars layout");
    CHECK(q.has_bar && q.has_hbar && q.view_w == 184 && q.visible == 4 && q.content_w == 284,
          "both V and H bars: vw=%d vis=%d cw=%d", q.view_w, q.visible, q.content_w);
    CHECK(q.sb.bar.b == 84 && q.hsb.bar.r == 184, "bars stop cleanly at 16x16 corner junction");
    /* Click in the corner square triggers nothing */
    CHECK(slit__panel_down(&q, &P2, 190, 90, &E) == 0 && q.drag == 0 && q.focus == 0, "corner square ignores clicks");

    rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, "fill 184 84 200 100 #eeeaf4\n") != 0, "corner square filled with BG2");

    /* Shift+Tab wraps to last item (row 4, RightCol x=124..284, line 4) -> reveals both V and H */
    CHECK(slit__panel_key(&q, &P2, SLIT__K_TAB, SLIT__M_SHIFT, &E) == 1 && q.focus == 13, "Shift+Tab to last RightCol");
    CHECK(q.top == 1 && q.scroll_x == 100, "2D reveal sets top=1 and scroll_x=100: top=%d sx=%d", q.top, q.scroll_x);
    /* Tab wraps back to row 0 Left (x=0..120, line 0) -> reveals top=0, scroll_x=0 */
    CHECK(slit__panel_key(&q, &P2, SLIT__K_TAB, 0, &E) == 1 && q.focus == 0, "Tab wraps to row 0 Left");
    CHECK(q.top == 0 && q.scroll_x == 0, "2D reveal returns to top=0 and scroll_x=0: top=%d sx=%d", q.top, q.scroll_x);
}

static void alignment_and_frame(void) {
    rec_port rp2; slit__port P2 = rec_port_make(&rp2, 8, 20);
    static const wchar_t *const ch[] = { L"One" };
    slit__box b2[12]; slit__item it2[12]; wchar_t lbl2[512]; slit__frag fr2[32];
    memset(b2, 0, sizeof b2);
    int k = 0;
    b2[k++] = (slit__box){ .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Note", .len = 4, .width = 100 };
    b2[k++] = (slit__box){ .kind = SLIT__BREAK };
    b2[k++] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"OK", .len = 2, .width = 100 };
    b2[k++] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"LeftBtn", .len = 7, .flags = SLIT__BF_ALIGN_LEFT, .width = 100 };
    b2[k++] = (slit__box){ .kind = SLIT__BREAK };
    b2[k++] = (slit__box){ .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"RightTxt", .len = 8, .flags = SLIT__BF_ALIGN_RIGHT, .width = 100 };
    b2[k++] = (slit__box){ .id = 4, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_TAB, .text = L"Tab", .len = 3, .width = 80 };
    b2[k++] = (slit__box){ .id = 5, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_CHOICE, .choices = ch, .max = 0, .width = 80 };
    b2[k++] = (slit__box){ .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"CenterTxt", .len = 9, .flags = SLIT__BF_ALIGN_CENTER, .width = 100 };

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = b2; q.n = k; q.items = it2; q.labels = lbl2; q.label_cap = 512;
    q.frags = fr2; q.frag_cap = 32; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 };
    q.bar_w = 16; q.arrow_h = 16; q.min_thumb = 8; q.ring = 2; q.framed = 1; q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &P2, (slit__rect){ 0, 0, 320, 100 }), q.nfrag > 0), "align & frame layout");
    rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, " 4 \"Note\"") != 0, "plain text defaults left (ELLIPSIS=4)");
    CHECK(strstr(rp2.log, " 12 \"OK\"") != 0, "button defaults center (ELLIPSIS|CENTER=12)");
    CHECK(strstr(rp2.log, " 4 \"LeftBtn\"") != 0, "button honors ALIGN_LEFT (ELLIPSIS=4)");
    CHECK(strstr(rp2.log, " 20 \"RightTxt\"") != 0, "text honors ALIGN_RIGHT (ELLIPSIS|RIGHT=20)");
    CHECK(strstr(rp2.log, " 12 \"Tab\"") != 0 && strstr(rp2.log, " 12 \"One\"") != 0,
          "tab and choice default center without literal brackets");
    CHECK(strstr(rp2.log, " 12 \"CenterTxt\"") != 0, "text honors ALIGN_CENTER (ELLIPSIS|CENTER=12)");
    CHECK(strstr(rp2.log, "fill 0 0 320 1 #937fb0\nfill 0 99 320 100 #937fb0\n") != 0, "framed panel draws 1px outer LINE ring");
    slit__rect br;
    CHECK(slit__panel_box_rect(&q, 2, &br) == 1 && br.l == 0 && br.r == 100 && br.t == 20 && br.b == 40,
          "slit__panel_box_rect returns accurate client rect");

    /* Verify colored RANGE cells, KEY badge borders, and HEADING hairline divider */
    slit__box b4[8]; slit__item it4[8]; wchar_t lbl4[256]; slit__frag fr4[16];
    memset(b4, 0, sizeof b4);
    b4[0] = (slit__box){ .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Sec", .len = 3, .style = SLIT__S_HEADING, .width = 80 };
    b4[1] = (slit__box){ .kind = SLIT__BREAK };
    b4[2] = (slit__box){ .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"F2", .len = 2, .style = SLIT__S_KEY, .width = 40 };
    b4[3] = (slit__box){ .id = 9, .kind = SLIT__BOX, .behaviour = SLIT__B_RANGE, .min = 0, .max = 100, .value = 50 };
    memset(&q, 0, sizeof q);
    q.box = b4; q.n = 4; q.items = it4; q.labels = lbl4; q.label_cap = 256;
    q.frags = fr4; q.frag_cap = 16; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 };
    q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &P2, (slit__rect){ 0, 0, 240, 80 }), q.nfrag > 0), "polish layout");
    rec_port_clear(&rp2); slit__panel_paint(&q, &P2);
    CHECK(strstr(rp2.log, "fill 0 19 80 20 #e0d8ec\n") != 0, "heading draws bottom BG3 hairline");
    CHECK(strstr(rp2.log, "fill 0 20 40 40 #eeeaf4\n") != 0, "SLIT__S_KEY paints BG2 pill fill");
    CHECK(strstr(rp2.log, "#eeeaf4\n") != 0 && strstr(rp2.log, "#584576\n") != 0,
          "range draws unified 2-color BG2 track and ACCENT fill/marker");
}

static void tight_toolbar_and_rects(void) {
    rec_port rpt = { 0 }; slit__port Pt = rec_port_make(&rpt, 8, 20);
    slit__box bt[8]; slit__item itt[8]; wchar_t lblt[256]; slit__frag frt[32];
    memset(bt, 0, sizeof bt);
    bt[0] = (slit__box){ .id = 10, .index = 0, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Go", .len = 2 };
    bt[1] = (slit__box){ .id = 11, .index = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE, .text = L"On", .len = 2, .value = 0 };
    bt[2] = (slit__box){ .id = 12, .index = 0, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Find", .len = 4 };
    bt[3] = (slit__box){ .id = 0,  .index = 0, .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Sep", .len = 3 };
    bt[4] = (slit__box){ .id = 99, .index = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Tag", .len = 3 };
    bt[5] = (slit__box){ .id = 13, .index = 0, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Help", .len = 4 };

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = bt; q.n = 6; q.items = itt; q.labels = lblt; q.label_cap = 256;
    q.frags = frt; q.frag_cap = 32;
    q.tight = 1; q.look = &slit__look_light;
    slit__panel_init(&q);
    slit__panel_metrics(&q, 16, 12, 96, 0);
    CHECK(q.m.cell == 12 && q.m.tab == 0, "tight metrics clear tab stop while keeping cell: cell=%d tab=%d", q.m.cell, q.m.tab);

    /* Wide 1-row toolbar: boxes pack strictly by m.gap (4 px), without 12 px rounding or 48 px tab snaps */
    CHECK((slit__panel_layout(&q, &Pt, (slit__rect){ 0, 0, 400, 40 }), q.nfrag > 0), "tight wide layout");
    CHECK(frt[0].r.l == 0 && frt[0].r.r == 28 && frt[1].r.l == 32 && frt[1].r.r == 76 &&
          frt[2].r.l == 80 && frt[2].r.r == 124,
          "tight packing separates by 4px gap: [%d..%d] [%d..%d] [%d..%d]",
          frt[0].r.l, frt[0].r.r, frt[1].r.l, frt[1].r.r, frt[2].r.l, frt[2].r.r);
    bt[1].value = 1;
    CHECK((slit__panel_layout(&q, &Pt, (slit__rect){ 0, 0, 400, 40 }), q.nfrag > 0) && frt[2].r.l == 80,
          "tight toggle keeps anti-jitter presize offset: %d", frt[2].r.l);

    /* 1-row wrapped toolbar (visible == 1): wheel steps by 1 line and short scrollbar stays usable */
    CHECK((slit__panel_layout(&q, &Pt, (slit__rect){ 0, 0, 96, 30 }), q.nfrag > 0), "1-row wrapped layout");
    CHECK(q.visible == 1 && q.lines >= 3 && q.has_bar, "1-row wraps into %d lines with bar", q.lines);
    CHECK(q.sb.up.t >= q.content.t && q.sb.up.b == q.sb.down.t && q.sb.down.b <= q.content.b &&
          q.sb.up.b - q.sb.up.t > 0 && q.sb.down.b - q.sb.down.t > 0,
          "1-row scrollbar arrows stay inside content");
    CHECK(slit__panel_wheel(&q, -1) && q.top == 1 && slit__panel_wheel(&q, -1) && q.top == 2,
          "1-row wheel down steps one row at a time: top=%d", q.top);
    CHECK(slit__panel_wheel(&q, 1) && q.top == 1 && slit__panel_wheel(&q, 1) && q.top == 0,
          "1-row wheel up steps one row at a time: top=%d", q.top);
    CHECK(press_release(&q, &Pt, q.sb.down.l + 2, q.sb.down.t + 2, &E) && q.top == 1 &&
          press_release(&q, &Pt, q.sb.up.l + 2, q.sb.up.t + 2, &E) && q.top == 0,
          "1-row scrollbar arrow clicks step line by line");
    rec_port_clear(&rpt); slit__panel_paint(&q, &Pt);
    CHECK(rpt.log[0] != 0, "1-row paint succeeds");

    /* visible == 2 steps by 2 lines per notch */
    q.top = 0;
    CHECK((slit__panel_layout(&q, &Pt, (slit__rect){ 0, 0, 96, 52 }), q.nfrag > 0) && q.visible == 2 && q.lines >= 4,
          "2-row layout: vis=%d lines=%d", q.visible, q.lines);
    CHECK(slit__panel_wheel(&q, -1) && q.top == 2, "2-row wheel steps by 2: top=%d", q.top);

    /* Box rect lookup: visible filtering, B_NONE id rules, and clipping against scrollbar/scroll_x */
    slit__rect br;
    q.top = 0;
    CHECK((slit__panel_layout(&q, &Pt, (slit__rect){ 0, 0, 96, 30 }), q.nfrag > 0), "rect query layout");
    CHECK(slit__panel_find_box_rect(&q, 10, 0, &br) == 1 && br.l == q.content.l && br.t == q.content.t && br.r <= q.sb.bar.l,
          "visible box 10 rect returned in client coords");
    CHECK(slit__panel_find_box_rect(&q, 11, 2, &br) == 0, "off-screen row returns 0 before scroll");
    CHECK(slit__panel_wheel(&q, -1) && q.top == 1 && slit__panel_find_box_rect(&q, 11, 2, &br) == 1 && slit__panel_find_box_rect(&q, 10, 0, &br) == 0,
          "scrolled-into-view box 11 found, scrolled-off box 10 hidden");
    CHECK(slit__panel_find_box_rect(&q, 0, 0, &br) == 0, "B_NONE id=0 ignored in find_box_rect");
    CHECK(slit__panel_find_box_rect(&q, 999, 0, &br) == 0, "unknown id returns 0");

    /* Non-zero id B_NONE + horizontal clipping */
    q.no_wrap = 1; q.top = 0; q.scroll_x = 0;
    CHECK((slit__panel_layout(&q, &Pt, (slit__rect){ 0, 0, 220, 48 }), q.nfrag > 0) && q.has_hbar, "hscroll rect layout");
    CHECK(slit__panel_find_box_rect(&q, 99, 1, &br) == 1 && br.r <= q.content.r, "non-zero B_NONE box rect found and clipped");
    q.scroll_x = 12;
    CHECK(slit__panel_find_box_rect(&q, 10, 0, &br) == 1 && br.l == q.content.l && br.r == q.content.l + 16,
          "partially scrolled box rect clipped at left edge: %d..%d", br.l, br.r);
}

static void menu_single_dividers(void) {
    rec_port rpm = { 0 }; slit__port Pm = rec_port_make(&rpm, 8, 20);
    slit__box bm[6]; slit__item itm[6]; wchar_t lblm[128]; slit__frag frm[16];
    memset(bm, 0, sizeof bm);
    bm[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"New", .len = 3, .width = 100 };
    bm[1] = (slit__box){ .kind = SLIT__BREAK };
    bm[2] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Open", .len = 4, .width = 100 };
    bm[3] = (slit__box){ .kind = SLIT__BREAK };
    bm[4] = (slit__box){ .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Close", .len = 5, .width = 100 };

    /* Framed popup menu: single 1px BG3 divider between rows, no 4-sided row borders, no bottom seam on last row */
    slit__panel q; memset(&q, 0, sizeof q);
    q.box = bm; q.n = 5; q.items = itm; q.labels = lblm; q.label_cap = 128;
    q.frags = frm; q.frag_cap = 16; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 };
    q.framed = 1; q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &Pm, (slit__rect){ 0, 0, 100, 60 }), q.nfrag > 0), "framed menu layout");
    q.focus = -1;
    rec_port_clear(&rpm); slit__panel_paint(&q, &Pm);
    CHECK(strstr(rpm.log, "fill 0 19 100 20 #937fb0\n") == 0 && strstr(rpm.log, "fill 0 20 100 21 #937fb0\n") == 0,
          "menu rows do not draw double LINE borders between rows");
    CHECK(strstr(rpm.log, "fill 0 19 100 20 #e0d8ec\n") != 0 && strstr(rpm.log, "fill 0 39 100 40 #e0d8ec\n") != 0,
          "menu rows draw single 1px BG3 divider between rows");
    CHECK(strstr(rpm.log, "fill 0 20 100 21 #e0d8ec\n") == 0 && strstr(rpm.log, "fill 0 59 100 60 #e0d8ec\n") == 0,
          "no adjacent second divider and no divider after last row");

    /* Non-framed compact stacked buttons at line_h=21 keep vy=1 separation so borders never double */
    q.framed = 0; q.m.line_h = 21;
    CHECK((slit__panel_layout(&q, &Pm, (slit__rect){ 0, 0, 100, 64 }), q.nfrag > 0), "compact stacked layout");
    q.focus = -1;
    rec_port_clear(&rpm); slit__panel_paint(&q, &Pm);
    CHECK(strstr(rpm.log, "fill 0 19 100 20 #937fb0\n") != 0 && strstr(rpm.log, "fill 0 22 100 23 #937fb0\n") != 0 &&
          strstr(rpm.log, "fill 0 20 100 21 #937fb0\n") == 0 && strstr(rpm.log, "fill 0 21 100 22 #937fb0\n") == 0,
          "compact line_h=21 separates adjacent button borders by 2px gap");
}

static void toggle_radio_affordance(void) {
    rec_port rpa = { 0 }; slit__port Pa = rec_port_make(&rpa, 8, 20);
    slit__box ba[10]; slit__item ita[10]; wchar_t lbla[256]; slit__frag fra[16];
    memset(ba, 0, sizeof ba);
    ba[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE, .text = L"Mute", .len = 4, .value = 0, .width = 120 };
    ba[1] = (slit__box){ .kind = SLIT__BREAK };
    ba[2] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE, .text = L"Mute", .len = 4, .value = 1, .width = 120 };
    ba[3] = (slit__box){ .kind = SLIT__BREAK };
    ba[4] = (slit__box){ .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_PICK, .form = SLIT__PICK_RADIO, .group = 1, .text = L"Opt", .len = 3, .value = 1, .width = 120 };
    ba[5] = (slit__box){ .kind = SLIT__BREAK };
    ba[6] = (slit__box){ .id = 4, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE, .text = L"Mute", .len = 4, .flags = SLIT__BF_DISABLED, .width = 120 };
    ba[7] = (slit__box){ .kind = SLIT__BREAK };
    ba[8] = (slit__box){ .id = 5, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE, .value = 0 };

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = ba; q.n = 9; q.items = ita; q.labels = lbla; q.label_cap = 256;
    q.frags = fra; q.frag_cap = 16; q.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 };
    q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &Pa, (slit__rect){ 0, 0, 160, 120 }), q.nfrag > 0), "affordance layout");
    q.focus = -1;
    rec_port_clear(&rpa); slit__panel_paint(&q, &Pa);
    CHECK(strstr(rpa.log, "text 4 0 12 20 f0 #937fb0 8 \"\xE2\x96\xA1\"") != 0 &&
          strstr(rpa.log, "text 4 20 12 40 f0 #584576 8 \"\xE2\x96\xA0\"") != 0 &&
          strstr(rpa.log, "text 4 40 12 60 f0 #584576 8 \"\xE2\x97\x8F\"") != 0 &&
          strstr(rpa.log, "text 4 80 12 100 f0 #937fb0 8 \"\xE2\x96\xA1\"") != 0,
          "toggle/radio paint filled/hollow geometric indicators with accent vs line color");
    CHECK(strstr(rpa.log, "fill 4 18 52 19 #584576\n") != 0 &&
          strstr(rpa.log, "fill 4 38 52 39 #584576\n") != 0 &&
          strstr(rpa.log, "fill 4 58 44 59 #584576\n") != 0,
          "enabled idle toggles and radios with labels draw 1px link-style accent underline");
    CHECK(strstr(rpa.log, "fill 4 78") == 0, "disabled toggle omits accent link underline");
    CHECK(strstr(rpa.log, "fill 4 98") == 0, "label-less toggle omits accent link underline");
}

static void inline_edit_and_clipping(void) {
    rec_port rpi = { 0 }; slit__port Pi = rec_port_make(&rpi, 8, 16);
    static wchar_t sbuf[32] = L"inline-text";
    static wchar_t mbuf[64] = L"line1\r\nline2";
    slit__box bi[8]; slit__item iti[8]; wchar_t lbli[256]; slit__frag fri[16];
    memset(bi, 0, sizeof bi);
    bi[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"OK", .len = 2 };
    bi[1] = (slit__box){ .kind = SLIT__BREAK };
    bi[2] = (slit__box){ .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Field", .len = 5 };
    bi[3] = (slit__box){ .id = 10, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = sbuf, .cap = 32, .flags = SLIT__BF_EDIT_INLINE };
    bi[4] = (slit__box){ .kind = SLIT__BREAK };
    bi[5] = (slit__box){ .id = 11, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = mbuf, .cap = 64,
                         .flags = SLIT__BF_MULTILINE | SLIT__BF_EDIT_INLINE | SLIT__BF_EDIT_NOWRAP, .width = 160 };

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = bi; q.n = 6; q.items = iti; q.labels = lbli; q.label_cap = 256;
    q.frags = fri; q.frag_cap = 16;
    q.edit_lines = 1; q.multi_lines = 4; q.docked_edit = 1; q.look = &slit__look_light;
    q.status = L"Status text"; q.status_len = 11;
    slit__panel_init(&q);
    slit__panel_metrics(&q, 16, 12, 96, 0); /* line_h=22, pad=6, ring=2, pad_x=6, pad_y=4 */

    CHECK((slit__panel_layout(&q, &Pi, (slit__rect){ 0, 0, 300, 180 }), q.nfrag > 0), "inline edit layout");
    /* 1. Status bar text height is line_h - 2*ring = 18 >= text_h (not clipped to 10 px!) */
    rec_port_clear(&rpi); slit__panel_paint(&q, &Pi);
    CHECK(strstr(rpi.log, "text 6 160 294 178 f0 #595066 4 \"Status text\"") != 0,
          "compact status text uses full unclipped 18px line height");

    /* 2. Single-line inline edit opens directly over its box without touching bottom edit_area */
    slit__rect br; CHECK(slit__panel_box_rect(&q, 3, &br) == 1, "inline box rect");
    rec_port_clear(&rpi);
    CHECK(slit__panel_edit_open(&q, &Pi, 3) == 1 && q.editing == 3, "open single-line inline edit");
    CHECK(q.edit_area.b - q.edit_area.t == 22 && q.edit_box.l == br.l && q.edit_box.t == br.t &&
          q.edit_box.r == br.r && q.edit_box.b == br.b,
          "inline edit preserves bottom status bar and anchors edit_box to control rect");
    CHECK(rpi.edit[0] != 0 && strstr(rpi.log, " 0 \"inline-text\"") != 0,
          "inline single-line edit passes unclipped rect and nowrap=0 flags: %s", rpi.log);
    rec_port_clear(&rpi); slit__panel_paint(&q, &Pi);
    CHECK(strstr(rpi.log, " \"Status text\"") != 0, "bottom bar remains idle status during inline edit");
    /* Click outside inline edit_box commits and closes; click inside keeps open */
    CHECK(press_release(&q, &Pi, (q.edit_box.l + q.edit_box.r) / 2, (q.edit_box.t + q.edit_box.b) / 2, &E) == 0 &&
          q.editing == 3, "click inside inline edit stays open");
    memcpy(rpi.edit, L"changed", 8 * sizeof *rpi.edit);
    CHECK(press_release(&q, &Pi, 10, 10, &E) == 1 && E.kind == SLIT__B_EDIT && q.editing < 0,
          "click outside inline edit commits");

    /* 3. Multiline inline edit honors NOWRAP flag and propagates flag updates on relayout */
    rec_port_clear(&rpi);
    CHECK(slit__panel_edit_open(&q, &Pi, 5) == 1 && q.editing == 5, "open multiline inline edit");
    CHECK(q.edit_area.b - q.edit_area.t == 22 && q.edit_box.t == br.t + 22 &&
          q.edit_box.b <= q.content.b && strstr(rpi.log, " 3 \"line1\r\nline2\"") != 0,
          "inline multiline opens inside content with MULTILINE|NOWRAP (3): %s", rpi.log);
    bi[5].flags &= ~SLIT__BF_EDIT_NOWRAP;
    rec_port_clear(&rpi);
    CHECK((slit__panel_layout(&q, &Pi, q.view), q.nfrag > 0) && strstr(rpi.log, " 1 \"\"") != 0,
          "toggling NOWRAP off updates edit flags live to MULTILINE (1)");
    slit__panel_edit_end(&q, &Pi, 0, &E);

    /* 4. Default is in-place; EDIT_DOCKED / docked_edit opts into bottom bar, EDIT_INLINE overrides */
    bi[3].flags = 0; q.edit_lines = 1; q.docked_edit = 0;
    CHECK((slit__panel_layout(&q, &Pi, q.view), q.nfrag > 0) && slit__panel_edit_open(&q, &Pi, 3) == 1 &&
          q.edit_box.t < q.edit_area.t, "plain panel EDIT opens in place by default");
    slit__panel_edit_end(&q, &Pi, 0, &E);

    bi[3].flags = SLIT__BF_EDIT_DOCKED;
    CHECK((slit__panel_layout(&q, &Pi, q.view), q.nfrag > 0) && slit__panel_edit_open(&q, &Pi, 3) == 1 &&
          q.edit_box.t == q.edit_area.t, "SLIT__BF_EDIT_DOCKED opens in bottom bar");
    slit__panel_edit_end(&q, &Pi, 0, &E);

    bi[3].flags = 0; q.docked_edit = 1;
    CHECK((slit__panel_layout(&q, &Pi, q.view), q.nfrag > 0) && slit__panel_edit_open(&q, &Pi, 3) == 1 &&
          q.edit_box.t == q.edit_area.t, "window docked_edit=1 opens in bottom bar");
    slit__panel_edit_end(&q, &Pi, 0, &E);

    bi[3].flags = SLIT__BF_EDIT_INLINE;
    CHECK((slit__panel_layout(&q, &Pi, q.view), q.nfrag > 0) && slit__panel_edit_open(&q, &Pi, 3) == 1 &&
          q.edit_box.t < q.edit_area.t, "SLIT__BF_EDIT_INLINE overrides docked_edit");
    slit__panel_edit_end(&q, &Pi, 0, &E);

    bi[3].flags = 0; q.edit_lines = 0; q.docked_edit = 1;
    CHECK((slit__panel_layout(&q, &Pi, q.view), q.nfrag > 0) && slit__panel_edit_open(&q, &Pi, 3) == 1 &&
          q.edit_box.t < q.edit_area.t, "edit_lines == 0 opens in place even with docked_edit");
}

static void arrow_nav_and_multiline_chrome(void) {
    rec_port rpn = { 0 }; slit__port Pn = rec_port_make(&rpn, 8, 16);
    slit__box bn[10]; slit__item itn[10]; wchar_t lbln[256]; slit__frag frn[16];
    static wchar_t ebuf[64] = L"a\r\nb", dbuf[64] = L"dock1\r\ndock2";
    memset(bn, 0, sizeof bn);
    bn[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"One", .len = 3 };
    bn[1] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Two", .len = 3 };
    bn[2] = (slit__box){ .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE, .text = L"Flag", .len = 4 };
    bn[3] = (slit__box){ .kind = SLIT__BREAK };
    bn[4] = (slit__box){ .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Note", .len = 4 };
    bn[5] = (slit__box){ .id = 4, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = ebuf, .cap = 64,
                         .flags = SLIT__BF_MULTILINE | SLIT__BF_EDIT_INLINE, .width = 160 };
    bn[6] = (slit__box){ .kind = SLIT__BREAK };
    bn[7] = (slit__box){ .kind = SLIT__BOX, .behaviour = SLIT__B_NONE, .text = L"Dock", .len = 4 };
    bn[8] = (slit__box){ .id = 5, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = dbuf, .cap = 64,
                         .flags = SLIT__BF_MULTILINE };

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = bn; q.n = 9; q.items = itn; q.labels = lbln; q.label_cap = 256;
    q.frags = frn; q.frag_cap = 16;
    q.edit_lines = 1; q.multi_lines = 5; q.look = &slit__look_light; q.unicode = 1;
    slit__panel_init(&q);
    slit__panel_metrics(&q, 16, 12, 96, 0);
    CHECK((slit__panel_layout(&q, &Pn, (slit__rect){ 0, 0, 320, 240 }), q.nfrag > 0), "arrow/chrome layout");

    /* 1. Left/Right move between PRESS/TOGGLE/EDIT, PgUp/PgDn pass through when unscrollable */
    CHECK(q.focus == 0, "starts on One");
    CHECK(slit__panel_key(&q, &Pn, SLIT__K_RIGHT, 0, &E) == 1 && E.kind == 0 && q.focus == 1, "Right moves to Two");
    CHECK(slit__panel_key(&q, &Pn, SLIT__K_RIGHT, 0, &E) == 1 && E.kind == 0 && q.focus == 2, "Right moves to Toggle");
    CHECK(slit__panel_key(&q, &Pn, SLIT__K_LEFT, 0, &E) == 1 && q.focus == 1, "Left moves back to Two");
    CHECK(slit__panel_key(&q, &Pn, SLIT__K_LEFT, 0, &E) == 1 && q.focus == 0, "Left moves back to One");
    CHECK(slit__panel_key(&q, &Pn, SLIT__K_LEFT, 0, &E) == 1 && q.focus == 8, "Left wraps to Dock edit");
    CHECK(slit__panel_key(&q, &Pn, SLIT__K_PGDN, 0, &E) == 0 && slit__panel_key(&q, &Pn, SLIT__K_PGUP, 0, &E) == 0 &&
          slit__panel_key(&q, &Pn, SLIT__K_HOME, 0, &E) == 0 && slit__panel_key(&q, &Pn, SLIT__K_END, 0, &E) == 0,
          "non-scrollable panel leaves PgUp/PgDn/Home/End unconsumed for host WndProc");

    /* 2. Inline multiline chrome: cursor hints, move, resize, clamp, OK/Cancel */
    CHECK(slit__panel_edit_open(&q, &Pn, 5) == 1 && q.edit_hdr.r > q.edit_hdr.l &&
          q.edit_ok.r > q.edit_ok.l && q.edit_cancel.r > q.edit_cancel.l && q.edit_grip.r > q.edit_grip.l,
          "inline multiline shows header, OK, Cancel, and resize grip");
    CHECK(slit__panel_edit_cursor(&q, q.edit_hdr.l + 6, q.edit_hdr.t + 4) == 1, "header cursor is move");
    CHECK(slit__panel_edit_cursor(&q, q.edit_ok.l + 4, q.edit_ok.t + 4) == 0 &&
          slit__panel_edit_cursor(&q, q.edit_cancel.l + 4, q.edit_cancel.t + 4) == 0, "button cursor is arrow");
    CHECK(slit__panel_edit_cursor(&q, q.edit_grip.l + 4, q.edit_grip.t + 2) == 4, "grip cursor is NWSE");
    CHECK(slit__panel_edit_cursor(&q, q.edit_box.r - 3, q.edit_hdr.b + 10) == 2, "right edge cursor is WE");
    CHECK(slit__panel_edit_cursor(&q, q.edit_box.l + 20, q.edit_box.b - 3) == 3, "bottom edge cursor is NS");

    int orig_l = q.edit_box.l, orig_t = q.edit_box.t;
    int hx = q.edit_hdr.l + 8, hy = q.edit_hdr.t + 8;
    CHECK(slit__panel_down(&q, &Pn, hx, hy, &E) == 1 && q.drag == 4, "down on header starts move drag");
    CHECK(slit__panel_move(&q, &Pn, hx + 25, hy + 18, &E) == 1 && q.edit_box.l == orig_l + 25 && q.edit_box.t == orig_t + 18,
          "move drag shifts inline edit_box: l=%d t=%d", q.edit_box.l, q.edit_box.t);
    CHECK(slit__panel_up(&q, &Pn, hx + 25, hy + 18, &E) == 1 && q.drag == 0 && q.edit_custom, "up finishes move");

    int gx = q.edit_grip.l + 4, gy = q.edit_grip.t + 4;
    int ow = q.edit_box.r - q.edit_box.l, oh = q.edit_box.b - q.edit_box.t;
    CHECK(slit__panel_down(&q, &Pn, gx, gy, &E) == 1 && q.drag == 5 && q.edit_drag_mode == 6, "grip starts NWSE resize");
    CHECK(slit__panel_move(&q, &Pn, gx + 20, gy + 24, &E) == 1 &&
          (q.edit_box.r - q.edit_box.l) == ow + 20 && (q.edit_box.b - q.edit_box.t) == oh + 24,
          "grip drag grows inline editor");
    CHECK(slit__panel_up(&q, &Pn, gx + 20, gy + 24, &E) == 1 && q.drag == 0, "up finishes resize");

    /* Shrinking parent window clamps custom rect completely inside content */
    CHECK((slit__panel_layout(&q, &Pn, (slit__rect){ 0, 0, 180, 130 }), q.nfrag > 0), "shrink parent while inline multiline open");
    CHECK(q.editing == 5 && q.edit_box.l >= q.content.l && q.edit_box.t >= q.content.t &&
          q.edit_box.r <= q.content.r && q.edit_box.b <= q.content.b &&
          q.edit_user.r <= q.content.r && q.edit_user.b <= q.content.b,
          "shrunk parent clamps inline editor inside bounds: box=%d..%d,%d..%d content=%d..%d,%d..%d",
          q.edit_box.l, q.edit_box.r, q.edit_box.t, q.edit_box.b, q.content.l, q.content.r, q.content.t, q.content.b);

    /* Cancel button discards edits, OK button commits */
    CHECK((slit__panel_layout(&q, &Pn, (slit__rect){ 0, 0, 320, 240 }), q.nfrag > 0), "restore parent size");
    memcpy(rpn.edit, L"discarded", 10 * sizeof *rpn.edit);
    CHECK(slit__panel_down(&q, &Pn, q.edit_cancel.l + 4, q.edit_cancel.t + 4, &E) == 1 && q.edit_btn_press == 2, "press X");
    CHECK(slit__panel_up(&q, &Pn, q.edit_cancel.l + 4, q.edit_cancel.t + 4, &E) == 1 && E.kind == 0 && q.editing < 0 && ebuf[0] == L'a',
          "X button cancels without modifying buffer");

    CHECK(slit__panel_edit_open(&q, &Pn, 5) == 1, "reopen inline multiline");
    memcpy(rpn.edit, L"committed", 10 * sizeof *rpn.edit);
    CHECK(press_release(&q, &Pn, q.edit_ok.l + 4, q.edit_ok.t + 4, &E) == 1 &&
          E.kind == SLIT__B_EDIT && E.id == 4 && ebuf[0] == L'c' && q.editing < 0,
          "OK button commits and closes");

    /* 3. Docked multiline chrome: vertical resize drag & Cancel button */
    q.docked_edit = 1;
    CHECK(slit__panel_edit_open(&q, &Pn, 8) == 1 && q.edit_hdr.r > q.edit_hdr.l, "docked multiline shows header");
    CHECK(slit__panel_edit_cursor(&q, q.edit_hdr.l + 6, q.edit_hdr.t + 4) == 3, "docked header cursor is NS");
    int dh = q.edit_area.b - q.edit_area.t;
    hx = q.edit_hdr.l + 6; hy = q.edit_hdr.t + 4;
    CHECK(slit__panel_down(&q, &Pn, hx, hy, &E) == 1 && q.drag == 5 && q.edit_drag_mode == 8, "down starts docked NS drag");
    CHECK(slit__panel_move(&q, &Pn, hx, hy - 30, &E) == 1 && (q.edit_area.b - q.edit_area.t) == dh + 30 && q.edit_dock_h == dh + 30,
          "dragging docked header up grows edit_area: h=%d", q.edit_area.b - q.edit_area.t);
    CHECK(slit__panel_up(&q, &Pn, hx, hy - 30, &E) == 1 && q.drag == 0, "up ends docked resize");
    CHECK((slit__panel_layout(&q, &Pn, (slit__rect){ 0, 0, 200, 90 }), q.nfrag > 0) &&
          q.edit_area.t >= q.view.t && q.edit_area.b <= q.view.b,
          "shrunk parent clamps docked multiline height safely");
    CHECK(press_release(&q, &Pn, q.edit_cancel.l + 4, q.edit_cancel.t + 4, &E) == 1 && E.kind == 0 && q.editing < 0,
          "docked X closes edit");
}

static void meter_live_edit_and_placeholder(void) {
    rec_port rpn; slit__port Pn = rec_port_make(&rpn, 8, 20);
    slit__box bn[10]; slit__item itn[10]; wchar_t lbn[512]; slit__frag frn[24];
    memset(bn, 0, sizeof bn);
    wchar_t live_buf[32] = L"", commit_buf[32] = L"stay";
    bn[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .text = L"Type filter...",
                         .len = 14, .buf = live_buf, .cap = 32, .flags = SLIT__BF_EDIT_LIVE };
    bn[1] = (slit__box){ .kind = SLIT__BREAK };
    bn[2] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_METER, .text = L"50% busy",
                         .len = 8, .style = SLIT__S_SUCCESS, .value = 50, .max = 100, .width = 160 };
    bn[3] = (slit__box){ .kind = SLIT__BREAK };
    bn[4] = (slit__box){ .id = 3, .kind = SLIT__BOX, .behaviour = SLIT__B_METER, .text = L"Working...",
                         .len = 10, .style = SLIT__S_WARN, .value = 20, .max = 0, .width = 160 };
    bn[5] = (slit__box){ .kind = SLIT__BREAK };
    bn[6] = (slit__box){ .id = 4, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT,
                         .buf = commit_buf, .cap = 32 };

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = bn; q.n = 7; q.items = itn; q.labels = lbn; q.label_cap = 512; q.frags = frn; q.frag_cap = 24;
    slit__panel_metrics(&q, 16, 8, 96, 1);
    q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &Pn, (slit__rect){ 0, 0, 320, 240 }), q.nfrag > 0), "meter/live layout ok");

    /* Tab skips both read-only meters (2, 4) and lands directly on second EDIT box (6) */
    slit__event E;
    CHECK(slit__panel_key(&q, &Pn, SLIT__K_TAB, 0, &E) == 1 && q.focus == 6,
          "Tab skips SLIT__B_METER boxes: focus=%d", q.focus);

    /* Paint checks: placeholder renders in MUTED color, meter draws fill + dual-clip + clip restore */
    rec_port_clear(&rpn);
    slit__panel_paint(&q, &Pn);
    CHECK(strstr(rpn.log, "\"Type filter...\"") != 0 && strstr(rpn.log, "#595066") != 0,
          "empty EDIT renders placeholder text in MUTED: %s", rpn.log);
    char expected_fill[16];
    snprintf(expected_fill, sizeof expected_fill, "#%06x", slit__look_light.c[SLIT__C_SUCCESS]);
    CHECK(strstr(rpn.log, expected_fill) != 0 && strstr(rpn.log, "clip none\nclip ") != 0,
          "SUCCESS meter draws fill + clipped text + restores content clip: %s", rpn.log);
    CHECK(strstr(rpn.log, "\"Working...\"") != 0, "indeterminate meter renders label");

    /* Live edit delivers EN_CHANGE event (value == 1) while staying open; non-live edit ignores live call */
    CHECK(slit__panel_edit_open(&q, &Pn, 0) == 1 && q.editing == 0, "open live edit box");
    CHECK(slit__panel_edit_live(&q, L"rubra", 5, &E) == 1 && E.kind == SLIT__B_EDIT &&
          E.id == 1 && E.value == 1 && q.editing == 0 && live_buf[0] == L'r' && live_buf[4] == L'a' && live_buf[5] == 0,
          "live edit keeps editing open and sets value=1");
    CHECK(slit__panel_edit_open(&q, &Pn, 6) == 1 && q.editing == 6, "open non-live edit box");
    CHECK(slit__panel_edit_live(&q, L"nope", 4, &E) == 0 && E.kind == 0 && commit_buf[0] == L's',
          "non-live edit ignores slit__panel_edit_live");
}

static void masked_edit(void) {
    rec_port rpm; slit__port Pm = rec_port_make(&rpm, 8, 20);
    wchar_t pw[32] = L"hunter2";
    slit__box bm[2] = {
        { .id = 50, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .text = L"Password", .len = 8,
          .flags = SLIT__BF_EDIT_MASKED | SLIT__BF_EDIT_LIVE, .buf = pw, .cap = 32 },
        { .id = 51, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"OK", .len = 2 },
    };
    slit__item itm[2]; wchar_t lbm[256]; slit__frag frm[8];
    slit__panel q; memset(&q, 0, sizeof q);
    q.box = bm; q.n = 2; q.items = itm; q.labels = lbm; q.label_cap = 256; q.frags = frm; q.frag_cap = 8;
    q.edit_lines = 1;
    slit__panel_metrics(&q, 16, 8, 96, 1);
    q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &Pm, (slit__rect){ 0, 0, 320, 160 }), q.nfrag > 0), "masked edit layout ok");

    rec_port_clear(&rpm);
    slit__panel_paint(&q, &Pm);
    CHECK(strstr(rpm.log, "hunter2") == 0 && strstr(rpm.log, "\"\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\"") != 0,
          "closed masked EDIT paints bullets and leaks no plaintext: %s", rpm.log);
    CHECK(strstr(rpm.log, "\"Enter: edit\"") != 0, "closed focused EDIT shows Enter: edit hint");

    rec_port_clear(&rpm);
    CHECK(slit__panel_edit_open(&q, &Pm, 0) == 1 && q.editing == 0, "open masked EDIT");
    char want_flag[32];
    snprintf(want_flag, sizeof want_flag, " %u \"hunter2\"", (unsigned)SLIT__EDIT_MASKED);
    CHECK(strstr(rpm.log, want_flag) != 0, "edit_open receives SLIT__EDIT_MASKED flag: %s", rpm.log);
    rec_port_clear(&rpm);
    slit__panel_paint(&q, &Pm);
    CHECK(strstr(rpm.log, "\"Enter: edit\"") == 0, "open inline EDIT hides Enter: edit hint");

    slit__event E;
    CHECK(slit__panel_edit_live(&q, L"newpass!", 8, &E) == 1 && E.kind == SLIT__B_EDIT && E.value == 1,
          "live update on masked EDIT emits event");
    CHECK(pw[0] == L'n' && pw[7] == L'!' && pw[8] == 0, "live update preserves plain UTF-16 in buf");

    memcpy(rpm.edit, L"finalpw", 8 * sizeof *rpm.edit);
    CHECK(slit__panel_edit_end(&q, &Pm, 1, &E) == 1 && E.kind == SLIT__B_EDIT && E.value == 0 &&
          pw[0] == L'f' && pw[6] == L'w' && pw[7] == 0, "commit preserves plain UTF-16 in buf");

    CHECK((slit__panel_layout(&q, &Pm, (slit__rect){ 0, 0, 320, 160 }), q.nfrag > 0), "masked relayout after commit");
    rec_port_clear(&rpm);
    slit__panel_paint(&q, &Pm);
    CHECK(strstr(rpm.log, "finalpw") == 0 && strstr(rpm.log, "\"\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\"") != 0,
          "repainted masked EDIT after commit stays masked: %s", rpm.log);
    CHECK(strstr(rpm.log, "\"Enter: edit\"") != 0, "Enter: edit hint returns after closing inline EDIT");
}

static void unified_bar_slider(void) {
    rec_port rps; slit__port Ps = rec_port_make(&rps, 8, 20);
    slit__box bs[4]; slit__item its[4]; wchar_t lbs[256]; slit__frag frs[16];
    memset(bs, 0, sizeof bs);
    bs[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_RANGE,
                         .text = L"50%", .len = 3, .min = 0, .max = 100, .step = 10, .value = 50, .width = 160 };
    bs[1] = (slit__box){ .kind = SLIT__BREAK };
    bs[2] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_RANGE,
                         .min = 0, .max = 100, .step = 10, .value = 0, .width = 160 };
    bs[3] = (slit__box){ .kind = SLIT__BREAK };
    bs[0].name = bs[2].name = L"Level"; bs[0].name_len = bs[2].name_len = 5;     /* a nameless one would be marked */

    slit__panel q; memset(&q, 0, sizeof q);
    q.box = bs; q.n = 4; q.items = its; q.labels = lbs; q.label_cap = 256; q.frags = frs; q.frag_cap = 16;
    slit__panel_metrics(&q, 16, 8, 96, 1);
    q.look = &slit__look_light;
    slit__panel_init(&q);
    CHECK((slit__panel_layout(&q, &Ps, (slit__rect){ 0, 0, 320, 160 }), q.nfrag > 0), "slider layout ok");

    slit__rect b0 = { 0 };
    CHECK(slit__panel_box_rect(&q, 0, &b0), "slider 0 rect");
    int bh = b0.b - b0.t;
    int vy = (bh >= 24) ? 2 : (bh >= 21 ? 1 : 0);
    int br_t = b0.t + vy, br_b = b0.b - vy;
    int dy = (br_b - br_t >= 20) ? 3 : ((br_b - br_t >= 12) ? 2 : 0);
    char want_track[64], want_mark_t[32], want_mark_b[32];
    snprintf(want_track, sizeof want_track, "fill %d %d %d %d #%06x", b0.l, br_t + dy, b0.r, br_b - dy,
             slit__look_light.c[SLIT__C_BG2]);
    snprintf(want_mark_t, sizeof want_mark_t, " %d ", br_t);
    snprintf(want_mark_b, sizeof want_mark_b, " %d #%06x", br_b, slit__look_light.c[SLIT__C_ACCENT]);

    rec_port_clear(&rps);
    slit__panel_paint(&q, &Ps);
    CHECK(strstr(rps.log, want_track) != 0, "slider draws inset BG2 track: %s", want_track);
    CHECK(dy > 0 && strstr(rps.log, want_mark_t) != 0 && strstr(rps.log, want_mark_b) != 0,
          "slider draws taller boundary marker bar spanning br.t..br.b (dy=%d)", dy);
    CHECK(strstr(rps.log, "\"50%\"") != 0 && strstr(rps.log, "clip none\nclip ") != 0,
          "slider with text draws dual-color clipped text and restores content clip");

    /* Pure 2-color slider (no text) at 0% still renders marker bar and emits no text for box 2 */
    bs[0].text = 0; bs[0].len = 0;
    CHECK((slit__panel_layout(&q, &Ps, (slit__rect){ 0, 0, 320, 160 }), q.nfrag > 0), "pure slider relayout");
    rec_port_clear(&rps);
    slit__panel_paint(&q, &Ps);
    CHECK(strstr(rps.log, "text ") == 0, "pure 2-color sliders emit zero text calls: %s", rps.log);
}

/* A module's part of a box: its room, its place before the text, and a box that paints itself. */
static void module_content(void) {
    setup(); nb = 0;
    int a = add(SLIT__BOX, SLIT__B_PRESS, 1, L"Open"), b = add(SLIT__BOX, SLIT__B_PRESS, 2, L"Open"); brk();
    int c = add(SLIT__BOX, SLIT__B_NONE, 0, L"a text far too long for one line of this view"); brk();
    int d = add(SLIT__BOX, SLIT__B_NONE, 0, L"Arial"); brk();
    bx[a].content = bx[c].content = "icon"; bx[d].content = "whole"; bx[d].width = 100;
    p.n = nb;
    CHECK((slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 160 }), p.nfrag > 0), "layout");
    slit__frag *fa = &frags[frag_of(a)], *fb = &frags[frag_of(b)];
    CHECK((fa->r.r - fa->r.l) - (fb->r.r - fb->r.l) == 20, "20 px more than without");
    int pieces = 0; for (int k = 0; k < p.nfrag; k++) pieces += frags[k].item == c;
    CHECK(pieces == 1 && frags[frag_of(c)].r.r <= p.content.r - p.content.l, "stays on one line, inside the view");
    rec_port_clear(&rp); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "content 4 0 56 20 #") != 0 && strstr(rp.log, "text 24 0 56 20 f0 #") != 0, "before the text: %s", rp.log);
    CHECK(strstr(rp.log, "\"Arial\"") == 0, "the core does not paint it again");
    P.content = 0; rec_port_clear(&rp);
    slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 160 }); slit__panel_paint(&p, &P);
    CHECK(strstr(rp.log, "content") == 0 && strstr(rp.log, "\"Arial\"") != 0, "without the module only the text");
}
/* RFC-0005 A03, A05 to A08: a layout always leaves something, and no place outlives its box. */
static void limits_and_identity(void) {
    static wchar_t longer[600], typed[8] = L"typed"; static slit__box b[8]; static slit__item it[8]; static wchar_t lb[8 * 33]; static slit__frag fr[8];
    static rec_port r; slit__port port = rec_port_make(&r, 8, 20); slit__event e; slit__panel q; memset(&q, 0, sizeof q);
    for (int i = 0; i < 599; i++) longer[i] = L'y';
    q.box = b; q.items = it; q.labels = lb; q.label_cap = 8 * 33; q.frags = fr; q.frag_cap = 8; q.look = &slit__look_light;
    q.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 }; q.bar_w = q.arrow_h = 16; q.min_thumb = 8; q.ring = 2;
    slit__panel_init(&q);
    b[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = longer, .cap = 600, .width = 80 };
    b[1] = (slit__box){ .id = 2, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Go", .len = 2 };
    q.n = 2; slit__panel_layout(&q, &port, (slit__rect){ 0, 0, 300, 100 });
    CHECK(q.nfrag == 2 && it[1].len == 2 && it[0].len > 200 && it[0].len < 264, "a buffer longer than all labels is cut, the button keeps its text: %d", it[0].len);
    /* a wrapped text with more lines than frags */
    b[2] = (slit__box){ .kind = SLIT__BOX, .text = longer, .len = 599 }; q.label_cap = 8 * 33; q.n = 3;
    slit__panel_layout(&q, &port, (slit__rect){ 0, 0, 40, 100 });
    CHECK(q.nfrag == 8 && q.lines > 0, "more lines than frags: what fits is shown: %d", q.nfrag);
    /* another kind of box takes the id of the edited one */
    b[0].buf = typed; b[0].cap = 8; q.n = 2; slit__panel_layout(&q, &port, (slit__rect){ 0, 0, 300, 100 });
    CHECK(slit__panel_edit_open(&q, &port, 0) && r.edit_open && r.cap == 8, "open, with the room its buffer has");
    b[0].cap = 5; for (int i = 0; i < 5; i++) typed[i] = L'x';
    slit__panel_layout(&q, &port, (slit__rect){ 0, 0, 300, 100 }); CHECK(r.cap == 5, "described again with less room");
    slit__panel_edit_end(&q, &port, 0, &e);
    CHECK(slit__panel_edit_open(&q, &port, 0) && typed[3] == L'x' && typed[4] == 0 && r.edit[4] == 0, "a buffer without its end is ended");
    b[0] = (slit__box){ .id = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_TOGGLE, .text = L"now a toggle", .len = 12 };
    slit__panel_layout(&q, &port, (slit__rect){ 0, 0, 300, 100 });
    CHECK(q.editing < 0 && !r.edit_open, "the native box closes");
    /* the list changes while the button is held: a new row above, then the button goes */
    int x = fr[1].r.l + 4, y = 4; slit__panel_down(&q, &port, x, y, &e);
    CHECK(q.pressed == 1, "held");
    b[2] = b[1]; b[1] = (slit__box){ .id = 9, .kind = SLIT__BOX, .behaviour = SLIT__B_PRESS, .text = L"Delete", .len = 6 }; q.n = 3;
    slit__panel_layout(&q, &port, (slit__rect){ 0, 0, 300, 100 });
    CHECK(q.pressed == 2, "the held button is found at its new place: %d", q.pressed);
    slit__panel_up(&q, &port, fr[1].r.l + 4, y, &e);
    CHECK(e.kind == 0, "and the box now under the pointer is not pressed: event of %d", e.id);
    slit__panel_down(&q, &port, fr[2].r.l + 4, y, &e); q.n = 2; slit__panel_layout(&q, &port, (slit__rect){ 0, 0, 300, 100 });
    CHECK(q.pressed < 0, "gone: nothing is held");
}

/* A window may be painted from inside the edit area's calls (a program's focus handler does it): the list must be whole
 * then, with nothing of the list before (RFC-0008 B03). */
static slit__panel *mid; static const slit__port *mid_port; static int mid_paints;
static void close_and_paint(void *ctx) { ((rec_port *)ctx)->edit_open = 0; mid_paints++; slit__panel_paint(mid, mid_port); }
static void paint_while_the_box_closes(void) {
    setup();
    const wchar_t **own = malloc(2 * sizeof *own); own[0] = L"one"; own[1] = L"two";
    nb = 0; bx[add(SLIT__BOX, SLIT__B_PRESS, 1, L"OK")].flags = 0; brk();
    int c = add(SLIT__BOX, SLIT__B_PICK, 2, 0), e = add(SLIT__BOX, SLIT__B_EDIT, 3, 0);
    bx[c].form = SLIT__PICK_CHOICE; bx[c].choices = own; bx[c].max = 1; bx[e].buf = name; bx[e].cap = 32;
    p.n = nb; slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 300, 140 });
    slit__panel_edit_open(&p, &P, e);
    P.edit_close = close_and_paint; mid = &p; mid_port = &P;
    free(own); p.n = 1;                           /* described again: the choice and the edit box are gone */
    slit__panel_layout(&p, &P, p.view);
    CHECK(mid_paints == 1 && p.editing < 0, "painted once inside, and closed");
}
static void disabled_while_edited(void) {
    setup(); slit__panel_layout(&p, &P, (slit__rect){ 0, 0, 200, 140 });
    slit__panel_edit_open(&p, &P, 12); bx[12].flags |= SLIT__BF_DISABLED;
    slit__panel_layout(&p, &P, p.view);
    CHECK(p.editing < 0 && !rp.edit_open, "a box that is disabled now is not typed in");
}

int main(void) { layout(); focus_on_accent(); nameless(); keys(); focus_scrolls(); clicks(); thumb_drag(); editing(); rebuild(); paint(); metrics(); presize_proportional(); audit_l2_panel_full(); hover_and_press(); access_keys(); hscroll_and_both_bars(); alignment_and_frame(); tight_toolbar_and_rects(); menu_single_dividers(); toggle_radio_affordance(); inline_edit_and_clipping(); arrow_nav_and_multiline_chrome(); meter_live_edit_and_placeholder(); masked_edit(); unified_bar_slider(); module_content(); limits_and_identity(); paint_while_the_box_closes(); disabled_while_edited(); return T_END("test_panel"); }
