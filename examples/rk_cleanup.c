/* rk_cleanup: RubraKey cleanup tool shell (item checklist, backup toggle, Refresh/Clean/Close).
 * "rk_cleanup.exe auto <log>" runs it as a test. */
#include "drive.h"

enum { ITEMS = 6, BACKUP = 1, REFRESH = 2, CLEAN = 3, CLOSE = 4, ROW = 100 };
static const struct { const wchar_t *tag, *label; } targets[ITEMS] = {
    { L"[REG]",   L"사용자 레지스트리 프로필" },
    { L"[CACHE]", L"후보창 글꼴 캐시" },
    { L"[TMP]",   L"임시 설치 로그" },
    { L"[CFG]",   L"예전 설정 백업 (.bak)" },
    { L"[LOG]",   L"업데이트 로그 캐시" },
    { L"[DMP]",   L"진단 크래시 덤프" },
};
static bool sel[ITEMS] = { true, true, true, false, false, false };
static bool cleaned[ITEMS];
static bool make_backup = true;

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"RubraKey 정리 도구", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_text(w, L"정리할 항목을 선택하세요.", SLIT_GUI_MUTED); slit_gui_break(w);

    int picked = 0, active = 0;
    for (int i = 0; i < ITEMS; i++) {
        if (!cleaned[i]) active++;
        if (sel[i] && !cleaned[i]) picked++;
        unsigned fl = cleaned[i] ? SLIT_GUI_DISABLED : 0u;
        slit_gui_box b = { .id = ROW, .index = i, .text = targets[i].label, .len = -1,
                           .behaviour = SLIT_GUI_B_TOGGLE, .value = sel[i], .flags = fl };
        slit_gui_put(w, &b);
        slit_gui_fill(w);
        slit_gui_text(w, cleaned[i] ? L"[정리됨]" : targets[i].tag, cleaned[i] ? SLIT_GUI_MUTED : SLIT_GUI_KEY);
        slit_gui_break(w);
    }

    slit_gui_check(w, BACKUP, L"제거 전 백업 폴더 생성", make_backup); slit_gui_break(w);

    wchar_t sum[40]; int n = ex_cat(sum, 0, L"선택: ");
    n = ex_int(sum, n, picked); n = ex_cat(sum, n, L" / "); n = ex_int(sum, n, active); sum[n] = 0;
    slit_gui_text(w, sum, SLIT_GUI_MUTED);
    slit_gui_fill(w);
    slit_gui_button(w, REFRESH, L"새로고침", 0);
    slit_gui_button(w, CLEAN, L"정리 실행", SLIT_GUI_DEFAULT | (picked ? 0u : SLIT_GUI_DISABLED));
    slit_gui_button(w, CLOSE, L"닫기", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id == ROW && e->index >= 0 && e->index < ITEMS) sel[e->index] = e->value;
    else if (e->id == BACKUP) make_backup = e->value;
    else if (e->id == REFRESH) { for (int i = 0; i < ITEMS; i++) cleaned[i] = false; }
    else if (e->id == CLEAN) {
        for (int i = 0; i < ITEMS; i++) if (sel[i]) { cleaned[i] = true; sel[i] = false; }
        slit_gui_set_status(w, L"선택한 항목을 정리했습니다");
    } else if (e->id == CLOSE) { ex_code = 0; slit_gui_close(w); }
    return true;
}

static void script(void) {
    ex_step(L"Down x4 to item 4, Space: select log cache"); ex_taps(VK_DOWN, 4); ex_tap(VK_SPACE);
    ex_shot(6000);
    ex_step(L"Enter: run Clean default button"); ex_tap(VK_RETURN);
    ex_step(L"Esc: Close button"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"RubraKey 정리 도구", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed, .width_dip = 440, .height_dip = 330 };
    ExitProcess((UINT)ex_run(&d, script));
}
