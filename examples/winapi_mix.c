/* winapi_mix: caller owns WNDCLASSW, HWND, GWLP_USERDATA, WM_TIMER, WM_APP+1, and the message
 * loop; SlitGUI binds via slit_gui_attach, runs inside WndProc via slit_gui_handle_msg, and
 * unbinds via slit_gui_detach. "winapi_mix.exe auto <log>" runs it as a test. */
#include "drive.h"

enum { ID_TIMER = 1, MSG_PING = WM_APP + 1, BTN_PING = 1, CHK_TIMER = 2, BTN_CLOSE = 3 };

typedef struct {
    slit_gui_win *ui;
    bool timer_on;
    int ticks;
    int app_pings;
    int dpi;
} mix_app;

static void describe(slit_gui_win *w, void *u) {
    mix_app *a = u;
    slit_gui_text(w, L"Host WndProc + SlitGUI", SLIT_GUI_HEADING); slit_gui_break(w);

    wchar_t tbuf[48]; int n = ex_cat(tbuf, 0, L"WM_TIMER ticks: ");
    n = ex_int(tbuf, n, a->ticks); tbuf[n] = 0;
    slit_gui_text(w, tbuf, SLIT_GUI_NORMAL);
    slit_gui_fill(w);
    slit_gui_text(w, a->timer_on ? L"RUNNING" : L"PAUSED",
                  a->timer_on ? SLIT_GUI_KEY | SLIT_GUI_BOLD : SLIT_GUI_MUTED);
    slit_gui_break(w);

    wchar_t mbuf[48]; n = ex_cat(mbuf, 0, L"WM_APP+1 count: ");
    n = ex_int(mbuf, n, a->app_pings); mbuf[n] = 0;
    slit_gui_text(w, mbuf, SLIT_GUI_NORMAL);
    slit_gui_fill(w);
    slit_gui_text(w, L"GWLP_USERDATA ok", SLIT_GUI_KEY);
    slit_gui_break(w);

    slit_gui_button(w, BTN_PING, L"Post WM_APP", SLIT_GUI_DEFAULT);
    slit_gui_check(w, CHK_TIMER, L"Live timer", a->timer_on);
    slit_gui_fill(w);
    slit_gui_button(w, BTN_CLOSE, L"Detach && Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    mix_app *a = u;
    ex_event(w, e);
    if (e->id == BTN_PING) {
        PostMessageW(slit_gui_hwnd(w), MSG_PING, 1, 0);
        return false;
    }
    if (e->id == CHK_TIMER) {
        a->timer_on = e->value != 0;
        if (a->timer_on) SetTimer(slit_gui_hwnd(w), ID_TIMER, 200, NULL);
        else KillTimer(slit_gui_hwnd(w), ID_TIMER);
        return true;
    }
    if (e->id == BTN_CLOSE) {
        slit_gui_close(w);
    }
    return false;
}

static LRESULT CALLBACK mix_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    mix_app *a = (mix_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    if (m == WM_TIMER && wp == ID_TIMER && a && a->ui) {
        a->ticks++;
        slit_gui_invalidate(a->ui);
        return 0;
    }
    if (m == MSG_PING && a && a->ui) {
        a->app_pings += (int)wp;
        slit_gui_invalidate(a->ui);
        slit_gui_set_status(a->ui, L"Host WndProc handled WM_APP+1");
        return 0;
    }

    LRESULT res = 0;
    if (a && a->ui && slit_gui_handle_msg(a->ui, h, m, wp, lp, &res)) return res;

    if (m == WM_KEYDOWN && wp == VK_ESCAPE) { PostMessageW(h, WM_CLOSE, 0, 0); return 0; }
    if (m == WM_CLOSE) {
        KillTimer(h, ID_TIMER);
        if (a && a->ui) { slit_gui_detach(a->ui); a->ui = NULL; }
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

static void script(void) {
    ex_step(L"Space: Post WM_APP+1 handled by host WndProc");
    ex_tap(VK_SPACE); ex_pump(300);
    ex_step(L"Tab, Space: pause WM_TIMER");
    ex_tap(VK_TAB); ex_tap(VK_SPACE);
    ex_step(L"Space: resume WM_TIMER and capture");
    ex_tap(VK_SPACE); ex_pump(500);
    ex_shot(6000);
    ex_step(L"Esc: Detach & Close button");
    ex_tap(VK_ESCAPE);
}

void start(void) {
    BOOL (WINAPI *aware)(HANDLE) = (BOOL (WINAPI *)(HANDLE))(void *)GetProcAddress(
        GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
    if (aware) aware((HANDLE)-4);

    const wchar_t *cl = GetCommandLineW();
    int idx = ex_find(cl, L" auto ");
    if (idx >= 0) {
        const wchar_t *p = cl + idx + 6; while (*p == L' ') p++;
        wchar_t path[MAX_PATH]; int n = 0, q = *p == L'"'; if (q) p++;
        while (*p && n < MAX_PATH - 1 && (q ? *p != L'"' : *p != L' ')) path[n++] = *p++;
        path[n] = 0;
        ex_log = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
        if (ex_log == INVALID_HANDLE_VALUE) ex_log = NULL;
    }

    mix_app app = { .timer_on = true };
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc = { .lpfnWndProc = mix_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitMixApp" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    ex_h = CreateWindowExW(0, L"SlitMixApp", L"SlitGUI + WinAPI", style,
                           CW_USEDEFAULT, CW_USEDEFAULT, 360, 200, NULL, NULL, inst, &app);
    if (!ex_h) { ex_say(L"create failed hwnd"); ExitProcess(3); }

    HDC dc = GetDC(ex_h);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(ex_h, dc);
    if (dpi <= 0) dpi = 96;
    RECT r = { 0, 0, (360 * dpi + 48) / 96, (190 * dpi + 48) / 96 };
    AdjustWindowRectEx(&r, style, FALSE, 0);
    SetWindowPos(ex_h, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event, .user = &app,
        .width_dip = 360, .height_dip = 190,
    };
    if (slit_gui_attach(ex_h, &desc, &app.ui) != SLIT_GUI_OK) ExitProcess(3);
    /* Verify GWLP_USERDATA was left untouched by slit_gui_attach */
    if ((mix_app *)GetWindowLongPtrW(ex_h, GWLP_USERDATA) != &app) {
        ex_say(L"ABORT: GWLP_USERDATA clobbered"); ExitProcess(4);
    }

    SetTimer(ex_h, ID_TIMER, 200, NULL);
    ShowWindow(ex_h, SW_SHOW);

    if (ex_log) {
        wchar_t s[40]; int n = ex_cat(s, 0, L"dpi "); n = ex_int(s, n, slit_gui_px(app.ui, 96)); ex_logs(s, n);
        ex_shot(6000);
        script();
    }

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    if (ex_log) {
        wchar_t s[64]; int n = ex_cat(s, 0, L"closed: GDI ");
        n = ex_int(s, n, (int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
        n = ex_cat(s, n, L" USER "); n = ex_int(s, n, (int)GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS));
        ex_logs(s, n); ex_say(L"done"); CloseHandle(ex_log);
    }
    ExitProcess(0);
}
