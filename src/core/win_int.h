/* What the parts of the window share: win.c (the public calls and the messages) and win_gdi.c. */
#ifndef SLIT_WIN_INT_H
#define SLIT_WIN_INT_H
#include "../slit_gui.h"
#include "win_core.h"
#include "mod_api.h"

typedef slit_gui_win slit__win;

struct slit_gui_win {
    HWND hwnd, edit; WNDPROC edit_old; unsigned edit_flags;
    slit__rect edit_rect;
    slit_gui_desc d;
    DWORD thread, ime_ext_at; int full;
    slit__port port; slit__panel panel; slit__look look;
    HDC mdc; HBITMAP back, back_old; int back_w, back_h;
    HFONT font[SLIT__FONT_COUNT]; int font_h[SLIT__FONT_COUNT];
    int dpi, theme, ime_note, ime_ext, in_key, in_change, committing, setting_edit, describing, stale, closing, owned_hwnd;
    int focus_seen;                         /* the first keyboard focus opens a focused EDIT box */
    slit__life life; int wheel_acc, hwheel_acc, tracking_mouse, alt_used, win_drag;
    POINT drag_pt; RECT drag_win;
    slit__win *dd;
    int dd_id, dd_index, dd_min, dd_max, dd_val, dd_width_dip, dd_need_boxes;
    const wchar_t *const *dd_choices;
    int max_boxes, text_cap, text_used;
    wchar_t *text, status[128];
    slit__width *widths; int width_cap;     /* texts measured before; emptied with new fonts */
    const slit__uia_ops *uia_ops;
    void *uia_ctx;
    const slit__hook_ops *hook_ops;
    void *hook_ctx;
    const slit__content_ops *content_ops;
    void *content_ctx;
};

/* Half a list (inside describe, until what it dropped is committed), or one whose data the program may have freed
 * (from on_close on): nobody reads the boxes then, and a paint shows the last picture. */
static inline int no_list(const slit__win *w) { return w->describing || w->closing; }
/* Nor is this the time for a new list: the text of the native box is on its way into the program's buffer. */
static inline int is_busy(const slit__win *w) { return no_list(w) || w->committing; }
void slit__win_release(slit__win *w);             /* the last one frees w */
/* The drop-down list (win_list.c). _open: 1 if box b has one; _owner: the window w is the list of, or 0. */
int slit__list_open(slit__win *w, int b);
void slit__list_hide(slit__win *w);
void slit__list_drop(slit__win *w);
slit__win *slit__list_owner(const slit__win *w);
static inline int is_focusable_popup(const slit__win *w) {
    return w->d.kind == SLIT_GUI_POPUP && (w->d.flags & SLIT_GUI_FOCUSABLE);
}
static inline int is_interactive_host(const slit__win *w) {
    return w->d.kind == SLIT_GUI_PANEL || w->d.kind == SLIT_GUI_CHILD || is_focusable_popup(w);
}

static inline unsigned cref(unsigned rgb) { return (rgb >> 16 & 0xFF) | (rgb & 0xFF00) | (rgb & 0xFF) << 16; }
static inline unsigned rgbof(COLORREF c) { return cref((unsigned)c); }   /* the same swap both ways */

void slit__g_fill(void *ctx, slit__rect r, unsigned rgb);
void slit__g_text(void *ctx, slit__rect r, const wchar_t *s, int n, int font, unsigned rgb, unsigned flags);
void slit__g_clip(void *ctx, const slit__rect *r);
int slit__g_measure(void *ctx, const wchar_t *s, int n, int font, int *lh);
int slit__g_fit(void *ctx, const wchar_t *s, int n, int font, int max_px);
int slit__g_content(void *ctx, const void *content, slit__rect *r, const wchar_t *s, int n, unsigned rgb, unsigned flags);
void slit__edit_drop(slit__win *w);
void slit__g_edit_open(void *ctx, slit__rect r, const wchar_t *s, int cap, unsigned flags);
int slit__g_edit_text(void *ctx, wchar_t *buf, int cap);
int slit__edit_read(HWND e, wchar_t *buf, int cap);
void slit__g_edit_close(void *ctx);
void slit__read_look(slit__win *w);
void *slit__resolve_proc(void *volatile *slot, const wchar_t *dll, const char *name, int load);
int slit__dpi_of(HWND h);
void slit__frame_of(RECT *r, DWORD style, int dpi);   /* a client area to its window, at that window's DPI */
int slit__dpi_of_monitor(HMONITOR mon);
void slit__make_fonts(slit__win *w);
LRESULT CALLBACK slit__edit_proc(HWND h, UINT m, WPARAM wp, LPARAM lp);
void slit__back_buffer(slit__win *w, int cw, int ch);

#endif
