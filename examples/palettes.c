/* palettes: the design guide's palettes (slit_gui_palette's, in its order), each light and dark, on one sample of
 * every role: text, muted, heading, states, a check, radio buttons, a range, an edit box and the
 * accent button. "palettes.exe auto <log>" runs it as a test and pauses for a shot of each look. */
#include "drive.h"

static int palette, theme;                               /* theme: 0 light, 1 dark */
static bool check_on = true;
static int pick = 2, level = 60;
static wchar_t name[32] = L"RubraKey";
static const wchar_t *const palettes[] = { L"inanis", L"plain", L"document", L"contrast", L"tile", L"catppuccin", L"gruvbox" };
static const wchar_t *const themes[] = { L"light", L"dark" };

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Palette", SLIT_GUI_NORMAL); slit_gui_choice(w, 1, 0, palettes, 7, palette);
    slit_gui_text(w, L"Theme", SLIT_GUI_NORMAL); slit_gui_choice(w, 2, 0, themes, 2, theme); slit_gui_break(w);
    slit_gui_text(w, L"Roles", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_check(w, 3, L"A check box", check_on);
    slit_gui_radio(w, 4, 1, L"One", pick == 4);
    slit_gui_radio(w, 5, 1, L"Two", pick == 5); slit_gui_break(w);
    wchar_t lt[16]; int ln = ex_int(lt, 0, level); lt[ln++] = L'%'; lt[ln] = 0;
    slit_gui_text(w, L"Level", SLIT_GUI_NORMAL); slit_gui_slider(w, 6, 0, lt, level, 0, 100, 10, 160); slit_gui_break(w);
    slit_gui_text(w, L"Name", SLIT_GUI_NORMAL); slit_gui_edit(w, 7, 0, name, 32, 0); slit_gui_break(w);
    slit_gui_text(w, L"Saved", SLIT_GUI_SUCCESS);
    slit_gui_text(w, L"Check this", SLIT_GUI_WARN);
    slit_gui_text(w, L"Failed", SLIT_GUI_ERROR);
    slit_gui_text(w, L"Ctrl+S", SLIT_GUI_KEY); slit_gui_break(w);
    slit_gui_text(w, L"Muted text explains a little, and wraps when the window is narrow.", SLIT_GUI_MUTED);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 8, L"OK", SLIT_GUI_DEFAULT);
    slit_gui_button(w, 9, L"Cancel", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    switch (e->id) {
    case 1: palette = e->value; slit_gui_set_palette(w, (slit_gui_palette)palette); break;
    case 2: theme = e->value; slit_gui_set_theme(w, theme ? SLIT_GUI_THEME_DARK : SLIT_GUI_THEME_LIGHT); break;
    case 3: check_on = e->value; break;
    case 4: case 5: pick = e->id; break;
    case 6: level = e->value; break;
    case 8: case 9: ex_code = e->id; slit_gui_close(w); break;
    }
    return true;
}

static void script(void) {
    ex_step(L"inanis light"); slit_gui_set_theme(ex_w, SLIT_GUI_THEME_LIGHT); ex_shot();
    ex_step(L"Tab to Theme, Right: inanis dark"); ex_tap(VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Shift+Tab, Right: plain dark"); ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Tab, Right: plain light"); ex_tap(VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Shift+Tab, Right: document light"); ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Tab, Right: document dark"); ex_tap(VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Shift+Tab, Right: contrast dark"); ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Tab, Right: contrast light"); ex_tap(VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Shift+Tab, Right: tile light"); ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Tab, Right: tile dark"); ex_tap(VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Shift+Tab, Right: catppuccin dark"); ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Tab, Right: catppuccin light"); ex_tap(VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Shift+Tab, Right: gruvbox light"); ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"Tab, Right: gruvbox dark"); ex_tap(VK_TAB); ex_tap(VK_RIGHT); ex_shot();
    ex_step(L"to the accent button: its ring"); for (int i = 0; i < 6 ; i++) ex_tap(VK_TAB); ex_shot();
    ex_step(L"Esc: the cancel box"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI palettes", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed, .width_dip = 380, .height_dip = 250 };
    ExitProcess((UINT)ex_run(&d, script));
}
