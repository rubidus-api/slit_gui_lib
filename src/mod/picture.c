/* M3 picture module (RFC-0001 D20 as RFC-0002 narrowed it): one line-high square before a box's text.
 * Pictures are loaded inside describe and only blended while painting (H7). Linked only by executables
 * that call it. No CRT. */
#include "../slit_gui.h"
#include "../core/mod_api.h"

/* The picture for a square of px: the largest that is not larger, else the smallest; -1 for none. */
int slit__picture_pick(const int size[3], int px) {
    int best = -1;
    for (int k = 0; k < 3; k++) {
        if (size[k] < 1) continue;
        if (best < 0 || (size[k] <= px ? size[best] > px || size[k] > size[best] : size[k] < size[best])) best = k;
    }
    return best;
}
/* Its side on the screen: a whole number of times larger, so nothing blurs, or shrunk to px. */
int slit__picture_side(int size, int px) { return size > px ? px : px / size * size; }
/* Every pixel to rgb, keeping its alpha, premultiplied. */
void slit__picture_tint(uint32_t *b, int n, unsigned rgb) {
    for (int i = 0; i < n; i++) {
        unsigned a = b[i] >> 24, v = a << 24;
        for (int s = 0; s < 24; s += 8) v |= ((rgb >> s & 255u) * a + 127u) / 255u << s;
        b[i] = v;
    }
}

#ifdef _WIN32
typedef struct {
    slit_gui_picture p; int px;             /* what it is, and for which square; px 0: free */
    HICON icon;                             /* loaded here, or the program's */
    HBITMAP dib; uint32_t *bits; int n;     /* n x n */
    unsigned tint; int used;
} entry;
typedef struct { entry *e; int cap; HDC dc; HGDIOBJ old; } pics;

static void drop(pics *c, entry *e) {
    if (e->dib) { SelectObject(c->dc, c->old); DeleteObject(e->dib); }
    if (e->icon && e->icon != e->p.icon) DestroyIcon(e->icon);
    *e = (entry){ 0 };
}
static int paint(void *ctx, void *hdc, const void *content, slit__rect *r, const wchar_t *s, int n, unsigned rgb, unsigned flags) {
    pics *c = ctx; entry *e = &c->e[(int)(INT_PTR)content - 1];
    int px = e->px, room = n > 0 ? px + px / 4 : px;
    (void)s; (void)flags;
    if (!r) return room;
    if (r->r - r->l >= px) {
        int x = r->l, y = r->t + ((r->b - r->t) - px) / 2;
        if (e->icon) DrawIconEx(hdc, x, y, e->icon, px, px, 0, NULL, DI_NORMAL);
        else if (e->dib) {
            int side = slit__picture_side(e->n, px);
            if ((e->p.flags & SLIT_GUI_PICTURE_MASK) && e->tint != rgb) {
                GdiFlush(); slit__picture_tint(e->bits, e->n * e->n, rgb); e->tint = rgb;
            }
            SelectObject(c->dc, e->dib);
            GdiAlphaBlend(hdc, x + (px - side) / 2, y + (px - side) / 2, side, side, c->dc, 0, 0, e->n, e->n,
                          (BLENDFUNCTION){ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA });
        }
    }
    r->l += room;
    return 0;
}
static void destroy(void *ctx) {
    pics *c = ctx;
    for (int k = 0; k < c->cap; k++) drop(c, &c->e[k]);
    if (c->dc) DeleteDC(c->dc);
    if (c->e) HeapFree(GetProcessHeap(), 0, c->e);
    HeapFree(GetProcessHeap(), 0, c);
}
static const slit__content_ops ops = { paint, destroy };

static int same(const slit_gui_picture *a, const slit_gui_picture *b) {
    for (int k = 0; k < 3; k++) if (a->px[k] != b->px[k] || a->size[k] != b->size[k]) return 0;
    return a->module == b->module && a->res == b->res && a->icon == b->icon && a->flags == b->flags;
}
static int load(pics *c, entry *e, const slit_gui_picture *p, int px) {
    drop(c, e);
    e->p = *p; e->px = px;
    if (p->res) {
        e->icon = LoadImageW(p->module ? p->module : GetModuleHandleW(NULL), p->res, IMAGE_ICON, px, px, 0);
        return e->icon != NULL;
    }
    if (p->icon) { e->icon = p->icon; return 1; }
    int k = slit__picture_pick(p->size, px), n = p->size[k];
    BITMAPINFO bi = { .bmiHeader = { .biSize = sizeof(BITMAPINFOHEADER), .biWidth = n, .biHeight = -n, .biPlanes = 1, .biBitCount = 32 } };
    void *bits = NULL;
    e->dib = CreateDIBSection(c->dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!e->dib) return 0;
    e->bits = bits;
    for (int i = 0; i < n * n; i++) e->bits[i] = ((const uint32_t *)p->px[k])[i];
    e->n = n; e->tint = ~0u;
    return 1;
}
/* The place of p in the table, + 1; 0: it could not be loaded. */
static int entry_of(pics *c, const slit__panel *pn, const slit_gui_picture *p, int px) {
    int at = -1;
    for (int k = 0; k < c->cap; k++) {
        if (c->e[k].px && same(&c->e[k].p, p)) {
            if (c->e[k].px == px) return k + 1;
            at = k; break;                       /* the scale changed */
        }
        if (at < 0 && !c->e[k].px) at = k;
    }
    if (at < 0) {                                /* full: drop what no box shows now, else grow */
        for (int k = 0; k < c->cap; k++) c->e[k].used = 0;
        for (int i = 0; i < pn->n; i++) if (pn->box[i].content) c->e[(INT_PTR)pn->box[i].content - 1].used = 1;
        for (int k = 0; k < c->cap; k++) if (!c->e[k].used) { drop(c, &c->e[k]); at = k; }
    }
    if (at < 0) {
        int cap = c->cap ? 2 * c->cap : 16; SIZE_T size = (SIZE_T)cap * sizeof *c->e;
        entry *e = c->e ? HeapReAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, c->e, size) : HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size);
        if (!e) return 0;
        at = c->cap; c->e = e; c->cap = cap;
    }
    if (load(c, &c->e[at], p, px)) return at + 1;
    drop(c, &c->e[at]);
    return 0;
}
slit_gui_status slit_gui_put_picture(slit_gui_win *w, const slit_gui_box *b, const slit_gui_picture *p) {
    if (!p) return slit_gui_put(w, b);
    int px = 0;
    for (int k = 0; k < 3; k++) {
        if (p->px[k] ? p->size[k] < 1 || p->size[k] > 1024 : p->size[k]) return SLIT_GUI_E_ARG;
        px |= p->px[k] != NULL;
    }
    if (!b || (p->res != NULL) + (p->icon != NULL) + px != 1 || (p->flags && (p->flags != SLIT_GUI_PICTURE_MASK || !px)) ||
        !(b->behaviour == SLIT_GUI_B_NONE || b->behaviour == SLIT_GUI_B_PRESS ||
          (b->behaviour == SLIT_GUI_B_PICK && b->form == SLIT_GUI_TAB))) return SLIT_GUI_E_ARG;
    slit_gui_status st = slit_gui_put(w, b);
    if (st != SLIT_GUI_OK) return st;
    slit__panel *pn = slit__win_panel(w);
    pics *c = slit__win_content_ctx(w);
    if (!c) {
        c = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *c);
        if (!c) return SLIT_GUI_E_SYSTEM;
        c->dc = CreateCompatibleDC(NULL); c->old = GetCurrentObject(c->dc, OBJ_BITMAP);
        slit__win_set_content(w, &ops, c);
    }
    int line = pn->m.line_h, big = line > slit_gui_px(w, 26);
    int at = entry_of(c, pn, p, big ? line - slit_gui_px(w, 6) : slit_gui_px(w, 16));
    pn->box[pn->n - 1].content = (const void *)(INT_PTR)at;
    return at ? SLIT_GUI_OK : SLIT_GUI_E_SYSTEM;
}
#endif
