/* L2 panel: the router: keys, the pointer, the wheel, and what they do to the boxes. */
#include "panel_int.h"

static unsigned buf_sum(const slit__box *x) {            /* FNV-1a of the text */
    unsigned h = 2166136261u;
    for (int i = 0; x->buf && i < x->cap && x->buf[i]; i++) h = (h ^ (unsigned)x->buf[i]) * 16777619u;
    return h;
}
static int edit_reflow(slit__panel *p, const slit__port *port, int old_h) {
    slit__panel_areas(p);
    if ((p->edit_area.b - p->edit_area.t) == old_h) return 0;
    slit__panel_reflow(p, port);
    return 1;
}
int slit__panel_edit_open(slit__panel *p, const slit__port *port, int b) {
    if (b < 0 || b >= p->n || p->box[b].behaviour != SLIT__B_EDIT || (p->box[b].flags & SLIT__BF_DISABLED)) return 0;
    if (!port->edit_open) return 0;
    int inl = slit__panel_is_inline_edit(p, b);
    if (!inl && p->edit_lines <= 0) return 0;
    int old_h = p->edit_area.b - p->edit_area.t, n = 0;
    slit__box *x = &p->box[b];
    while (x->buf && n < x->cap && x->buf[n]) n++;
    if (n > 0 && n == x->cap) x->buf[n - 1] = 0;         /* the program left out the end */
    p->editing = b; p->eid = x->id; p->eindex = x->index;
    p->edit_sum = buf_sum(&p->box[b]);
    slit__panel_reset_edit_state(p);
    p->show_keys = 0; p->hover = p->pressed = -1; p->press_inside = 0;
    slit__panel_set_focus(p, b);
    if (edit_reflow(p, port, old_h) || inl) slit__panel_reveal(p, b);
    else slit__panel_bar(p);
    slit__rect er = slit__panel_compute_edit_rects(p, port, &p->edit_box);
    port->edit_open(port->ctx, er, x->buf && x->cap > 0 ? x->buf : L"", x->cap, slit__panel_edit_flags_of(x));
    return 1;
}

int slit__panel_edit_live(slit__panel *p, const wchar_t *text, int len, slit__event *e) {
    if (!e) return 0;
    e->kind = 0;
    if (!p || p->editing < 0 || p->editing >= p->n) return 0;
    slit__box *x = &p->box[p->editing];
    if (x->behaviour != SLIT__B_EDIT || !(x->flags & SLIT__BF_EDIT_LIVE) || !x->buf || x->cap <= 0)
        return 0;
    int lim = x->cap - 1;
    int n = 0;
    if (text && len != 0) {
        while (n < lim && (len < 0 || n < len) && text[n]) {
            x->buf[n] = text[n];
            n++;
        }
    }
    x->buf[n] = 0;
    *e = (slit__event){ SLIT__B_EDIT, x->id, x->index, 1, x->buf };
    return 1;
}

int slit__panel_capture_key(slit__panel *p, unsigned vk, unsigned mods, int is_up, int extended, slit__event *e) {
    if (e) e->kind = 0;
    if (!p || p->capturing < 0 || !p->cap_ops || !p->cap_ops->key) return 0;
    return p->cap_ops->key(p, vk, mods, is_up, extended, e);
}
void slit__panel_capture_cancel(slit__panel *p) {
    if (!p || p->capturing < 0) return;
    if (p->cap_ops && p->cap_ops->cancel) p->cap_ops->cancel(p);
    else { p->capturing = -1; p->cap_pending_mod = 0; }
}

int slit__panel_edit_end(slit__panel *p, const slit__port *port, int commit, slit__event *e) {
    e->kind = 0;
    int b = p->editing;
    if (b < 0) return 0;
    slit__box *x = &p->box[b];
    if (commit && x->buf && x->cap > 0) {         /* 2: only if changed since it opened */
        port->edit_text(port->ctx, x->buf, x->cap);
        if (commit != 2 || buf_sum(x) != p->edit_sum) *e = (slit__event){ SLIT__B_EDIT, x->id, x->index, 0, x->buf };
    }
    port->edit_close(port->ctx);
    int old_h = p->edit_area.b - p->edit_area.t;
    p->editing = -1; p->drag = 0;
    p->edit_box = (slit__rect){ 0, 0, 0, 0 };
    slit__panel_reset_edit_state(p);
    if (!edit_reflow(p, port, old_h)) slit__panel_bar(p);
    return 1;
}

/* Space, Enter or a click on b. */
static int activate(slit__panel *p, const slit__port *port, int b, slit__event *e) {
    slit__box *x = &p->box[b];
    if (!slit__box_focusable(x)) return 0;
    switch (x->behaviour) {
    case SLIT__B_PRESS: break;
    case SLIT__B_TOGGLE: x->value = !x->value; break;
    case SLIT__B_PICK:
        if (x->form == SLIT__PICK_CHOICE) {
            if (x->max < x->min) return 0;
            x->value = (x->value >= x->max || x->value < x->min) ? x->min : (int)((unsigned)x->value + 1u);
            break;
        }
        slit__panel_clear_pick_group(p, x->form, x->group);
        x->value = 1; break;
    case SLIT__B_RANGE: return 1;
    case SLIT__B_EDIT: return slit__panel_edit_open(p, port, b);
    case SLIT__B_CAPTURE:
        if (p->cap_ops && p->cap_ops->activate && p->cap_ops->activate(p, b)) return 1;
        return 0;
    }
    *e = (slit__event){ x->behaviour, x->id, x->index, x->value, 0 };
    return 1;
}

/* Left and Right, Home and End, PgUp and PgDn on a value. */
static int step(slit__panel *p, int b, int dir, unsigned mag, int to, slit__event *e) {
    slit__box *x = &p->box[b];
    if (x->behaviour == SLIT__B_PICK && x->form != SLIT__PICK_CHOICE) {   /* move the choice in the group */
        if (to) return 0;
        for (int k = 1; k < p->n; k++) {
            int i = ((b + (dir > 0 ? k : -k)) % p->n + p->n) % p->n;
            slit__box *y = &p->box[i];
            if (y->behaviour == SLIT__B_PICK && y->form == x->form && y->group == x->group && slit__box_focusable(y)) {
                slit__panel_set_focus(p, i); slit__panel_reveal(p, i);
                slit__panel_clear_pick_group(p, x->form, x->group);
                y->value = 1;
                *e = (slit__event){ SLIT__B_PICK, y->id, y->index, 1, 0 };
                return 1;
            }
        }
        return 1;
    }
    if (x->behaviour != SLIT__B_RANGE && x->behaviour != SLIT__B_PICK) return 0;
    if (x->max < x->min) return 0;
    unsigned span = (unsigned)x->max - (unsigned)x->min;
    unsigned cur = x->value <= x->min ? 0u : x->value >= x->max ? span : (unsigned)x->value - (unsigned)x->min;
    int v = x->value;
    if (to < 0) v = x->min;
    else if (to > 0) v = x->max;
    else if (x->behaviour == SLIT__B_PICK) {     /* a choice wraps */
        if (dir > 0) v = (x->value < x->min || mag > span - cur) ? x->min : (int)((unsigned)x->min + cur + mag);
        else if (dir < 0) v = (x->value > x->max || mag > cur) ? x->max : (int)((unsigned)x->min + cur - mag);
    } else {
        if (dir > 0) { unsigned next = mag >= span - cur ? span : cur + mag; v = (int)((unsigned)x->min + next); }
        else if (dir < 0) { unsigned next = mag >= cur ? 0u : cur - mag; v = (int)((unsigned)x->min + next); }
    }
    if (v != x->value) { x->value = v; *e = (slit__event){ x->behaviour, x->id, x->index, v, 0 }; }
    return 1;
}

static int move_focus(slit__panel *p, int d) {
    int f = slit__panel_next_focus(p, p->focus >= 0 ? p->focus : (d > 0 ? -1 : 0), d);
    if (f < 0) return 0;
    slit__panel_set_focus(p, f); slit__panel_reveal(p, f);
    return 1;
}
/* Keyboard focus that lands on an EDIT box opens it, so typing goes straight in. */
int slit__panel_focus_open(slit__panel *p, const slit__port *port) {
    int f = p->focus;
    if (f < 0 || f >= p->n || p->editing >= 0 || p->box[f].behaviour != SLIT__B_EDIT) return 0;
    if ((p->box[f].flags & SLIT__BF_MULTILINE) && !slit__panel_is_inline_edit(p, f)) return 0;   /* Enter, F2, a click */
    return slit__panel_edit_open(p, port, f);
}
static int arrive(slit__panel *p, const slit__port *port, int d) {
    if (!move_focus(p, d)) return 0;
    slit__panel_focus_open(p, port);
    return 1;
}
static int scroll(slit__panel *p, int to) { p->top = to; slit__panel_bar(p); return 1; }
static int hscroll(slit__panel *p, int to) { p->scroll_x = to; slit__panel_bar(p); return 1; }
static int hstep_px(const slit__panel *p) { return p->m.cell > 0 ? 2 * p->m.cell : (p->m.line_h > 0 ? p->m.line_h : 16); }

int slit__panel_alt(slit__panel *p, int on) {
    int next = (on && p->editing < 0 && p->capturing < 0) ? 1 : 0;
    if (p->show_keys == next) return 0;
    p->show_keys = next;
    return 1;
}

int slit__panel_key(slit__panel *p, const slit__port *port, unsigned vk, unsigned mods, slit__event *e) {
    e->kind = 0;
    int ctrl = mods & SLIT__M_CTRL, f = p->focus;
    if (p->capturing >= 0) return slit__panel_capture_key(p, vk, mods, 0, 0, e);
    if (p->editing >= 0) {                       /* the native box sends only these here */
        int multi = p->box[p->editing].flags & SLIT__BF_MULTILINE;
        if (vk == SLIT__K_ENTER && (ctrl || !multi)) return slit__panel_edit_end(p, port, 1, e);
        if (vk == SLIT__K_ESC) return slit__panel_edit_end(p, port, 0, e);
        if (vk == SLIT__K_TAB && !ctrl) { slit__panel_edit_end(p, port, 2, e); arrive(p, port, (mods & SLIT__M_SHIFT) ? -1 : 1); return 1; }
        if ((vk == SLIT__K_UP || vk == SLIT__K_DOWN) && !multi && !ctrl) {
            slit__panel_edit_end(p, port, 2, e); arrive(p, port, vk == SLIT__K_DOWN ? 1 : -1); return 1;
        }
        return 0;
    }
    if (mods & SLIT__M_ALT) {
        if (!ctrl) {
            unsigned char k = (vk <= 0x7Fu) ? slit__panel_fold_key((wchar_t)vk) : 0;
            if (k) {
                for (int i = 0; i < p->n; i++) {
                    if (p->items[i].key == k && slit__box_focusable(&p->box[i])) {
                        slit__panel_set_focus(p, i);
                        slit__panel_reveal(p, i);
                        p->show_keys = 0;
                        slit__panel_focus_open(p, port);
                        return 1;
                    }
                }
            }
        }
        return 0;
    }
    const slit__box *x = f >= 0 ? &p->box[f] : 0;
    int range = x && x->behaviour == SLIT__B_RANGE, page = x && x->step > 0 ? x->step : 1;
    int consumed = 0;
    switch (vk) {
    case SLIT__K_TAB: consumed = ctrl ? 0 : arrive(p, port, (mods & SLIT__M_SHIFT) ? -1 : 1); break;
    case SLIT__K_UP: consumed = arrive(p, port, -1); break;
    case SLIT__K_DOWN: consumed = arrive(p, port, 1); break;
    case SLIT__K_LEFT: case SLIT__K_RIGHT: {
        int d = vk == SLIT__K_RIGHT ? 1 : -1;
        consumed = (!ctrl && x) ? step(p, f, d, (unsigned)page, 0, e) : 0;
        if (!consumed && !ctrl) consumed = arrive(p, port, d);
        break;
    }
    case SLIT__K_HOME: case SLIT__K_END:
        if (ctrl || !range) {
            if (p->visible > 0 && p->lines > p->visible)
                consumed = scroll(p, vk == SLIT__K_HOME ? 0 : p->lines);
        } else consumed = step(p, f, 0, 0u, vk == SLIT__K_HOME ? -1 : 1, e);
        break;
    case SLIT__K_PGUP: case SLIT__K_PGDN: {
        int d = vk == SLIT__K_PGDN ? 1 : -1;
        if (range && !ctrl) {
            unsigned span = x->max > x->min ? (unsigned)x->max - (unsigned)x->min : 0u;
            unsigned big = span / 10u;
            consumed = step(p, f, d, big > (unsigned)page ? big : (unsigned)page, 0, e);
        } else if (p->visible > 0 && p->lines > p->visible) {
            consumed = scroll(p, p->top + d * (p->visible > 1 ? p->visible - 1 : 1));
        }
        break;
    }
    case SLIT__K_SPACE: consumed = x ? activate(p, port, f, e) : 0; break;
    case SLIT__K_F2: consumed = x && (x->behaviour == SLIT__B_EDIT || x->behaviour == SLIT__B_CAPTURE) ? activate(p, port, f, e) : 0; break;
    case SLIT__K_ENTER:
        if (x && (x->behaviour == SLIT__B_PRESS || x->behaviour == SLIT__B_EDIT || x->behaviour == SLIT__B_CAPTURE))
            consumed = activate(p, port, f, e);
        else {
            for (int i = 0; i < p->n; i++)
                if ((p->box[i].flags & SLIT__BF_DEFAULT) && slit__box_focusable(&p->box[i])) {
                    consumed = activate(p, port, i, e); break;
                }
        }
        break;
    case SLIT__K_ESC:
        for (int i = 0; i < p->n; i++)
            if ((p->box[i].flags & SLIT__BF_CANCEL) && slit__box_focusable(&p->box[i])) {
                consumed = activate(p, port, i, e); break;
            }
        break;
    }
    if (consumed) p->show_keys = 0;
    return consumed;
}

static int range_at_x(slit__panel *p, const slit__port *port, int b, slit__rect r, int fx, slit__event *e) {
    (void)port;
    slit__box *bx = &p->box[b];
    if (bx->max < bx->min) return 0;
    int v = slit__bar_value_at(fx - (r.l + 1), (r.r - r.l) - 2, bx->min, bx->max, bx->step);
    if (v != bx->value) { bx->value = v; *e = (slit__event){ SLIT__B_RANGE, bx->id, bx->index, v, 0 }; return 1; }
    return 0;
}

static int in_content_viewport(const slit__panel *p, int x, int y) {
    if (!slit__rect_has(p->content, x, y)) return 0;
    if (p->has_bar && x >= p->sb.bar.l) return 0;
    if (p->has_hbar && y >= p->hsb.bar.t) return 0;
    return 1;
}

static int box_at(const slit__panel *p, int x, int y, int *fx_out, int *frag_out) {
    if (!in_content_viewport(p, x, y)) return -1;
    int fx = x - p->content.l + p->scroll_x;
    int fy = y - p->content.t + p->top * p->m.line_h;
    int k = slit__flow_hit(p->frags, p->nfrag, fx, fy);
    if (k < 0) return -1;
    int b = p->frags[k].item;
    if (b < 0 || b >= p->n || !slit__box_focusable(&p->box[b])) return -1;
    if (fx_out) *fx_out = fx;
    if (frag_out) *frag_out = k;
    return b;
}

static int edit_btn_at(const slit__panel *p, int x, int y) {
    if (p->editing < 0) return 0;
    if (p->edit_ok.r > p->edit_ok.l && slit__rect_has(p->edit_ok, x, y)) return 1;
    if (p->edit_cancel.r > p->edit_cancel.l && slit__rect_has(p->edit_cancel, x, y)) return 2;
    return 0;
}

static int edit_resize_hit(const slit__panel *p, int x, int y) {
    if (p->editing < 0 || !(p->box[p->editing].flags & SLIT__BF_MULTILINE)) return 0;
    if (slit__panel_is_inline_edit(p, p->editing)) {
        slit__rect o = p->edit_box;
        if (o.r <= o.l || o.b <= o.t || !slit__rect_has(o, x, y)) return 0;
        if (p->edit_grip.r > p->edit_grip.l && slit__rect_has(p->edit_grip, x, y)) return 6;
        int m = 0;
        if (x >= o.r - 6 && y >= p->edit_hdr.b) m |= 2;
        if (y >= o.b - 6 && !slit__rect_has(p->edit_hdr, x, y)) m |= 4;
        return m;
    }
    if (edit_btn_at(p, x, y)) return 0;
    if ((p->edit_hdr.r > p->edit_hdr.l && slit__rect_has(p->edit_hdr, x, y)) ||
        (y >= p->edit_area.t && y < p->edit_area.t + 5 && x >= p->edit_area.l && x < p->edit_area.r))
        return 8;
    return 0;
}

static int resize_cursor(int rm) {
    if (rm == 6) return 4;
    if (rm == 2) return 2;
    return (rm == 4 || rm == 8) ? 3 : 0;
}
int slit__panel_edit_cursor(const slit__panel *p, int x, int y) {
    if (!p || p->editing < 0 || !(p->box[p->editing].flags & SLIT__BF_MULTILINE)) return 0;
    if (p->drag == 4) return 1;
    if (p->drag == 5) return resize_cursor(p->edit_drag_mode);
    int cur = resize_cursor(edit_resize_hit(p, x, y));
    if (cur) return cur;
    if (edit_btn_at(p, x, y)) return 0;
    if (slit__panel_is_inline_edit(p, p->editing) && p->edit_hdr.r > p->edit_hdr.l && slit__rect_has(p->edit_hdr, x, y)) return 1;
    return 0;
}

int slit__panel_hover(slit__panel *p, int x, int y) {
    int nh = -1, nhsb = SLIT__HIT_NONE, nhhsb = SLIT__HIT_NONE, neb = 0;
    if (p->editing < 0) {
        if (p->has_bar && slit__rect_has(p->sb.bar, x, y)) nhsb = slit__scrollbar_hit(&p->sb, x, y);
        else if (p->has_hbar && slit__rect_has(p->hsb.bar, x, y)) nhhsb = slit__hscrollbar_hit(&p->hsb, x, y);
        else nh = box_at(p, x, y, 0, 0);
    } else {
        neb = edit_btn_at(p, x, y);
    }
    if (nh == p->hover && nhsb == p->hover_sb && nhhsb == p->hover_hsb && neb == p->edit_btn_hover) return 0;
    p->hover = nh; p->hover_sb = nhsb; p->hover_hsb = nhhsb; p->edit_btn_hover = neb;
    return 1;
}

int slit__panel_hover_leave(slit__panel *p) {
    if (p->hover < 0 && p->hover_sb == SLIT__HIT_NONE && p->hover_hsb == SLIT__HIT_NONE && !p->edit_btn_hover) return 0;
    p->hover = -1; p->hover_sb = SLIT__HIT_NONE; p->hover_hsb = SLIT__HIT_NONE; p->edit_btn_hover = 0;
    return 1;
}

int slit__panel_cancel_press(slit__panel *p) {
    int chg = p->drag != 0 || p->pressed >= 0 || p->press_sb != SLIT__HIT_NONE || p->press_hsb != SLIT__HIT_NONE ||
              p->edit_drag_mode != 0 || p->edit_btn_press != 0;
    p->drag = 0; p->pressed = -1; p->press_inside = 0;
    p->press_sb = SLIT__HIT_NONE; p->press_hsb = SLIT__HIT_NONE;
    p->edit_drag_mode = 0; p->edit_btn_press = 0;
    return chg;
}

/* A click outside the open box commits it. Returns 1 when the click is spent: the commit made an
 * event (click_again asks the caller to send the click once more after delivering it), or the
 * click was on the edited box itself. Otherwise the click acts as usual. */
static int leave_by_click(slit__panel *p, const slit__port *port, int x, int y, slit__event *e) {
    int was = p->editing;
    slit__panel_edit_end(p, port, 2, e);
    if (e->kind) { p->click_again = 1; return 1; }
    return box_at(p, x, y, 0, 0) == was;
}
static int sb_hit_act(slit__panel *p, int x, int y) {
    int h = 0, hit;
    if (p->has_bar && slit__rect_has(p->sb.bar, x, y)) hit = slit__scrollbar_hit(&p->sb, x, y);
    else if (p->has_hbar && slit__rect_has(p->hsb.bar, x, y)) { h = 1; hit = slit__hscrollbar_hit(&p->hsb, x, y); }
    else return -1;
    int st = h ? hstep_px(p) : 1;
    int pg = h ? (p->view_w > st ? p->view_w - st : st) : (p->visible > 1 ? p->visible - 1 : 1);
    int pos = h ? p->scroll_x : p->top;
    if (hit == SLIT__HIT_THUMB) {
        p->drag = h ? 2 : 1;
        p->drag_off = h ? (x - p->hsb.thumb.l) : (y - p->sb.thumb.t);
        return 1;
    }
    if (hit == SLIT__HIT_UP || hit == SLIT__HIT_DOWN) {
        if (h) p->press_hsb = hit; else p->press_sb = hit;
        pos += (hit == SLIT__HIT_UP) ? -st : st;
    } else if (hit == SLIT__HIT_PAGE_UP || hit == SLIT__HIT_PAGE_DOWN) {
        pos += (hit == SLIT__HIT_PAGE_UP) ? -pg : pg;
    } else return 1;
    return h ? hscroll(p, pos) : scroll(p, pos);
}

int slit__panel_down(slit__panel *p, const slit__port *port, int x, int y, slit__event *e) {
    e->kind = 0;
    int chg = 0;
    if (p->show_keys) { p->show_keys = 0; chg = 1; }
    if (p->capturing >= 0) { slit__panel_capture_cancel(p); return 1; }
    if (p->editing >= 0) {
        int btn = edit_btn_at(p, x, y);
        if (btn) { p->edit_btn_press = btn; p->edit_btn_hover = btn; return 1; }
        int inl = slit__panel_is_inline_edit(p, p->editing);
        int rm = edit_resize_hit(p, x, y);
        int hdr = !rm && inl && (p->box[p->editing].flags & SLIT__BF_MULTILINE) &&
                  p->edit_hdr.r > p->edit_hdr.l && slit__rect_has(p->edit_hdr, x, y);
        if (rm || hdr) {
            p->drag = hdr ? 4 : 5; p->edit_drag_mode = hdr ? 1 : rm;
            p->edit_drag_x = x; p->edit_drag_y = y;
            if (rm == 8) p->edit_drag_start = p->edit_area;
            else { p->edit_drag_start = p->edit_user = p->edit_box; p->edit_custom = 1; }
            return 1;
        }
        slit__rect er = inl ? p->edit_box : p->edit_area;
        if (slit__rect_has(er, x, y)) return chg;
        if (leave_by_click(p, port, x, y, e)) return 1;   /* else the click goes on below */
        chg = 1;
    }
    int sb_r = sb_hit_act(p, x, y);
    if (sb_r >= 0) return sb_r;
    if (!in_content_viewport(p, x, y)) return chg;
    int fx = 0, k = -1;
    int b = box_at(p, x, y, &fx, &k);
    if (b < 0) return chg;
    slit__panel_set_focus(p, b);
    p->pressed = b; p->pid = p->box[b].id; p->pindex = p->box[b].index;
    p->press_inside = 1;
    if (p->box[b].behaviour == SLIT__B_RANGE) {
        p->drag = 3;
        range_at_x(p, port, b, p->frags[k].r, fx, e);
    }
    return 1;
}

int slit__panel_move(slit__panel *p, const slit__port *port, int x, int y, slit__event *e) {
    e->kind = 0;
    if (p->drag == 1) return slit__panel_drag(p, y);
    if (p->drag == 2) return slit__panel_hdrag(p, x);
    if (p->drag == 3 && p->pressed >= 0 && p->pressed < p->n) {
        for (int i = 0; i < p->nfrag; i++) {
            if (p->frags[i].item == p->pressed) {
                int fx = x - p->content.l + p->scroll_x;
                return range_at_x(p, port, p->pressed, p->frags[i].r, fx, e);
            }
        }
        return 0;
    }
    if ((p->drag == 4 || p->drag == 5) && p->editing >= 0) {
        int dx = x - p->edit_drag_x, dy = y - p->edit_drag_y;
        if (p->drag == 5 && p->edit_drag_mode == 8) {
            int min_h = 2 * p->m.line_h, max_h = (p->view.b - p->view.t) - p->m.line_h;
            int nh = clamp_i((p->edit_drag_start.b - p->edit_drag_start.t) - dy, min_h, max_h < min_h ? p->view.b - p->view.t : max_h);
            if (nh == p->edit_dock_h) return 0;
            p->edit_dock_h = nh;
            slit__panel_reflow(p, port);
            slit__panel_place_edit(p, port);
            return 1;
        }
        p->edit_user = p->edit_drag_start;
        if (p->drag == 4) { p->edit_user.l += dx; p->edit_user.t += dy; p->edit_user.r += dx; p->edit_user.b += dy; }
        else { if (p->edit_drag_mode & 2) p->edit_user.r += dx; if (p->edit_drag_mode & 4) p->edit_user.b += dy; }
        p->edit_custom = 1;
        slit__panel_place_edit(p, port);
        return 1;
    }
    if (p->edit_btn_press) {
        int hb = edit_btn_at(p, x, y) == p->edit_btn_press ? p->edit_btn_press : 0;
        if (hb == p->edit_btn_hover) return 0;
        p->edit_btn_hover = hb;
        return 1;
    }
    if (p->pressed >= 0) {
        int ins = box_at(p, x, y, 0, 0) == p->pressed;
        if (ins == p->press_inside) return 0;
        p->press_inside = ins;
        return 1;
    }
    if (p->press_sb != SLIT__HIT_NONE || p->press_hsb != SLIT__HIT_NONE) return 0;
    return slit__panel_hover(p, x, y);
}

int slit__panel_up(slit__panel *p, const slit__port *port, int x, int y, slit__event *e) {
    e->kind = 0;
    int was_drag = p->drag, was_pressed = p->pressed, was_inside = p->press_inside;
    int was_psb = p->press_sb, was_phsb = p->press_hsb, was_btn = p->edit_btn_press;
    p->drag = 0; p->pressed = -1; p->press_inside = 0;
    p->press_sb = SLIT__HIT_NONE; p->press_hsb = SLIT__HIT_NONE;
    p->edit_drag_mode = 0; p->edit_btn_press = 0;
    if (was_btn) {
        int on = edit_btn_at(p, x, y);
        slit__panel_hover(p, x, y);
        if (on == was_btn && p->editing >= 0) return slit__panel_edit_end(p, port, was_btn == 1, e);
        return 1;
    }
    slit__panel_hover(p, x, y);
    if (was_drag || was_psb != SLIT__HIT_NONE || was_phsb != SLIT__HIT_NONE) return 1;
    if (was_pressed < 0) return 0;
    if (!was_inside) return 1;
    int fx = 0, k = -1;
    int b = box_at(p, x, y, &fx, &k);
    if (b != was_pressed) return 1;
    slit__box *bx = &p->box[b];
    if (bx->behaviour == SLIT__B_PICK && bx->form == SLIT__PICK_CHOICE)
        return step(p, b, fx < p->frags[k].r.l + (p->frags[k].r.r - p->frags[k].r.l) / 3 ? -1 : 1, 1u, 0, e);
    return activate(p, port, b, e);
}

static int drag_axis(int span, int delta, int total, int vis) {
    int max_v = total - vis;
    int nv = (span <= 0 || max_v <= 0 || delta <= 0) ? 0
           : delta >= span ? max_v : (int)slit__scale_u32((unsigned)delta, (unsigned)max_v, (unsigned)span, 1);
    return slit__scroll_clamp(nv, total, vis);
}

int slit__panel_drag(slit__panel *p, int y) {
    if (p->drag != 1 || !p->has_bar) return 0;
    int nt = drag_axis((p->sb.track.b - p->sb.track.t) - (p->sb.thumb.b - p->sb.thumb.t),
                       y - p->drag_off - p->sb.track.t, p->lines, p->visible);
    return nt == p->top ? 0 : scroll(p, nt);
}

int slit__panel_hdrag(slit__panel *p, int x) {
    if (p->drag != 2 || !p->has_hbar) return 0;
    int nx = drag_axis((p->hsb.track.r - p->hsb.track.l) - (p->hsb.thumb.r - p->hsb.thumb.l),
                       x - p->drag_off - p->hsb.track.l, p->content_w, p->view_w);
    return nx == p->scroll_x ? 0 : hscroll(p, nx);
}

int slit__panel_wheel(slit__panel *p, int notches) {
    if (p->editing >= 0 || p->visible <= 0 || p->lines <= p->visible) return 0;
    notches = clamp_i(notches, -100000, 100000);
    return scroll(p, p->top - (p->visible < 3 ? p->visible : 3) * notches);
}

int slit__panel_hwheel(slit__panel *p, int notches) {
    if (p->editing >= 0 || p->content_w <= p->view_w || p->view_w <= 0) return 0;
    notches = clamp_i(notches, -100000, 100000);
    return hscroll(p, p->scroll_x + notches * 2 * hstep_px(p));
}
