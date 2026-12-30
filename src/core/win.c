/* The L3 window behind the public header (RFC-0001 D6a, D8, D10, D11, H6-H8; RFC-0002): one window
 * class, the panel inside, the native edit box in it. No C runtime. */
#include "win_int.h"
#include "panel_int.h"
#ifndef WM_MOUSEHWHEEL
#define WM_MOUSEHWHEEL 0x020E
#endif
#ifndef WM_DPICHANGED_AFTERPARENT
#define WM_DPICHANGED_AFTERPARENT 0x02E3
#endif

static const struct { DWORD style, ex; } kinds[4] = {
    [SLIT_GUI_PANEL]   = { WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 0 },
    [SLIT_GUI_POPUP]   = { WS_POPUP | WS_CLIPCHILDREN, WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TOOLWINDOW },
    [SLIT_GUI_OVERLAY] = { WS_POPUP, WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT },
    [SLIT_GUI_CHILD]   = { WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_TABSTOP, 0 },
};

static void uia_notify(slit__win *w) {
    if (w->uia_ops && w->uia_ops->notify && slit__life_alive(&w->life)) w->uia_ops->notify(w->uia_ctx);
}
static void uia_destroy(slit__win *w, HWND h) {
    if (!w->uia_ops) return;
    void (*fn)(void *, void *) = w->uia_ops->destroy;
    void *ctx = w->uia_ctx;
    w->uia_ops = NULL; w->uia_ctx = NULL;
    if (fn) fn(ctx, h);
}
static void hook_show(slit__win *w, int vis) {
    if (w->hook_ops && w->hook_ops->show && slit__life_alive(&w->life)) w->hook_ops->show(w->hook_ctx, vis);
}
static void hook_destroy(slit__win *w) {
    if (!w->hook_ops) return;
    void (*fn)(void *) = w->hook_ops->destroy;
    void *ctx = w->hook_ctx;
    w->hook_ops = NULL; w->hook_ctx = NULL;
    if (fn) fn(ctx);
}
static void content_destroy(slit__win *w) {
    const slit__content_ops *ops = w->content_ops;
    w->content_ops = NULL;
    if (ops) ops->destroy(w->content_ctx);
    w->content_ctx = NULL;
}
void slit__win_release(slit__win *w) {
    if (!w || !slit__life_release(&w->life)) return;
    hook_destroy(w);
    content_destroy(w);
    uia_destroy(w, w->hwnd);
    slit__back_buffer(w, 0, 0);
    if (w->mdc) SelectObject(w->mdc, GetStockObject(SYSTEM_FONT));
    for (int k = 0; k < SLIT__FONT_COUNT; k++)
        if (w->font[k]) { DeleteObject(w->font[k]); w->font[k] = NULL; }
    if (w->mdc) { DeleteDC(w->mdc); w->mdc = NULL; }
    HeapFree(GetProcessHeap(), 0, w);
}
/* ---- describe, layout, events ---- */
static slit_gui_status check_win(const slit__win *w) {
    if (!w) return SLIT_GUI_E_ARG;
    if (GetCurrentThreadId() != w->thread) return SLIT_GUI_E_THREAD;
    if (!slit__life_alive(&w->life) || !w->hwnd) return SLIT_GUI_E_STATE;
    return SLIT_GUI_OK;
}
static int settle(slit__win *w);
slit__panel *slit__win_panel(slit__win *w) {
    return check_win(w) == SLIT_GUI_OK && !w->closing && settle(w) ? &w->panel : NULL;
}
slit__panel *slit__win_idle_panel(slit__win *w) {
    return check_win(w) == SLIT_GUI_OK && !no_list(w) && settle(w) ? &w->panel : NULL;
}
int slit__win_check(const slit_gui_win *w) { return (int)check_win(w); }
void *slit__win_hwnd(const slit_gui_win *w) { return slit_gui_hwnd(w); }
void *slit__win_uia_ctx(const slit_gui_win *w) { return w ? w->uia_ctx : NULL; }
void slit__win_set_uia(slit_gui_win *w, const slit__uia_ops *ops, void *ctx) {
    if (!w) return;
    w->uia_ops = ops; w->uia_ctx = ctx;
    if (w->edit) ops->edit(ctx, w->edit, &w->panel);     /* opened while the window was made */
}
void *slit__win_hook_ctx(const slit_gui_win *w) { return w ? w->hook_ctx : NULL; }
void slit__win_set_hook(slit_gui_win *w, const slit__hook_ops *ops, void *ctx) {
    if (!w) return;
    w->hook_ops = ops; w->hook_ctx = ctx;
}
void *slit__win_content_ctx(const slit_gui_win *w) { return w ? w->content_ctx : NULL; }
void slit__win_set_content(slit_gui_win *w, const slit__content_ops *ops, void *ctx) {
    if (!w) return;
    w->content_ops = ops; w->content_ctx = ctx;
}
static void after(slit__win *w, int consumed, const slit__event *e);
void slit__win_route_key(slit__win *w, unsigned vk, unsigned m) {
    if (!slit__win_idle_panel(w)) return;
    slit__life_retain(&w->life);
    slit__event e = { 0 };
    if (slit__panel_key(&w->panel, &w->port, vk, m, &e)) after(w, 1, &e);
    else if (vk == VK_ESCAPE && w->owned_hwnd && w->d.kind == SLIT_GUI_POPUP) slit_gui_hide(w);
    slit__win_release(w);
}
static slit_gui_status put(slit__win *w, const slit__box *b) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if (!w->describing) return SLIT_GUI_E_STATE;
    slit__panel *p = &w->panel;
    if (w->full || p->n >= w->max_boxes || w->text_used > w->text_cap || b->len > w->text_cap - w->text_used - b->name_len) {
        w->full = 1; return SLIT_GUI_E_FULL;
    }   /* D3 */
    slit__box *x = &p->box[p->n];
    *x = *b;
    if (b->text && b->len > 0) {
        x->text = w->text + w->text_used;
        for (int k = 0; k < b->len; k++) w->text[w->text_used++] = b->text[k];
    }
    if (b->name) x->name = w->text + w->text_used;
    for (int k = 0; k < b->name_len; k++) w->text[w->text_used++] = b->name[k];
    p->n++;
    return SLIT_GUI_OK;
}
slit_gui_status slit_gui_put(slit__win *w, const slit_gui_box *g) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if (!w->describing) return SLIT_GUI_E_STATE;
    if (!g) return SLIT_GUI_E_ARG;
    if (slit__box_validate(g->behaviour, g->form, g->style, g->flags, g->min, g->max,
                           g->choices != NULL, g->buf != NULL, g->cap, g->width) < 0)
        return SLIT_GUI_E_ARG;
    slit__box b = { .id = g->id, .index = g->index, .text = g->text, .len = g->len, .kind = SLIT__BOX,
                    .behaviour = (unsigned char)g->behaviour, .form = (unsigned char)g->form, .style = (unsigned char)g->style,
                    .flags = g->flags, .rgb = rgbof(g->swatch), .value = g->value, .min = g->min, .max = g->max,
                    .step = g->step, .group = g->group, .choices = g->choices, .buf = g->buf, .cap = g->cap,
                    .accept = g->accept, .name = g->name };
    int lim = w->text_cap - w->text_used + 1;
    if (b.text && b.len < 0) {
        b.len = 0;
        while (b.len < lim && b.text[b.len]) b.len++;
    }
    while (b.name && b.name_len < lim && b.name[b.name_len]) b.name_len++;
    if (!b.text) b.len = 0;
    if (g->width > 0) b.width = slit__px(g->width, w->dpi);   /* again on a DPI change */
    return put(w, &b);
}
slit_gui_status slit_gui_break(slit__win *w) { slit__box b = { .kind = SLIT__BREAK }; return put(w, &b); }
slit_gui_status slit_gui_fill(slit__win *w) { slit__box b = { .kind = SLIT__FILL }; return put(w, &b); }
static int deliver(slit__win *w, const slit__event *e) {
    slit_gui_event g = { e->id, e->index, e->kind, e->value, e->text };
    return w->d.on_event && w->d.on_event(w, &g, w->d.user);
}
static void layout(slit__win *w) {
    if (!slit__life_alive(&w->life) || !w->hwnd || no_list(w)) return;   /* rebuild does it */
    RECT c; GetClientRect(w->hwnd, &c);
    slit__panel_layout(&w->panel, &w->port, (slit__rect){ 0, 0, c.right, c.bottom });
}
static void describe_only(slit__win *w, slit__event *e) {
    *e = (slit__event){ 0, 0, 0, 0, 0 };
    slit__list_hide(w); w->dd_choices = NULL;    /* its list has the choices of the last describe only */
    if (!slit__life_alive(&w->life)) return;
    slit__panel *p = &w->panel;
    slit__box was = { 0 }; int open = p->editing >= 0 && p->editing < p->n;
    if (open) was = p->box[p->editing];
    p->n = 0; w->text_used = 0; w->full = 0; w->stale = 0; w->describing = 1;
    w->d.describe(w, w->d.user);
    if (!w->life.destroyed) slit__edit_commit_if_gone(p, &was, open, &w->port, e);
    w->describing = 0;                           /* the layout is next, with nothing of the program's in between */
}
static void rebuild(slit__win *w) {
    if (is_busy(w)) { w->stale = 1; return; }
    for (int depth = 0; depth < 8 && slit__life_alive(&w->life); depth++) {
        slit__event e;
        describe_only(w, &e);
        if (!slit__life_alive(&w->life)) return;
        layout(w);                               /* closes the area if its box is gone */
        if (!slit__life_alive(&w->life)) return;
        InvalidateRect(w->hwnd, NULL, FALSE);
        if (!e.kind || !deliver(w, &e) || !slit__life_alive(&w->life)) break;
    }
    uia_notify(w);
}
/* What slit_gui_invalidate put off, before anyone reads the boxes; 0: the window is gone, and maybe w. */
static int settle(slit__win *w) {
    if (!w->stale || is_busy(w)) return 1;
    slit__life_retain(&w->life);
    rebuild(w);
    int alive = slit__life_alive(&w->life);
    slit__win_release(w);
    return alive;
}
slit_gui_status slit_gui_invalidate(slit__win *w) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if (w->describing && !w->committing) return SLIT_GUI_E_STATE;
    w->stale = 1;
    if (w->panel.editing >= 0 && !is_busy(w)) settle(w);        /* its box may go: that EDIT event never waits for a paint */
    else InvalidateRect(w->hwnd, NULL, FALSE);
    return SLIT_GUI_OK;
}
slit_gui_status slit_gui_set_status(slit__win *w, const wchar_t *s) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    int n = 0;
    while (s && s[n] && n < 127) { w->status[n] = s[n]; n++; }
    w->status[n] = 0;
    w->panel.status = w->status; w->panel.status_len = n;
    InvalidateRect(w->hwnd, NULL, FALSE);
    return SLIT_GUI_OK;
}
static void refresh_look(slit__win *w) {
    slit__read_look(w);
    InvalidateRect(w->hwnd, NULL, FALSE);
    if (w->edit) InvalidateRect(w->edit, NULL, TRUE);
    if (w->dd && slit__life_alive(&w->dd->life)) {
        w->dd->theme = w->theme;
        w->dd->d.palette = w->d.palette;
        refresh_look(w->dd);
    }
}
static void sync_surface(slit__win *w, int do_rebuild) {
    if (!slit__life_alive(&w->life) || !w->hwnd) return;
    RECT cr; GetClientRect(w->hwnd, &cr);
    slit__back_buffer(w, cr.right, cr.bottom);
    if (do_rebuild) rebuild(w);
    else { layout(w); InvalidateRect(w->hwnd, NULL, FALSE); }
}
static int holds(const slit__panel *p) {         /* the button is down on something */
    return p->drag || p->edit_btn_press || p->pressed >= 0 || p->press_sb != SLIT__HIT_NONE || p->press_hsb != SLIT__HIT_NONE;
}
slit_gui_status slit_gui_set_theme(slit__win *w, slit_gui_theme theme) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if (theme < SLIT_GUI_THEME_SYSTEM || theme > SLIT_GUI_THEME_DARK) return SLIT_GUI_E_ARG;
    w->theme = theme;
    refresh_look(w);
    return SLIT_GUI_OK;
}
slit_gui_status slit_gui_set_palette(slit__win *w, slit_gui_palette palette) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if ((unsigned)palette >= SLIT__P_COUNT) return SLIT_GUI_E_ARG;
    w->d.palette = palette;
    refresh_look(w);
    return SLIT_GUI_OK;
}
slit_gui_status slit_gui_close(slit__win *w) {   /* after the current message: never frees w under a caller */
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    return PostMessageW(w->hwnd, WM_CLOSE, 0, 0) ? SLIT_GUI_OK : SLIT_GUI_E_SYSTEM;
}
HWND slit_gui_hwnd(const slit__win *w) { return (w && slit__life_alive(&w->life)) ? w->hwnd : NULL; }
int slit_gui_px(const slit__win *w, int dip) { return slit__px(dip, w ? w->dpi : 96); }
bool slit_gui_box_rect(const slit__win *w, int id, int index, RECT *out_rect) {
    if (!out_rect) return false;
    *out_rect = (RECT){ 0, 0, 0, 0 };
    if (check_win(w) != SLIT_GUI_OK || !settle((slit__win *)w)) return false;
    slit__rect r;
    if (!slit__panel_find_box_rect(&w->panel, id, index, &r)) return false;
    *out_rect = (RECT){ r.l, r.t, r.r, r.b };
    return true;
}

static unsigned mods(void) {
    return (GetKeyState(VK_SHIFT) < 0 ? SLIT__M_SHIFT : 0) | (GetKeyState(VK_CONTROL) < 0 ? SLIT__M_CTRL : 0) |
           (GetKeyState(VK_MENU) < 0 ? SLIT__M_ALT : 0) |
           ((GetKeyState(VK_LWIN) < 0 || GetKeyState(VK_RWIN) < 0) ? SLIT__M_WIN : 0);
}
static void after(slit__win *w, int consumed, const slit__event *e) {
    if (!slit__life_alive(&w->life)) return;
    if (e->kind && deliver(w, e)) { if (slit__life_alive(&w->life)) rebuild(w); }
    else if (consumed && slit__life_alive(&w->life) && w->hwnd) { InvalidateRect(w->hwnd, NULL, FALSE); uia_notify(w); }
}

void slit__win_after(slit__win *w, const slit__event *e) {   /* modules: deliver, then repaint */
    if (check_win(w) != SLIT_GUI_OK) return;
    slit__life_retain(&w->life);
    after(w, 1, e);
    slit__win_release(w);
}

/* The native box's keys (D6, D6a): Enter, Esc, Tab (and Up, Down in one line) go to the router; an Esc that ends a
 * composition (WM_IME_ENDCOMPOSITION, or an external commit such as Jamotong's EM_REPLACESEL /
 * EN_CHANGE) only ends it. */
LRESULT CALLBACK slit__edit_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    slit__win *w = (slit__win *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (!w) return DefWindowProcW(h, m, wp, lp);
    WNDPROC old = w->edit_old;
    if (m == WM_NCDESTROY) {
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)old);
        if (w->edit == h) w->edit = NULL;
        return CallWindowProcW(old, h, m, wp, lp);
    }
    slit__life_retain(&w->life);
    LRESULT res = 0;
    int multi = w->edit_flags & SLIT__EDIT_MULTILINE;
    switch (m) {
    case WM_IME_ENDCOMPOSITION: w->ime_note = 1; break;
    case EM_REPLACESEL:
        if (lp && ((const wchar_t *)lp)[0] && !w->in_key) { w->ime_ext = 1; w->ime_ext_at = GetTickCount(); }
        break;
    case WM_KEYUP: w->ime_note = 0; break;
    case WM_KEYDOWN:
        if (is_busy(w)) goto done;
        if (wp == VK_PROCESSKEY) break;
        {
            int ended = w->ime_note || (w->ime_ext && (GetTickCount() - w->ime_ext_at) < 250u);
            w->ime_note = 0; w->ime_ext = 0;
            if (wp == VK_ESCAPE && ended) goto done;
        }
        if (wp == 'A' && (GetKeyState(VK_CONTROL) < 0) && (GetKeyState(VK_MENU) >= 0) && (GetKeyState(VK_SHIFT) >= 0)) {
            SendMessageW(h, EM_SETSEL, 0, -1);
            goto done;
        }
        if (wp == VK_TAB && multi && GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) {
            w->in_key++;                         /* Ctrl+Tab: a tab character in a multi-line box */
            SendMessageW(h, EM_REPLACESEL, TRUE, (LPARAM)L"\t");
            w->in_key--;
            goto done;
        }
        if (wp == VK_RETURN || wp == VK_ESCAPE || wp == VK_TAB || (!multi && (wp == VK_UP || wp == VK_DOWN))) {
            slit__event e;
            if (slit__panel_key(&w->panel, &w->port, (unsigned)wp, mods(), &e)) { after(w, 1, &e); goto done; }
        }
        goto call_in_key;
    case WM_CHAR:                                /* no beep, no stray character */
        if (wp == 0x01 || wp == 0x1B || wp == L'\t' || wp == 0x0A || (wp == L'\r' && !multi) ||
            ((w->edit_flags & SLIT__EDIT_MASKED) && (wp == 0x03 || wp == 0x18))) goto done;
        goto call_in_key;
    case WM_COPY:
        if (w->edit_flags & SLIT__EDIT_MASKED) goto done;
        break;
    case WM_CUT:
        if (w->edit_flags & SLIT__EDIT_MASKED) goto done;
        goto call_in_key;
    case WM_PASTE: case WM_CLEAR: case WM_UNDO:
    call_in_key:
        w->in_key++;
        res = CallWindowProcW(old, h, m, wp, lp);
        w->in_key--;
        goto done;
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN:
        res = CallWindowProcW(old, h, m, wp, lp);
        w->ime_note = 0; w->ime_ext = 0;
        goto done;
    }
    res = CallWindowProcW(old, h, m, wp, lp);
done:
    slit__win_release(w);
    return res;
}

void slit__back_buffer(slit__win *w, int cw, int ch) {
    if (w->back && w->back_w == cw && w->back_h == ch) return;
    if (w->back) {
        if (w->mdc && w->back_old) SelectObject(w->mdc, w->back_old);
        DeleteObject(w->back); w->back = NULL; w->back_old = NULL; w->back_w = w->back_h = 0;
    }
    if (cw <= 0 || ch <= 0 || w->life.destroyed || !w->hwnd || !w->mdc) return;
    BITMAPINFO bi = { .bmiHeader = { .biSize = sizeof(BITMAPINFOHEADER), .biWidth = cw, .biHeight = -ch, .biPlanes = 1, .biBitCount = 32 } };
    void *px; w->back = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &px, NULL, 0);   /* GDI draws text faster here than on a device bitmap */
    if (w->back) { w->back_old = SelectObject(w->mdc, w->back); w->back_w = cw; w->back_h = ch; }
}

static void closed(slit__win *w) {               /* once; the program's data may be gone after */
    if (w->closing) return;
    w->closing = 1;
    if (w->d.on_close) w->d.on_close(w, w->d.user);
}
/* What hangs on the window, before it goes or is given back. */
static void let_go(slit__win *w, HWND h) { slit__list_drop(w); hook_destroy(w); uia_destroy(w, h); slit__edit_drop(w); }

static int is_choice(const slit__panel *p, int b) {
    return b >= 0 && b < p->n && p->box[b].behaviour == SLIT__B_PICK && p->box[b].form == SLIT__PICK_CHOICE;
}
static bool key_down(slit__win *w, HWND h, UINT m, WPARAM wp, LPARAM lp) {
    slit__panel *p = &w->panel;
    slit__event e = { 0 };
    int sys = m == WM_SYSKEYDOWN, f = p->focus;
    if (p->capturing >= 0) {
        if (wp != VK_PROCESSKEY && slit__panel_capture_key(p, (unsigned)wp, mods(), 0, (int)((lp >> 24) & 1L), &e)) after(w, 1, &e);
        return true;
    }
    if (wp == VK_PROCESSKEY) return false;
    if (sys && wp == VK_MENU) {
        if (!(lp & (1L << 30))) w->alt_used = 0;
        if (slit__panel_alt(p, 1)) InvalidateRect(h, NULL, FALSE);
        return false;
    }
    if (p->editing < 0 && is_choice(p, f) && slit__box_focusable(&p->box[f]) &&
        (sys ? wp == VK_DOWN : wp == VK_SPACE || wp == VK_RETURN || wp == VK_F4)) {
        if (sys) w->alt_used = 1;
        p->show_keys = 0;
        InvalidateRect(h, NULL, FALSE);
        if (slit__list_open(w, f)) return true;
    }
    if (slit__panel_key(p, &w->port, (unsigned)wp, mods(), &e)) { if (sys) w->alt_used = 1; after(w, 1, &e); return true; }
    if (!w->owned_hwnd || wp != VK_ESCAPE) return false;
    int child = w->d.kind == SLIT_GUI_CHILD;
    if (is_focusable_popup(w) || (child && (w->d.flags & SLIT_GUI_FOCUSABLE))) slit_gui_hide(w);
    else if (!child) PostMessageW(h, WM_CLOSE, 0, 0);
    else return false;
    return true;
}
static void button_down(slit__win *w, HWND h, int x, int y) {
    slit__panel *p = &w->panel;
    slit__event e = { 0 };
    if (is_interactive_host(w) && !w->edit && GetFocus() != h) SetFocus(h);
    int c = slit__panel_down(p, &w->port, x, y, &e);
    if (holds(p) || p->click_again) SetCapture(h);
    else if (!c && w->d.kind == SLIT_GUI_POPUP && p->editing < 0) {
        w->win_drag = 1; GetCursorPos(&w->drag_pt); GetWindowRect(h, &w->drag_win); SetCapture(h);
    }
    after(w, c, &e);
    if (slit__life_alive(&w->life) && p->click_again) {   /* the commit is delivered and no dialog came: now the click */
        p->click_again = 0;
        c = slit__panel_down(p, &w->port, x, y, &e);
        if (!holds(p)) ReleaseCapture();
        after(w, c, &e);
    }
    if (slit__life_alive(&w->life) && w->edit && !p->drag && !p->edit_btn_press && GetFocus() != w->edit) SetFocus(w->edit);
}
static bool button_up(slit__win *w, HWND h, int x, int y) {
    slit__panel *p = &w->panel;
    slit__event e = { 0 }; slit__rect br;
    int had_cap = GetCapture() == h, b = p->pressed;
    if (w->win_drag) { w->win_drag = 0; if (had_cap) ReleaseCapture(); return true; }
    int list = p->press_inside && is_choice(p, b) && slit__panel_box_rect(p, b, &br) && slit__rect_has(br, x, y), c;
    if (list) { c = slit__panel_cancel_press(p); slit__panel_hover(p, x, y); }
    else c = slit__panel_up(p, &w->port, x, y, &e);
    if (had_cap) ReleaseCapture();
    if (list) { InvalidateRect(h, NULL, FALSE); slit__list_open(w, b); }
    else after(w, c, &e);
    return c || list || had_cap || w->owned_hwnd != 0;
}

bool slit_gui_handle_msg(slit__win *w, HWND h, UINT m, WPARAM wp, LPARAM lp, LRESULT *out) {
    if (!w || !h || w->hwnd != h || GetCurrentThreadId() != w->thread || !slit__life_alive(&w->life)) return false;
    if (slit__msg_reads_boxes(m) && (no_list(w) ? m != WM_PAINT : !settle(w))) return false;
    slit__life_retain(&w->life);
    LRESULT res = 0;
    bool handled = false;
    slit__event e = { 0, 0, 0, 0, 0 };
    switch (m) {
    case WM_ERASEBKGND: res = 1; handled = true; break;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        if (!w->back) { RECT c; GetClientRect(h, &c); slit__back_buffer(w, c.right, c.bottom); }   /* it failed before */
        if (w->back) {
            if (!no_list(w)) slit__panel_paint(&w->panel, &w->port);
            BitBlt(dc, 0, 0, w->back_w, w->back_h, w->mdc, 0, 0, SRCCOPY);
        }
        EndPaint(h, &ps);
        uia_notify(w);                           /* a new status text comes by no other way */
        handled = true;
        break;
    }
    case WM_SIZE: {
        int cw = (int)LOWORD(lp), ch = (int)HIWORD(lp);
        slit__back_buffer(w, cw, ch);
        if (cw > 0 && ch > 0) { layout(w); InvalidateRect(h, NULL, FALSE); }
        handled = w->owned_hwnd != 0;
        break;
    }
    case WM_DPICHANGED: case WM_DPICHANGED_AFTERPARENT: {   /* the second for a child: its parent sizes it */
        RECT *r = (RECT *)lp;
        w->dpi = r ? HIWORD(wp) : slit__dpi_of(h); slit__make_fonts(w);
        if (r && (w->owned_hwnd || !(GetWindowLongW(h, GWL_STYLE) & WS_CHILD)))
            SetWindowPos(h, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        if (slit__life_alive(&w->life)) rebuild(w);   /* fixed widths convert again */
        handled = w->owned_hwnd != 0;
        break;
    }
    case WM_SETTINGCHANGE: case WM_THEMECHANGED: case WM_SYSCOLORCHANGE:   /* D10: never per paint */
        slit__read_look(w); InvalidateRect(h, NULL, FALSE);
        if (w->edit) InvalidateRect(w->edit, NULL, TRUE);
        break;
    case WM_SHOWWINDOW: if (wp) slit__read_look(w); hook_show(w, wp != 0); break;
    case WM_MOUSEACTIVATE:
        if (!is_interactive_host(w)) { res = MA_NOACTIVATE; handled = true; }
        break;
    case WM_ACTIVATE:
        if (is_focusable_popup(w) && LOWORD(wp) == WA_INACTIVE && !(w->dd && (HWND)lp == w->dd->hwnd)) {
            slit__win *o = slit__list_owner(w);  /* w is a list: its popup stayed for it, and takes it along when it goes */
            ShowWindow(h, SW_HIDE);
            if (o && slit__life_alive(&w->life) && is_focusable_popup(o) && o->hwnd && o->hwnd != (HWND)lp) ShowWindow(o->hwnd, SW_HIDE);
            handled = true;
        }
        break;
    case WM_GETDLGCODE:
        if (w->d.kind == SLIT_GUI_CHILD || (GetWindowLongW(h, GWL_STYLE) & WS_CHILD)) {
            res = DLGC_WANTARROWS | DLGC_WANTTAB;
            handled = true;
        }
        break;
    case WM_NCHITTEST:
        if (w->d.kind == SLIT_GUI_OVERLAY) { res = HTTRANSPARENT; handled = true; }
        break;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && w->panel.editing >= 0) {
            POINT pt;
            if (GetCursorPos(&pt) && ScreenToClient(h, &pt)) {
                int cm = slit__panel_edit_cursor(&w->panel, pt.x, pt.y);
                if (cm > 0) {
                    static const LPCWSTR ids[4] = {
                        (LPCWSTR)IDC_SIZEALL, (LPCWSTR)IDC_SIZEWE, (LPCWSTR)IDC_SIZENS, (LPCWSTR)IDC_SIZENWSE
                    };
                    SetCursor(LoadCursorW(NULL, ids[cm - 1]));
                    res = TRUE; handled = true;
                }
            }
        }
        break;
    case WM_GETOBJECT:
        if (w->uia_ops && w->uia_ops->getobject) {
            intptr_t r = 0;
            if (w->uia_ops->getobject(w->uia_ctx, h, (uintptr_t)wp, (intptr_t)lp, &r)) {
                res = (LRESULT)r; handled = true;
            }
        }
        break;
    case WM_SETFOCUS:
        if (w->edit && !w->committing) { SetFocus(w->edit); handled = true; }
        else if (!w->focus_seen && !w->committing &&
                 slit__panel_focus_open(&w->panel, &w->port)) {
            InvalidateRect(h, NULL, FALSE); handled = true;
        } else handled = w->owned_hwnd != 0;
        w->focus_seen = 1;
        if (!w->edit) uia_notify(w);
        break;
    case WM_COMMAND:
        if ((HWND)lp == w->edit && HIWORD(wp) == EN_CHANGE) {
            if (!w->in_key) { w->ime_ext = 1; w->ime_ext_at = GetTickCount(); }
            if (!w->setting_edit && !is_busy(w) && w->panel.editing >= 0 && w->panel.editing < w->panel.n) {
                slit__box *eb = &w->panel.box[w->panel.editing];
                if ((eb->flags & SLIT__BF_EDIT_LIVE) && eb->buf && eb->cap > 0) {
                    int got = slit__edit_read(w->edit, eb->buf, eb->cap);
                    slit__event le = { 0 };
                    if (slit__panel_edit_live(&w->panel, eb->buf, got, &le)) { w->in_change++; after(w, 0, &le); w->in_change--; }
                }
            }
            handled = true;
        }
        break;
    case WM_CTLCOLOREDIT:
        if ((HWND)lp == w->edit) {
            HDC dc = (HDC)wp;
            SetTextColor(dc, cref(w->look.c[SLIT__C_FG])); SetBkColor(dc, cref(w->look.c[SLIT__C_EDIT_BG]));
            SetDCBrushColor(dc, cref(w->look.c[SLIT__C_EDIT_BG]));
            res = (LRESULT)GetStockObject(DC_BRUSH);
            handled = true;
        }
        break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: handled = key_down(w, h, m, wp, lp); break;
    case WM_CHAR: case WM_SYSCHAR:
        if (w->panel.capturing >= 0) { res = 0; handled = true; break; }
        if (m == WM_SYSCHAR && w->alt_used) { res = 0; handled = true; }
        break;
    case WM_SYSKEYUP: case WM_KEYUP:
        if (w->panel.capturing >= 0) {
            int c = slit__panel_capture_key(&w->panel, (unsigned)wp, mods(), 1, (int)((lp >> 24) & 1L), &e);
            if (c) after(w, 1, &e);
            res = 0; handled = true;
            break;
        }
        if (wp == VK_MENU) {
            int was_shown = w->panel.show_keys;
            if (slit__panel_alt(&w->panel, 0)) InvalidateRect(h, NULL, FALSE);
            if (w->alt_used || was_shown) { w->alt_used = 0; res = 0; handled = true; }
        }
        break;
    case WM_SYSCOMMAND:
        if (((wp & 0xFFF0) == SC_KEYMENU && lp == 0) ||
            (w->panel.capturing >= 0 && (wp & 0xFFF0) == SC_KEYMENU)) {
            res = 0; handled = true;
        }
        break;
    case WM_KILLFOCUS:
        w->alt_used = 0; w->win_drag = 0;
        slit__panel_capture_cancel(&w->panel);
        if (slit__panel_alt(&w->panel, 0) | slit__panel_cancel_press(&w->panel))
            InvalidateRect(h, NULL, FALSE);
        uia_notify(w); break;
    case WM_LBUTTONDOWN: button_down(w, h, (short)LOWORD(lp), (short)HIWORD(lp)); handled = true; break;
    case WM_MOUSEMOVE: {
        if (w->win_drag) {
            POINT pt; GetCursorPos(&pt);
            SetWindowPos(h, NULL, w->drag_win.left + (pt.x - w->drag_pt.x),
                         w->drag_win.top + (pt.y - w->drag_pt.y), 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            handled = true;
            break;
        }
        if (!w->tracking_mouse) {
            TRACKMOUSEEVENT tme = { sizeof tme, TME_LEAVE, h, 0 };
            if (TrackMouseEvent(&tme)) w->tracking_mouse = 1;
        }
        int c = slit__panel_move(&w->panel, &w->port, (short)LOWORD(lp), (short)HIWORD(lp), &e);
        if (c) { after(w, 1, &e); handled = true; } else handled = w->owned_hwnd != 0;
        break;
    }
    case WM_MOUSELEAVE:
        w->tracking_mouse = 0;
        if (slit__panel_hover_leave(&w->panel)) InvalidateRect(h, NULL, FALSE);
        handled = w->owned_hwnd != 0;
        break;
    case WM_LBUTTONUP: handled = button_up(w, h, (short)LOWORD(lp), (short)HIWORD(lp)); break;
    case WM_CAPTURECHANGED:
        w->win_drag = 0; w->panel.click_again = 0;
        if (slit__panel_cancel_press(&w->panel)) InvalidateRect(h, NULL, FALSE);
        handled = w->owned_hwnd != 0;
        break;
    case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: {
        int horiz = (m == WM_MOUSEHWHEEL) || ((GetKeyState(VK_SHIFT) < 0) && w->panel.has_hbar);
        int notches = slit__wheel_step(horiz ? &w->hwheel_acc : &w->wheel_acc, (short)HIWORD(wp), WHEEL_DELTA);
        int moved = notches && (horiz ? slit__panel_hwheel(&w->panel, m == WM_MOUSEHWHEEL ? notches : -notches)
                                      : slit__panel_wheel(&w->panel, notches));
        if (moved) { InvalidateRect(h, NULL, FALSE); handled = true; }
        else handled = w->owned_hwnd != 0;
        break;
    }
    case WM_CLOSE:
        if (w->owned_hwnd) {
            closed(w);
            if (!w->life.destroyed) DestroyWindow(h);
            handled = true;
        }
        break;
    case WM_DESTROY:
        let_go(w, h);
        closed(w);
        if (w->d.flags & SLIT_GUI_QUIT_ON_CLOSE) PostQuitMessage(0);
        handled = w->owned_hwnd != 0;
        break;
    case WM_NCDESTROY:
        if (w->owned_hwnd) SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        w->hwnd = NULL;
        slit__life_detach(&w->life);             /* drop attached ref; win_release drops this message's ref */
        break;
    default:
        if (w->hook_ops && w->hook_ops->msg && w->hook_ops->msg(w->hook_ctx, m, (uintptr_t)wp, (intptr_t)lp))
            handled = true;
        break;
    }
    if (handled && out) *out = res;
    slit__win_release(w);
    return handled;
}

static LRESULT CALLBACK win_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    slit__win *w = (slit__win *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        w = ((CREATESTRUCTW *)lp)->lpCreateParams;
        if (!w) return FALSE;
        w->hwnd = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)w);
        slit__life_attach(&w->life);
        return DefWindowProcW(h, m, wp, lp);     /* it stores CREATESTRUCT.lpszName: the title */
    }
    LRESULT res = 0;
    if (w && slit_gui_handle_msg(w, h, m, wp, lp, &res)) return res;
    return DefWindowProcW(h, m, wp, lp);
}

/* The end of a call that held w (slit__life_retain) while the program's code could run. */
static slit_gui_status leave(slit__win *w) {
    slit_gui_status st = slit__life_alive(&w->life) ? SLIT_GUI_OK : SLIT_GUI_E_STATE;
    slit__win_release(w);
    return st;
}
/* The edit box open now commits first, as with a click on box i. Returns where i is then, -1: gone. The caller holds w. */
static int leave_edit(slit__win *w, int i) {
    slit__panel *p = &w->panel;
    if (i < 0 || p->editing < 0 || p->editing == i) return i;
    int id = p->box[i].id, index = p->box[i].index, kind = p->box[i].behaviour; slit__event e;
    slit__panel_edit_end(p, &w->port, 2, &e);
    after(w, 1, &e);
    return slit__life_alive(&w->life) ? slit__panel_find_on(p, id, index, kind) : -1;
}
int slit__win_go(slit__win *w, int i) {
    slit__panel *p = slit__win_idle_panel(w);
    if (!p || w->committing) return SLIT_GUI_E_STATE;
    if (i < 0 || i >= p->n || !slit__box_focusable(&p->box[i])) return SLIT_GUI_E_ARG;
    if (p->box[i].behaviour == SLIT__B_EDIT) return slit_gui_edit_open(w, p->box[i].id, p->box[i].index);
    slit__life_retain(&w->life);
    if (p->capturing >= 0) slit__panel_capture_cancel(p);
    i = leave_edit(w, i);
    if (i >= 0) {
        slit__panel_set_focus(p, i); slit__panel_reveal(p, i);
        if (GetFocus() != w->hwnd) SetFocus(w->hwnd);
        after(w, 1, &(slit__event){ 0 });
    }
    slit_gui_status st = leave(w);
    return (int)(st == SLIT_GUI_OK && i < 0 ? SLIT_GUI_E_ARG : st);
}
slit_gui_status slit_gui_edit_open(slit__win *w, int id, int index) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if (is_busy(w) || !settle(w)) return SLIT_GUI_E_STATE;
    slit__panel *p = &w->panel;
    slit__life_retain(&w->life);
    int i = leave_edit(w, slit__panel_find(p, id, index, SLIT__B_EDIT));
    if (i < 0) st = SLIT_GUI_E_ARG;
    else if (p->editing == i && w->edit) SetFocus(w->edit);
    else if (!slit__panel_edit_open(p, &w->port, i)) st = SLIT_GUI_E_STATE;
    if (slit__life_alive(&w->life)) InvalidateRect(w->hwnd, NULL, FALSE);
    slit_gui_status alive = leave(w);
    return alive ? alive : st;
}

static void no_ime(HWND h) {
    typedef BOOL (WINAPI *fn_t)(HWND, void *, DWORD);
    static void *volatile slot;
    fn_t fn = (fn_t)slit__resolve_proc(&slot, L"imm32.dll", "ImmAssociateContextEx", 1);
    if (fn) fn(h, NULL, 0);
}

slit_gui_status slit_gui_show_at(slit__win *w, RECT anchor) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if (is_busy(w)) return SLIT_GUI_E_STATE;
    int is_child = (w->d.kind == SLIT_GUI_CHILD);
    if (is_child && (!w->d.owner || !IsWindow(w->d.owner))) return SLIT_GUI_E_ARG;
    slit__life_retain(&w->life);
    HWND z = is_child ? HWND_TOP : (w->d.kind == SLIT_GUI_PANEL ? NULL : HWND_TOPMOST);
    UINT zf = is_child ? 0 : (w->d.kind == SLIT_GUI_PANEL ? SWP_NOZORDER : 0);
    RECT work = { 0, 0, 0, 0 };
    int dpi = 0;
    if (is_child) {
        GetClientRect(w->d.owner, &work);
        w->panel.framed = 1;
        dpi = slit__dpi_of(w->d.owner);
    } else {
        HMONITOR mon = MonitorFromRect(&anchor, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = { .cbSize = sizeof mi };
        if (mon && GetMonitorInfoW(mon, &mi)) work = mi.rcWork;
        else SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        dpi = slit__dpi_of_monitor(mon);
        if (dpi <= 0) {
            if (!IsWindowVisible(w->hwnd))
                SetWindowPos(w->hwnd, z, anchor.left, anchor.bottom, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | zf);
            dpi = slit__life_alive(&w->life) ? slit__dpi_of(w->hwnd) : 0;
        }
    }
    if (!slit__life_alive(&w->life)) return leave(w);
    if (dpi > 0 && dpi != w->dpi) { w->dpi = dpi; slit__make_fonts(w); }
    slit__read_look(w);
    for (int depth = 0; depth < 8 && slit__life_alive(&w->life); depth++) {
        slit__event e;
        describe_only(w, &e);
        if (!e.kind || !slit__life_alive(&w->life) || !deliver(w, &e)) break;
    }
    if (!slit__life_alive(&w->life)) return leave(w);
    int work_w = work.right - work.left, work_h = work.bottom - work.top;
    int mw = 0, mh = 0, cw = 0, ch = 0;
    slit__popup_fit_size(NULL, w->d.width_dip, w->d.height_dip, w->dpi, work_w, work_h, &mw, &mh);
    slit__panel *p = &w->panel;
    slit__panel_layout(p, &w->port, (slit__rect){ 0, 0, mw, mh });
    slit__popup_fit_size(p, w->d.width_dip, w->d.height_dip, w->dpi, work_w, work_h, &cw, &ch);
    int ow = cw, oh = ch;
    if (w->d.kind == SLIT_GUI_PANEL) {
        RECT adj = { 0, 0, cw, ch };
        slit__frame_of(&adj, kinds[0].style, w->dpi);
        ow = adj.right - adj.left; oh = adj.bottom - adj.top;
    }
    slit__rect pos = slit__place_popup((slit__rect){ anchor.left, anchor.top, anchor.right, anchor.bottom },
                                       ow, oh, (slit__rect){ work.left, work.top, work.right, work.bottom });
    int activate = is_child ? ((w->d.flags & SLIT_GUI_FOCUSABLE) != 0) : is_interactive_host(w);
    UINT swp = zf | SWP_SHOWWINDOW | (activate ? 0u : SWP_NOACTIVATE);
    SetWindowPos(w->hwnd, z, pos.l, pos.t, pos.r - pos.l, pos.b - pos.t, swp);
    if (slit__life_alive(&w->life) && w->hwnd) {
        hook_show(w, 1);
        sync_surface(w, 0);
        if (activate) {
            if (!is_child) SetForegroundWindow(w->hwnd);
            SetFocus(w->hwnd);
        }
    }
    return leave(w);
}

slit_gui_status slit_gui_show(slit__win *w) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if (is_busy(w)) return SLIT_GUI_E_STATE;
    slit__life_retain(&w->life);
    int dpi = slit__dpi_of(w->hwnd);
    if (dpi != w->dpi) { w->dpi = dpi; slit__make_fonts(w); }
    slit__read_look(w);
    sync_surface(w, 1);
    if (slit__life_alive(&w->life) && w->hwnd) {
        ShowWindow(w->hwnd, is_interactive_host(w) ? SW_SHOW : SW_SHOWNOACTIVATE);
        hook_show(w, 1);
    }
    return leave(w);
}

slit_gui_status slit_gui_hide(slit__win *w) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    slit__life_retain(&w->life);
    w->win_drag = 0; slit__list_hide(w);
    if (w->hwnd && w->d.kind == SLIT_GUI_CHILD && w->d.owner && IsWindow(w->d.owner)) {
        if (GetFocus() == w->hwnd) SetFocus(w->d.owner);
    } else if (is_focusable_popup(w) && w->d.owner && IsWindow(w->d.owner)) {
        HWND cur = GetForegroundWindow(), foc = GetFocus();
        if (cur == w->hwnd || foc == w->hwnd) SetForegroundWindow(w->d.owner);
    }
    if (slit__life_alive(&w->life)) ShowWindow(w->hwnd, SW_HIDE);
    hook_show(w, 0);
    return leave(w);
}

bool slit_gui_visible(const slit__win *w) { return check_win(w) == SLIT_GUI_OK && IsWindowVisible(w->hwnd); }

/* Checks d and makes the window's block; w->d has the defaults filled in. */
static slit_gui_status win_new(const slit_gui_desc *d, int has_owner, slit__win **out) {
    slit__desc_spec in = { d->kind, d->describe != NULL, has_owner, d->flags, d->font_dip, d->width_dip, d->height_dip,
                           d->max_boxes, d->text_units, d->edit_lines, d->multi_lines }, dn;
    if (slit__desc_normalize(&in, &dn) < 0) return SLIT_GUI_E_ARG;
    if ((unsigned)d->palette >= SLIT__P_COUNT) return SLIT_GUI_E_ARG;
    slit__win_arena_plan pl;
    if (slit__win_arena_calc(sizeof(slit__win), dn.max_boxes, dn.text_units, &pl) < 0) return SLIT_GUI_E_ARG;
    unsigned char *mem = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, pl.total_bytes);   /* one block (D13) */
    if (!mem) return SLIT_GUI_E_SYSTEM;
    slit__arena a; slit__panel pan = { 0 }; wchar_t *txt = NULL; slit__width *widths = NULL;
    slit__arena_init(&a, mem, pl.total_bytes);
    slit__win *w = slit__win_arena_bind(&a, sizeof *w, &pl, &pan, &txt, &widths);
    if (!w) { HeapFree(GetProcessHeap(), 0, mem); return SLIT_GUI_E_SYSTEM; }

    w->d = *d;
    w->d.font_dip = dn.font_dip; w->d.width_dip = dn.width_dip; w->d.height_dip = dn.height_dip;
    w->d.max_boxes = dn.max_boxes; w->d.text_units = dn.text_units;
    w->d.edit_lines = dn.edit_lines; w->d.multi_lines = dn.multi_lines;
    w->max_boxes = pl.max_boxes; w->text_cap = pl.text_cap; w->text = txt; w->widths = widths; w->width_cap = pl.width_cap;
    w->panel = pan;
    w->panel.edit_lines = dn.edit_lines; w->panel.multi_lines = dn.multi_lines;
    w->panel.unicode = (dn.flags & SLIT_GUI_UNICODE_GLYPHS) != 0;
    w->panel.look = &w->look;
    slit__panel_init(&w->panel);
    w->panel.no_wrap = (dn.flags & SLIT_GUI_NO_WRAP) != 0;
    w->panel.tight = (dn.flags & SLIT_GUI_TIGHT) != 0;
    w->panel.docked_edit = (dn.flags & SLIT_GUI_DOCKED_EDIT) != 0;
    w->panel.framed = (dn.kind == SLIT_GUI_POPUP);
    w->thread = GetCurrentThreadId();
    slit__life_init(&w->life);
    w->port = (slit__port){ w, slit__g_fill, slit__g_text, slit__g_content, slit__g_clip, slit__g_measure, slit__g_fit, slit__g_edit_open, slit__g_edit_text, slit__g_edit_close };
    w->mdc = CreateCompatibleDC(NULL);
    if (!w->mdc) { slit__win_release(w); return SLIT_GUI_E_SYSTEM; }
    slit__read_look(w);
    *out = w;
    return SLIT_GUI_OK;
}

slit_gui_status slit__attach(HWND hwnd, const slit_gui_desc *d, slit__win **out) {
    if (!hwnd || !IsWindow(hwnd) || !d || !out) return SLIT_GUI_E_ARG;
    *out = NULL;
    if (GetWindowThreadProcessId(hwnd, NULL) != GetCurrentThreadId()) return SLIT_GUI_E_THREAD;
    int has_owner = d->owner != NULL || GetParent(hwnd) != NULL || GetWindow(hwnd, GW_OWNER) != NULL ||
                    (GetWindowLongW(hwnd, GWL_STYLE) & WS_CHILD) != 0;
    slit__win *w = NULL;
    slit_gui_status st = win_new(d, has_owner, &w);
    if (st != SLIT_GUI_OK) return st;
    w->hwnd = hwnd; w->owned_hwnd = 0;
    slit__life_attach(&w->life);
    no_ime(hwnd);
    w->dpi = slit__dpi_of(hwnd); slit__make_fonts(w);
    slit__read_look(w);
    sync_surface(w, 1);
    st = leave(w);
    if (st == SLIT_GUI_OK) *out = w;
    return st;
}

slit_gui_status slit_gui_detach(slit__win *w) {
    slit_gui_status st = check_win(w);
    if (st != SLIT_GUI_OK) return st;
    if ((w->describing && !w->committing) || w->owned_hwnd) return SLIT_GUI_E_STATE;
    slit__life_retain(&w->life);
    let_go(w, w->hwnd);
    w->hwnd = NULL;
    slit__life_detach(&w->life);
    slit__win_release(w);
    return SLIT_GUI_OK;
}

slit_gui_status slit__create(const slit_gui_desc *d, slit__win **out) {
    static volatile LONG cls_ok;
    if (!d || !out) return SLIT_GUI_E_ARG;
    *out = NULL;
    if (d->kind == SLIT_GUI_CHILD && (!d->owner || !IsWindow(d->owner))) return SLIT_GUI_E_ARG;

    HINSTANCE inst = NULL;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            (LPCWSTR)(const void *)win_proc, &inst) || !inst)
        inst = GetModuleHandleW(NULL);
    if (!InterlockedCompareExchange(&cls_ok, 0, 0)) {
        WNDCLASSW wc = { 0, win_proc, 0, 0, inst, NULL, LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), NULL, NULL, L"SlitGUI" };
        for (int again = 0; !RegisterClassW(&wc); again = 1) {   /* it outlives a DLL: ours, or one's that was at this address */
            WNDCLASSW old;
            if (again || GetLastError() != ERROR_CLASS_ALREADY_EXISTS || !GetClassInfoW(inst, wc.lpszClassName, &old)) return SLIT_GUI_E_SYSTEM;
            if (old.lpfnWndProc == win_proc) break;
            UnregisterClassW(wc.lpszClassName, inst);
        }
        InterlockedExchange(&cls_ok, 1);
    }

    slit__win *w = NULL;
    slit_gui_status st = win_new(d, d->owner != NULL, &w);
    if (st != SLIT_GUI_OK) return st;
    w->owned_hwnd = 1;
    const slit_gui_desc dn = w->d;
    int cx = dn.kind == SLIT_GUI_PANEL ? CW_USEDEFAULT : 0, cy = dn.kind == SLIT_GUI_PANEL ? CW_USEDEFAULT : 0;
    int cw = dn.kind == SLIT_GUI_PANEL ? 100 : dn.kind == SLIT_GUI_CHILD ? 0 : 1;
    int ch = dn.kind == SLIT_GUI_PANEL ? 100 : dn.kind == SLIT_GUI_CHILD ? 0 : 1;
    DWORD style = kinds[dn.kind].style;
    if (dn.kind == SLIT_GUI_CHILD && (dn.flags & SLIT_GUI_HIDDEN)) style &= ~WS_VISIBLE;
    DWORD ex = kinds[dn.kind].ex;
    if (dn.kind == SLIT_GUI_POPUP && (dn.flags & SLIT_GUI_FOCUSABLE)) ex &= ~WS_EX_NOACTIVATE;
    HWND h = CreateWindowExW(ex, L"SlitGUI", d->title ? d->title : L"", style,
                             cx, cy, cw, ch, d->owner, NULL, inst, w);
    if (!h) { slit__life_detach(&w->life); slit__win_release(w); return SLIT_GUI_E_SYSTEM; }
    if (dn.kind == SLIT_GUI_OVERLAY) SetLayeredWindowAttributes(h, 0, 235, LWA_ALPHA);
    no_ime(h);
    w->dpi = slit__dpi_of(h); slit__make_fonts(w);
    if (dn.kind == SLIT_GUI_PANEL) {
        slit__read_look(w);
        RECT r = { 0, 0, slit__px(dn.width_dip, w->dpi), slit__px(dn.height_dip, w->dpi) };
        slit__frame_of(&r, style, w->dpi);
        SetWindowPos(h, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        sync_surface(w, 1);
        if (slit__life_alive(&w->life) && w->hwnd && !(dn.flags & SLIT_GUI_HIDDEN)) ShowWindow(h, SW_SHOW);
    } else if (dn.kind == SLIT_GUI_CHILD) {
        if (dn.width_dip > 0 && dn.height_dip > 0)
            SetWindowPos(h, NULL, 0, 0, slit__px(dn.width_dip, w->dpi), slit__px(dn.height_dip, w->dpi),
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        sync_surface(w, 1);
    }
    st = leave(w);
    if (st == SLIT_GUI_OK) *out = w;
    return st;
}
