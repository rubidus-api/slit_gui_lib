/* L1 over GDI: drawing, measuring, the native edit box, the look, fonts and DPI (RFC-0001 D8, D10, D11, H6-H8). */
#include "win_int.h"

/* ---- L1 over GDI; ctx is the window ---- */
static HFONT select_font(slit__win *w, int font) {
    if (font < 0 || font >= SLIT__FONT_COUNT) font = SLIT__FONT_NORMAL;
    return w->font[font];
}
void slit__g_fill(void *ctx, slit__rect r, unsigned rgb) {
    slit__win *w = ctx; RECT q = { r.l, r.t, r.r, r.b };
    SetBkColor(w->mdc, cref(rgb)); ExtTextOutW(w->mdc, 0, 0, ETO_OPAQUE, &q, NULL, 0, NULL);   /* faster than FillRect */
}
/* ExtTextOutW takes half of DrawTextW's time and draws the same pixels (T022). DrawTextW is left for "&", for a text
 * that needs "...", and for control characters. */
void slit__g_text(void *ctx, slit__rect r, const wchar_t *s, int n, int font, unsigned rgb, unsigned flags) {
    slit__win *w = ctx; RECT q = { r.l, r.t, r.r, r.b };
    int slow = 0, room = r.r - r.l, tw = 0;
    if (n <= 0) return;
    if (font < 0 || font >= SLIT__FONT_COUNT) font = SLIT__FONT_NORMAL;
    for (int i = 0; i < n; i++) slow |= s[i] < L' ' || (s[i] == L'&' && (flags & (SLIT__TEXT_HIDEPREFIX | SLIT__TEXT_SHOWPREFIX)));
    if (!slow && (flags & (SLIT__TEXT_ELLIPSIS | SLIT__TEXT_CENTER | SLIT__TEXT_RIGHT))) tw = slit__g_measure(ctx, s, n, font, 0);
    HFONT hf = w->font[font]; if (hf) SelectObject(w->mdc, hf);
    SetTextColor(w->mdc, cref(rgb)); SetBkMode(w->mdc, TRANSPARENT);
    if (!slow && !((flags & SLIT__TEXT_ELLIPSIS) && tw > room)) {
        int x = (flags & SLIT__TEXT_CENTER) ? r.l + ((room - tw) >> 1) : (flags & SLIT__TEXT_RIGHT) ? r.r - tw : r.l;
        ExtTextOutW(w->mdc, x, r.t + (r.b - r.t - w->font_h[font]) / 2, (flags & SLIT__TEXT_ELLIPSIS) ? ETO_CLIPPED : 0, &q, s, (UINT)n, NULL);
        return;
    }
    UINT f = DT_SINGLELINE | DT_VCENTER | DT_NOCLIP;
    f |= (flags & SLIT__TEXT_HIDEPREFIX) ? DT_HIDEPREFIX : (flags & SLIT__TEXT_SHOWPREFIX) ? 0 : DT_NOPREFIX;
    if (flags & SLIT__TEXT_ELLIPSIS) f = (f & ~DT_NOCLIP) | DT_END_ELLIPSIS;
    if (flags & SLIT__TEXT_CENTER) f |= DT_CENTER;
    else if (flags & SLIT__TEXT_RIGHT) f |= DT_RIGHT;
    DrawTextW(w->mdc, s, n, &q, f);
}
void slit__g_clip(void *ctx, const slit__rect *r) {
    slit__win *w = ctx;
    if (r) IntersectClipRect(w->mdc, r->l, r->t, r->r, r->b); else SelectClipRgn(w->mdc, NULL);
}
int slit__g_measure(void *ctx, const wchar_t *s, int n, int font, int *lh) {
    slit__win *w = ctx; SIZE z = { 0, 0 };
    slit__width key, *k = NULL;
    if (n > 0 && !lh) {
        k = slit__width_at(w->widths, w->width_cap, s, n, font, &key);
        if (k->b) return k->w;
    }
    HFONT hf = select_font(w, font); if (hf) SelectObject(w->mdc, hf);
    if (n > 0 && GetTextExtentPoint32W(w->mdc, s, n, &z) && k) { key.w = z.cx; *k = key; }
    if (lh) { TEXTMETRICW tm; GetTextMetricsW(w->mdc, &tm); *lh = tm.tmHeight; }
    return z.cx;
}
int slit__g_fit(void *ctx, const wchar_t *s, int n, int font, int max_px) {
    slit__win *w = ctx; int fit = 0; SIZE z;
    HFONT hf = select_font(w, font); if (hf) SelectObject(w->mdc, hf);
    if (n <= 0 || max_px <= 0 || !GetTextExtentExPointW(w->mdc, s, n, max_px, &fit, NULL, &z)) return 0;
    if (fit > 0 && fit < n && (unsigned short)s[fit - 1] >= 0xD800 && (unsigned short)s[fit - 1] <= 0xDBFF) fit--;   /* U1 */
    return fit;
}
int slit__g_content(void *ctx, const void *content, slit__rect *r, const wchar_t *s, int n, unsigned rgb, unsigned flags) {
    slit__win *w = ctx;
    return w->content_ops ? w->content_ops->paint(w->content_ctx, w->mdc, content, r, s, n, rgb, flags) : 0;
}
void slit__edit_drop(slit__win *w) {
    HWND e = w->edit;
    if (!e) return;
    if (w->uia_ops) w->uia_ops->edit(w->uia_ctx, NULL, NULL);
    w->edit = NULL; w->edit_flags = 0; w->edit_rect = (slit__rect){ 0, 0, 0, 0 };
    if (!w->life.destroyed && w->hwnd && GetFocus() == e) { w->committing++; SetFocus(w->hwnd); w->committing--; }
    if (!w->in_change) { DestroyWindow(e); return; }
    SetWindowLongPtrW(e, GWLP_USERDATA, 0);      /* inside its own EN_CHANGE: it goes after that */
    SetWindowLongPtrW(e, GWLP_WNDPROC, (LONG_PTR)w->edit_old);
    ShowWindow(e, SW_HIDE); PostMessageW(e, WM_CLOSE, 0, 0);
}
static void set_edit_text(slit__win *w, const wchar_t *s) { w->setting_edit = 1; SetWindowTextW(w->edit, s); w->setting_edit = 0; }
void slit__g_edit_open(void *ctx, slit__rect r, const wchar_t *s, int cap, unsigned flags) {
    slit__win *w = ctx;
    if (!w || !slit__life_alive(&w->life) || !w->hwnd) return;
    int th = w->font_h[SLIT__FONT_NORMAL];
    if (!(flags & SLIT__EDIT_MULTILINE) && th > 0 && r.b - r.t > th) { r.t += ((r.b - r.t) - th) / 2; r.b = r.t + th; }
    wchar_t *saved = NULL; int saved_n = 0, saved_focus = 0;
    DWORD sel_s = 0, sel_e = 0;
    if (w->edit && flags != w->edit_flags) {     /* another style needs another native box; what was typed moves over */
        if (!s) {
            saved_focus = GetFocus() == w->edit;
            SendMessageW(w->edit, EM_GETSEL, (WPARAM)&sel_s, (LPARAM)&sel_e);
            int n = GetWindowTextLengthW(w->edit) + 1;
            saved = HeapAlloc(GetProcessHeap(), 0, (SIZE_T)n * sizeof *saved);
            if (!saved) return;                  /* the old box stays: better than losing the text */
            saved[0] = 0; saved_n = GetWindowTextW(w->edit, saved, n);
        }
        slit__edit_drop(w);
    }
    if (!w->edit) {
        if (!s && !saved) return;                /* never one without its text: a commit would wipe the program's */
        DWORD st = WS_CHILD | WS_VISIBLE;
        if (flags & SLIT__EDIT_MULTILINE) {
            st |= ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL;
            if (flags & SLIT__EDIT_NOWRAP) st |= ES_AUTOHSCROLL | WS_HSCROLL;
        } else {
            st |= ES_AUTOHSCROLL;
            if (flags & SLIT__EDIT_MASKED) st |= ES_PASSWORD;
        }
        w->edit = CreateWindowExW(0, L"EDIT", L"", st, r.l, r.t, r.r - r.l, r.b - r.t, w->hwnd, NULL,
                                  (HINSTANCE)GetWindowLongPtrW(w->hwnd, GWLP_HINSTANCE), NULL);
        if (!w->edit) goto done;
        w->edit_flags = flags;
        w->edit_rect = r;
        SendMessageW(w->edit, WM_SETFONT, (WPARAM)w->font[SLIT__FONT_NORMAL], 0);
        if (!(flags & SLIT__EDIT_MULTILINE) && (flags & SLIT__EDIT_MASKED))
            SendMessageW(w->edit, EM_SETPASSWORDCHAR, (WPARAM)L'\x2022', 0);
        int margin = (flags & SLIT__EDIT_MULTILINE) ? 2 : 1;
        SendMessageW(w->edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(margin, margin));
        w->edit_old = (WNDPROC)GetWindowLongPtrW(w->edit, GWLP_WNDPROC);
        SetWindowLongPtrW(w->edit, GWLP_USERDATA, (LONG_PTR)w);
        SetWindowLongPtrW(w->edit, GWLP_WNDPROC, (LONG_PTR)slit__edit_proc);
        if (w->uia_ops) w->uia_ops->edit(w->uia_ctx, w->edit, &w->panel);
    } else if (r.l != w->edit_rect.l || r.t != w->edit_rect.t || r.r != w->edit_rect.r || r.b != w->edit_rect.b) {
        w->edit_rect = r;
        MoveWindow(w->edit, r.l, r.t, r.r - r.l, r.b - r.t, TRUE);
    }
    SendMessageW(w->edit, EM_SETLIMITTEXT, (WPARAM)(cap > 2 ? cap - 1 : 1), 0);   /* 0 would mean no limit */
    if (saved) {
        set_edit_text(w, saved);
        SendMessageW(w->edit, EM_SETSEL, (WPARAM)sel_s, (LPARAM)sel_e);
        if (saved_focus) SetFocus(w->edit);
    } else if (s) {
        set_edit_text(w, s);
        int n = GetWindowTextLengthW(w->edit);
        SendMessageW(w->edit, EM_SETSEL, (WPARAM)n, (LPARAM)n);
        w->ime_note = 0; w->ime_ext = 0;
        SetFocus(w->edit);
    }
done:
    if (saved) {
        for (int k = 0; k < saved_n; k++) ((volatile wchar_t *)saved)[k] = 0;   /* it may be a password */
        HeapFree(GetProcessHeap(), 0, saved);
    }
}
int slit__edit_read(HWND e, wchar_t *buf, int cap) {
    buf[0] = 0;
    int n = GetWindowTextW(e, buf, cap);
    if (n > 0 && (buf[n - 1] & 0xFC00) == 0xD800) buf[--n] = 0;   /* at its limit it takes half a character (U1) */
    return n;
}
int slit__g_edit_text(void *ctx, wchar_t *buf, int cap) {
    slit__win *w = ctx;
    if (cap <= 0 || !buf) return 0;
    if (!w || w->life.destroyed) return 0;
    HWND e = w->edit;
    if (!e) return 0;
    w->committing++;                             /* the messages below must not rebuild (settle) */
    if (GetFocus() == e && !w->life.destroyed && w->hwnd) SetFocus(w->hwnd);
    MSG m;
    for (int k = 0; k < 64 && !w->life.destroyed && IsWindow(e) && PeekMessageW(&m, e, 0, 0, PM_REMOVE); k++) {
        TranslateMessage(&m); DispatchMessageW(&m);
    }
    w->committing--;
    if (w->life.destroyed || !IsWindow(e)) return 0;
    return slit__edit_read(e, buf, cap);
}
void slit__g_edit_close(void *ctx) { slit__edit_drop(ctx); }
void slit__dwm_dark(void *hwnd, int dark) {
    HWND h = hwnd;
    if (!h || (GetWindowLongW(h, GWL_STYLE) & WS_CHILD)) return;
    typedef HRESULT (WINAPI *fn_t)(HWND, DWORD, const void *, DWORD);
    static void *volatile slot;
    fn_t fn = (fn_t)slit__resolve_proc(&slot, L"dwmapi.dll", "DwmSetWindowAttribute", 1);
    if (!fn) return;
    BOOL on = dark ? TRUE : FALSE;
    if (fn(h, 20, &on, sizeof on) != 0) fn(h, 19, &on, sizeof on);
}
int slit__system_look(slit__look *out, int theme, int palette) {
    HIGHCONTRASTW hc = { sizeof hc, 0, 0 };
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON)) {
        unsigned *c = out->c;                    /* D10: the system's colours */
        c[SLIT__C_BG] = c[SLIT__C_BG2] = c[SLIT__C_BG3] = c[SLIT__C_EDIT_BG] = rgbof(GetSysColor(COLOR_WINDOW));
        c[SLIT__C_FG] = c[SLIT__C_MUTED] = c[SLIT__C_LINE] = c[SLIT__C_DANGER] =
            c[SLIT__C_SUCCESS] = c[SLIT__C_WARN] = rgbof(GetSysColor(COLOR_WINDOWTEXT));
        c[SLIT__C_ACCENT] = c[SLIT__C_SELECT] = c[SLIT__C_RING] = rgbof(GetSysColor(COLOR_HIGHLIGHT));
        c[SLIT__C_ON_ACCENT] = rgbof(GetSysColor(COLOR_HIGHLIGHTTEXT));
        return 0;
    }
    int light = 1;
    if (theme == SLIT_GUI_THEME_LIGHT) light = 1;
    else if (theme == SLIT_GUI_THEME_DARK) light = 0;
    else {
        DWORD v = 1, sz = sizeof v;              /* a missing value means light */
        RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &v, &sz);
        light = v != 0;
    }
    *out = slit__looks[(unsigned)palette < SLIT__P_COUNT ? palette : 0][!light];
    return !light;
}
static void forget_widths(slit__win *w) { for (int i = 0; i < w->width_cap; i++) w->widths[i].b = 0; }
void slit__read_look(slit__win *w) {
    forget_widths(w);                            /* the text smoothing may have changed */
    slit__dwm_dark(w->hwnd, slit__system_look(&w->look, w->theme, (int)w->d.palette));
}
void *slit__resolve_proc(void *volatile *slot, const wchar_t *dll, const char *name, int load) {
    void *p = InterlockedCompareExchangePointer(slot, NULL, NULL);
    if (!p) {
        HMODULE m = load ? LoadLibraryExW(dll, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) : GetModuleHandleW(dll);
        void *resolved = m ? (void *)GetProcAddress(m, name) : NULL;
        void *cand = resolved ? resolved : (void *)(UINT_PTR)1;
        void *prev = InterlockedCompareExchangePointer(slot, cand, NULL);
        if (prev) {
            if (load && m) FreeLibrary(m);
            p = prev;
        } else {
            p = cand;
        }
    }
    return p == (void *)(UINT_PTR)1 ? NULL : p;
}
int slit__dpi_of(HWND h) {
    typedef UINT (WINAPI *fn_t)(HWND);
    static void *volatile slot;
    fn_t fn = (fn_t)slit__resolve_proc(&slot, L"user32.dll", "GetDpiForWindow", 0);
    if (fn && h) return (int)fn(h);
    HDC dc = GetDC(NULL); int d = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(NULL, dc);
    return d > 0 ? d : 96;
}
void slit__frame_of(RECT *r, DWORD style, int dpi) {
    typedef BOOL (WINAPI *fn_t)(RECT *, DWORD, BOOL, DWORD, UINT);
    static void *volatile slot;                  /* Windows 10 1607 and later; else the system's DPI */
    fn_t fn = (fn_t)slit__resolve_proc(&slot, L"user32.dll", "AdjustWindowRectExForDpi", 0);
    if (!fn || !fn(r, style, FALSE, 0, (UINT)dpi)) AdjustWindowRectEx(r, style, FALSE, 0);
}
int slit__dpi_of_monitor(HMONITOR mon) {
    typedef HRESULT (WINAPI *fn_t)(HMONITOR, int, UINT *, UINT *);
    static void *volatile slot;
    fn_t fn = (fn_t)slit__resolve_proc(&slot, L"shcore.dll", "GetDpiForMonitor", 1);
    if (fn && mon) {
        UINT dx = 0, dy = 0;
        if (fn(mon, 0, &dx, &dy) == 0 && dy > 0) return (int)dy;
    }
    return 0;
}
static int is_touch(const slit__win *w) {
    if (w->d.flags & SLIT_GUI_TOUCH) return 1;
    if (w->d.flags & SLIT_GUI_COMPACT) return 0;
    return is_interactive_host(w);
}
void slit__make_fonts(slit__win *w) {
    NONCLIENTMETRICSW nm = { .cbSize = sizeof nm };
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof nm, &nm, 0);
    forget_widths(w);
    LOGFONTW lf = nm.lfMessageFont;
    lf.lfHeight = -slit__px(w->d.font_dip, w->dpi); lf.lfWidth = 0;
    HFONT old[SLIT__FONT_COUNT];
    for (int k = 0; k < SLIT__FONT_COUNT; k++) { old[k] = w->font[k]; w->font[k] = NULL; }
    if (w->mdc) SelectObject(w->mdc, GetStockObject(SYSTEM_FONT));
    lf.lfWeight = FW_NORMAL; w->font[SLIT__FONT_NORMAL] = CreateFontIndirectW(&lf);
    lf.lfWeight = FW_BOLD; w->font[SLIT__FONT_BOLD] = CreateFontIndirectW(&lf);
    lf.lfWeight = FW_NORMAL; lf.lfPitchAndFamily = FIXED_PITCH | FF_MODERN;
    static const wchar_t mono[] = L"Consolas";
    for (int k = 0; k < (int)(sizeof mono / sizeof *mono); k++) lf.lfFaceName[k] = mono[k];
    w->font[SLIT__FONT_KEY] = CreateFontIndirectW(&lf);
    if (w->edit) SendMessageW(w->edit, WM_SETFONT, (WPARAM)w->font[SLIT__FONT_NORMAL], TRUE);
    for (int k = 0; k < SLIT__FONT_COUNT; k++) if (old[k]) DeleteObject(old[k]);
    for (int k = 0; k < SLIT__FONT_COUNT; k++) slit__g_measure(w, L"", 0, k, &w->font_h[k]);
    int th = w->font_h[SLIT__FONT_NORMAL];
    int cw = slit__g_measure(w, L"W", 1, SLIT__FONT_NORMAL, 0);
    int ch = slit__g_measure(w, L"\xD55C", 1, SLIT__FONT_NORMAL, 0);
    int c0 = slit__g_measure(w, L"0", 1, SLIT__FONT_NORMAL, 0);
    int cell = cw > ch ? cw : ch;
    if (c0 > cell) cell = c0;
    if (cell <= 0) cell = slit__px(w->d.font_dip, w->dpi);
    slit__panel_metrics(&w->panel, th, cell, w->dpi, is_touch(w));
}
