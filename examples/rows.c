/* rows: sixty rows, each a label, a fill and a switch, in a window that shows a few: scrolling
 * by whole lines, the bar with both arrows at the bottom, focus kept in view, and boxes told
 * apart by index (one id, sixty indexes). "rows.exe auto <log>" runs it as a test. */
#include "drive.h"

enum { ROWS = 60, SWITCH = 10 };
static bool on[ROWS];

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    for (int i = 0; i < ROWS; i++) {
        wchar_t t[16]; int n = ex_cat(t, 0, L"Row "); n = ex_int(t, n, i + 1); t[n] = 0;
        slit_gui_text(w, t, SLIT_GUI_NORMAL);
        slit_gui_fill(w);
        slit_gui_box b = { .id = SWITCH, .index = i, .behaviour = SLIT_GUI_B_TOGGLE, .value = on[i] };
        slit_gui_put(w, &b);
        slit_gui_break(w);
    }
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id == SWITCH && e->index >= 0 && e->index < ROWS) on[e->index] = e->value;
    return true;
}

static void script(void) {
    ex_step(L"Space: row 1"); ex_tap(VK_SPACE);
    ex_step(L"Shift+Tab: wraps to row 60, scrolled into view; Space"); ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_SPACE);
    ex_shot();
    ex_step(L"PgUp twice, Ctrl+Home, wheel down 2, Ctrl+End: scrolling, no events");
    ex_taps(VK_PRIOR, 2); ex_chord(VK_CONTROL, VK_HOME); ex_wheel(-2, SWITCH); ex_chord(VK_CONTROL, VK_END);
    ex_step(L"Tab: wraps to row 1; Down three times: row 4; Space"); ex_tap(VK_TAB); ex_taps(VK_DOWN, 3); ex_tap(VK_SPACE);
    ex_step(L"Esc: no cancel box, the window closes"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI rows", .describe = describe, .on_event = on_event,
                        .on_close = ex_closed, .width_dip = 240, .height_dip = 200, .max_boxes = 256 };
    ExitProcess((UINT)ex_run(&d, script));
}
