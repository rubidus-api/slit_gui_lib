/* L2 panel: painting; nothing here changes the panel. */
#include "panel_int.h"

static void ring(const slit__port *port, slit__rect r, int w, unsigned rgb) {
    fill_r(port, r.l,     r.t,     r.r,     r.t + w, rgb);
    fill_r(port, r.l,     r.b - w, r.r,     r.b,     rgb);
    fill_r(port, r.l,     r.t + w, r.l + w, r.b - w, rgb);
    fill_r(port, r.r - w, r.t + w, r.r,     r.b - w, rgb);
}

/* A box's ring. On a fill of its own colour (high contrast, plain) it goes 1 px inside, in the text's colour. */
static void ring_on(const slit__port *port, slit__rect r, int w, unsigned rgb, const slit__paint *s) {
    if (s->has_fill && s->fill == rgb) { r.l++; r.t++; r.r--; r.b--; rgb = s->fg; }
    ring(port, r, w, rgb);
}

/* Draws a geometric triangle centered in r: dir 0=up, 1=down, 2=left, 3=right. */
static void draw_arrow(const slit__port *port, slit__rect r, int dir, unsigned rgb) {
    int rw = r.r - r.l, rh = r.b - r.t;
    int h = clamp_i((rw < rh ? rw : rh) / 4, 3, 7);
    int need_w = dir < 2 ? 2 * h - 1 : h, need_h = dir < 2 ? h : 2 * h - 1;
    if (rw < need_w || rh < need_h) return;
    if (dir < 2) {
        int cx = (r.l + r.r) / 2, top = r.t + (rh - h) / 2;
        for (int row = 0; row < h; row++) {
            int span = dir == 0 ? row : (h - 1 - row);
            fill_r(port, cx - span, top + row, cx + span + 1, top + row + 1, rgb);
        }
    } else {
        int cy = (r.t + r.b) / 2, left = r.l + (rw - h) / 2;
        for (int col = 0; col < h; col++) {
            int span = dir == 2 ? col : (h - 1 - col);
            fill_r(port, left + col, cy - span, left + col + 1, cy + span + 1, rgb);
        }
    }
}

static void paint_edit_btn(const slit__port *port, slit__rect r, const wchar_t *txt, int active, int hovered, int danger, const slit__look *k) {
    if (r.r <= r.l || r.b <= r.t) return;
    unsigned bg = active ? k->c[danger ? SLIT__C_DANGER : SLIT__C_ACCENT] : k->c[hovered ? SLIT__C_SELECT : SLIT__C_BG3];
    unsigned fg = k->c[active || bg == k->c[SLIT__C_ACCENT] ? SLIT__C_ON_ACCENT : SLIT__C_FG];
    port->fill(port->ctx, r, bg);
    ring(port, r, 1, k->c[SLIT__C_LINE]);
    port->text(port->ctx, r, txt, slit__panel_wlen(txt), SLIT__FONT_NORMAL, fg, SLIT__TEXT_CENTER);
}

static void paint_edit_chrome(const slit__panel *p, const slit__port *port, const slit__look *k, int inl) {
    if (p->edit_hdr.r <= p->edit_hdr.l || p->edit_hdr.b <= p->edit_hdr.t) return;
    port->fill(port->ctx, p->edit_hdr, k->c[SLIT__C_BG2]);
    fill_r(port, p->edit_hdr.l, p->edit_hdr.b, p->edit_hdr.r, p->edit_hdr.b + 1, k->c[SLIT__C_LINE]);
    const slit__box *lb = slit__panel_edit_label_box(p, p->editing);
    const wchar_t *lbl = lb ? lb->text : L"Edit";
    int llen = lb ? lb->len : 4;
    int right_lim = p->edit_ok.r > p->edit_ok.l ? p->edit_ok.l :
                    (p->edit_cancel.r > p->edit_cancel.l ? p->edit_cancel.l : p->edit_hdr.r);
    if (right_lim - p->m.gap > p->edit_hdr.l + p->m.pad)
        text_r(port, p->edit_hdr.l + p->m.pad, p->edit_hdr.t, right_lim - p->m.gap, p->edit_hdr.b,
               lbl, llen, SLIT__FONT_BOLD, k->c[SLIT__C_FG], SLIT__TEXT_ELLIPSIS);
    paint_edit_btn(port, p->edit_ok, p->unicode ? L"\x2713" : L"OK", p->edit_btn_press == 1, p->edit_btn_hover == 1 && !p->edit_btn_press, 0, k);
    paint_edit_btn(port, p->edit_cancel, p->unicode ? L"\x00D7" : L"X", p->edit_btn_press == 2, p->edit_btn_hover == 2 && !p->edit_btn_press, 1, k);
    if (inl && p->edit_grip.r > p->edit_grip.l && p->edit_grip.b > p->edit_grip.t) {
        fill_r(port, p->edit_hdr.l, p->edit_grip.t, p->edit_hdr.r, p->edit_grip.b, k->c[SLIT__C_BG2]);
        fill_r(port, p->edit_hdr.l, p->edit_grip.t, p->edit_hdr.r, p->edit_grip.t + 1, k->c[SLIT__C_BG3]);
        int gx = p->edit_grip.r - 3, gy = p->edit_grip.b - 3;
        for (int s = 0; s < 3; s++) {
            int len = 3 + s * 3;
            fill_r(port, gx - len, gy - s * 2 - 1, gx - s * 2, gy - s * 2, k->c[SLIT__C_LINE]);
        }
    }
}
static void paint_arrow_btn(const slit__port *port, slit__rect r, int dir, int active, int hovered, const slit__look *k) {
    unsigned bg = k->c[active ? SLIT__C_ACCENT : hovered ? SLIT__C_SELECT : SLIT__C_BG3];
    port->fill(port->ctx, r, bg);
    draw_arrow(port, r, dir, k->c[bg == k->c[SLIT__C_ACCENT] ? SLIT__C_ON_ACCENT : SLIT__C_FG]);
}
static void paint_scrollbar(const slit__port *port, slit__rect bar, slit__rect track, slit__rect thumb,
                            slit__rect a0, slit__rect a1, int h, int bar_w, int drag, int idle,
                            int ps, int hs, const slit__look *k) {
    int ins = bar_w >= 24 ? 4 : 3;
    if (h ? track.r > track.l : track.b > track.t) port->fill(port->ctx, track, k->c[SLIT__C_BG2]);
    fill_r(port, bar.l, bar.t, h ? bar.r : bar.l + 1, h ? bar.t + 1 : bar.b, k->c[SLIT__C_BG3]);
    if (h ? thumb.r > thumb.l : thumb.b > thumb.t) {
        if (h && thumb.b - thumb.t > 2 * ins + 2 && thumb.r - thumb.l > 2) { thumb.t += ins; thumb.b -= ins; }
        else if (!h && thumb.r - thumb.l > 2 * ins + 2 && thumb.b - thumb.t > 2) { thumb.l += ins; thumb.r -= ins; }
        port->fill(port->ctx, thumb, k->c[drag ? SLIT__C_FG : (idle && hs == SLIT__HIT_THUMB ? SLIT__C_ACCENT : SLIT__C_LINE)]);
    }
    paint_arrow_btn(port, a0, h ? 2 : 0, ps == SLIT__HIT_UP, idle && hs == SLIT__HIT_UP, k);
    paint_arrow_btn(port, a1, h ? 3 : 1, ps == SLIT__HIT_DOWN, idle && hs == SLIT__HIT_DOWN, k);
    if (h ? a0.r > a0.l : a0.b > a0.t) fill_r(port, h ? a0.r - 1 : a0.l, h ? a0.t : a0.b - 1, a0.r, a0.b, k->c[SLIT__C_BG2]);
}
static void paint_bar(const slit__panel *p, const slit__port *port, const slit__box *b, const slit__item *it,
                      slit__rect br, slit__rect tr, const slit__paint *s, unsigned tflags,
                      int is_hover, int is_press, int is_slider, const slit__look *k) {
    int bh_px = br.b - br.t;
    int dy = is_slider ? (bh_px >= 20 ? 3 : (bh_px >= 12 ? 2 : 0)) : 0;
    slit__rect track = { br.l, br.t + dy, br.r, br.b - dy };
    slit__rect ir = { track.l + 1, track.t + 1, track.r - 1, track.b - 1 };
    if (s->has_fill) port->fill(port->ctx, track, s->fill);
    int sb = b->style & 0x0F;
    unsigned fc = k->c[SLIT__C_ACCENT];
    if (b->flags & SLIT__BF_DISABLED) fc = k->c[SLIT__C_LINE];
    else if (b->flags & SLIT__BF_RGB) fc = b->rgb;
    else if (sb == SLIT__S_SUCCESS) fc = k->c[SLIT__C_SUCCESS];
    else if (sb == SLIT__S_WARN) fc = k->c[SLIT__C_WARN];
    else if (sb == SLIT__S_ERROR) fc = k->c[SLIT__C_DANGER];
    unsigned fill_fg = (fc == k->c[SLIT__C_ACCENT]) ? k->c[SLIT__C_ON_ACCENT] : slit__text_on(fc);
    slit__rect mt = { tr.l + p->m.pad, track.t, tr.r - p->m.pad, track.b };
    if (it->len > 0 && mt.r > mt.l) port->text(port->ctx, mt, it->text, it->len, s->font, s->fg, tflags);
    int fl = 0, fr = 0;
    int has_fill = (ir.r > ir.l && ir.b > ir.t) &&
                   slit__bar_fill_px(b->value, b->min, b->max, ir.r - ir.l, !is_slider, &fl, &fr);
    slit__rect frect = { ir.l + fl, ir.t, ir.l + fr, ir.b };
    if (has_fill) port->fill(port->ctx, frect, fc);
    ring(port, track, 1, k->c[(is_slider && is_hover && !is_press) ? SLIT__C_ACCENT : SLIT__C_LINE]);
    slit__rect mark = { 0, 0, 0, 0 };
    if (is_slider && br.r > br.l) {
        int mw = p->ring * 2;
        if (mw < 3) mw = 3;
        if (mw > br.r - br.l) mw = br.r - br.l;
        int bx = (ir.r > ir.l) ? (ir.l + (has_fill ? fr : 0)) : br.l;
        int ml = clamp_i(bx - mw / 2, br.l, br.r - mw);
        mark = (slit__rect){ ml, br.t, ml + mw, br.b };
        port->fill(port->ctx, mark, fc);
    }
    if (it->len > 0 && mt.r > mt.l && port->clip && (has_fill || is_slider)) {
        slit__rect fz = has_fill ? frect : (slit__rect){ mark.l, ir.t, mark.r, ir.b };
        if (is_slider) {
            if (mark.l < fz.l) fz.l = mark.l;
            if (mark.r > fz.r) fz.r = mark.r;
        }
        slit__rect cr = {
            fz.l > p->content.l ? fz.l : p->content.l,
            fz.t > p->content.t ? fz.t : p->content.t,
            fz.r < p->content.r ? fz.r : p->content.r,
            fz.b < p->content.b ? fz.b : p->content.b,
        };
        if (cr.r > cr.l && cr.b > cr.t) {
            port->clip(port->ctx, &cr);
            port->text(port->ctx, mt, it->text, it->len, s->font, fill_fg, tflags);
            port->clip(port->ctx, 0);
            port->clip(port->ctx, &p->content);
        }
    }
}
static void paint_edit_area(const slit__panel *p, const slit__port *port, const slit__look *k) {
    int active = p->editing >= 0 && !slit__panel_is_inline_edit(p, p->editing);
    int vp = slit__panel_edit_vpad(p);
    if (active && p->edit_hdr.r > p->edit_hdr.l) {
        port->fill(port->ctx, p->edit_area, k->c[SLIT__C_EDIT_BG]);
        paint_edit_chrome(p, port, k, 0);
        ring(port, p->edit_area, p->ring, k->c[SLIT__C_RING]);
        return;
    }
    port->fill(port->ctx, p->edit_area, k->c[SLIT__C_BG2]);
    fill_r(port, p->edit_area.l, p->edit_area.t, p->edit_area.r, p->edit_area.t + 1, k->c[SLIT__C_LINE]);
    if (active) {
        slit__rect inr = (p->edit_box.r > p->edit_box.l && p->edit_box.b > p->edit_box.t) ? p->edit_box : p->edit_area;
        port->fill(port->ctx, inr, k->c[SLIT__C_EDIT_BG]);
        ring(port, inr, p->ring, k->c[SLIT__C_RING]);
        const slit__box *lb = slit__panel_edit_label_box(p, p->editing);
        if (lb && inr.l > p->edit_area.l + p->m.pad + p->m.gap && p->edit_area.b - vp > p->edit_area.t + vp)
            text_r(port, p->edit_area.l + p->m.pad, p->edit_area.t + vp, inr.l - p->m.gap, p->edit_area.b - vp,
                   lb->text, lb->len, SLIT__FONT_BOLD, k->c[SLIT__C_FG], SLIT__TEXT_ELLIPSIS);
        return;
    }
    int t_t = p->edit_area.t + vp, t_b = p->edit_area.t + p->m.line_h - vp;
    if (t_b > p->edit_area.b - vp) t_b = p->edit_area.b - vp;
    if (t_b < t_t) t_b = t_t;
    int t_l = p->edit_area.l + p->m.pad, t_r = p->edit_area.r - p->m.pad;
    int f = p->focus;                    /* a focused, closed EDIT box: say how to open it */
    if (p->editing < 0 && f >= 0 && f < p->n && p->capturing < 0 && p->box[f].behaviour == SLIT__B_EDIT &&
        slit__box_focusable(&p->box[f])) {
        static const wchar_t hint[] = L"Enter: edit";
        int hw = port->measure(port->ctx, hint, 11, SLIT__FONT_NORMAL, 0);
        if (hw > 0 && t_r - hw > t_l) {
            text_r(port, t_r - hw, t_t, t_r, t_b, hint, 11, SLIT__FONT_NORMAL, k->c[SLIT__C_MUTED], 0);
            t_r -= hw + p->m.gap;
        }
    }
    if (p->status && t_r > t_l)
        text_r(port, t_l, t_t, t_r, t_b, p->status, p->status_len, SLIT__FONT_NORMAL, k->c[SLIT__C_MUTED], SLIT__TEXT_ELLIPSIS);
}

static unsigned box_align(const slit__box *b) {
    if (b->flags & SLIT__BF_ALIGN_LEFT) return 0;
    if (b->flags & SLIT__BF_ALIGN_CENTER) return SLIT__TEXT_CENTER;
    if (b->flags & SLIT__BF_ALIGN_RIGHT) return SLIT__TEXT_RIGHT;
    if (b->behaviour == SLIT__B_PRESS || b->behaviour == SLIT__B_METER || b->behaviour == SLIT__B_RANGE) return SLIT__TEXT_CENTER;
    if (b->behaviour == SLIT__B_PICK && b->form != SLIT__PICK_RADIO) return SLIT__TEXT_CENTER;
    if (b->flags & SLIT__BF_RGB) return SLIT__TEXT_CENTER;
    return 0;
}

void slit__panel_paint(const slit__panel *p, const slit__port *port) {
    const slit__look *k = p->look;
    int hints = p->show_keys && p->editing < 0;
    port->fill(port->ctx, (slit__rect){ p->view.l, p->view.t, p->view.r, p->edit_area.t }, k->c[SLIT__C_BG]);
    if (port->clip) port->clip(port->ctx, &p->content);
    for (int i = 0; i < p->nfrag; i++) {
        const slit__frag *f = &p->frags[i];
        if (f->line < p->top || f->line >= p->top + p->visible) continue;
        const slit__box *b = &p->box[f->item];
        if (b->kind != SLIT__BOX) continue;
        slit__rect r = slit__panel_on_screen(p, f->r);
        int bh = b->behaviour;
        int focusable = slit__box_focusable(b);
        int is_press = focusable && f->item == p->pressed && p->press_inside;
        int is_hover = focusable && f->item == p->hover && p->pressed < 0;
        int is_key = (bh == SLIT__B_NONE && (b->style & 0x0F) == SLIT__S_KEY);
        int is_choice = (bh == SLIT__B_PICK && b->form == SLIT__PICK_CHOICE);
        int is_tab = (bh == SLIT__B_PICK && b->form == SLIT__PICK_TAB);
        int styled = bh == SLIT__B_PRESS || bh == SLIT__B_EDIT || bh == SLIT__B_KEYS ||
                     bh == SLIT__B_METER || bh == SLIT__B_RANGE || bh == SLIT__B_CAPTURE ||
                     is_choice || is_tab || (b->flags & SLIT__BF_RGB) || is_key;
        int is_menu_row = (p->framed && bh == SLIT__B_PRESS);
        int vy = (!is_menu_row && styled && (r.b - r.t) >= 21) ? ((r.b - r.t) >= 24 ? 2 : 1) : 0;
        slit__rect br = { r.l, r.t + vy, r.r, r.b - vy };
        unsigned st = (f->item == p->focus ? SLIT__ST_FOCUS : 0) |
                      (is_press ? SLIT__ST_PRESSED : is_hover ? SLIT__ST_HOVER : 0);
        slit__paint s = slit__box_paint(b, st, k);
        int live = (bh == SLIT__B_CAPTURE && f->item == p->capturing) || f->item == p->keys_live;
        if (live) {                              /* KEYS keeps its muted placeholder */
            s.has_fill = 1; s.fill = k->c[SLIT__C_EDIT_BG];
            if (bh == SLIT__B_CAPTURE) s.fg = k->c[SLIT__C_FG];
        }
        if (is_menu_row && !is_press && !is_hover &&
            !(b->flags & (SLIT__BF_DEFAULT | SLIT__BF_RGB | SLIT__BF_DISABLED))) {
            s.has_fill = (st & SLIT__ST_FOCUS) != 0;
            s.fill = k->c[SLIT__C_BG2];
        }
        if (s.has_fill && bh != SLIT__B_METER && bh != SLIT__B_RANGE) port->fill(port->ctx, br, s.fill);
        else if (is_key) port->fill(port->ctx, br, k->c[SLIT__C_BG2]);
        const slit__item *it = &p->items[f->item];
        slit__rect tr = br;
        if (is_press && bh != SLIT__B_RANGE) { tr.t++; tr.b++; }
        unsigned af = box_align(b);
        unsigned tflags = (b->width > 0 || b->content ? SLIT__TEXT_ELLIPSIS : 0) | af;
        if (it->key_explicit) tflags |= (hints && it->key_explicit == 1) ? SLIT__TEXT_SHOWPREFIX : SLIT__TEXT_HIDEPREFIX;
        int single = (f->start == 0 && f->len == it->len), drawn = 0;
        int is_toggle_radio = (bh == SLIT__B_TOGGLE || (bh == SLIT__B_PICK && b->form == SLIT__PICK_RADIO));
        int ul_l = 0, ul_r = 0;
        if (single && af == 0 && is_toggle_radio) {
            int g1 = bh == SLIT__B_TOGGLE ? SLIT__G_ON : SLIT__G_RADIO_ON;
            int g2 = bh == SLIT__B_TOGGLE ? SLIT__G_OFF : SLIT__G_RADIO_OFF;
            int gw = slit__panel_max_glyph_w(port, p->unicode, g1, g2, s.font, 0);
            const wchar_t *g = slit__glyph(p->unicode, b->value ? g1 : g2);
            unsigned gc = k->c[(b->flags & SLIT__BF_DISABLED) ? SLIT__C_LINE : b->value ? SLIT__C_ACCENT : SLIT__C_LINE];
            int x = tr.l + p->m.pad;
            text_r(port, x, tr.t, x + gw, tr.b, g, slit__panel_wlen(g), s.font, gc, SLIT__TEXT_CENTER);
            ul_l = x; ul_r = x + gw;
            if (b->text && b->len > 0) {
                int tx = x + gw + port->measure(port->ctx, L" ", 1, s.font, 0);
                text_r(port, tx, tr.t, tr.r - p->m.pad, tr.b, b->text, b->len, s.font, s.fg, tflags);
                ul_r = tx + port->measure(port->ctx, b->text, b->len, s.font, 0);
            }
            if (ul_r > tr.r - p->m.pad) ul_r = tr.r - p->m.pad;
            drawn = 1;
        } else if (single && is_choice) {
            const wchar_t *ct = (b->choices && b->max >= b->min && b->value >= b->min && b->value <= b->max)
                                ? b->choices[(unsigned)b->value - (unsigned)b->min] : L"";
            int cw = (br.b - br.t) >= 16 ? (br.b - br.t) : 16;
            if (cw > (br.r - br.l) / 3) cw = (br.r - br.l) / 3;
            int right_t = tr.r - cw - 2;
            if (right_t < tr.l + p->m.pad) right_t = tr.l + p->m.pad;
            text_r(port, tr.l + p->m.pad, tr.t, right_t, tr.b, ct, slit__panel_wlen(ct), s.font, s.fg, tflags);
            if (cw >= 10) {
                slit__rect ar = { br.r - cw, br.t, br.r, br.b };
                fill_r(port, ar.l, br.t + 3, ar.l + 1, br.b - 3, k->c[SLIT__C_BG3]);
                draw_arrow(port, ar, 1, s.fg);
            }
            drawn = 1;
        } else if (single && (bh == SLIT__B_RANGE || bh == SLIT__B_METER)) {
            paint_bar(p, port, b, it, br, tr, &s, tflags, is_hover, is_press, bh == SLIT__B_RANGE, k);
            drawn = 1;
        }
        if (!drawn) {
            slit__rect cr = { tr.l + p->m.pad, tr.t, tr.r - p->m.pad, tr.b };
            if (!b->content || !port->content || !port->content(port->ctx, b->content, &cr, it->text, it->len, s.fg, tflags))
                port->text(port->ctx, cr, it->text + f->start, f->len, s.font, s.fg, tflags);
            if (is_toggle_radio) {
                int tw = port->measure(port->ctx, it->text + f->start, f->len, s.font, 0);
                int avail = (tr.r - p->m.pad) - (tr.l + p->m.pad);
                if (avail < 0) avail = 0;
                if (tw > avail) tw = avail;
                ul_l = tr.l + p->m.pad + (af == SLIT__TEXT_CENTER ? (avail - tw) / 2 : af == SLIT__TEXT_RIGHT ? avail - tw : 0);
                ul_r = ul_l + tw;
            }
        }
        if (is_press) ring_on(port, br, p->ring, k->c[SLIT__C_ACCENT], &s);
        else if ((st & SLIT__ST_FOCUS) || live) ring_on(port, br, p->ring, k->c[SLIT__C_RING], &s);
        else if (is_hover && bh != SLIT__B_RANGE) {
            if (!is_menu_row) ring(port, br, 1, k->c[SLIT__C_LINE]);
            int uh = clamp_i(p->ring > 2 ? p->ring : 2, 0, br.b - br.t);
            fill_r(port, br.l, br.b - uh, br.r, br.b, k->c[(b->flags & SLIT__BF_DEFAULT) ? SLIT__C_RING : SLIT__C_ACCENT]);
        } else if (is_menu_row && !(b->flags & SLIT__BF_DEFAULT) && f->line + 1 < p->lines && br.b > br.t + 1)
            fill_r(port, br.l, br.b - 1, br.r, br.b, k->c[SLIT__C_BG3]);
        else if (is_tab) {
            int th = clamp_i(b->value ? (p->ring > 2 ? p->ring : 3) : 1, 0, br.b - br.t);
            fill_r(port, br.l, br.b - th, br.r, br.b, k->c[b->value ? SLIT__C_ACCENT : SLIT__C_BG3]);
        } else if (is_choice || bh == SLIT__B_EDIT || is_key || (bh == SLIT__B_PRESS && !(b->flags & SLIT__BF_DEFAULT))) {
            ring(port, br, 1, k->c[SLIT__C_LINE]);
            if (bh == SLIT__B_EDIT && br.b - br.t >= 4) fill_r(port, br.l + 1, br.b - 2, br.r - 1, br.b - 1, k->c[SLIT__C_LINE]);
        } else if (bh == SLIT__B_NONE && (b->style & 0x0F) == SLIT__S_HEADING && r.b > r.t + 2)
            fill_r(port, r.l, r.b - 1, r.r, r.b, k->c[SLIT__C_BG3]);
        else if (is_toggle_radio && !(b->flags & SLIT__BF_DISABLED) && b->text && b->len > 0 && ul_r > ul_l && br.b > br.t + 2) {
            int uy = br.b - br.t >= 4 ? br.b - 2 : br.b - 1;
            fill_r(port, ul_l, uy, ul_r, uy + 1, k->c[SLIT__C_ACCENT]);
        }
        if (hints && f->start == 0 && it->key && focusable) {
            int kh = (br.b - br.t) - 2;
            int min_kw = p->m.cell > 0 ? p->m.cell + 4 : (p->m.line_h * 2) / 3;
            if (kh > min_kw) kh = min_kw;
            if (kh < 10) kh = br.b - br.t;
            int kw = kh > br.r - br.l ? br.r - br.l : kh;
            if (kw > 0 && kh > 0) {
                int bt = br.t + ((br.b - br.t) - kh) / 2, kr_r = br.l + 1 + kw > br.r ? br.r : br.l + 1 + kw;
                wchar_t kc = (wchar_t)it->key;
                fill_r(port, br.l + 1, bt, kr_r, bt + kh, k->c[(b->flags & SLIT__BF_DEFAULT) ? SLIT__C_RING : SLIT__C_ACCENT]);
                text_r(port, br.l + 1, bt, kr_r, bt + kh, &kc, 1, SLIT__FONT_KEY, k->c[SLIT__C_ON_ACCENT], SLIT__TEXT_CENTER);
            }
        }
    }
    if (port->clip) port->clip(port->ctx, 0);
    int idle = p->pressed < 0 && !p->drag;
    if (p->has_bar)
        paint_scrollbar(port, p->sb.bar, p->sb.track, p->sb.thumb, p->sb.up, p->sb.down,
                        0, p->bar_w, p->drag == 1, idle, p->press_sb, p->hover_sb, k);
    if (p->has_hbar)
        paint_scrollbar(port, p->hsb.bar, p->hsb.track, p->hsb.thumb, p->hsb.left, p->hsb.right,
                        1, p->bar_w, p->drag == 2, idle, p->press_hsb, p->hover_hsb, k);
    if (p->has_bar && p->has_hbar)
        fill_r(port, p->sb.bar.l, p->hsb.bar.t, p->content.r, p->content.b, k->c[SLIT__C_BG2]);
    if (p->editing >= 0 && slit__panel_is_inline_edit(p, p->editing) &&
        p->edit_box.r > p->edit_box.l && p->edit_box.b > p->edit_box.t) {
        port->fill(port->ctx, p->edit_box, k->c[SLIT__C_EDIT_BG]);
        paint_edit_chrome(p, port, k, 1);
        ring(port, p->edit_box, p->ring, k->c[SLIT__C_RING]);
    }
    if (p->edit_area.b > p->edit_area.t) paint_edit_area(p, port, k);
    if (p->framed && p->view.r - p->view.l >= 2 && p->view.b - p->view.t >= 2)
        ring(port, p->view, 1, k->c[SLIT__C_LINE]);
}
