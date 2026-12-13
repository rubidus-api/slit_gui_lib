/* candidates: a Hanja candidate list as flowing boxes (RFC-0002 section 2): numbered candidates
 * wrap by width, pages of nine, page arrows as boxes, the Unicode glyph set.
 * "candidates.exe auto <log>" runs it as a test. */
#include "drive.h"

static const wchar_t hanja[] = L"韓漢寒限恨旱汗閑悍翰罕澣瀚邯閒僩嫻嫺爟鷴鼾哻扞捍狠暵癎";
static int page;
enum { PER_PAGE = 9, PREV = 1, NEXT = 2, FIRST = 100 };

static int count(void) { return ex_len(hanja); }
static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"한", SLIT_GUI_HEADING); slit_gui_break(w);
    int n = count(), pages = (n + PER_PAGE - 1) / PER_PAGE;
    for (int k = 0; k < PER_PAGE && page * PER_PAGE + k < n; k++) {
        int i = page * PER_PAGE + k;
        wchar_t t[4] = { (wchar_t)(L'1' + k), L' ', hanja[i], 0 };
        slit_gui_box b = { .id = FIRST + i, .text = t, .len = 3, .behaviour = SLIT_GUI_B_PRESS };
        slit_gui_put(w, &b);
    }
    slit_gui_break(w);
    wchar_t pg[16]; int m = ex_int(pg, 0, page + 1); pg[m++] = L'/'; m = ex_int(pg, m, pages); pg[m] = 0;
    slit_gui_box prev = { .id = PREV, .text = L"\x25C0", .len = 1, .behaviour = SLIT_GUI_B_PRESS, .flags = page ? 0 : SLIT_GUI_DISABLED };
    slit_gui_box next = { .id = NEXT, .text = L"\x25B6", .len = 1, .behaviour = SLIT_GUI_B_PRESS, .flags = page + 1 < pages ? 0 : SLIT_GUI_DISABLED };
    slit_gui_fill(w); slit_gui_put(w, &prev); slit_gui_text(w, pg, SLIT_GUI_MUTED); slit_gui_put(w, &next); slit_gui_fill(w);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id == PREV && page > 0) page--;
    if (e->id == NEXT && (page + 1) * PER_PAGE < count()) page++;
    return true;
}

static void script(void) {
    ex_step(L"Tab twice, Space: the third candidate"); ex_taps(VK_TAB, 2); ex_tap(VK_SPACE);
    ex_step(L"Tab to the next-page arrow (the disabled one is skipped), Space"); ex_taps(VK_TAB, 7); ex_tap(VK_SPACE);
    ex_shot(6000);
    ex_step(L"Shift+Tab twice: the last candidate of page 2, Space"); ex_chord(VK_SHIFT, VK_TAB); ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_SPACE);
    ex_step(L"Tab to the previous-page arrow, Space"); ex_tap(VK_TAB); ex_tap(VK_SPACE);
    ex_step(L"Esc: no cancel box, the window closes"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI candidates", .describe = describe, .on_event = on_event,
                        .on_close = ex_closed, .flags = SLIT_GUI_UNICODE_GLYPHS | SLIT_GUI_COMPACT, .font_dip = 16,
                        .width_dip = 260, .height_dip = 150, .edit_lines = 1 };
    ExitProcess((UINT)ex_run(&d, script));
}
