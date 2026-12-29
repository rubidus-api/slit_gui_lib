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
    slit_gui_box prev = { .id = PREV, .name = L"Previous page", .text = L"\x25C0", .len = 1, .behaviour = SLIT_GUI_B_PRESS, .flags = page ? 0 : SLIT_GUI_DISABLED };
    slit_gui_box next = { .id = NEXT, .name = L"Next page", .text = L"\x25B6", .len = 1, .behaviour = SLIT_GUI_B_PRESS, .flags = page + 1 < pages ? 0 : SLIT_GUI_DISABLED };
    slit_gui_fill(w); slit_gui_put(w, &prev); slit_gui_text(w, pg, SLIT_GUI_MUTED); slit_gui_put(w, &next); slit_gui_fill(w);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id == PREV && page > 0) page--;
    if (e->id == NEXT && (page + 1) * PER_PAGE < count()) page++;
    return true;
}

static bool on_msg(HWND h, UINT m, WPARAM wp, LPARAM lp, LRESULT *out) {
    (void)h; (void)lp; (void)out;
    if (m != WM_KEYDOWN || GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) return false;
    slit_gui_event e = { .kind = SLIT_GUI_B_PRESS };
    if (wp == VK_PRIOR && page > 0) e.id = PREV;
    else if (wp == VK_NEXT && (page + 1) * PER_PAGE < count()) e.id = NEXT;
    else {
        int k = (wp >= '1' && wp <= '9') ? (int)(wp - '1')
              : (wp >= VK_NUMPAD1 && wp <= VK_NUMPAD9) ? (int)(wp - VK_NUMPAD1) : -1;
        if (k < 0) return false;
        int idx = page * PER_PAGE + k;
        if (idx >= count()) return false;
        e.id = FIRST + idx;
    }
    if (ex_w && on_event(ex_w, &e, NULL)) slit_gui_invalidate(ex_w);
    return true;
}

static void script(void) {
    ex_step(L"Right twice, Enter: the third candidate"); ex_taps(VK_RIGHT, 2); ex_tap(VK_RETURN);
    ex_step(L"PgDn: page 2"); ex_tap(VK_NEXT);
    ex_shot();
    ex_step(L"Key '2': second candidate on page 2"); ex_tap('2');
    ex_step(L"PgUp, Left, Space: second candidate on page 1"); ex_tap(VK_PRIOR); ex_tap(VK_LEFT); ex_tap(VK_SPACE);
    ex_step(L"Esc: no cancel box, the window closes"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI candidates", .describe = describe, .on_event = on_event,
                        .on_close = ex_closed, .flags = SLIT_GUI_UNICODE_GLYPHS | SLIT_GUI_COMPACT, .font_dip = 16,
                        .width_dip = 260, .height_dip = 150, .edit_lines = 1 };
    ex_on_msg = on_msg;
    ExitProcess((UINT)ex_run(&d, script));
}
