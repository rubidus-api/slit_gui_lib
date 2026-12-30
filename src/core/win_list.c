/* The drop-down list of a CHOICE: a popup of its own, made at the first use and kept hidden. Its user is the window
 * it belongs to; the choices are the program's and gone at that window's next describe. */
#include "win_int.h"

static void describe(slit_gui_win *ddw, void *u) {
    slit__win *w = u;
    if (!w || !slit__life_alive(&w->life) || !w->dd_choices || w->dd_max < w->dd_min) return;
    unsigned count = (unsigned)w->dd_max - (unsigned)w->dd_min;
    if (count > 255u) count = 255u;
    for (unsigned k = 0; k <= count; k++) {
        int val = (int)((unsigned)w->dd_min + k);
        unsigned fl = SLIT_GUI_ALIGN_LEFT | (val == w->dd_val ? SLIT_GUI_DEFAULT : 0u);
        const wchar_t *t = w->dd_choices[k];
        slit_gui_put(ddw, &(slit_gui_box){
            .id = 1, .index = (int)k, .text = t, .len = -1, .name = t && *t ? NULL : L" ",   /* a blank choice is one */
            .behaviour = SLIT_GUI_B_PRESS, .flags = fl, .width = w->dd_width_dip
        });
        if (k < count) slit_gui_break(ddw);
    }
}

static bool on_event(slit_gui_win *ddw, const slit_gui_event *e, void *u) {
    slit__win *w = u;
    slit__life_retain(&w->life);                 /* hiding moves the focus: the program may let go of w there */
    slit_gui_hide(ddw);
    if (!slit__life_alive(&w->life)) { slit__win_release(w); return false; }
    int nv = (int)((unsigned)w->dd_min + (unsigned)e->index);
    int i = slit__panel_find(&w->panel, w->dd_id, w->dd_index, SLIT__B_PICK);
    if (i >= 0) w->panel.box[i].value = nv;
    if (nv != w->dd_val) {
        slit__event ev = { SLIT__B_PICK, w->dd_id, w->dd_index, nv, 0 };
        slit__win_after(w, &ev);
    } else if (slit__life_alive(&w->life) && w->hwnd) {
        InvalidateRect(w->hwnd, NULL, FALSE);
    }
    slit__win_release(w);
    return false;
}

static void on_close(slit_gui_win *ddw, void *u) {
    slit__win *w = u;
    if (w && w->dd == ddw) w->dd = NULL;
}

void slit__list_hide(slit__win *w) { if (w->dd && slit_gui_visible(w->dd)) slit_gui_hide(w->dd); }
slit__win *slit__list_owner(const slit__win *w) { return w->d.describe == describe ? w->d.user : NULL; }
int slit__list_shown(const slit__win *w, int id, int index) {
    return w->dd && slit_gui_visible(w->dd) && w->dd_id == id && w->dd_index == index;
}
/* Its user is w: it never outlives w's window. */
void slit__list_drop(slit__win *w) {
    slit__win *old = w->dd; w->dd = NULL;
    if (old && slit__life_alive(&old->life) && old->hwnd) DestroyWindow(old->hwnd);
}
int slit__list_open(slit__win *w, int b) {
    if (!w || !slit__life_alive(&w->life) || b < 0 || b >= w->panel.n) return 0;
    const slit__box *bx = &w->panel.box[b];
    if (!slit__box_focusable(bx) || bx->behaviour != SLIT__B_PICK ||
        bx->form != SLIT__PICK_CHOICE || !bx->choices || bx->max < bx->min)
        return 0;
    if (slit__list_shown(w, bx->id, bx->index)) {
        slit_gui_hide(w->dd);
        return 1;
    }
    slit__rect br;
    if (!slit__panel_box_rect(&w->panel, b, &br)) return 0;
    int vy = (br.b - br.t >= 24) ? 2 : (br.b - br.t >= 21) ? 1 : 0;
    br.t += vy; br.b -= vy;
    POINT p1 = { br.l, br.t }, p2 = { br.r, br.b };
    ClientToScreen(w->hwnd, &p1); ClientToScreen(w->hwnd, &p2);
    RECT anchor = { p1.x, p1.y, p2.x, p2.y };

    unsigned count = (unsigned)bx->max - (unsigned)bx->min;
    if (count > 255u) count = 255u;
    int nitems = (int)count + 1;
    int need = nitems * 2 + 4;
    int dpi = w->dpi > 0 ? w->dpi : 96;
    int box_dip = ((br.r - br.l) * 96 + dpi / 2) / dpi;
    if (box_dip < 100) box_dip = 100;
    int row_dip = ((w->panel.m.line_h > 0 ? w->panel.m.line_h : 22) * 96 + dpi / 2) / dpi;
    int h_dip = nitems > 8 ? (8 * row_dip + 10) : 0;

    w->dd_id = bx->id; w->dd_index = bx->index;
    w->dd_min = bx->min; w->dd_max = bx->max; w->dd_val = bx->value;
    w->dd_choices = bx->choices; w->dd_width_dip = box_dip;

    if (w->dd && (w->dd_need_boxes < need || !slit__life_alive(&w->dd->life))) slit__list_drop(w);
    if (!w->dd) {
        slit_gui_desc dd_desc = {
            .kind = SLIT_GUI_POPUP, .owner = w->hwnd,
            .describe = describe, .on_event = on_event, .on_close = on_close, .user = w,
            .flags = SLIT_GUI_COMPACT | SLIT_GUI_FOCUSABLE | (w->d.flags & SLIT_GUI_UNICODE_GLYPHS),
            .font_dip = w->d.font_dip,
            .width_dip = 0, .height_dip = h_dip,
            .max_boxes = need < 64 ? 64 : need, .text_units = 4096 + 32 * need,   /* 64 a choice, and some long ones */
        };
        if (slit__create(&dd_desc, &w->dd) != SLIT_GUI_OK) return 0;
        w->dd_need_boxes = need < 64 ? 64 : need; w->dd->panel.plain = 1;
    } else {
        w->dd->d.width_dip = 0;
        w->dd->d.height_dip = h_dip;
    }
    if (w->uia_ops) w->uia_ops->list(w->dd);
    int sel = (w->dd_val >= w->dd_min && w->dd_val <= w->dd_max) ? (int)((unsigned)w->dd_val - (unsigned)w->dd_min) : 0;
    w->dd->panel.focus = sel * 2;
    w->dd->panel.fid = 1;
    w->dd->panel.findex = sel;
    w->dd->panel.top = 0;
    w->dd->theme = w->theme; w->dd->d.palette = w->d.palette;
    slit_gui_show_at(w->dd, anchor);
    if (w->dd && slit__life_alive(&w->dd->life)) {
        slit__panel_reveal(&w->dd->panel, w->dd->panel.focus);
        if (w->dd->hwnd) InvalidateRect(w->dd->hwnd, NULL, FALSE);
    }
    return 1;
}
