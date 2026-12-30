/* L2 panel: its state, the edit area's place and the layout (RFC-0002, RFC-0001 D3, D6, D7). */
#include "panel_int.h"

const slit__box *slit__panel_edit_label_box(const slit__panel *p, int b) {
    if (b > 0 && p->box[b - 1].kind == SLIT__BOX && p->box[b - 1].behaviour == SLIT__B_NONE && p->box[b - 1].text)
        return &p->box[b - 1];
    return 0;
}
const wchar_t *slit__panel_name(const slit__panel *p, int i, int *len) {
    const slit__box *b = &p->box[i];
    while (i > 0 && p->box[i - 1].kind == SLIT__FILL) i--;
    const slit__box *lb = slit__panel_edit_label_box(p, i);
    int own = b->text && b->len > 0;
    if (b->name && b->name_len > 0) { *len = b->name_len; return b->name; }
    if (lb && (lb->len <= 0 || (lb->style & 0x0F) == SLIT__S_HEADING || b->behaviour == SLIT__B_PRESS)) lb = 0;
    if (own && (b->behaviour == SLIT__B_TOGGLE || (b->behaviour == SLIT__B_PICK && b->form != SLIT__PICK_CHOICE))) lb = 0;
    *len = lb ? lb->len : own ? b->len : 0;
    return lb ? lb->text : own ? b->text : 0;
}
void slit__panel_clear_pick_group(slit__panel *p, int form, int group) {
    for (int i = 0; i < p->n; i++)
        if (p->box[i].behaviour == SLIT__B_PICK && p->box[i].form == form && p->box[i].group == group)
            p->box[i].value = 0;
}

static void clear_edit_chrome(slit__panel *p) {
    slit__rect z = { 0, 0, 0, 0 };
    p->edit_hdr = p->edit_ok = p->edit_cancel = p->edit_grip = z;
    p->edit_btn_hover = p->edit_btn_press = 0;
}
void slit__panel_reset_edit_state(slit__panel *p) {
    slit__rect z = { 0, 0, 0, 0 };
    p->edit_custom = p->edit_dock_h = p->edit_drag_mode = 0;
    p->edit_user = z;
    clear_edit_chrome(p);
}

void slit__panel_init(slit__panel *p) {
    slit__rect z = { 0, 0, 0, 0 };
    p->top = p->visible = p->has_bar = p->has_hbar = p->nfrag = p->lines = 0;
    p->scroll_x = p->content_w = p->view_w = 0;
    p->edit_box = p->edit_drag_start = z;
    p->focus = p->editing = p->capturing = p->keys_live = p->hover = p->pressed = -1;
    p->fid = p->findex = p->eid = p->eindex = p->cid = p->cindex = 0;
    p->cap_pending_mod = 0; p->cap_text[0] = 0;
    p->edit_drag_x = p->edit_drag_y = p->drag = p->drag_off = p->press_inside = p->show_keys = 0;
    p->hover_sb = p->hover_hsb = p->press_sb = p->press_hsb = SLIT__HIT_NONE;
    slit__panel_reset_edit_state(p);
}

void slit__panel_metrics(slit__panel *p, int text_h, int cell, int dpi, int touch) {
    int lh = text_h + slit__px(6, dpi);
    p->m.pad = slit__px(6, dpi);
    p->m.cell = cell;
    p->m.tab = (!p->tight && cell > 0) ? 4 * cell : 0;
    if (touch) {
        int min_lh = slit__px(26, dpi);
        p->m.line_h = lh < min_lh ? min_lh : lh;
        p->m.gap = slit__px(6, dpi);
        p->bar_w = p->arrow_h = slit__px(22, dpi);
        p->min_thumb = slit__px(18, dpi);
        p->pad_x = slit__px(10, dpi);
        p->pad_y = slit__px(8, dpi);
    } else {
        p->m.line_h = lh;
        p->m.gap = slit__px(4, dpi);
        p->bar_w = p->arrow_h = slit__px(16, dpi);
        p->min_thumb = slit__px(12, dpi);
        p->pad_x = slit__px(6, dpi);
        p->pad_y = slit__px(4, dpi);
    }
    p->ring = slit__border_px(2, dpi);
}

/* By identity, among boxes with a behaviour: plain text shares id 0 and is never matched. */
int slit__panel_find(const slit__panel *p, int id, int index, int behaviour) {
    for (int i = 0; i < p->n; i++) {
        const slit__box *b = &p->box[i];
        if (b->kind == SLIT__BOX && b->id == id && b->index == index && b->behaviour != SLIT__B_NONE &&
            (!behaviour || b->behaviour == behaviour)) return i;
    }
    return -1;
}
int slit__panel_find_on(const slit__panel *p, int id, int index, int behaviour) {
    int i = slit__panel_find(p, id, index, behaviour);
    return i >= 0 && !(p->box[i].flags & SLIT__BF_DISABLED) ? i : -1;
}
void slit__panel_set_focus(slit__panel *p, int b) {
    p->focus = b;
    if (b >= 0) { p->fid = p->box[b].id; p->findex = p->box[b].index; }
}
int slit__panel_next_focus(const slit__panel *p, int b, int d) {
    for (int k = 1; k <= p->n; k++) {
        int i = ((b + d * k) % p->n + p->n) % p->n;
        if (slit__box_focusable(&p->box[i])) return i;
    }
    return -1;
}
void slit__panel_bar(slit__panel *p) {
    p->top = slit__scroll_clamp(p->top, p->lines, p->visible);
    p->scroll_x = slit__scroll_clamp(p->scroll_x, p->content_w, p->view_w);
    int nv = p->bar_w > 0 && p->visible > 0 && p->lines > p->visible;
    int nh = p->bar_w > 0 && p->view_w > 0 && p->content_w > p->view_w;
    slit__rect vr = p->content, hr = p->content;
    if (nh) vr.b -= p->bar_w;
    if (nv) hr.r -= p->bar_w;
    p->has_bar = (nv && vr.b > vr.t) ? slit__scrollbar_layout(vr, p->bar_w, p->arrow_h, p->min_thumb, p->lines, p->visible, p->top, &p->sb) : 0;
    p->has_hbar = (nh && hr.r > hr.l) ? slit__hscrollbar_layout(hr, p->bar_w, p->arrow_h, p->min_thumb, p->content_w, p->view_w, p->scroll_x, &p->hsb) : 0;
}

int slit__panel_is_inline_edit(const slit__panel *p, int b) {
    if (!p || b < 0 || b >= p->n) return 0;
    if (p->box[b].flags & SLIT__BF_EDIT_INLINE) return 1;
    if (p->edit_lines <= 0) return 1;
    if (p->docked_edit || (p->box[b].flags & SLIT__BF_EDIT_DOCKED)) return 0;
    return 1;
}
unsigned slit__panel_edit_flags_of(const slit__box *b) {
    return ((b->flags & SLIT__BF_MULTILINE) ? SLIT__EDIT_MULTILINE : 0u) |
           ((b->flags & SLIT__BF_EDIT_NOWRAP) ? SLIT__EDIT_NOWRAP : 0u) |
           ((b->flags & SLIT__BF_EDIT_MASKED) ? SLIT__EDIT_MASKED : 0u);
}
int slit__panel_edit_vpad(const slit__panel *p) { return p->ring > 0 ? p->ring : 2; }

static slit__rect layout_edit_hdr(slit__panel *p, slit__rect inner, int hdr_h) {
    p->edit_hdr = (slit__rect){ inner.l, inner.t, inner.r, inner.t + hdr_h };
    int bw_btn = hdr_h + 4;
    if (bw_btn > (inner.r - inner.l) / 3) bw_btn = (inner.r - inner.l) / 3;
    if (bw_btn >= 12) {
        p->edit_cancel = (slit__rect){ inner.r - bw_btn, inner.t, inner.r, inner.t + hdr_h };
        if (inner.r - inner.l >= 2 * bw_btn + 24)
            p->edit_ok = (slit__rect){ p->edit_cancel.l - bw_btn - 2, inner.t, p->edit_cancel.l - 2, inner.t + hdr_h };
    }
    return (slit__rect){ inner.l, p->edit_hdr.b + 1, inner.r, inner.b };
}

/* Native EDIT box placement & multiline move/resize/close chrome. */
slit__rect slit__panel_compute_edit_rects(slit__panel *p, const slit__port *port, slit__rect *outer_out) {
    int b = p->editing, vp = slit__panel_edit_vpad(p);
    int multi = (b >= 0 && (p->box[b].flags & SLIT__BF_MULTILINE) != 0);
    int inl = slit__panel_is_inline_edit(p, b);
    int hdr_h = p->m.line_h > 0 ? p->m.line_h : 22;
    slit__rect z = { 0, 0, 0, 0 }, outer = p->edit_area, r;
    p->edit_hdr = z; p->edit_ok = z; p->edit_cancel = z; p->edit_grip = z;
    if (inl) {
        if (multi) {
            slit__rect bounds = { p->content.l, p->content.t,
                                  p->has_bar ? p->sb.bar.l : p->content.r,
                                  p->has_hbar ? p->hsb.bar.t : p->content.b };
            int bw = bounds.r - bounds.l, bh = bounds.b - bounds.t;
            if (bw <= 0 || bh <= 0) {
                outer = z; r = z;
                if (outer_out) *outer_out = outer;
                return r;
            }
            int min_w = clamp_i((p->m.cell > 0 ? p->m.cell : 8) * 12, 120, bw);
            int min_h = 3 * hdr_h > bh ? bh : 3 * hdr_h;
            if (p->edit_custom) outer = p->edit_user;
            else {
                int mh = (p->multi_lines > 1 ? p->multi_lines : 6) * hdr_h;
                slit__rect br;
                if (slit__panel_box_rect(p, b, &br)) {
                    outer.l = br.l < bounds.l ? bounds.l : br.l;
                    outer.r = (p->box[b].width > 0 && br.r - br.l >= 80) ? br.r : bounds.r;
                    if (outer.r > bounds.r) outer.r = bounds.r;
                    if (outer.r - outer.l < min_w) outer.r = outer.l + min_w;
                    outer.t = br.t; outer.b = outer.t + mh;
                } else outer = (slit__rect){ bounds.l, bounds.t, bounds.r, bounds.t + mh };
            }
            int ow = clamp_i(outer.r - outer.l, min_w, bw), oh = clamp_i(outer.b - outer.t, min_h, bh);
            outer.l = clamp_i(outer.l, bounds.l, bounds.r - ow);
            outer.t = clamp_i(outer.t, bounds.t, bounds.b - oh);
            outer.r = outer.l + ow; outer.b = outer.t + oh;
            if (p->edit_custom) p->edit_user = outer;
            slit__rect inner = { outer.l + vp, outer.t + vp, outer.r - vp, outer.b - vp };
            if (inner.b - inner.t >= 2 * hdr_h) {
                r = layout_edit_hdr(p, inner, hdr_h);
                int gh = (inner.b - r.t > 10 + hdr_h) ? 10 : 6;
                if (inner.b - r.t > gh + 8) {
                    p->edit_grip = (slit__rect){ inner.r - 14 < inner.l ? inner.l : inner.r - 14, inner.b - gh, inner.r, inner.b };
                    r.r -= 3; r.b -= gh;
                }
            } else r = inner;
        } else {
            slit__rect br;
            if (slit__panel_box_rect(p, b, &br)) {
                int hp = vp + 2 > (br.r - br.l) / 4 ? (br.r - br.l) / 4 : vp + 2;
                outer = br;
                r = (slit__rect){ outer.l + hp, outer.t + vp, outer.r - hp, outer.b - vp };
            } else { outer = z; r = z; }
        }
    } else if (multi) {
        slit__rect inner = { outer.l + vp, outer.t + vp, outer.r - vp, outer.b - vp };
        if (inner.b - inner.t >= 2 * hdr_h) r = layout_edit_hdr(p, inner, hdr_h);
        else {
            r = (slit__rect){ outer.l + p->m.pad, outer.t + vp, outer.r - p->m.pad, outer.b - vp };
            const slit__box *lb = slit__panel_edit_label_box(p, b);
            if (lb) r.l += port->measure(port->ctx, lb->text, lb->len, SLIT__FONT_NORMAL, 0) + p->m.gap;
        }
    } else {
        const slit__box *lb = slit__panel_edit_label_box(p, b);
        if (lb) {
            int lbl_w = port->measure(port->ctx, lb->text, lb->len, SLIT__FONT_BOLD, 0);
            int min_in = outer.r - outer.l >= 80 ? 40 : (outer.r - outer.l) / 2;
            outer.l = clamp_i(outer.l + p->m.pad + lbl_w + p->m.gap, outer.l, outer.r - min_in);
        }
        int hp = p->m.pad > vp + 1 ? p->m.pad : vp + 1;
        r = (slit__rect){ outer.l + hp, outer.t + vp, outer.r - hp, outer.b - vp };
    }
    if (r.r < r.l) r.l = r.r = (outer.l + outer.r) / 2;
    if (r.b < r.t) r.t = r.b = (outer.t + outer.b) / 2;
    if (outer_out) *outer_out = outer;
    return r;
}
/* Moves and restyles the open native box; the text typed so far stays. */
void slit__panel_place_edit(slit__panel *p, const slit__port *port) {
    const slit__box *b = &p->box[p->editing];
    slit__rect er = slit__panel_compute_edit_rects(p, port, &p->edit_box);
    if (port->edit_open) port->edit_open(port->ctx, er, 0, b->cap, slit__panel_edit_flags_of(b));
}
void slit__panel_areas(slit__panel *p) {
    int multi = p->editing >= 0 && !slit__panel_is_inline_edit(p, p->editing) && (p->box[p->editing].flags & SLIT__BF_MULTILINE);
    int vh = p->view.b - p->view.t;
    int h = (multi && p->multi_lines > p->edit_lines ? p->multi_lines : p->edit_lines) * p->m.line_h;
    if (multi && p->edit_dock_h > 0) {
        int min_h = 2 * p->m.line_h, max_h = vh - p->m.line_h;
        h = clamp_i(p->edit_dock_h, min_h, max_h < min_h ? vh : max_h);
    }
    h = clamp_i(h, 0, vh);
    int cl = p->view.l + p->pad_x, ct = p->view.t + p->pad_y;
    int cr = p->view.r - p->pad_x, cb = (p->view.b - h) - p->pad_y;
    if (cr < cl) cl = cr = (p->view.l + p->view.r) / 2;
    if (cb < ct) cb = ct;
    p->content = (slit__rect){ cl, ct, cr, cb };
    p->edit_area = (slit__rect){ p->view.l, p->view.b - h, p->view.r, p->view.b };
    p->visible = p->m.line_h > 0 ? (p->content.b - p->content.t) / p->m.line_h : 0;
}

int slit__panel_wlen(const wchar_t *s) { int n = 0; while (s && s[n]) n++; return n; }

int slit__panel_max_glyph_w(const slit__port *port, int unicode, int g1, int g2, int font, int *same) {
    const wchar_t *s1 = slit__glyph(unicode, g1), *s2 = slit__glyph(unicode, g2);
    int w1 = port->measure(port->ctx, s1, slit__panel_wlen(s1), font, 0);
    int w2 = port->measure(port->ctx, s2, slit__panel_wlen(s2), font, 0);
    if (same) *same = (w1 == w2);
    return w1 > w2 ? w1 : w2;
}

static int glyph_label_w(const slit__panel *p, const slit__port *port, const slit__box *b, int font, int g1, int g2) {
    int gw = slit__panel_max_glyph_w(port, p->unicode, g1, g2, font, 0);
    int tw = (b->text && b->len > 0)
           ? port->measure(port->ctx, L" ", 1, font, 0) + port->measure(port->ctx, b->text, b->len, font, 0) : 0;
    return gw + tw + 2 * p->m.pad;
}

static int box_presize(const slit__panel *p, const slit__port *port, const slit__box *b, const slit__item *it) {
    int font = it->font;
    if (b->content && port->content)
        return port->content(port->ctx, b->content, 0, it->text, it->len, 0, 0) +
               port->measure(port->ctx, it->text, it->len, font, 0) + 2 * p->m.pad;
    switch (b->behaviour) {
    case SLIT__B_TOGGLE: return glyph_label_w(p, port, b, font, SLIT__G_ON, SLIT__G_OFF);
    case SLIT__B_PICK:
        if (b->form == SLIT__PICK_RADIO) return glyph_label_w(p, port, b, font, SLIT__G_RADIO_ON, SLIT__G_RADIO_OFF);
        if (b->form == SLIT__PICK_CHOICE && b->choices && b->max >= b->min) {
            const wchar_t *gp = slit__glyph(p->unicode, SLIT__G_PREV), *gn = slit__glyph(p->unicode, SLIT__G_NEXT);
            int pw = port->measure(port->ctx, gp, slit__panel_wlen(gp), font, 0) + port->measure(port->ctx, gn, slit__panel_wlen(gn), font, 0), mc = 0;
            unsigned count = (unsigned)b->max - (unsigned)b->min;
            if (count > 4096u) count = 4096u;
            for (unsigned k = 0; k <= count; k++) {
                int cw = b->choices[k] ? port->measure(port->ctx, b->choices[k], slit__panel_wlen(b->choices[k]), font, 0) : 0;
                if (cw > mc) mc = cw;
            }
            return pw + mc + 2 * p->m.pad;
        }
        return 0;
    case SLIT__B_EDIT: case SLIT__B_KEYS: case SLIT__B_METER: case SLIT__B_RANGE: case SLIT__B_CAPTURE:
        if (p->m.cell > 0) {
            int cur = port->measure(port->ctx, it->text, it->len, font, 0);
            int mc = (b->behaviour == SLIT__B_METER || b->behaviour == SLIT__B_RANGE || b->behaviour == SLIT__B_CAPTURE) ? 12
                   : (b->cap > 1 ? (b->cap - 1 < 12 ? b->cap - 1 : 12) : 8);
            int min_w = mc * p->m.cell;
            return (cur > min_w ? cur : min_w) + 2 * p->m.pad;
        }
        return 0;
    }
    return 0;
}

void slit__panel_reflow(slit__panel *p, const slit__port *port) {
    slit__panel_areas(p);
    int full_w = p->content.r - p->content.l; if (full_w < 0) full_w = 0;
    int full_h = p->content.b - p->content.t; if (full_h < 0) full_h = 0;
    int need_v = 0, need_h = 0, vw = full_w, max_r = 0;

    for (int pass = 0; pass < 3; pass++) {
        vw = full_w - (need_v ? p->bar_w : 0); if (vw < 0) vw = 0;
        int vh = full_h - (need_h ? p->bar_w : 0); if (vh < 0) vh = 0;
        p->visible = p->m.line_h > 0 ? vh / p->m.line_h : 0;
        for (int i = 0; i < p->n; i++) {
            const slit__box *b = &p->box[i];
            slit__item *it = &p->items[i];
            it->width = b->width;
            if (b->kind != SLIT__BOX || b->width > 0) continue;
            int pw = box_presize(p, port, b, it);
            if (pw <= 0) continue;
            if (!p->tight) pw = slit__align_up(pw, p->m.cell);
            if (!p->no_wrap && vw > 0 && pw > vw) pw = vw;
            it->width = pw;
        }
        p->m.width = vw;
        slit__flow_metrics fm = p->m;
        if (p->tight) { fm.cell = 0; fm.tab = 0; }
        p->nfrag = slit__flow(port, p->items, p->n, &fm, p->no_wrap, p->frags, p->frag_cap, &p->lines);
        max_r = 0;
        for (int i = 0; i < p->nfrag; i++) if (p->frags[i].r.r > max_r) max_r = p->frags[i].r.r;
        int next_v = p->bar_w > 0 && p->visible > 0 && p->lines > p->visible;
        int next_h = p->bar_w > 0 && vw > 0 && max_r > vw;
        if (next_v <= need_v && next_h <= need_h) break;
        need_v |= next_v;
        need_h |= next_h;
    }
    p->view_w = vw;
    p->content_w = max_r;
    slit__panel_bar(p);
}

unsigned char slit__panel_fold_key(wchar_t c) {
    if (c >= L'0' && c <= L'9') return (unsigned char)c;
    if (c >= L'A' && c <= L'Z') return (unsigned char)c;
    if (c >= L'a' && c <= L'z') return (unsigned char)(c - L'a' + L'A');
    return 0;
}
static int key_taken(unsigned unum, unsigned ualpha, unsigned char k) {
    if (k >= '0' && k <= '9') return (unum & (1u << (k - '0'))) != 0;
    if (k >= 'A' && k <= 'Z') return (ualpha & (1u << (k - 'A'))) != 0;
    return 1;
}
static void key_mark(unsigned *unum, unsigned *ualpha, unsigned char k) {
    if (k >= '0' && k <= '9') *unum |= 1u << (k - '0');
    else if (k >= 'A' && k <= 'Z') *ualpha |= 1u << (k - 'A');
}
/* "&" in the text is a mark, not a character. Also on a box that is off, which gets no key by it. */
static int box_uses_text_mnemonics(const slit__panel *p, const slit__box *b) {
    if (p->plain || b->kind != SLIT__BOX || !b->text || b->len <= 0) return 0;
    if (b->behaviour == SLIT__B_PRESS || b->behaviour == SLIT__B_TOGGLE) return 1;
    return b->behaviour == SLIT__B_PICK && b->form != SLIT__PICK_CHOICE;
}

static void assign_access_keys(slit__panel *p) {
    static const char auto_keys[] = "1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    unsigned used_num = 0, used_alpha = 0;
    for (int i = 0; i < p->n; i++) {
        const slit__box *b = &p->box[i];
        slit__item *it = &p->items[i];
        if (!box_uses_text_mnemonics(p, b)) continue;
        int has_esc = 0, has_single = 0;
        for (int j = 0; j + 1 < b->len; j++) {
            if (b->text[j] != L'&') continue;
            if (b->text[j + 1] == L'&') { has_esc = 1; j++; continue; }
            unsigned char k = slit__panel_fold_key(b->text[j + 1]);
            if (k) {
                has_single = 1;
                if (slit__box_focusable(b) && !it->key && !key_taken(used_num, used_alpha, k)) {
                    it->key = k; it->key_explicit = 1;
                    key_mark(&used_num, &used_alpha, k);
                }
            }
        }
        if (!it->key_explicit && (has_esc || has_single)) it->key_explicit = 2;
    }
    int ak = 0;
    for (int i = 0; i < p->n; i++) {
        if (!slit__box_focusable(&p->box[i]) || p->items[i].key) continue;
        while (auto_keys[ak] && key_taken(used_num, used_alpha, (unsigned char)auto_keys[ak])) ak++;
        if (!auto_keys[ak]) break;
        p->items[i].key = (unsigned char)auto_keys[ak];
        key_mark(&used_num, &used_alpha, (unsigned char)auto_keys[ak++]);
    }
}

void slit__panel_layout(slit__panel *p, const slit__port *port, slit__rect view) {
    p->view = view;
    if (p->capturing >= 0) {
        int c = slit__panel_find_on(p, p->cid, p->cindex, SLIT__B_CAPTURE);
        if (c < 0) slit__panel_capture_cancel(p); else p->capturing = c;
    }
    int used = 0, spare = p->label_cap;          /* what is left when each box has its text and 32 units more */
    for (int i = 0; i < p->n; i++) spare -= p->box[i].len + 32;
    p->keys_live = -1;
    for (int i = 0; i < p->n; i++) {
        const slit__box *b = &p->box[i];
        slit__item *it = &p->items[i];
        if (p->keys_live < 0 && b->kind == SLIT__BOX && b->behaviour == SLIT__B_KEYS && !(b->flags & SLIT__BF_DISABLED))
            p->keys_live = i;                    /* the KEYS box that takes fed keys */
        *it = (slit__item){ 0, 0, b->width, b->kind, 0, 0, 0 };
        if (b->kind != SLIT__BOX) continue;
        /* A buffer or a choice may be longer than its box's share: it is cut, and the others keep theirs. */
        int own = b->len + 32, room = own + (spare > 0 ? spare : 0), rest = p->label_cap - used;
        if (room > rest) room = rest;
        if (room < 1) continue;
        wchar_t *lb = p->labels + used;
        int k = (b->behaviour == SLIT__B_CAPTURE && p->cap_ops && p->cap_ops->label)
              ? p->cap_ops->label(b, p->capturing == i, lb, room) : slit__box_label(b, p->unicode, lb, room);
        if (k < 0) { k = room - 1; if (k > 0 && lb[k - 1] >= 0xD800 && lb[k - 1] <= 0xDBFF) k--; lb[k] = 0; }
        if (k + 1 > own) spare -= k + 1 - own;
        it->text = lb; it->len = k;
        it->font = (unsigned char)slit__box_paint(b, 0, p->look).font;
        used += k + 1;
    }
    assign_access_keys(p);
    int was_open = p->editing >= 0;              /* the edited box survives a rebuild by identity */
    if (was_open) p->editing = slit__panel_find_on(p, p->eid, p->eindex, SLIT__B_EDIT);
    slit__panel_reflow(p, port);
    if (p->hover >= p->n || (p->hover >= 0 && !slit__box_focusable(&p->box[p->hover]))) p->hover = -1;
    if (p->pressed >= 0 && (p->pressed >= p->n || p->box[p->pressed].id != p->pid || p->box[p->pressed].index != p->pindex))
        p->pressed = slit__panel_find(p, p->pid, p->pindex, 0);          /* the list changed under the pointer */
    if (p->pressed < 0 || !slit__box_focusable(&p->box[p->pressed])) {
        p->pressed = -1; p->press_inside = 0; if (p->drag == 3) p->drag = 0;
    }
    if (p->editing >= 0 || p->capturing >= 0) p->show_keys = 0;
    int f = p->focus >= 0 ? slit__panel_find(p, p->fid, p->findex, 0) : -1;
    if (f >= 0 && !slit__box_focusable(&p->box[f])) f = slit__panel_next_focus(p, f, 1);   /* now disabled: move on */
    if (f < 0) f = slit__panel_next_focus(p, (p->focus >= 0 ? (p->focus < p->n ? p->focus : p->n) : 0) - 1, 1);
    slit__panel_set_focus(p, f);
    if (p->editing >= 0) slit__panel_place_edit(p, port);
    else {
        p->edit_box = (slit__rect){ 0, 0, 0, 0 };
        clear_edit_chrome(p);
        if (was_open && port->edit_close) port->edit_close(port->ctx);   /* last: the program may paint in it */
    }
}

slit__rect slit__panel_on_screen(const slit__panel *p, slit__rect r) {
    int dx = p->content.l - p->scroll_x;
    int dy = p->content.t - p->top * p->m.line_h;
    return (slit__rect){ r.l + dx, r.t + dy, r.r + dx, r.b + dy };
}

void slit__panel_reveal(slit__panel *p, int b) {
    int first = -1, last = -1, min_l = 0, max_r = 0;
    for (int i = 0; i < p->nfrag; i++) {
        if (p->frags[i].item != b) continue;
        if (first < 0) {
            first = last = p->frags[i].line;
            min_l = p->frags[i].r.l;
            max_r = p->frags[i].r.r;
        } else {
            last = p->frags[i].line;
            if (p->frags[i].r.l < min_l) min_l = p->frags[i].r.l;
            if (p->frags[i].r.r > max_r) max_r = p->frags[i].r.r;
        }
    }
    if (first < 0) return;
    if (last >= p->top + p->visible) p->top = last - p->visible + 1;
    if (first < p->top) p->top = first;
    if (p->view_w > 0) {
        if (max_r > p->scroll_x + p->view_w) p->scroll_x = max_r - p->view_w;
        if (min_l < p->scroll_x) p->scroll_x = min_l;
    }
    slit__panel_bar(p);
}

int slit__panel_frag_rect(const slit__panel *p, int i, slit__rect *out) {
    if (i < 0 || i >= p->nfrag || p->visible <= 0) return 0;
    const slit__frag *f = &p->frags[i];
    if (f->line < p->top || f->line >= p->top + p->visible) return 0;
    int vr = p->has_bar ? p->sb.bar.l : p->content.r;
    int vb = p->has_hbar ? p->hsb.bar.t : p->content.b;
    int line_b = p->content.t + p->visible * p->m.line_h;
    if (line_b < vb) vb = line_b;
    slit__rect r = slit__panel_on_screen(p, f->r);
    r.l = r.l < p->content.l ? p->content.l : r.l;
    r.t = r.t < p->content.t ? p->content.t : r.t;
    r.r = r.r > vr ? vr : r.r;
    r.b = r.b > vb ? vb : r.b;
    if (r.r <= r.l || r.b <= r.t) return 0;
    *out = r;
    return 1;
}

int slit__panel_box_rect(const slit__panel *p, int b, slit__rect *out) {
    if (!p || !out || b < 0 || b >= p->n) return 0;
    for (int i = 0; i < p->nfrag; i++) if (p->frags[i].item == b && slit__panel_frag_rect(p, i, out)) return 1;
    return 0;
}

int slit__panel_find_box_rect(const slit__panel *p, int id, int index, slit__rect *out) {
    if (!p || !out) return 0;
    for (int i = 0; i < p->n; i++) {
        const slit__box *b = &p->box[i];
        if (b->kind != SLIT__BOX) continue;
        if (b->behaviour == SLIT__B_NONE && id == 0) continue;
        if (b->id == id && b->index == index) return slit__panel_box_rect(p, i, out);
    }
    return 0;
}
