/* What the parts of the panel share: panel.c (state and layout), panel_paint.c, panel_input.c. */
#ifndef SLIT_PANEL_INT_H
#define SLIT_PANEL_INT_H
#include "panel.h"

static inline int clamp_i(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline void fill_r(const slit__port *port, int l, int t, int r, int b, unsigned rgb) {
    slit__rect q = { l, t, r, b };
    port->fill(port->ctx, q, rgb);
}
static inline void text_r(const slit__port *port, int l, int t, int r, int b,
                   const wchar_t *s, int n, int font, unsigned rgb, unsigned flags) {
    slit__rect q = { l, t, r, b };
    port->text(port->ctx, q, s, n, font, rgb, flags);
}

const slit__box *slit__panel_edit_label_box(const slit__panel *p, int b);
void slit__panel_clear_pick_group(slit__panel *p, int form, int group);
void slit__panel_reset_edit_state(slit__panel *p);
void slit__panel_set_focus(slit__panel *p, int b);
int slit__panel_next_focus(const slit__panel *p, int b, int d);
void slit__panel_bar(slit__panel *p);
int slit__panel_is_inline_edit(const slit__panel *p, int b);
unsigned slit__panel_edit_flags_of(const slit__box *b);
int slit__panel_edit_vpad(const slit__panel *p);
slit__rect slit__panel_compute_edit_rects(slit__panel *p, const slit__port *port, slit__rect *outer_out);
void slit__panel_place_edit(slit__panel *p, const slit__port *port);
void slit__panel_areas(slit__panel *p);
int slit__panel_wlen(const wchar_t *s);
int slit__panel_max_glyph_w(const slit__port *port, int unicode, int g1, int g2, int font, int *same);
void slit__panel_reflow(slit__panel *p, const slit__port *port);
unsigned char slit__panel_fold_key(wchar_t c);
slit__rect slit__panel_on_screen(const slit__panel *p, slit__rect r);

#endif
