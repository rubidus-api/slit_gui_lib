/* settings: a settings window, as RubraKey's (RFC-0002 section 2). Every core behaviour once:
 * a check, radio buttons, a choice, a range, a one-line and a multi-line edit, OK and Cancel,
 * a long note that wraps, and the scroll bar. "settings.exe auto <log>" runs it as a test. */
#include "drive.h"

static bool mute;
static int hand = 2, layout_, volume = 50;
static wchar_t name[64] = L"RubraKey", notes[512] = L"First line";
static const wchar_t *const layouts[] = { L"2-set", L"3-set", L"390" };

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Input", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_check(w, 1, L"Mute the sound", mute); slit_gui_break(w);
    slit_gui_radio(w, 2, 1, L"Left hand", hand == 2);
    slit_gui_radio(w, 3, 1, L"Right hand", hand == 3); slit_gui_break(w);
    slit_gui_text(w, L"Layout", SLIT_GUI_NORMAL); slit_gui_choice(w, 4, 0, layouts, 3, layout_); slit_gui_break(w);
    wchar_t vt[16]; int vn = ex_int(vt, 0, volume); vt[vn++] = L'%'; vt[vn] = 0;
    slit_gui_text(w, L"Volume", SLIT_GUI_NORMAL); slit_gui_slider(w, 5, 0, vt, volume, 0, 100, 10, 160); slit_gui_break(w);
    slit_gui_text(w, L"Name", SLIT_GUI_NORMAL); slit_gui_edit(w, 6, 0, name, 64, 0); slit_gui_break(w);
    slit_gui_text(w, L"Notes", SLIT_GUI_NORMAL); slit_gui_edit(w, 7, 0, notes, 512, SLIT_GUI_MULTILINE); slit_gui_break(w);
    slit_gui_text(w, L"A long note wraps by itself at spaces, like inline text, and stays one box; "
                     L"the window scrolls by whole lines. R&D keeps its ampersand.", SLIT_GUI_MUTED);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 8, L"OK", SLIT_GUI_DEFAULT);
    slit_gui_button(w, 9, L"Cancel", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    switch (e->id) {
    case 1: mute = e->value; break;
    case 2: case 3: hand = e->id; break;
    case 4: layout_ = e->value; break;
    case 5: volume = e->value; break;
    case 8: case 9: ex_code = e->id; slit_gui_close(w); break;
    }
    return true;
}

static void script(void) {
    ex_step(L"Space on Mute"); ex_tap(VK_SPACE);
    ex_step(L"Tab, Right: Right hand"); ex_tap(VK_TAB); ex_tap(VK_RIGHT);
    ex_step(L"Down, Right: the layout choice"); ex_tap(VK_DOWN); ex_tap(VK_RIGHT);
    ex_step(L"Down, Right: volume"); ex_tap(VK_DOWN); ex_tap(VK_RIGHT);
    ex_step(L"Down: Name opens; End, type X, Enter"); ex_tap(VK_DOWN); ex_tap(VK_END); ex_tap('X'); ex_tap(VK_RETURN);
    ex_step(L"Down: notes open; type A, Enter, B, Ctrl+Enter"); ex_tap(VK_DOWN); ex_pump(400);
    ex_tap(VK_END); ex_tap('A'); ex_tap(VK_RETURN); ex_tap('B'); ex_chord(VK_CONTROL, VK_RETURN);
    ex_step(L"F2 on notes, Z, Esc: cancelled, no event"); ex_tap(VK_F2); ex_tap('Z'); ex_tap(VK_ESCAPE);
    ex_step(L"wheel down"); ex_wheel(-1, 7);
    ex_shot();
    ex_step(L"Esc: the cancel box"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI settings", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed, .width_dip = 360, .height_dip = 280 };
    ExitProcess((UINT)ex_run(&d, script));
}
