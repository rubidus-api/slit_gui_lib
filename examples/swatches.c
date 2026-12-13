/* swatches: a colour palette as flowing swatch boxes (RFC-0002 section 2, D18's colour chooser):
 * the text on each swatch turns black or white; a hex value is typed in the edit line.
 * "swatches.exe auto <log>" runs it as a test. */
#include "drive.h"

static const COLORREF colours[] = {
    RGB(0, 0, 0), RGB(64, 64, 64), RGB(128, 128, 128), RGB(255, 255, 255),
    RGB(155, 27, 48), RGB(240, 122, 140), RGB(150, 83, 15), RGB(242, 176, 74),
    RGB(29, 110, 55), RGB(120, 200, 140), RGB(88, 69, 118), RGB(196, 179, 230),
    RGB(0, 90, 160), RGB(110, 180, 240), RGB(250, 240, 200), RGB(20, 30, 60) };
enum { N = 16, FIRST = 100, CLOSE = 9, HEX = 7 };
static COLORREF chosen = RGB(88, 69, 118);
static wchar_t hex[16];

static int hexdigit(wchar_t c) { return c >= L'0' && c <= L'9' ? c - L'0' : c >= L'a' && c <= L'f' ? c - L'a' + 10 : c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1; }
static void to_hex(COLORREF c, wchar_t *o) {
    static const wchar_t d[] = L"0123456789ABCDEF";
    unsigned v[3] = { GetRValue(c), GetGValue(c), GetBValue(c) };
    o[0] = L'#'; for (int k = 0; k < 3; k++) { o[1 + 2 * k] = d[v[k] >> 4]; o[2 + 2 * k] = d[v[k] & 15]; }
    o[7] = 0;
}
static void describe(slit_gui_win *w, void *u) {
    (void)u;
    for (int k = 0; k < N; k++) {
        wchar_t t[8]; to_hex(colours[k], t);
        slit_gui_box b = { .id = FIRST + k, .text = t, .len = 7, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_SWATCH,
                           .swatch = colours[k], .style = SLIT_GUI_KEY };
        slit_gui_put(w, &b);
    }
    slit_gui_break(w);
    wchar_t t[8]; to_hex(chosen, t);
    slit_gui_text(w, L"Chosen", SLIT_GUI_NORMAL);
    slit_gui_box sw = { .text = t, .len = 7, .flags = SLIT_GUI_SWATCH, .swatch = chosen, .style = SLIT_GUI_KEY, .width = 90 };
    slit_gui_put(w, &sw); slit_gui_break(w);
    to_hex(chosen, hex);
    slit_gui_text(w, L"Hex", SLIT_GUI_NORMAL); slit_gui_edit(w, HEX, hex, 16, 0); slit_gui_break(w);
    slit_gui_fill(w); slit_gui_button(w, CLOSE, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id >= FIRST && e->id < FIRST + N) chosen = colours[e->id - FIRST];
    if (e->id == HEX) {                          /* six hex digits, '#' optional; anything else is ignored */
        const wchar_t *s = e->text; unsigned v = 0; int n = 0;
        if (*s == L'#') s++;
        while (n < 6 && hexdigit(s[n]) >= 0) v = v * 16 + (unsigned)hexdigit(s[n++]);
        if (n == 6 && !s[6]) chosen = RGB(v >> 16, v >> 8 & 255, v & 255);
    }
    if (e->id == CLOSE) { ex_code = CLOSE; slit_gui_close(w); }
    return true;
}

static void script(void) {
    ex_step(L"Tab three times, Space: the fourth swatch (white)"); ex_taps(VK_TAB, 3); ex_tap(VK_SPACE);
    ex_step(L"Tab past the other twelve swatches to the hex box, Enter, select all, type FF8800, Enter");
    ex_taps(VK_TAB, 13); ex_tap(VK_RETURN); ex_tap(VK_HOME); ex_chord(VK_SHIFT, VK_END);
    ex_tap('F'); ex_tap('F'); ex_tap('8'); ex_tap('8'); ex_tap('0'); ex_tap('0'); ex_tap(VK_RETURN);
    ex_shot(6000);
    ex_step(L"Esc: the Close box"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI swatches", .describe = describe, .on_event = on_event,
                        .on_close = ex_closed, .width_dip = 300, .height_dip = 200 };
    ExitProcess((UINT)ex_run(&d, script));
}
