/* uses: src/core/base.c src/core/box.c src/core/flow.c src/core/panel.c src/core/panel_paint.c src/core/panel_input.c src/core/win_core.c tests/rec_port.c */
/* RFC-0003: host ASan+UBSan verification for platform-free L3 core: descriptor normalization,
 * aligned single-block arena binding, box validation, refcounted lifetime (F01/F04/F05),
 * wheel accumulator (F16), and popup auto-fit sizing (F14). */
#include "t.h"
#include "rec_port.h"
#include "../src/core/win_core.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static void desc_normalize(void) {
    slit__desc_spec in = { SLIT__K_PANEL, 1, 0, 0u, 0, 0, 0, 0, 0, 0, 0 }, out;
    CHECK(slit__desc_normalize(&in, &out) == 0, "panel defaults succeed");
    CHECK(out.width_dip == 360 && out.height_dip == 240 && out.font_dip == 12, "panel default dims/font");
    CHECK(out.max_boxes == 128 && out.text_units == 4096 && out.edit_lines == 1 && out.multi_lines == 6, "panel default arena/edit");

    in = (slit__desc_spec){ SLIT__K_POPUP, 1, 1, SLIT__WF_UNICODE_GLYPHS, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) == 0 && out.width_dip == 0 && out.edit_lines == 0 && out.multi_lines == 0,
          "popup keeps fit-width and 0 edit lines");
    in = (slit__desc_spec){ SLIT__K_CHILD, 1, 1, 0u, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) == 0 && out.width_dip == 0 && out.height_dip == 0 &&
          out.edit_lines == 0 && out.multi_lines == 0,
          "child with parent succeeds and defaults to 0 edit_lines");
    in = (slit__desc_spec){ SLIT__K_CHILD, 1, 1, 0u, 0, 0, 0, 0, 0, 1, 0 };
    CHECK(slit__desc_normalize(&in, &out) == 0 && out.edit_lines == 1, "child preserves explicit edit_lines");

    CHECK(slit__desc_normalize(NULL, &out) < 0, "null spec rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 0, 0, 0u, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "missing describe rejected");
    in = (slit__desc_spec){ 4, 1, 0, 0u, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "out-of-range kind 4 rejected");
    in = (slit__desc_spec){ 99, 1, 0, 0u, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "invalid kind rejected");
    in = (slit__desc_spec){ SLIT__K_CHILD, 1, 0, 0u, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "child without parent rejected");
    in = (slit__desc_spec){ SLIT__K_CHILD, 1, 0, SLIT__WF_UNOWNED, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "child without parent rejected even with UNOWNED");
    in = (slit__desc_spec){ SLIT__K_CHILD, 1, 1, SLIT__WF_UNOWNED, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "child with UNOWNED rejected");
    in = (slit__desc_spec){ SLIT__K_POPUP, 1, 0, 0u, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "unowned popup without UNOWNED flag rejected");
    in.flags = SLIT__WF_UNOWNED;
    CHECK(slit__desc_normalize(&in, &out) == 0, "unowned popup with UNOWNED flag accepted");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, SLIT__WF_QUIT_ON_CLOSE | SLIT__WF_NO_WRAP, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) == 0 && out.flags == (SLIT__WF_QUIT_ON_CLOSE | SLIT__WF_NO_WRAP),
          "quit-on-close and no-wrap accepted and preserved");
    in = (slit__desc_spec){ SLIT__K_POPUP, 1, 1, SLIT__WF_FOCUSABLE, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) == 0 && out.flags == SLIT__WF_FOCUSABLE, "focusable popup accepted");
    in = (slit__desc_spec){ SLIT__K_OVERLAY, 1, 1, SLIT__WF_FOCUSABLE, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "focusable overlay rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, SLIT__WF_TIGHT | SLIT__WF_HIDDEN | SLIT__WF_INLINE_EDIT | SLIT__WF_DOCKED_EDIT, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) == 0 && out.flags == (SLIT__WF_TIGHT | SLIT__WF_HIDDEN | SLIT__WF_INLINE_EDIT | SLIT__WF_DOCKED_EDIT),
          "tight, hidden, inline_edit, and docked_edit accepted and preserved");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, SLIT__WF_COMPACT | SLIT__WF_TOUCH, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "compact+touch conflict rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0x800u, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "out-of-range win flags rejected");

    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0u, -1, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "negative font_dip rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0u, 257, 0, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "huge font_dip rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0u, 12, -5, 0, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "negative width_dip rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0u, 12, 0, 16385, 0, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "huge height_dip rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0u, 12, 0, 0, 65537, 0, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "huge max_boxes rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0u, 12, 0, 0, 0, (1 << 20) + 1, 0, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "huge text_units rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0u, 12, 0, 0, 0, 0, -1, 0 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "negative edit_lines rejected");
    in = (slit__desc_spec){ SLIT__K_PANEL, 1, 0, 0u, 12, 0, 0, 0, 0, 0, 257 };
    CHECK(slit__desc_normalize(&in, &out) < 0, "huge multi_lines rejected");
}

static void arena_plan_bind(void) {
    slit__win_arena_plan pl;
    CHECK(slit__win_arena_calc(0, 10, 100, &pl) < 0, "0 win_sz rejected");
    CHECK(slit__win_arena_calc(128, 0, 100, &pl) < 0, "0 max_boxes rejected");
    CHECK(slit__win_arena_calc(128, 65537, 100, &pl) < 0, "overcap max_boxes rejected");
    CHECK(slit__win_arena_calc(128, 10, 0, &pl) < 0, "0 text_units rejected");

    /* Odd sizes for win struct, max_boxes, text_units must still produce 8-aligned sub-blocks cleanly */
    size_t odd_win_sz = 133;
    CHECK(slit__win_arena_calc(odd_win_sz, 3, 17, &pl) == 0, "odd arena calc");
    void *mem = calloc(1, pl.total_bytes);
    CHECK(mem != NULL, "calloc arena");
    slit__arena a; slit__arena_init(&a, mem, pl.total_bytes);
    slit__panel pan; memset(&pan, 0, sizeof pan);
    wchar_t *txt = NULL; slit__width *wid = NULL;
    void *win = slit__win_arena_bind(&a, odd_win_sz, &pl, &pan, &txt, &wid);
    CHECK(wid && ((uintptr_t)wid & 7u) == 0 && pl.width_cap == 64, "the widths are bound, 64 at least");
    CHECK(win == mem && pan.box && pan.items && pan.frags && pan.labels && txt, "all sub-blocks bound");
    CHECK(((uintptr_t)pan.box & 7u) == 0 && ((uintptr_t)pan.items & 7u) == 0 &&
          ((uintptr_t)pan.frags & 7u) == 0 && ((uintptr_t)pan.labels & 7u) == 0 &&
          ((uintptr_t)txt & 7u) == 0, "all sub-blocks 8-byte aligned");
    CHECK(pan.frag_cap == 12 + 17 / 16 && pan.label_cap == 17 + 32 * 3, "capacities match plan");
    /* Exercise ends of every slice under ASan to prove no out-of-bounds write */
    memset(win, 0xAA, odd_win_sz);
    memset(pan.box, 0xBB, 3 * sizeof(slit__box));
    memset(pan.items, 0xCC, 3 * sizeof(slit__item));
    memset(pan.frags, 0xDD, (size_t)pan.frag_cap * sizeof(slit__frag));
    pan.labels[pan.label_cap - 1] = L'L';
    txt[pl.text_cap - 1] = L'T';
    wid[pl.width_cap - 1].w = 1;
    free(mem);
    CHECK(slit__win_arena_calc(128, 65536, 100, &pl) == 0 && pl.width_cap == 131072, "the most boxes, a power of 2");
}

static void box_validate(void) {
    CHECK(slit__box_validate(SLIT__B_NONE, 0, SLIT__S_KEY | SLIT__S_BOLD, 0u, 0, 0, 0, 0, 0, 0) == 0, "KEY|BOLD valid");
    CHECK(slit__box_validate(SLIT__B_PICK, SLIT__PICK_CHOICE, SLIT__S_NORMAL, 0u, 0, 1, 1, 0, 0, 0) == 0, "CHOICE valid");
    CHECK(slit__box_validate(SLIT__B_RANGE, 0, SLIT__S_NORMAL, 0u, -10, 10, 0, 0, 0, 40) == 0, "RANGE valid");
    CHECK(slit__box_validate(SLIT__B_EDIT, 0, SLIT__S_NORMAL, SLIT__BF_MULTILINE, 0, 0, 0, 1, 32, 0) == 0, "EDIT valid");
    CHECK(slit__box_validate(SLIT__B_EDIT, 0, SLIT__S_NORMAL, SLIT__BF_EDIT_MASKED, 0, 0, 0, 1, 32, 0) == 0, "EDIT masked valid");
    CHECK(slit__box_validate(SLIT__B_EDIT, 0, SLIT__S_NORMAL,
                             SLIT__BF_EDIT_MASKED | SLIT__BF_EDIT_LIVE | SLIT__BF_EDIT_INLINE | SLIT__BF_EDIT_DOCKED,
                             0, 0, 0, 1, 32, 0) == 0, "EDIT masked + live/inline/docked valid");
    CHECK(slit__box_validate(SLIT__B_EDIT, 0, SLIT__S_NORMAL, SLIT__BF_EDIT_MASKED | SLIT__BF_MULTILINE, 0, 0, 0, 1, 32, 0) < 0,
          "EDIT masked + multiline rejected");
    CHECK(slit__box_validate(SLIT__B_EDIT, 0, SLIT__S_NORMAL,
                             SLIT__BF_MULTILINE | SLIT__BF_EDIT_INLINE | SLIT__BF_EDIT_NOWRAP |
                             SLIT__BF_EDIT_DOCKED | SLIT__BF_EDIT_LIVE,
                             0, 0, 0, 1, 32, 0) == 0, "EDIT inline/docked/live + nowrap valid");
    CHECK(slit__box_validate(SLIT__B_METER, 0, SLIT__S_SUCCESS, 0u, 0, 100, 0, 0, 0, 120) == 0, "METER SUCCESS valid");
    CHECK(slit__box_validate(SLIT__B_NONE, 0, SLIT__S_WARN | SLIT__S_BOLD, 0u, 0, 0, 0, 0, 0, 0) == 0, "WARN|BOLD valid");
    CHECK(slit__box_validate(SLIT__B_PRESS, 0, SLIT__S_NORMAL, SLIT__BF_ALIGN_LEFT, 0, 0, 0, 0, 0, 60) == 0, "ALIGN_LEFT valid");
    CHECK(slit__box_validate(SLIT__B_NONE, 0, SLIT__S_NORMAL, SLIT__BF_ALIGN_CENTER, 0, 0, 0, 0, 0, 60) == 0, "ALIGN_CENTER valid");
    CHECK(slit__box_validate(SLIT__B_NONE, 0, SLIT__S_NORMAL, SLIT__BF_ALIGN_RIGHT, 0, 0, 0, 0, 0, 60) == 0, "ALIGN_RIGHT valid");
    CHECK(slit__box_validate(SLIT__B_PRESS, 0, SLIT__S_NORMAL, SLIT__BF_ALIGN_LEFT | SLIT__BF_ALIGN_RIGHT, 0, 0, 0, 0, 0, 60) < 0, "conflicting align flags rejected");
    CHECK(slit__box_validate(SLIT__B_PRESS, 0, SLIT__S_NORMAL, SLIT__BF_ALIGN_CENTER | SLIT__BF_ALIGN_RIGHT, 0, 0, 0, 0, 0, 60) < 0, "conflicting align flags 2 rejected");

    CHECK(slit__box_validate(-1, 0, 0, 0u, 0, 0, 0, 0, 0, 0) < 0, "bad behaviour");
    CHECK(slit__box_validate(99, 0, 0, 0u, 0, 0, 0, 0, 0, 0) < 0, "out-of-range behaviour");
    CHECK(slit__box_validate(SLIT__B_NONE, 0, SLIT__S_KEY | SLIT__S_ERROR, 0u, 0, 0, 0, 0, 0, 0) < 0, "out-of-range combined style rejected");
    CHECK(slit__box_validate(SLIT__B_NONE, 0, 0, 0x4000u, 0, 0, 0, 0, 0, 0) < 0, "unknown flags rejected");
    CHECK(slit__box_validate(SLIT__B_KEYS, 0, 0, SLIT__BF_KEYS_UPPER, 0, 0, 0, 1, 5, 0) == 0, "KEYS with buf valid");
    CHECK(slit__box_validate(SLIT__B_KEYS, 0, 0, 0u, 0, 0, 0, 0, 5, 0) < 0, "KEYS NULL buf rejected");
    CHECK(slit__box_validate(SLIT__B_KEYS, 0, 0, 0u, 0, 0, 0, 1, 0, 0) < 0, "KEYS cap 0 rejected");
    CHECK(slit__box_validate(SLIT__B_PICK, 9, 0, 0u, 0, 0, 0, 0, 0, 0) < 0, "bad PICK form rejected");
    CHECK(slit__box_validate(SLIT__B_PICK, SLIT__PICK_CHOICE, 0, 0u, 2, 1, 1, 0, 0, 0) < 0, "CHOICE min>max rejected");
    CHECK(slit__box_validate(SLIT__B_PICK, SLIT__PICK_CHOICE, 0, 0u, 0, 1, 0, 0, 0, 0) < 0, "CHOICE NULL choices rejected");
    CHECK(slit__box_validate(SLIT__B_RANGE, 0, 0, 0u, 5, 4, 0, 0, 0, 0) < 0, "RANGE min>max rejected");
    CHECK(slit__box_validate(SLIT__B_EDIT, 0, 0, 0u, 0, 0, 0, 1, -1, 0) < 0, "EDIT negative cap rejected");
    CHECK(slit__box_validate(SLIT__B_EDIT, 0, 0, 0u, 0, 0, 0, 0, 16, 0) < 0, "EDIT NULL buf with cap>0 rejected");
    CHECK(slit__box_validate(SLIT__B_NONE, 0, 0, 0u, 0, 0, 0, 0, 0, -2) < 0, "negative width rejected");
}

static void lifetime(void) {
    slit__life l;

    /* 1. F01 Create fails before WM_NCCREATE: single release */
    slit__life_init(&l);
    slit__life_detach(&l);
    CHECK(!slit__life_alive(&l) && slit__life_release(&l) == 1, "F01 pre-NCCREATE failure releases once");

    /* 2. F01 Create fails after WM_NCCREATE + WM_NCDESTROY: HWND ref and create ref never double-free */
    slit__life_init(&l);
    slit__life_attach(&l);
    CHECK(slit__life_alive(&l) && l.refs == 2, "attached holds create + hwnd refs");
    slit__life_retain(&l);    /* simulates WM_NCDESTROY dispatch pin */
    slit__life_detach(&l);
    CHECK(!slit__life_alive(&l) && slit__life_release(&l) == 0, "WM_NCDESTROY return keeps create ref");
    slit__life_detach(&l);    /* idempotent detach in error path */
    CHECK(slit__life_release(&l) == 1, "error path release frees exactly once");

    /* 3. F05 Re-entrant destroy inside nested callback/pump stays pinned until outer frame returns */
    slit__life_init(&l);
    slit__life_attach(&l);
    CHECK(slit__life_release(&l) == 0, "create drops local ref -> only HWND ref remains");
    slit__life_retain(&l);    /* outer win_proc / show_at */
    slit__life_retain(&l);    /* inner callback calls DestroyWindow -> WM_NCDESTROY */
    slit__life_detach(&l);
    CHECK(!slit__life_alive(&l), "immediately marked not alive after detach");
    CHECK(slit__life_release(&l) == 0, "inner frame returns, outer still alive");
    CHECK(slit__life_release(&l) == 1, "outer frame release frees once");

    /* 4. Re-entrant slit_gui_detach inside slit_gui_handle_msg stays pinned until handle_msg returns */
    slit__life_init(&l);
    slit__life_attach(&l);
    CHECK(slit__life_release(&l) == 0, "attach returns -> only host ref remains");
    slit__life_retain(&l);    /* outer slit_gui_handle_msg */
    slit__life_retain(&l);    /* slit_gui_detach inside host callback */
    slit__life_detach(&l);    /* clears attached ref and marks destroyed */
    CHECK(!slit__life_alive(&l), "detach marks not alive right away");
    CHECK(slit__life_release(&l) == 0, "detach exits cleanly while handle_msg active");
    CHECK(slit__life_release(&l) == 1, "outer handle_msg releases final ref");
}

static void wheel_and_popup_fit(void) {
    int acc = 0;
    CHECK(slit__wheel_step(&acc, 40, 120) == 0 && acc == 40, "wheel accumulate 40");
    CHECK(slit__wheel_step(&acc, 40, 120) == 0 && acc == 80, "wheel accumulate 80");
    CHECK(slit__wheel_step(&acc, 40, 120) == 1 && acc == 0, "wheel emits +1 at 120");
    CHECK(slit__wheel_step(&acc, -150, 120) == -1 && acc == -30, "wheel negative remainder");
    CHECK(slit__wheel_step(&acc, 0x7FFFFFFF, 120) == 100000 && acc == 0, "wheel extreme positive clamped");
    CHECK(slit__wheel_step(&acc, (-0x7FFFFFFF - 1), 120) == -100000 && acc == 0, "wheel extreme negative clamped");

    /* Popup fit sizing */
    rec_port rp; slit__port P = rec_port_make(&rp, 8, 20);
    slit__box bx[4]; slit__item it[4]; wchar_t lbl[128]; slit__frag fr[8];
    memset(bx, 0, sizeof bx);
    bx[0] = (slit__box){ .kind = SLIT__BOX, .text = L"Hello", .len = 5 };
    bx[1] = (slit__box){ .kind = SLIT__BREAK };
    bx[2] = (slit__box){ .kind = SLIT__BOX, .text = L"World!", .len = 6 };
    slit__panel p; memset(&p, 0, sizeof p);
    p.box = bx; p.n = 3; p.items = it; p.labels = lbl; p.label_cap = 128;
    p.frags = fr; p.frag_cap = 8; p.m = (slit__flow_metrics){ 0, 20, 4, 4, 0, 0 };
    p.bar_w = 16; p.arrow_h = 16; p.min_thumb = 8; p.look = &slit__look_light;
    slit__panel_init(&p);

    int mw = 0, mh = 0, cw = 0, ch = 0;
    slit__popup_fit_size(NULL, 0, 0, 96, 800, 600, &mw, &mh);
    CHECK(mw == 360 && mh == 600, "initial max popup bounds");
    slit__panel_layout(&p, &P, (slit__rect){ 0, 0, mw, mh });
    slit__popup_fit_size(&p, 0, 0, 96, 800, 600, &cw, &ch);
    CHECK(cw == 56 && ch == 40, "auto-fit popup shrinks to content: %dx%d", cw, ch);
    slit__popup_fit_size(&p, 200, 120, 144, 800, 600, &cw, &ch);
    CHECK(cw == 300 && ch == 180, "explicit DIP popup scales at 144 dpi: %dx%d", cw, ch);
    p.has_hbar = 1;
    slit__popup_fit_size(&p, 0, 0, 96, 800, 600, &cw, &ch);
    CHECK(cw == 56 && ch == 56, "auto-fit popup adds hbar height: %dx%d", cw, ch);
}

static void edit_commit_on_rebuild(void) {
    rec_port rp; slit__port P = rec_port_make(&rp, 8, 20);
    wchar_t eb1[32] = L"old", eb2[32] = L"other";
    slit__box bx[2]; memset(bx, 0, sizeof bx);
    bx[0] = (slit__box){ .id = 10, .index = 0, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = eb1, .cap = 32 };
    bx[1] = (slit__box){ .id = 10, .index = 1, .kind = SLIT__BOX, .behaviour = SLIT__B_EDIT, .buf = eb2, .cap = 32 };
    slit__panel p; memset(&p, 0, sizeof p); p.box = bx; p.n = 2;

    slit__box was = bx[0];
    memcpy(rp.edit, L"unsaved", 8 * sizeof *rp.edit);
    slit__event e;
    /* 1. Box still present with matching id+index -> no rebuild commit */
    CHECK(slit__edit_commit_if_gone(&p, &was, 1, &P, &e) == 0 && e.kind == 0 && eb1[0] == L'o',
          "surviving EDIT box does not fire gone-commit");
    /* 2. Box removed or swapped out on rebuild -> commits native edit text */
    p.n = 1; bx[0] = bx[1]; /* only index 1 remains, index 0 disappeared */
    CHECK(slit__edit_commit_if_gone(&p, &was, 1, &P, &e) == 1 && e.kind == SLIT__B_EDIT &&
          e.id == 10 && e.index == 0 && eb1[0] == L'u' && eb1[6] == L'd',
          "disappeared EDIT box commits native text on rebuild");
    p.n = 2; bx[0] = was; bx[0].flags |= SLIT__BF_DISABLED;
    CHECK(slit__edit_commit_if_gone(&p, &was, 1, &P, &e) == 1 && e.id == 10, "a box that is disabled now commits too");
    /* 3. Not open or zero cap -> no commit */
    CHECK(slit__edit_commit_if_gone(&p, &was, 0, &P, &e) == 0 && e.kind == 0, "closed edit emits nothing");
    was.cap = 0;
    CHECK(slit__edit_commit_if_gone(&p, &was, 1, &P, &e) == 0 && e.kind == 0, "zero-cap edit emits nothing");
}

static void messages_that_settle(void) {
    static const unsigned yes[] = { 0x0007, 0x0008, 0x000F, 0x003D, 0x0100, 0x0101, 0x0102, 0x0104, 0x0112, 0x0200, 0x0201, 0x0202, 0x020A, 0x020E, 0x02A3 };
    static const unsigned no[] = { 0x0002, 0x0005, 0x0014, 0x0018, 0x0082, 0x0113, 0x0400, 0x8000, 0xC000 };   /* DESTROY SIZE ERASEBKGND SHOWWINDOW NCDESTROY TIMER USER APP registered */
    for (unsigned i = 0; i < sizeof yes / sizeof *yes; i++) CHECK(slit__msg_reads_boxes(yes[i]), "input and paint describe first");
    for (unsigned i = 0; i < sizeof no / sizeof *no; i++) CHECK(!slit__msg_reads_boxes(no[i]), "other messages leave it for the paint");
}

static void text_widths(void) {
    slit__width t[64], key, *k; memset(t, 0, sizeof t);
    k = slit__width_at(t, 64, L"abc", 3, 0, &key); CHECK(k >= t && k < t + 64 && !k->b && key.b, "a new text is not known");
    key.w = 21; *k = key;
    k = slit__width_at(t, 64, L"abcd", 3, 0, &key); CHECK(k->b && k->w == 21, "the same text is, with its width");
    CHECK(!slit__width_at(t, 64, L"abc", 3, 1, &key)->b, "in another font it is not");
    CHECK(!slit__width_at(t, 64, L"abc", 2, 0, &key)->b && !slit__width_at(t, 64, L"acb", 3, 0, &key)->b, "nor a part, nor another order");
    int wrong = 0, lost = 0, dup = 0;            /* 20,000 texts through 64 places: never the width of another */
    for (int round = 0; round < 2; round++) for (int i = 0; i < 20000; i++) {
        wchar_t s[8]; int n = 0; for (int v = i + 1; v; v /= 10) s[n++] = (wchar_t)(L'0' + v % 10);
        k = slit__width_at(t, 64, s, n, 0, &key);
        if (k < t || k >= t + 64) { wrong++; break; }
        if (k->b && k->w != i + 1000) wrong++;
        if (!k->b) { key.w = i + 1000; *k = key; }
        k = slit__width_at(t, 64, s, n, 0, &key); if (!k->b || k->w != i + 1000) lost++;
    }
    for (int i = 0; i < 64; i++) for (int j = 0; j < i; j++) dup += t[i].b && t[i].a == t[j].a && t[i].b == t[j].b;
    CHECK(wrong == 0 && lost == 0 && dup == 0, "a full table gives way, and keeps the last one");
    enum { CAP = 16384 }; static slit__width big[CAP]; int known = 0;   /* 5,000 boxes, 5,000 breaks */
    for (int round = 0; round < 2; round++) for (int i = 0; i < 5000; i++) {
        wchar_t s[16] = L"Item name "; for (int d = 14, v = i; d >= 10; d--) { s[d] = (wchar_t)(L'0' + v % 10); v /= 10; }
        k = slit__width_at(big, CAP, s, 15, 0, &key);
        if (k->b) known += round; else { key.w = 1; *k = key; }
    }
    CHECK(known > 4500, "nearly all of 5,000 alike texts stay known");
}

int main(void) {
    text_widths();
    desc_normalize();
    arena_plan_bind();
    box_validate();
    lifetime();
    wheel_and_popup_fit();
    edit_commit_on_rebuild();
    messages_that_settle();
    return T_END("test_win_core");
}
