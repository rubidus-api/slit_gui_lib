/* choosers: the colour and the font chooser (modules color and font). "choosers.exe auto <log>" runs it as
 * a test. */
#include "drive.h"
#include "modal.h"

enum { COLOR = 1, FONT, DARK, CLOSE };
static COLORREF ink = RGB(0x58, 0x45, 0x76);
static wchar_t face[LF_FACESIZE] = L"Segoe UI"; static int points = 12, dark;

static void describe(slit_gui_win *w, void *u) {
    wchar_t s[LF_FACESIZE + 16]; int n = ex_cat(s, 0, face); (void)u;
    n = ex_cat(s, n, L", "); n = ex_int(s, n, points); n = ex_cat(s, n, L" pt"); s[n] = 0;
    slit_gui_put(w, &(slit_gui_box){ .id = COLOR, .text = L"Colour...", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_SWATCH, .swatch = ink });
    slit_gui_break(w);
    slit_gui_button(w, FONT, s, 0); slit_gui_break(w);
    slit_gui_check(w, DARK, L"Dark", dark); slit_gui_break(w);
    slit_gui_fill(w); slit_gui_button(w, CLOSE, L"Close", SLIT_GUI_CANCEL);
}
/* How long the font chooser takes to its first paint, and the longest time it then does not answer: a
 * timer's tick comes after all other messages. Logged, not compared. */
static DWORD t0, last, first, longest;
static void CALLBACK tick(HWND h, UINT m, UINT_PTR id, DWORD now) {
    (void)h; (void)m; (void)id; now = GetTickCount();
    if (!first) first = now - t0 + 1; else if (now - last > longest) longest = now - last;
    last = now;
}
static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    static const wchar_t *const okc[] = { L"&OK", L"Cancel" };
    wchar_t s[80]; int n; (void)u;
    slit_gui_dialog d = { .title = L"SlitGUI choosers", .buttons = okc, .count = 2, .cancel = 1, .theme = dark ? SLIT_GUI_THEME_DARK : SLIT_GUI_THEME_LIGHT };
    switch (e->id) {
    case COLOR: {
        bool yes = slit_gui_ask_color(ex_h, &d, &ink);
        n = ex_cat(s, 0, L"ASK color "); n = ex_int(s, n, yes);
        for (int k = 0; k < 3; k++) { s[n++] = L' '; n = ex_int(s, n, (int)(ink >> (8 * k) & 255)); }
        ex_logs(s, n);
        break;
    }
    case FONT: {
        t0 = GetTickCount(); first = longest = 0;
        UINT_PTR timer = ex_log ? SetTimer(NULL, 0, 10, tick) : 0;
        bool yes = slit_gui_ask_font(ex_h, &d, face, LF_FACESIZE, &points);
        if (timer) {
            KillTimer(NULL, timer);
            n = ex_cat(s, 0, L"time: first page "); n = ex_int(s, n, (int)first); n = ex_cat(s, n, L" ms, longest wait "); n = ex_int(s, n, (int)longest);
            ex_logs(s, n);
        }
        n = ex_cat(s, 0, L"ASK font "); n = ex_int(s, n, yes); s[n++] = L' '; s[n++] = face[0]; s[n++] = L' '; n = ex_int(s, n, points);   /* the first letter: the faces differ between machines */
        ex_logs(s, n);
        break;
    }
    case DARK: dark = e->value; slit_gui_set_theme(w, dark ? SLIT_GUI_THEME_DARK : SLIT_GUI_THEME_LIGHT); break;
    case CLOSE: slit_gui_close(w); DestroyWindow(ex_h); return false;
    }
    return IsWindow(ex_h);
}
static void script(void) {
    ex_step(L"colour: a ready one; Esc keeps the old");
    /* the default button has the focus: Shift+Tab goes to the colour in words, then the sliders */
    open_and((const int[]){ SHOT, VK_ESCAPE, 0 });
    ex_step(L"the first ready colour, then OK by its letter");
    open_and((const int[]){ VK_TAB, VK_TAB, VK_SPACE, ALT | 'O', 0 });
    ex_step(L"red up with its slider, OK");
    open_and((const int[]){ VK_LEFT, SHIFT | VK_TAB, SHIFT | VK_TAB, SHIFT | VK_TAB, VK_END, ALT | 'O', 0 });
    ex_step(L"words that are no colour, then a colour, dark");
    ex_taps(VK_TAB, 2); ex_tap(VK_SPACE); ex_chord(VK_SHIFT, VK_TAB); ex_chord(VK_SHIFT, VK_TAB);
    open_and((const int[]){ SHIFT | VK_TAB, 'Z', VK_RETURN, VK_RETURN, CTRL | 'A', '1', '2', '3', 'A', 'B', 'C', SHOT, VK_RETURN, 0 });
    ex_step(L"font: Esc keeps it"); ex_tap(VK_TAB);
    open_and((const int[]){ VK_HOME, VK_ESCAPE, 0 });
    ex_step(L"to Arial by its letter, larger, OK");
    open_and((const int[]){ SHOT, VK_HOME, 'C', 'A', SHOT, VK_RETURN, 0 });
    ex_step(L"end of the list, then the first with C; Tab leaves the list in one step");
    open_and((const int[]){ VK_END, 'C', VK_TAB, VK_TAB, VK_RIGHT, VK_RIGHT, SHOT, VK_RETURN, 0 });
    ex_step(L"five more: GDI and USER objects do not grow");
    int gdi = (int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS), usr = (int)GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    for (int i = 0; i < 5; i++) open_and((const int[]){ VK_NEXT, VK_ESCAPE, 0 });
    if ((int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) > gdi || (int)GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS) > usr)
        ex_say(L"ABORT: objects grow with each chooser");
    ex_step(L"Esc: Close"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .title = L"SlitGUI choosers", .describe = describe, .on_event = on_event, .on_close = ex_closed,
                        .width_dip = 340, .height_dip = 160 };
    ExitProcess((UINT)ex_run(&d, script));
}
