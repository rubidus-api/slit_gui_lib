/* tabs: multi-page tabbed settings with validation (SLIT_GUI_TAB, SLIT_GUI_ERROR, SLIT_GUI_BOLD,
 * SLIT_GUI_KEY, SLIT_GUI_DISABLED). "tabs.exe auto <log>" runs it as a test. */
#include "drive.h"

static int tab, theme;
static bool autostart = true;
static wchar_t host[64] = L"127.0.0.1", port_s[16] = L"8080";
static const wchar_t *const themes[] = { L"System", L"Light", L"Dark" };

static bool port_valid(void) {
    int v = 0, i = 0;
    if (!port_s[0]) return false;
    while (port_s[i]) {
        if (port_s[i] < L'0' || port_s[i] > L'9') return false;
        v = v * 10 + (port_s[i] - L'0');
        if (v > 65535) return false;
        i++;
    }
    return v >= 1;
}

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_tab(w, 1, 1, L"General", tab == 0);
    slit_gui_tab(w, 2, 1, L"Network", tab == 1);
    slit_gui_tab(w, 3, 1, L"About", tab == 2);
    slit_gui_break(w);

    if (tab == 0) {
        slit_gui_text(w, L"Startup", SLIT_GUI_HEADING); slit_gui_break(w);
        slit_gui_check(w, 10, L"Start automatically", autostart); slit_gui_break(w);
        slit_gui_text(w, L"Theme", SLIT_GUI_NORMAL);
        slit_gui_choice(w, 11, themes, 3, theme); slit_gui_break(w);
        slit_gui_text(w, L"Keys", SLIT_GUI_MUTED);
        slit_gui_text(w, L"Tab", SLIT_GUI_KEY);
        slit_gui_text(w, L"Left/Right", SLIT_GUI_KEY);
        slit_gui_text(w, L"Enter", SLIT_GUI_KEY);
        slit_gui_text(w, L"Esc", SLIT_GUI_KEY);
        slit_gui_break(w);
    } else if (tab == 1) {
        bool ok = port_valid();
        slit_gui_text(w, L"Endpoint", SLIT_GUI_HEADING); slit_gui_break(w);
        slit_gui_text(w, L"Host", SLIT_GUI_NORMAL); slit_gui_edit(w, 20, host, 64, 0); slit_gui_break(w);
        slit_gui_text(w, L"Port", SLIT_GUI_NORMAL); slit_gui_edit(w, 21, port_s, 16, 0); slit_gui_break(w);
        if (!ok) slit_gui_text(w, L"Port must be 1..65535", SLIT_GUI_ERROR | SLIT_GUI_BOLD);
        else slit_gui_text(w, L"Endpoint valid", SLIT_GUI_MUTED);
        slit_gui_break(w);
        slit_gui_button(w, 22, L"Apply", SLIT_GUI_DEFAULT | (ok ? 0u : SLIT_GUI_DISABLED));
        slit_gui_break(w);
    } else {
        slit_gui_text(w, L"SlitGUI", SLIT_GUI_HEADING);
        slit_gui_text(w, L"0.1.0-m1", SLIT_GUI_KEY); slit_gui_break(w);
        slit_gui_text(w, L"Equal-height flowing boxes with tab-stop alignment, no CRT, and four system DLLs.", SLIT_GUI_MUTED);
        slit_gui_break(w);
    }

    slit_gui_fill(w);
    slit_gui_button(w, 30, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    switch (e->id) {
    case 1: case 2: case 3: tab = e->id - 1; break;
    case 10: autostart = e->value; break;
    case 11: theme = e->value; break;
    case 22: slit_gui_set_status(w, L"Network endpoint applied"); return false;
    case 30: ex_code = 0; slit_gui_close(w); break;
    }
    return true;
}

static void script(void) {
    ex_step(L"Right: switch to Network tab"); ex_tap(VK_RIGHT);
    ex_step(L"Tab x3 to Port, Enter, type 99999, Enter: validation error");
    ex_taps(VK_TAB, 3); ex_tap(VK_RETURN); ex_tap(VK_HOME); ex_chord(VK_SHIFT, VK_END);
    ex_tap('9'); ex_tap('9'); ex_tap('9'); ex_tap('9'); ex_tap('9'); ex_tap(VK_RETURN);
    ex_shot(6000);
    ex_step(L"F2 on Port, type 443, Enter: valid again; Tab, Space on Apply");
    ex_tap(VK_F2); ex_tap(VK_HOME); ex_chord(VK_SHIFT, VK_END);
    ex_tap('4'); ex_tap('4'); ex_tap('3'); ex_tap(VK_RETURN);
    ex_tap(VK_TAB); ex_tap(VK_SPACE);
    ex_step(L"Esc: Close button"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI tabs", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed, .width_dip = 380, .height_dip = 260 };
    ExitProcess((UINT)ex_run(&d, script));
}
