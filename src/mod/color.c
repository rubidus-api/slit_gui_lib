/* M3 color module (RFC-0001 D18): a modal colour chooser over the dialogs module: ready colours, three
 * sliders and the colour in words. Linked only by executables that call it. No CRT. */
#ifdef _WIN32
#include "dialogs.h"
#else
#include "../slit_gui.h"
#endif

/* "#rrggbb", with or without the #, blanks around it: 0xBBGGRR as COLORREF, or -1. */
int slit__color_parse(const wchar_t *s) {
    int c = 0, k = 0;
    while (*s == L' ') s++;
    if (*s == L'#') s++;
    for (; k < 6; k++, s++) {
        int x = *s | 32, h = *s >= L'0' && *s <= L'9' ? *s - L'0' : x >= L'a' && x <= L'f' ? x - L'a' + 10 : -1;
        if (h < 0) return -1;
        c |= h << (k / 2 * 8 + (k % 2 ? 0 : 4));
    }
    while (*s == L' ') s++;
    return *s ? -1 : c;
}
void slit__color_text(COLORREF c, wchar_t out[8]) {
    out[0] = L'#'; out[7] = 0;
    for (int k = 0; k < 6; k++) out[k + 1] = L"0123456789abcdef"[c >> (k / 2 * 8 + (k % 2 ? 0 : 4)) & 15u];
}

#ifdef _WIN32
enum { HEX = SLIT__DIALOG_ID, PART, READY };
typedef struct { slit__dialog_rows x; COLORREF rgb; wchar_t hex[12]; } pick;

static const COLORREF ready[16] = {
    RGB(0x00, 0x00, 0x00), RGB(0x5F, 0x5F, 0x5F), RGB(0xBF, 0xBF, 0xBF), RGB(0xFF, 0xFF, 0xFF),
    RGB(0xC6, 0x28, 0x28), RGB(0xEF, 0x6C, 0x00), RGB(0xFB, 0xC0, 0x2D), RGB(0x6D, 0x4C, 0x41),
    RGB(0x2E, 0x7D, 0x32), RGB(0x9C, 0xCC, 0x65), RGB(0x00, 0x83, 0x8F), RGB(0x80, 0xDE, 0xEA),
    RGB(0x15, 0x65, 0xC0), RGB(0x90, 0xCA, 0xF9), RGB(0x6A, 0x1B, 0x9A), RGB(0xEC, 0x40, 0x7A) };

/* A colour box: its fill is the colour and its text the colour in words. */
static void swatch(slit_gui_win *w, slit_gui_box *b, COLORREF c) {
    wchar_t s[8];
    slit__color_text(c, s);
    b->text = s; b->len = 7; b->flags |= SLIT_GUI_SWATCH; b->swatch = c; b->width = 92;
    slit_gui_put(w, b);
}
static void pick_put(slit_gui_win *w, slit__dialog_rows *x) {
    pick *p = (pick *)x;
    for (int k = 0; k < 16; k++)
        swatch(w, &(slit_gui_box){ .id = READY, .index = k, .behaviour = SLIT_GUI_B_PRESS }, ready[k]);
    slit_gui_break(w);
    for (int k = 0; k < 3; k++) {
        wchar_t s[4]; int v = (int)(p->rgb >> (8 * k) & 255u);
        s[0] = (wchar_t)(L'0' + v / 100); s[1] = (wchar_t)(L'0' + v / 10 % 10); s[2] = (wchar_t)(L'0' + v % 10); s[3] = 0;
        slit_gui_put(w, &(slit_gui_box){ .text = &L"RGB"[k], .len = 1, .style = SLIT_GUI_MUTED, .width = 28 });
        slit_gui_put(w, &(slit_gui_box){ .id = PART, .index = k, .text = s + (v < 10 ? 2 : v < 100), .len = -1, .behaviour = SLIT_GUI_B_RANGE,
                                         .value = v, .max = 255, .width = 348 });
        slit_gui_break(w);
    }
    slit__color_text(p->rgb, p->hex);
    slit_gui_put(w, &(slit_gui_box){ .id = HEX, .behaviour = SLIT_GUI_B_EDIT, .buf = p->hex, .cap = 12, .flags = SLIT_GUI_EDIT_INLINE, .width = 92 });
    swatch(w, &(slit_gui_box){ 0 }, p->rgb);
    slit_gui_break(w);
}
static bool pick_event(slit_gui_win *w, const slit_gui_event *e, slit__dialog_rows *x) {
    pick *p = (pick *)x; (void)w;
    if (e->id == PART) p->rgb = (p->rgb & ~(255u << (8 * e->index))) | (COLORREF)e->value << (8 * e->index);
    else if (e->id == HEX) {
        int c = slit__color_parse(e->text);
        x->refused = c < 0;
        if (c >= 0) p->rgb = (COLORREF)c;
    } else p->rgb = ready[e->index & 15];
    return true;
}
bool slit_gui_ask_color(HWND owner, const slit_gui_dialog *d, COLORREF *rgb) {
    if (!d || !rgb) return false;
    slit_gui_dialog my = *d;
    pick p = { .x = { .put = pick_put, .event = pick_event, .boxes = 40, .units = 180, .flags = SLIT_GUI_TIGHT }, .rgb = *rgb & 0xFFFFFFu };
    if (!my.width_dip) my.width_dip = 408;
    if (slit__dialog_run(owner, &my, &p.x) != (d->def > 0 && d->def < d->count ? d->def : 0)) return false;
    *rgb = p.rgb;
    return true;
}
#endif
