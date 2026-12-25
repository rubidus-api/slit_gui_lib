/* dialogs: the modal questions of the dialogs module, in place of MessageBoxW (T008).
 * "dialogs.exe auto <log>" runs it as a test: while a dialog is open the script's own thread waits in
 * it, so a second thread presses the keys. */
#include "drive.h"
#include "modal.h"

enum { ERR = 1, DELETE_, SAVE, STUCK, NAME, SECRET, THEME, CLOSE };
static wchar_t name[32] = L"report.txt", secret[32];
static int dark;

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_button(w, ERR, L"Fail...", 0); slit_gui_button(w, DELETE_, L"Delete...", 0); slit_gui_break(w);
    slit_gui_button(w, SAVE, L"Save...", 0); slit_gui_button(w, STUCK, L"Must answer...", 0); slit_gui_break(w);
    slit_gui_button(w, NAME, L"Rename...", 0); slit_gui_button(w, SECRET, L"Password...", 0); slit_gui_break(w);
    slit_gui_check(w, THEME, L"Dark", dark); slit_gui_break(w);
    slit_gui_text(w, name, SLIT_GUI_MUTED); slit_gui_fill(w);
    slit_gui_button(w, CLOSE, L"Close", SLIT_GUI_CANCEL);
}
static void answer(const wchar_t *what, int v, const wchar_t *text) {
    wchar_t s[200]; int n = ex_cat(s, 0, L"ASK "); n = ex_cat(s, n, what); n = ex_cat(s, n, L" "); n = ex_int(s, n, v);
    if (text) { n = ex_cat(s, n, L" \""); n = ex_cat(s, n, text); s[n++] = L'"'; }
    ex_logs(s, n);
    if (ex_log && IsWindow(ex_h) && !IsWindowEnabled(ex_h)) ex_say(L"ABORT: the owner stays disabled");
}
static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    static const wchar_t *const save[] = { L"&Save", L"&Don't save", L"&Cancel" }, *const yesno[] = { L"&Yes", L"&No" },
                         *const okc[] = { L"확인", L"취소" };
    HWND h = slit_gui_hwnd(w); (void)u;
    slit_gui_dialog d = { .title = L"SlitGUI dialogs", .theme = dark ? SLIT_GUI_THEME_DARK : SLIT_GUI_THEME_LIGHT };
    switch (e->id) {
    case ERR:
        answer(L"message", slit_gui_message(h, L"SlitGUI dialogs", L"The file could not be opened.\n\nIt is in use by another program.", SLIT_GUI_ERROR), NULL);
        break;
    case DELETE_:
        answer(L"confirm", slit_gui_confirm(h, L"SlitGUI dialogs", L"Delete 3 files?\nThey do not go to the recycle bin, and this long line shows that the text wraps by itself.", L"&Delete", L"&Cancel"), NULL);
        break;
    case SAVE:
        d.text = L"Save the changes?"; d.style = SLIT_GUI_HEADING; d.buttons = save; d.count = 3; d.cancel = 2;
        answer(L"three", slit_gui_ask(h, &d), NULL);
        break;
    case STUCK:
        d.text = L"Only Yes or No: Esc and the close button do nothing."; d.style = SLIT_GUI_WARN; d.buttons = yesno; d.count = 2; d.cancel = -1;
        answer(L"two", slit_gui_ask(h, &d), NULL);
        break;
    case NAME: {
        d.text = L"새 이름"; d.buttons = okc; d.count = 2; d.cancel = 1;
        bool yes = slit_gui_ask_text(h, &d, name, 32, 0);   /* its own statement: it changes name */
        answer(L"text", yes, name);
        break;
    }
    case SECRET: {
        d.text = L"Password"; d.buttons = okc; d.count = 2; d.cancel = 1;
        bool yes = slit_gui_ask_text(h, &d, secret, 32, SLIT_GUI_EDIT_MASKED);
        answer(L"masked", yes, secret);
        break;
    }
    case THEME: dark = e->value; slit_gui_set_theme(w, dark ? SLIT_GUI_THEME_DARK : SLIT_GUI_THEME_LIGHT); break;
    case CLOSE: ex_code = 0; slit_gui_close(w); DestroyWindow(ex_h); return false;
    }
    return IsWindow(h);
}

static void check_copy(void) {
    static const wchar_t want[] = L"SlitGUI dialogs\r\n\r\nThe file could not be opened.\r\n\r\nIt is in use by another program.\r\n\r\nOK\r\n";
    int same = 0, open = 0;
    for (int i = 0; i < 20 && !(open = OpenClipboard(NULL)); i++) Sleep(50);   /* another program may look at it */
    if (open) {
        HANDLE g = GetClipboardData(CF_UNICODETEXT); const wchar_t *p = g ? GlobalLock(g) : NULL;
        if (p) { int i = 0; while (want[i] && p[i] == want[i]) i++; same = !want[i] && !p[i]; GlobalUnlock(g); }
        EmptyClipboard(); CloseClipboard();
    }
    if (!same) fail(open ? L"ABORT: Ctrl+C copied something else" : L"ABORT: the clipboard stays taken");
}
static void script(void) {
    copied = check_copy;
    ex_step(L"message: Enter held, 1 is no answer, Ctrl+C, Enter");
    open_and((const int[]){ HELD, SHOT, '1', CTRL | 'C', COPIED, VK_RETURN, 0 });
    ex_step(L"confirm: Esc, then Enter"); ex_tap(VK_TAB);
    open_and((const int[]){ SHOT, VK_ESCAPE, 0 }); open_and((const int[]){ VK_RETURN, 0 });
    ex_step(L"three buttons, dark: Alt+D; C; Right twice, Space"); ex_taps(VK_TAB, 5); ex_tap(VK_SPACE);
    for (int i = 0; i < 4; i++) ex_chord(VK_SHIFT, VK_TAB);
    open_and((const int[]){ SHOT, ALT | 'D', 0 }); open_and((const int[]){ 'C', 0 }); open_and((const int[]){ VK_RIGHT, VK_RIGHT, VK_SPACE, 0 });
    ex_step(L"two buttons: Esc and Alt+F4 do nothing, Tab, Enter"); ex_tap(VK_TAB);
    open_and((const int[]){ VK_ESCAPE, ALT | VK_F4, SHOT, VK_TAB, VK_RETURN, 0 });
    ex_step(L"text: type over it, Enter; type, Esc; type, Tab, Enter"); ex_tap(VK_TAB);
    open_and((const int[]){ 'A', 'B', SHOT, VK_RETURN, 0 }); open_and((const int[]){ 'C', VK_ESCAPE, 0 });
    open_and((const int[]){ 'D', VK_TAB, VK_RETURN, 0 });
    ex_step(L"password"); ex_tap(VK_TAB);
    open_and((const int[]){ 'P', 'W', SHOT, VK_RETURN, 0 });
    ex_step(L"five more: GDI and USER objects do not grow");
    int gdi = (int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS), usr = (int)GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    for (int i = 0; i < 5; i++) open_and((const int[]){ VK_ESCAPE, 0 });
    if ((int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) > gdi || (int)GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS) > usr)
        fail(L"ABORT: objects grow with each dialog");
    ex_step(L"the owner goes while a dialog is open");
    open_and((const int[]){ KILL, 0 });
}
static void on_close(slit_gui_win *w, void *u) { (void)w; (void)u; PostQuitMessage(ex_code); }

void start(void) {
    slit_gui_desc d = { .title = L"SlitGUI dialogs", .describe = describe, .on_event = on_event, .on_close = on_close,
                        .flags = SLIT_GUI_INLINE_EDIT, .width_dip = 360, .height_dip = 220 };
    ExitProcess((UINT)ex_run(&d, script));
}
