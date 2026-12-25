/* native: a window of ordinary Win32 controls, dark by one call of slit_gui_native_attach.
 * "native.exe auto <log>" runs it as a test: it asks for the control colours as Windows does,
 * switches themes 200 times counting GDI objects, and attaches a title-only window. */
#include "drive.h"

enum { ID_EDIT = 1, ID_CHECK, ID_COMBO, ID_LIST, ID_LOG, ID_OFF, ID_OK, ID_NOTE };
static slit_gui_native_look seen;
static int changes;

static void changed(HWND h, const slit_gui_native_look *look, void *u) { (void)h; seen = *look; ++*(int *)u; }
static slit_gui_native_desc desc = { .theme = SLIT_GUI_THEME_SYSTEM, .changed = changed, .user = &changes };

static HWND put(int id, const wchar_t *cls, const wchar_t *text, DWORD style, DWORD ex, int x, int y, int w, int ht) {
    HWND c = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, ht, ex_h, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), 0);
    return c;
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_COMMAND && LOWORD(wp) == ID_OK && h == ex_h) {
        ex_say(L"PRESS id 7 value 0");
        return 0;
    }
    if (m == WM_CLOSE) { DestroyWindow(h); return 0; }
    if (m == WM_DESTROY && h == ex_h) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

static void must(int ok, const wchar_t *what) {
    if (ok) return;
    wchar_t s[120]; int n = ex_cat(s, 0, L"ABORT: "); n = ex_cat(s, n, what); ex_logs(s, n);
}
/* The background a control of window h is told to use for message m; CLR_INVALID: no brush. */
static COLORREF asked(HWND h, UINT m, int id) {
    HDC dc = GetDC(h);
    SetBkColor(dc, RGB(1, 2, 3));
    LRESULT br = SendMessageW(h, m, (WPARAM)dc, (LPARAM)GetDlgItem(h, id));
    COLORREF c = br ? GetBkColor(dc) : CLR_INVALID;
    ReleaseDC(h, dc);
    return c;
}
static void set_theme(slit_gui_theme t) {
    desc.theme = t;
    must(slit_gui_native_attach(ex_h, &desc) == SLIT_GUI_OK, L"attach");
}

static void script(void) {
    set_theme(SLIT_GUI_THEME_DARK); ex_pump(300);
    must(seen.dark, L"the callback says dark");
    must(asked(ex_h, WM_CTLCOLOREDIT, ID_EDIT) == seen.field, L"an edit gets the field colour");
    must(asked(ex_h, WM_CTLCOLORSTATIC, ID_LOG) == seen.field, L"a read-only edit gets the field colour");
    must(asked(ex_h, WM_CTLCOLORSTATIC, ID_NOTE) == seen.back, L"a label gets the window colour");
    must(slit_gui_native_attach(ex_h, &(slit_gui_native_desc){ .flags = 8 }) == SLIT_GUI_E_ARG, L"an unknown flag is refused");
    ex_shot(4000);
    SendMessageW(GetDlgItem(ex_h, ID_COMBO), CB_SHOWDROPDOWN, TRUE, 0); ex_pump(300);
    ex_shot(4000);
    SendMessageW(GetDlgItem(ex_h, ID_COMBO), CB_SHOWDROPDOWN, FALSE, 0);

    HWND t = CreateWindowExW(0, L"SlitExNative", L"title only", WS_OVERLAPPEDWINDOW, 0, 0, 200, 100, NULL, NULL, GetModuleHandleW(NULL), NULL);
    must(slit_gui_native_attach(t, &(slit_gui_native_desc){ .theme = SLIT_GUI_THEME_DARK, .flags = SLIT_GUI_NATIVE_TITLE }) == SLIT_GUI_OK, L"attach title only");
    must(asked(t, WM_CTLCOLORSTATIC, 0) != seen.back, L"title only leaves control colours alone");
    DestroyWindow(t);
    must(slit_gui_native_attach(t, NULL) == SLIT_GUI_E_ARG, L"a dead window is refused");

    int before = changes, gdi = (int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (int i = 0; i < 200; i++) set_theme(i & 1 ? SLIT_GUI_THEME_DARK : SLIT_GUI_THEME_LIGHT);
    must(changes == before + 200, L"one callback per attach");
    must((int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) <= gdi + 4, L"GDI objects do not grow");

    before = changes;
    SendMessageW(ex_h, WM_SETTINGCHANGE, 0, 0);
    must(changes == before, L"a setting that changes no colour is quiet");
    SendMessageW(ex_h, WM_SYSCOLORCHANGE, 0, 0);
    must(changes == before + 1, L"new system colours always reach the program");

    set_theme(SLIT_GUI_THEME_LIGHT); ex_pump(300);
    must(!seen.dark && asked(ex_h, WM_CTLCOLORSTATIC, ID_NOTE) != seen.back, L"light leaves Windows' colours");
    ex_shot(4000);
    ex_step(L"Space presses the button");
    SetFocus(GetDlgItem(ex_h, ID_OK)); ex_tap(VK_SPACE);
    PostMessageW(ex_h, WM_CLOSE, 0, 0);
}

void start(void) {
    const wchar_t *cl = GetCommandLineW();
    int a = ex_find(cl, L" auto ");
    if (a >= 0) {
        const wchar_t *p = cl + a + 6; while (*p == L' ' || *p == L'"') p++;
        wchar_t path[MAX_PATH]; int n = 0;
        while (*p && *p != L'"' && n < MAX_PATH - 1) path[n++] = *p++;
        path[n] = 0;
        ex_log = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
        if (ex_log == INVALID_HANDLE_VALUE) ex_log = NULL;
    }
    WNDCLASSW wc = { .lpfnWndProc = proc, .hInstance = GetModuleHandleW(NULL), .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
                     .hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1), .lpszClassName = L"SlitExNative" };
    RegisterClassW(&wc);
    ex_h = CreateWindowExW(0, L"SlitExNative", L"Native controls", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 440, 340, NULL, NULL, wc.hInstance, NULL);
    if (!ex_h) ExitProcess(3);
    put(ID_NOTE, L"STATIC", L"A label", 0, 0, 12, 14, 100, 20);
    put(ID_EDIT, L"EDIT", L"one line", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, 120, 10, 290, 24);
    put(ID_CHECK, L"BUTTON", L"A check box", WS_TABSTOP | BS_AUTOCHECKBOX, 0, 12, 44, 120, 22);
    HWND cb = put(ID_COMBO, L"COMBOBOX", L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, 0, 150, 42, 260, 120);
    HWND lb = put(ID_LIST, L"LISTBOX", L"", WS_TABSTOP | WS_VSCROLL | LBS_NOINTEGRALHEIGHT, WS_EX_CLIENTEDGE, 12, 76, 130, 170);
    for (int i = 1; i <= 24; i++) {
        wchar_t s[24]; int n = ex_cat(s, 0, L"Choice "); n = ex_int(s, n, i); s[n] = 0;
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)s); SendMessageW(lb, LB_ADDSTRING, 0, (LPARAM)s);
    }
    SendMessageW(cb, CB_SETCURSEL, 1, 0); SendMessageW(lb, LB_SETCURSEL, 2, 0);
    put(ID_LOG, L"EDIT", L"A read-only text\r\nof several\r\nlines\r\n4\r\n5\r\n6\r\n7\r\n8\r\n9\r\n10\r\n11\r\n12\r\n13\r\n14",
        WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, 150, 76, 260, 170);
    put(ID_OFF, L"BUTTON", L"Disabled", WS_DISABLED, 0, 220, 258, 90, 28);
    put(ID_OK, L"BUTTON", L"OK", WS_TABSTOP | BS_DEFPUSHBUTTON, 0, 320, 258, 90, 28);
    if (slit_gui_native_attach(ex_h, &desc) != SLIT_GUI_OK) ExitProcess(4);
    ShowWindow(ex_h, SW_SHOW);
    if (ex_log) script();
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) if (!IsDialogMessageW(ex_h, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    if (ex_log) { ex_say(L"closed"); ex_say(L"done"); CloseHandle(ex_log); }
    ExitProcess(0);
}
