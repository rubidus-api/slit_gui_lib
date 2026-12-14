/* rk_manager: RubraKey tray/management app shell (5-item menu bar + drop-down POPUP with
 * accelerators/check/submenu cue, .jmt multiline editor, and test EDIT). "rk_manager.exe auto <log>" runs it. */
#include "drive.h"

static slit_gui_win *drop;
static int open_menu;
static bool word_wrap = true;
static wchar_t jmt_doc[1024] = L"# RubraKey layout\r\nname = custom-390\r\nshift_space = hanja";
static wchar_t test_buf[128] = L"여기에 입력을 시험하세요";

static void describe_drop(slit_gui_win *w, void *u) {
    (void)u;
    if (open_menu == 1) {
        slit_gui_text(w, L"열기...", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L"Ctrl+O", SLIT_GUI_KEY); slit_gui_break(w);
        slit_gui_text(w, L"저장", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L"Ctrl+S", SLIT_GUI_KEY); slit_gui_break(w);
        slit_gui_text(w, L"--------", SLIT_GUI_MUTED); slit_gui_break(w);
        slit_gui_text(w, L"끝내기", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L"Alt+F4", SLIT_GUI_KEY);
    } else if (open_menu == 2) {
        slit_gui_text(w, L"실행 취소", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L"Ctrl+Z", SLIT_GUI_KEY); slit_gui_break(w);
        slit_gui_text(w, L"모두 선택", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L"Ctrl+A", SLIT_GUI_KEY);
    } else if (open_menu == 3) {
        slit_gui_check(w, 100, L"자동 줄바꿈", word_wrap); slit_gui_break(w);
        slit_gui_text(w, L"테마", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L">", SLIT_GUI_MUTED); slit_gui_break(w);
        slit_gui_text(w, L"새로고침", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L"F5", SLIT_GUI_KEY);
    } else if (open_menu == 4) {
        slit_gui_text(w, L"배열 편집", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L"F2", SLIT_GUI_KEY); slit_gui_break(w);
        slit_gui_text(w, L"정리 도구", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L">", SLIT_GUI_MUTED);
    } else {
        slit_gui_text(w, L"단축키 안내", SLIT_GUI_NORMAL); slit_gui_fill(w); slit_gui_text(w, L"F1", SLIT_GUI_KEY); slit_gui_break(w);
        slit_gui_text(w, L"RubraKey 정보", SLIT_GUI_MUTED);
    }
}

static void hide_drop(void) {
    if (drop && slit_gui_visible(drop)) slit_gui_hide(drop);
    open_menu = 0;
}

static void on_drop_close(slit_gui_win *w, void *u) {
    (void)u;
    if (drop == w) drop = NULL;
}

static bool on_drop_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    slit_gui_win *owner = u;
    if (e->id == 100) {
        word_wrap = e->value != 0;
        slit_gui_invalidate(owner);
        slit_gui_set_status(owner, word_wrap ? L"자동 줄바꿈: 켜짐" : L"자동 줄바꿈: 꺼짐");
        if (GetFocus() == slit_gui_hwnd(w) && ex_h) SetFocus(ex_h);
        return true;
    }
    return false;
}

static void show_drop(slit_gui_win *w, int menu_id) {
    if (open_menu == menu_id && slit_gui_visible(drop)) {
        hide_drop(); return;
    }
    open_menu = menu_id;
    if (!drop) {
        slit_gui_desc d = { .kind = SLIT_GUI_CHILD, .owner = slit_gui_hwnd(w), .describe = describe_drop,
                            .on_event = on_drop_event, .on_close = on_drop_close, .user = w,
                            .flags = SLIT_GUI_UNICODE_GLYPHS | SLIT_GUI_HIDDEN, .width_dip = 170 };
        if (slit_gui_create(&d, &drop) != SLIT_GUI_OK) { ex_say(L"ABORT: menu child create"); ExitProcess(4); }
    }
    RECT br, a;
    if (slit_gui_box_rect(w, menu_id, 0, &br)) {
        a = (RECT){ br.left, br.top, br.right, br.bottom + 2 };
    } else {
        int dx = 12 + (menu_id - 1) * 48;
        a = (RECT){ dx, 4, dx + 48, 28 };
    }
    slit_gui_show_at(drop, a);
    if (!slit_gui_visible(drop) || GetForegroundWindow() != ex_h) {
        ex_say(L"ABORT: menu child focus/show"); ExitProcess(4);
    }
}

static bool on_msg(HWND h, UINT m, WPARAM wp, LPARAM lp, LRESULT *out) {
    (void)h; (void)out;
    if (m == WM_DESTROY || m == WM_NCDESTROY || !drop || !slit_gui_visible(drop) || !ex_w) return false;
    switch (m) {
    case WM_LBUTTONDOWN: {
        RECT br;
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
        if (open_menu >= 1 && open_menu <= 5 && slit_gui_box_rect(ex_w, open_menu, 0, &br) && PtInRect(&br, pt))
            return false;
        hide_drop();
        return false;
    }
    case WM_RBUTTONDOWN: case WM_NCLBUTTONDOWN: case WM_SIZE:
        hide_drop();
        return false;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) { hide_drop(); return true; }
        break;
    }
    return false;
}

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_button(w, 1, L"파일", 0);
    slit_gui_button(w, 2, L"편집", 0);
    slit_gui_button(w, 3, L"보기", 0);
    slit_gui_button(w, 4, L"도구", 0);
    slit_gui_button(w, 5, L"도움말", 0);
    slit_gui_fill(w);
    slit_gui_text(w, L"v0.76.10", SLIT_GUI_MUTED);
    slit_gui_break(w);

    slit_gui_text(w, L"배열 파일 (.jmt)", SLIT_GUI_HEADING);
    slit_gui_fill(w);
    slit_gui_button(w, 10, L"배열 편집", 0);
    slit_gui_break(w);

    int ln = 1, i = 0;
    while (jmt_doc[i]) {
        int s = i;
        while (jmt_doc[i] && jmt_doc[i] != L'\n') i++;
        int len = i - s;
        if (len > 0 && jmt_doc[s + len - 1] == L'\r') len--;
        wchar_t num[8]; int nn = ex_int(num, 0, ln++); num[nn] = 0;
        slit_gui_put(w, &(slit_gui_box){ .text = num, .len = nn, .style = SLIT_GUI_KEY, .width = 24 });
        slit_gui_put(w, &(slit_gui_box){ .text = jmt_doc + s, .len = len, .style = SLIT_GUI_NORMAL });
        slit_gui_break(w);
        if (jmt_doc[i] == L'\n') i++;
    }

    slit_gui_text(w, L"배열", SLIT_GUI_MUTED);
    slit_gui_edit(w, 20, jmt_doc, 1024,
                  SLIT_GUI_MULTILINE | SLIT_GUI_EDIT_INLINE | (word_wrap ? 0u : SLIT_GUI_EDIT_NOWRAP));
    slit_gui_break(w);
    slit_gui_text(w, L"입력 테스트", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 21, test_buf, 128, SLIT_GUI_EDIT_INLINE);
    slit_gui_break(w);
    slit_gui_check(w, 22, L"자동 줄바꿈", word_wrap);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id >= 1 && e->id <= 5) { show_drop(w, e->id); return false; }
    if (e->id == 10) { slit_gui_edit_open(w, 20, 0); return false; }
    if (e->id == 22) {
        word_wrap = e->value != 0;
        if (drop && slit_gui_visible(drop)) slit_gui_invalidate(drop);
        slit_gui_set_status(w, word_wrap ? L"자동 줄바꿈: 켜짐" : L"자동 줄바꿈: 꺼짐");
        return true;
    }
    return true;
}

static void script(void) {
    ex_step(L"Space: open File drop-down"); ex_tap(VK_SPACE);
    ex_step(L"Tab x2, Space: switch to View drop-down"); ex_taps(VK_TAB, 2); ex_tap(VK_SPACE);
    ex_shot(6000);
    ex_step(L"Space: hide View drop-down"); ex_tap(VK_SPACE);
    ex_step(L"Tab x3, Space: open .jmt multiline editor, append x, Ctrl+Enter");
    ex_taps(VK_TAB, 3); ex_tap(VK_SPACE); ex_pump(400);
    ex_chord(VK_CONTROL, VK_END); ex_tap(VK_RETURN); ex_tap('X'); ex_chord(VK_CONTROL, VK_RETURN);
    ex_step(L"Esc: close"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"RubraKey 관리", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed, .flags = SLIT_GUI_COMPACT,
                        .width_dip = 460, .height_dip = 360, .edit_lines = 1, .multi_lines = 7 };
    ex_on_msg = on_msg;
    ExitProcess((UINT)ex_run(&d, script));
}
