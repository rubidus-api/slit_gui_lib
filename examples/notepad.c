/* notepad: line-numbered document viewer with programmatic slit_gui_edit_open and an 8-line
 * multi-line edit area. "notepad.exe auto <log>" runs it as a test. */
#include "drive.h"

static wchar_t doc[1024] = L"font = Malgun Gothic 12\r\ntouch = on\r\nlayout = 2-set";

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_button(w, 1, L"Edit", 0);
    slit_gui_button(w, 2, L"Sample", 0);
    slit_gui_button(w, 3, L"Clear", 0);
    slit_gui_fill(w);

    int lines = 1, chars = 0;
    for (int i = 0; doc[i]; i++) { if (doc[i] == L'\n') lines++; if (doc[i] != L'\r' && doc[i] != L'\n') chars++; }
    if (!doc[0]) lines = 0;
    wchar_t badge[40]; int bn = ex_int(badge, 0, lines); bn = ex_cat(badge, bn, L" lines, ");
    bn = ex_int(badge, bn, chars); bn = ex_cat(badge, bn, L" ch"); badge[bn] = 0;
    slit_gui_text(w, badge, SLIT_GUI_KEY);
    slit_gui_break(w);

    if (!doc[0]) {
        slit_gui_text(w, L"(empty document)", SLIT_GUI_MUTED); slit_gui_break(w);
    } else {
        int ln = 1, i = 0;
        while (doc[i]) {
            int s = i;
            while (doc[i] && doc[i] != L'\n') i++;
            int len = i - s;
            if (len > 0 && doc[s + len - 1] == L'\r') len--;
            wchar_t num[12]; int nn = ex_int(num, 0, ln++); num[nn] = 0;
            slit_gui_put(w, &(slit_gui_box){ .text = num, .len = nn, .style = SLIT_GUI_KEY, .width = 28 });
            slit_gui_put(w, &(slit_gui_box){ .text = doc + s, .len = len, .style = SLIT_GUI_NORMAL });
            slit_gui_break(w);
            if (doc[i] == L'\n') i++;
        }
    }

    slit_gui_text(w, L"Document", SLIT_GUI_MUTED);
    slit_gui_edit(w, 10, doc, 1024, SLIT_GUI_MULTILINE);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id == 1) { slit_gui_edit_open(w, 10, 0); return false; }
    if (e->id == 2) {
        static const wchar_t s[] = L"font = Malgun Gothic 12\r\ntouch = on\r\nlayout = 2-set";
        int k = 0; while (s[k]) { doc[k] = s[k]; k++; } doc[k] = 0;
    } else if (e->id == 3) doc[0] = 0;
    return true;
}

static void script(void) {
    ex_step(L"Space on Edit: open 8-line multiline edit area"); ex_tap(VK_SPACE); ex_pump(400);
    ex_step(L"Ctrl+End, Enter, Ctrl+Tab (a tab character), type ok, Ctrl+Enter to commit");
    ex_chord(VK_CONTROL, VK_END); ex_tap(VK_RETURN); ex_chord(VK_CONTROL, VK_TAB); ex_tap('O'); ex_tap('K');
    ex_chord(VK_CONTROL, VK_RETURN);
    ex_shot(6000);
    ex_step(L"Esc: close"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI notepad", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed, .flags = SLIT_GUI_COMPACT,
                        .width_dip = 380, .height_dip = 340, .edit_lines = 1, .multi_lines = 8 };
    ExitProcess((UINT)ex_run(&d, script));
}
