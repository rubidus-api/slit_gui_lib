/* Shared by the examples: an entry point without a C runtime, and the "auto" mode that makes
 * each example a test. Run "example.exe auto <log>" in an interactive session: the example
 * presses real keys (SendInput) on itself, logs every event, and closes; tests/win/vmrun.sh
 * compares the event lines with examples/expected/<name>.txt.
 * Include once, in the example's one source file. */
#ifndef SLIT_EXAMPLE_DRIVE_H
#define SLIT_EXAMPLE_DRIVE_H
#include "../src/slit_gui.h"
#define EX_ __attribute__((unused)) static

static HANDLE ex_log;
static HWND ex_h;
static slit_gui_win *ex_w;
static int ex_code;
static void (*ex_on_close_cb)(slit_gui_win *w, void *user);
static void *ex_on_close_user;
static bool (*ex_on_msg)(HWND h, UINT m, WPARAM wp, LPARAM lp, LRESULT *out);

EX_ int ex_len(const wchar_t *s) { int n = 0; while (s[n]) n++; return n; }
EX_ int ex_cat(wchar_t *o, int n, const wchar_t *s) { while (*s) o[n++] = *s++; return n; }
EX_ int ex_int(wchar_t *o, int n, int v) {
    wchar_t d[12]; int k = 12; unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;
    do d[--k] = (wchar_t)(L'0' + u % 10); while (u /= 10);
    if (v < 0) o[n++] = L'-';
    while (k < 12) o[n++] = d[k++];
    return n;
}
/* One line of UTF-8 in the log (UTF-16 to UTF-8 by hand: no C runtime). */
EX_ void ex_logs(const wchar_t *s, int n) {
    if (!ex_log) return;
    char u[2048]; int k = 0;
    for (int i = 0; i < n && k < (int)sizeof u - 6; i++) {
        unsigned c = (unsigned short)s[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && (unsigned short)s[i + 1] >= 0xDC00 && (unsigned short)s[i + 1] <= 0xDFFF)
            c = 0x10000 + ((c - 0xD800) << 10) + ((unsigned short)s[++i] - 0xDC00);
        else if (c >= 0xD800 && c <= 0xDFFF) c = 0xFFFD;
        if (c < 0x80) u[k++] = (char)c;
        else if (c < 0x800) { u[k++] = (char)(0xC0 | c >> 6); u[k++] = (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { u[k++] = (char)(0xE0 | c >> 12); u[k++] = (char)(0x80 | (c >> 6 & 63)); u[k++] = (char)(0x80 | (c & 63)); }
        else { u[k++] = (char)(0xF0 | c >> 18); u[k++] = (char)(0x80 | (c >> 12 & 63)); u[k++] = (char)(0x80 | (c >> 6 & 63)); u[k++] = (char)(0x80 | (c & 63)); }
    }
    u[k++] = '\n'; DWORD wr; WriteFile(ex_log, u, (DWORD)k, &wr, NULL);
}
EX_ void ex_say(const wchar_t *s) { ex_logs(s, ex_len(s)); }
/* "EDIT id 6 value 0 text "abc"": the line the expected files hold. Also shown in the edit line. */
EX_ void ex_event(slit_gui_win *w, const slit_gui_event *e) {
    static const wchar_t *const kinds[] = { L"-", L"PRESS", L"TOGGLE", L"PICK", L"RANGE", L"EDIT", L"METER", L"CAPTURE", L"KEYS" };
    wchar_t s[600]; int n = ex_cat(s, 0, kinds[e->kind >= 0 && e->kind <= 8 ? e->kind : 0]);
    n = ex_cat(s, n, L" id "); n = ex_int(s, n, e->id);
    if (e->index) { n = ex_cat(s, n, L" index "); n = ex_int(s, n, e->index); }
    n = ex_cat(s, n, L" value "); n = ex_int(s, n, e->value);
    if (e->text) {
        n = ex_cat(s, n, L" text \"");
        for (int k = 0; e->text[k] && n < 580; k++) s[n++] = e->text[k] == L'\r' ? L'|' : e->text[k] == L'\n' ? L'/' : e->text[k];
        s[n++] = L'"';
    }
    ex_logs(s, n);
    s[n] = 0; slit_gui_set_status(w, s);
}

/* ---- the script's actions ---- */
EX_ void ex_pump(DWORD ms) {
    DWORD end = GetTickCount() + ms; MSG m;
    for (;;) {
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) { PostQuitMessage((int)m.wParam); return; }
            TranslateMessage(&m); DispatchMessageW(&m);
        }
        DWORD now = GetTickCount();
        if ((int)(end - now) <= 0) return;
        MsgWaitForMultipleObjects(0, NULL, FALSE, end - now, QS_ALLINPUT);
    }
}
/* Never send a key elsewhere: if the example is gone or not in front, stop (a stray key once
 * opened another program on the test machine). */
EX_ void ex_guard(void) {
    if (IsWindow(ex_h) && GetForegroundWindow() == ex_h) return;
    ex_say(L"ABORT: the example is not in front");
    if (ex_log) CloseHandle(ex_log);
    ExitProcess(9);
}
EX_ void ex_key(WORD vk, int up) {
    INPUT in = { .type = INPUT_KEYBOARD }; in.ki.wVk = vk; in.ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    in.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0; SendInput(1, &in, sizeof in);
}
EX_ void ex_tap(WORD vk) { ex_guard(); ex_key(vk, 0); ex_pump(30); ex_key(vk, 1); ex_pump(250); }
EX_ void ex_taps(WORD vk, int n) { while (n-- > 0) ex_tap(vk); }
EX_ void ex_chord(WORD mod, WORD vk) { ex_guard(); ex_key(mod, 0); ex_pump(30); ex_tap(vk); ex_key(mod, 1); ex_pump(250); }
EX_ void ex_wheel(int notches) {
    ex_guard();
    INPUT in = { .type = INPUT_MOUSE }; in.mi.dwFlags = MOUSEEVENTF_WHEEL; in.mi.mouseData = (DWORD)(notches * WHEEL_DELTA);
    SendInput(1, &in, sizeof in); ex_pump(300);
}
EX_ void ex_step(const wchar_t *what) { wchar_t s[120]; int n = ex_cat(s, 0, L"step: "); while (*what && n < 118) s[n++] = *what++; ex_logs(s, n); }
/* A pause for the runner's screenshot ("shot" in the log), which may take the foreground for a
 * moment; then take it back. An Alt tap is sent only if needed: on our own window it would open
 * the system menu. */
EX_ void ex_shot(DWORD ms) {
    ex_say(L"shot"); ex_pump(ms);
    if (GetForegroundWindow() != ex_h) {
        keybd_event(VK_MENU, 0, 0, 0); keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0);
        SetForegroundWindow(ex_h);
    }
    ex_pump(500);
}

EX_ int ex_find(const wchar_t *s, const wchar_t *t) {
    for (int i = 0; s[i]; i++) { int k = 0; while (t[k] && s[i + k] == t[k]) k++; if (!t[k]) return i; }
    return -1;
}
static LRESULT CALLBACK ex_wndproc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    LRESULT res = 0;
    if (ex_on_msg && ex_on_msg(h, m, wp, lp, &res)) return res;
    if (ex_w && slit_gui_handle_msg(ex_w, h, m, wp, lp, &res)) return res;
    if (m == WM_KEYDOWN && wp == VK_ESCAPE) { PostMessageW(h, WM_CLOSE, 0, 0); return 0; }
    if (m == WM_CLOSE) { DestroyWindow(h); return 0; }
    if (m == WM_DESTROY) {
        if (ex_on_close_cb) ex_on_close_cb(ex_w, ex_on_close_user);
        else PostQuitMessage(ex_code);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

/* Creates the host HWND, binds SlitGUI via slit_gui_attach, and runs the loop. Returns the exit code. */
EX_ int ex_run(slit_gui_desc *d, void (*script)(void)) {
    BOOL (WINAPI *aware)(HANDLE) = (BOOL (WINAPI *)(HANDLE))(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
    if (aware) aware((HANDLE)-4);                /* the program's choice (per monitor v2), not the library's */
    const wchar_t *cl = GetCommandLineW();
    int a = ex_find(cl, L" auto ");
    if (a >= 0) {
        const wchar_t *p = cl + a + 6; while (*p == L' ') p++;
        wchar_t path[MAX_PATH]; int n = 0, q = *p == L'"'; if (q) p++;
        while (*p && n < MAX_PATH - 1 && (q ? *p != L'"' : *p != L' ')) path[n++] = *p++;
        path[n] = 0;
        ex_log = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
        if (ex_log == INVALID_HANDLE_VALUE) ex_log = NULL;
    }
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc = { .lpfnWndProc = ex_wndproc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitExPanel" };
    RegisterClassW(&wc);
    ex_on_close_cb = d->on_close;
    ex_on_close_user = d->user;
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    ex_h = CreateWindowExW(0, L"SlitExPanel", d->title ? d->title : L"", style,
                           CW_USEDEFAULT, CW_USEDEFAULT, 360, 240, d->owner, NULL, inst, NULL);
    if (!ex_h) { ex_say(L"create failed 5"); return 3; }
    HDC dc = GetDC(ex_h);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(ex_h, dc);
    if (dpi <= 0) dpi = 96;
    int wd = d->width_dip > 0 ? d->width_dip : 360;
    int hd = d->height_dip > 0 ? d->height_dip : 240;
    RECT r = { 0, 0, (wd * dpi + 48) / 96, (hd * dpi + 48) / 96 };
    AdjustWindowRectEx(&r, style, FALSE, 0);
    SetWindowPos(ex_h, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    slit_gui_status st = slit_gui_attach(ex_h, d, &ex_w);
    if (st != SLIT_GUI_OK) {
        DestroyWindow(ex_h); ex_h = NULL;
        wchar_t s[40]; int n = ex_cat(s, 0, L"create failed "); n = ex_int(s, n, st); ex_logs(s, n); return 3;
    }
    ShowWindow(ex_h, SW_SHOW);
    if (ex_log && script) {
        wchar_t s[40]; int n = ex_cat(s, 0, L"dpi "); n = ex_int(s, n, slit_gui_px(ex_w, 96)); ex_logs(s, n);
        ex_shot(6000);                           /* the first screenshot; the window settles */
        script();
    }
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    if (ex_log) {
        wchar_t s[64]; int n = ex_cat(s, 0, L"closed: GDI ");
        n = ex_int(s, n, (int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
        n = ex_cat(s, n, L" USER "); n = ex_int(s, n, (int)GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS));
        ex_logs(s, n); ex_say(L"done"); CloseHandle(ex_log);
    }
    return ex_code;
}
/* An example's on_close: end the program. */
EX_ void ex_closed(slit_gui_win *w, void *u) { (void)w; (void)u; PostQuitMessage(ex_code); }

#endif
