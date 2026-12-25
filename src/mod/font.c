/* M3 font module (RFC-0001 D18): a modal font chooser over the dialogs module. A face's first use costs
 * Windows 20-30 ms, so a row is in the window's font until a timer has readied its own, one face a tick
 * (U14b); painting makes no fonts (H7). Linked only by executables that call it. No CRT. */
#ifdef _WIN32
#include "dialogs.h"
#endif
#include "../core/mod_api.h"

/* The first row shown so that at is among them, moving as little as possible. */
int slit__font_top(int top, int at, int rows, int count) {
    if (at >= 0 && at < top) top = at;
    if (at >= top + rows) top = at - rows + 1;
    if (top > count - rows) top = count - rows;
    return top < 0 ? 0 : top;
}
/* The next name after from that starts with ch (a capital letter or a digit), around the end; from if none. */
int slit__font_next(const wchar_t (*name)[32], int count, int from, wchar_t ch) {
    for (int k = 1; k <= count; k++) {
        int i = (from + k) % count;
        wchar_t c = name[i][0];
        if ((c >= L'a' && c <= L'z' ? (wchar_t)(c - 32) : c) == ch) return i;
    }
    return from;
}

#ifdef _WIN32
enum { ROWS = 10, FACE = SLIT__DIALOG_ID, POS, PT, SAMPLE = 1 << 20 };
typedef wchar_t name32[32];
typedef struct {
    slit__dialog_rows x;
    name32 *name; int count, cap;           /* sorted, each once */
    int top, sel, points, lo, hi, width;    /* sel -1: the face given is not installed */
    name32 face;
    slit_gui_win *w;
    struct { int at, px; HFONT f; } row[ROWS];                /* the ready faces, by place modulo ROWS; at 0: none, else place + 1 */
    HFONT sample; name32 sample_face; int sample_px, line_h, timer;
} chooser;

static void copy(wchar_t *to, const wchar_t *from) { int i = 0; for (; i < 31 && from[i]; i++) to[i] = from[i]; to[i] = 0; }
static HFONT make(const wchar_t *face, int px) {
    LOGFONTW lf = { .lfHeight = -px, .lfCharSet = DEFAULT_CHARSET };
    copy(lf.lfFaceName, face);
    return CreateFontIndirectW(&lf);
}
static int CALLBACK found(const LOGFONTW *lf, const TEXTMETRICW *tm, DWORD type, LPARAM lp) {
    chooser *c = (chooser *)lp; (void)tm; (void)type;
    if (lf->lfFaceName[0] == L'@' || (c->count && !lstrcmpW(c->name[c->count - 1], lf->lfFaceName))) return 1;   /* @: for vertical text */
    if (c->count == c->cap) {
        int cap = c->cap ? 2 * c->cap : 256; SIZE_T size = (SIZE_T)cap * sizeof *c->name;
        name32 *n = c->name ? HeapReAlloc(GetProcessHeap(), 0, c->name, size) : HeapAlloc(GetProcessHeap(), 0, size);
        if (!n) return 0;
        c->name = n; c->cap = cap;
    }
    copy(c->name[c->count++], lf->lfFaceName);
    return 1;
}
static void list(chooser *c) {
    HDC dc = GetDC(NULL);
    LOGFONTW lf = { .lfCharSet = DEFAULT_CHARSET };
    EnumFontFamiliesExW(dc, &lf, found, (LPARAM)c, 0);
    ReleaseDC(NULL, dc);
    for (int gap = c->count / 2; gap > 0; gap /= 2)
        for (int i = gap; i < c->count; i++) {
            name32 t; copy(t, c->name[i]);
            int k = i;
            for (; k >= gap && lstrcmpiW(c->name[k - gap], t) > 0; k -= gap) copy(c->name[k], c->name[k - gap]);
            copy(c->name[k], t);
        }
    int n = 0;
    for (int i = 0; i < c->count; i++)           /* a face comes once for each script */
        if (!n || lstrcmpiW(c->name[n - 1], c->name[i])) copy(c->name[n++], c->name[i]);
    c->count = n;
}

/* ---- drawing ---- */
static int paint(void *ctx, void *hdc, const void *content, slit__rect *r, const wchar_t *s, int n, unsigned rgb, unsigned flags) {
    chooser *c = ctx; int at = (int)(INT_PTR)content; HFONT f = NULL;
    (void)flags;
    if (!r) return 0;
    RECT q = { r->l, r->t, r->r, r->b };
    if (at == SAMPLE) { f = c->sample; q.bottom += 2 * c->line_h; }   /* the two empty lines below are its own */
    else if (c->row[at % ROWS].at == at) f = c->row[at % ROWS].f;
    if (!f) return 0;
    SelectObject(hdc, f); SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255));
    DrawTextW(hdc, s, n, &q, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(hdc, GetStockObject(SYSTEM_FONT));   /* f may be deleted before the next paint */
    return 1;
}
static void destroy(void *ctx) {
    chooser *c = ctx;
    for (int k = 0; k < ROWS; k++) if (c->row[k].f) DeleteObject(c->row[k].f);
    if (c->sample) DeleteObject(c->sample);
}
static const slit__content_ops ops = { paint, destroy };

/* A row whose own face is not ready, or -1. */
static int unready(const chooser *c, int px) {
    for (int i = c->top; i < c->top + ROWS && i < c->count; i++)
        if (c->row[(i + 1) % ROWS].at != i + 1 || c->row[(i + 1) % ROWS].px != px) return i;
    return -1;
}
static void CALLBACK ready_one(HWND h, UINT m, UINT_PTR id, DWORD now) {
    chooser *c = (chooser *)id; (void)m; (void)now;
    int px = slit_gui_px(c->w, 12), i = unready(c, px);
    if (i >= 0) {
        int k = (i + 1) % ROWS;
        if (c->row[k].f) DeleteObject(c->row[k].f);
        HFONT f = make(c->name[i], px);
        HDC dc = GetDC(h);
        HGDIOBJ old = f ? SelectObject(dc, f) : NULL;
        TEXTMETRICW tm; SIZE z;                  /* the first use, outside of paint */
        int symbols = f && GetTextMetricsW(dc, &tm) && tm.tmCharSet == SYMBOL_CHARSET, len = 0;
        while (c->name[i][len]) len++;
        if (f) { GetTextExtentPoint32W(dc, c->name[i], len, &z); SelectObject(dc, old); }
        ReleaseDC(h, dc);
        if (symbols) { DeleteObject(f); f = NULL; }           /* its name would be pictures: the window's font */
        c->row[k].f = f; c->row[k].at = i + 1; c->row[k].px = px;
        InvalidateRect(h, NULL, FALSE);
    }
    if (unready(c, px) < 0) { KillTimer(h, id); c->timer = 0; }
}

/* ---- the rows ---- */
static int number(wchar_t *o, int v) { int n = v >= 1000 ? 4 : v >= 100 ? 3 : v >= 10 ? 2 : 1; for (int k = n; k--; v /= 10) o[k] = (wchar_t)(L'0' + v % 10); return n; }
static void rows_put(slit_gui_win *w, slit__dialog_rows *x) {
    chooser *c = (chooser *)x; slit__panel *p = slit__win_panel(w); wchar_t s[16]; int n;
    c->w = w; c->line_h = p->m.line_h;
    if (!slit__win_content_ctx(w)) slit__win_set_content(w, &ops, c);
    c->top = slit__font_top(c->top, -1, ROWS, c->count);
    for (int i = c->top; i < c->top + ROWS && i < c->count; i++) {
        if (slit_gui_put(w, &(slit_gui_box){ .id = FACE, .index = i, .text = c->name[i], .len = -1, .behaviour = SLIT_GUI_B_PICK, .form = SLIT_GUI_TAB,
                                             .group = FACE, .value = i == c->sel, .flags = SLIT_GUI_ALIGN_LEFT, .width = c->width }) == SLIT_GUI_OK)
            p->box[p->n - 1].content = (const void *)(INT_PTR)(i + 1);
        slit_gui_break(w);
    }
    if (c->count > ROWS) {                       /* where in the list */
        n = number(s, c->top + 1); s[n++] = L' '; s[n++] = L'/'; s[n++] = L' '; n += number(s + n, c->count);
        slit_gui_put(w, &(slit_gui_box){ .id = POS, .text = s, .len = n, .behaviour = SLIT_GUI_B_RANGE, .value = c->top, .max = c->count - ROWS, .width = c->width });
        slit_gui_break(w);
    }
    n = number(s, c->points); s[n++] = L' '; s[n++] = L'p'; s[n++] = L't';
    slit_gui_put(w, &(slit_gui_box){ .id = PT, .text = s, .len = n, .behaviour = SLIT_GUI_B_RANGE, .value = c->points, .min = c->lo, .max = c->hi, .width = c->width });
    slit_gui_break(w);
    int px = slit_gui_px(w, (c->points * 96 + 36) / 72);
    if (!c->sample || px != c->sample_px || lstrcmpW(c->sample_face, c->face)) {
        if (c->sample) DeleteObject(c->sample);
        c->sample = make(c->face, px); c->sample_px = px; copy(c->sample_face, c->face);
    }
    if (slit_gui_put(w, &(slit_gui_box){ .text = L"AaBbYyZz 0123 \xAC00\xB098\xB2E4", .len = -1, .width = c->width }) == SLIT_GUI_OK)
        p->box[p->n - 1].content = (const void *)(INT_PTR)SAMPLE;
    slit_gui_break(w); slit_gui_break(w); slit_gui_break(w);
    if (!c->timer && unready(c, slit_gui_px(w, 12)) >= 0) c->timer = SetTimer(slit_gui_hwnd(w), (UINT_PTR)c, 10, ready_one) != 0;
}
static void choose(chooser *c, int at) { c->sel = at; copy(c->face, c->name[at]); }
static bool rows_event(slit_gui_win *w, const slit_gui_event *e, slit__dialog_rows *x) {
    chooser *c = (chooser *)x; (void)w;
    if (e->id == FACE) choose(c, e->index);
    else if (e->id == POS) c->top = e->value;
    else c->points = e->value;
    return true;
}
static bool rows_msg(slit_gui_win *w, const MSG *m, slit__dialog_rows *x) {
    chooser *c = (chooser *)x; slit__panel *p = slit__win_panel(w);
    if (!p || !c->count) return false;
    if (m->message == WM_MOUSEWHEEL) {
        c->top = slit__font_top(c->top - (short)HIWORD(m->wParam) * 3 / WHEEL_DELTA, -1, ROWS, c->count);
        slit_gui_invalidate(w);
        return true;
    }
    if (m->message != WM_KEYDOWN || p->focus < 0 || p->fid != FACE || GetKeyState(VK_CONTROL) < 0) return false;
    int at = p->findex, last = c->count - 1; WPARAM k = m->wParam;
    if (k == VK_TAB) {                           /* the list is one stop: go on from its end */
        for (int i = 0; i < p->n; i++)
            if (p->box[i].id == FACE) { p->focus = i; if (GetKeyState(VK_SHIFT) < 0) break; }
        return false;
    }
    if (k == VK_UP) at--;
    else if (k == VK_DOWN) at++;
    else if (k == VK_PRIOR) at -= ROWS;
    else if (k == VK_NEXT) at += ROWS;
    else if (k == VK_HOME) at = 0;
    else if (k == VK_END) at = last;
    else if ((k >= '0' && k <= '9') || (k >= 'A' && k <= 'Z')) at = slit__font_next((const wchar_t (*)[32])c->name, c->count, at, (wchar_t)k);
    else return false;
    at = at < 0 ? 0 : at > last ? last : at;
    choose(c, at);
    c->top = slit__font_top(c->top, at, ROWS, c->count);
    p->fid = FACE; p->findex = at;               /* the focus goes along when the rows are put again */
    slit_gui_invalidate(w);
    return true;
}
bool slit_gui_ask_font(HWND owner, const slit_gui_dialog *d, wchar_t *face, int cap, int *points) {
    if (!d || !face || cap < 32 || !points || *points < 1 || *points > 999) return false;
    chooser c = { .x = { .put = rows_put, .event = rows_event, .msg = rows_msg, .boxes = 40, .units = ROWS * 32 + 64 },
                  .sel = -1, .points = *points, .lo = *points < 6 ? *points : 6, .hi = *points > 72 ? *points : 72,
                  .width = (d->width_dip ? d->width_dip : 360) - 32 };
    copy(c.face, face);
    list(&c);
    for (int i = 0; i < c.count; i++) if (!lstrcmpiW(c.name[i], c.face)) c.sel = i;
    if (c.sel >= 0) { c.top = c.sel - 3; c.x.focus = FACE; c.x.focus_index = c.sel; }
    bool yes = slit__dialog_run(owner, d, &c.x) == (d->def > 0 && d->def < d->count ? d->def : 0);
    if (yes) { copy(face, c.face); *points = c.points; }
    if (c.name) HeapFree(GetProcessHeap(), 0, c.name);
    return yes;
}
#endif
