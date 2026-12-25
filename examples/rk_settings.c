/* rk_settings: RubraKey settings shell with Input, Candidate, Hotkeys (SLIT_GUI_B_CAPTURE),
 * and Appearance tabs plus Revert/Apply/Cancel. "rk_settings.exe auto <log>" runs it as a test. */
#include "drive.h"

static int tab, hangul_layout, cand_dir, cand_count = 9, theme, font_pt = 12;
static bool moachigi, symbol_ext = true, show_gloss = true, show_chip = true, show_code = true;
static wchar_t font_name[64] = L"Malgun Gothic";
static unsigned key_hangul = SLIT_GUI_KEY_CODE(VK_SPACE, SLIT_GUI_MOD_SHIFT);
static unsigned key_hanja  = SLIT_GUI_KEY_CODE(VK_F9, 0);
static unsigned key_code   = SLIT_GUI_KEY_CODE('U', SLIT_GUI_MOD_CTRL | SLIT_GUI_MOD_SHIFT);

static const wchar_t *const layouts[] = { L"두벌식", L"세벌식 390", L"세벌식 최종", L"모아치기" };
static const wchar_t *const themes[] = { L"시스템", L"라이트", L"다크" };

static void set_str(wchar_t *dst, const wchar_t *src) {
    int i = 0; while (src[i]) { dst[i] = src[i]; i++; } dst[i] = 0;
}

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_uia_enable(w);
    slit_gui_tab(w, 1, 1, L"입력", tab == 0);
    slit_gui_tab(w, 2, 1, L"후보창", tab == 1);
    slit_gui_tab(w, 3, 1, L"단축키", tab == 2);
    slit_gui_tab(w, 4, 1, L"외관", tab == 3);
    slit_gui_break(w);

    if (tab == 0) {
        slit_gui_text(w, L"입력기", SLIT_GUI_HEADING); slit_gui_break(w);
        slit_gui_text(w, L"한글 배열", SLIT_GUI_NORMAL);
        slit_gui_choice(w, 10, layouts, 4, hangul_layout); slit_gui_break(w);
        slit_gui_check(w, 11, L"모아치기 허용", moachigi); slit_gui_break(w);
        slit_gui_check(w, 12, L"특수 기호 확장", symbol_ext); slit_gui_break(w);
        slit_gui_text(w, L"글꼴", SLIT_GUI_NORMAL); slit_gui_edit(w, 13, font_name, 64, 0); slit_gui_break(w);
        wchar_t pt[16]; int pn = ex_int(pt, 0, font_pt); pn = ex_cat(pt, pn, L" pt"); pt[pn] = 0;
        slit_gui_text(w, L"크기", SLIT_GUI_NORMAL); slit_gui_slider(w, 14, pt, font_pt, 9, 24, 1, 140); slit_gui_break(w);
    } else if (tab == 1) {
        slit_gui_text(w, L"후보창 및 칩", SLIT_GUI_HEADING); slit_gui_break(w);
        slit_gui_text(w, L"방향", SLIT_GUI_NORMAL);
        slit_gui_radio(w, 20, 2, L"가로", cand_dir == 0);
        slit_gui_radio(w, 21, 2, L"세로", cand_dir == 1); slit_gui_break(w);
        wchar_t ct[16]; int cn = ex_int(ct, 0, cand_count); ct[cn] = 0;
        slit_gui_text(w, L"페이지 수", SLIT_GUI_NORMAL); slit_gui_slider(w, 22, ct, cand_count, 5, 9, 1, 140); slit_gui_break(w);
        slit_gui_check(w, 23, L"한자 뜻음 표시", show_gloss); slit_gui_break(w);
        slit_gui_check(w, 24, L"조합 칩 표시", show_chip); slit_gui_break(w);
        slit_gui_check(w, 25, L"코드 입력기 사용", show_code); slit_gui_break(w);
    } else if (tab == 2) {
        slit_gui_text(w, L"단축키 (키 캡처)", SLIT_GUI_HEADING); slit_gui_break(w);
        slit_gui_text(w, L"한영 전환", SLIT_GUI_NORMAL); slit_gui_capture(w, 30, key_hangul, 0); slit_gui_button(w, 31, L"초기화", 0); slit_gui_break(w);
        slit_gui_text(w, L"한자 변환", SLIT_GUI_NORMAL); slit_gui_capture(w, 32, key_hanja, 0); slit_gui_button(w, 33, L"초기화", 0); slit_gui_break(w);
        slit_gui_text(w, L"코드 입력", SLIT_GUI_NORMAL); slit_gui_capture(w, 34, key_code, 0); slit_gui_button(w, 35, L"초기화", 0); slit_gui_break(w);
        slit_gui_text(w, L"칸을 클릭하거나 Enter를 누른 뒤 원하는 키 조합을 누르세요 (Esc 취소).", SLIT_GUI_MUTED); slit_gui_break(w);
    } else {
        slit_gui_text(w, L"외관", SLIT_GUI_HEADING); slit_gui_break(w);
        slit_gui_text(w, L"테마", SLIT_GUI_NORMAL); slit_gui_choice(w, 40, themes, 3, theme); slit_gui_break(w);
        slit_gui_text(w, L"강조색", SLIT_GUI_NORMAL);
        slit_gui_put(w, &(slit_gui_box){ .text = L"#9B1B30", .len = -1, .style = SLIT_GUI_KEY,
                                         .flags = SLIT_GUI_SWATCH, .swatch = RGB(155, 27, 48) });
        slit_gui_break(w);
        slit_gui_text(w, L"고대비 및 시스템 테마 전환 시 창이 즉시 새 색상을 읽습니다.", SLIT_GUI_MUTED); slit_gui_break(w);
    }

    slit_gui_button(w, 50, L"되돌리기", 0);
    slit_gui_fill(w);
    slit_gui_button(w, 51, L"적용", SLIT_GUI_DEFAULT);
    slit_gui_button(w, 52, L"취소", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    switch (e->id) {
    case 1: case 2: case 3: case 4: tab = e->id - 1; break;
    case 10: hangul_layout = e->value; break;
    case 11: moachigi = e->value; break;
    case 12: symbol_ext = e->value; break;
    case 14: font_pt = e->value; break;
    case 20: cand_dir = 0; break;
    case 21: cand_dir = 1; break;
    case 22: cand_count = e->value; break;
    case 23: show_gloss = e->value; break;
    case 24: show_chip = e->value; break;
    case 25: show_code = e->value; break;
    case 30: key_hangul = (unsigned)e->value; break;
    case 31: key_hangul = SLIT_GUI_KEY_CODE(VK_SPACE, SLIT_GUI_MOD_SHIFT); break;
    case 32: key_hanja = (unsigned)e->value; break;
    case 33: key_hanja = SLIT_GUI_KEY_CODE(VK_F9, 0); break;
    case 34: key_code = (unsigned)e->value; break;
    case 35: key_code = SLIT_GUI_KEY_CODE('U', SLIT_GUI_MOD_CTRL | SLIT_GUI_MOD_SHIFT); break;
    case 40: theme = e->value; slit_gui_set_theme(w, (slit_gui_theme)theme); break;
    case 50:
        hangul_layout = 0; cand_dir = 0; cand_count = 9; theme = 0; font_pt = 12;
        slit_gui_set_theme(w, SLIT_GUI_THEME_SYSTEM);
        moachigi = false; symbol_ext = show_gloss = show_chip = show_code = true;
        set_str(font_name, L"Malgun Gothic");
        key_hangul = SLIT_GUI_KEY_CODE(VK_SPACE, SLIT_GUI_MOD_SHIFT);
        key_hanja  = SLIT_GUI_KEY_CODE(VK_F9, 0);
        key_code   = SLIT_GUI_KEY_CODE('U', SLIT_GUI_MOD_CTRL | SLIT_GUI_MOD_SHIFT);
        break;
    case 51: slit_gui_set_status(w, L"설정을 적용했습니다"); return false;
    case 52: ex_code = 0; slit_gui_close(w); break;
    }
    return true;
}

static void script(void) {
    ex_step(L"Right x2: switch to Hotkeys tab"); ex_taps(VK_RIGHT, 2);
    ex_step(L"Tab x2 to Hangul hotkey capture, Enter, tap F9");
    ex_taps(VK_TAB, 2); ex_tap(VK_RETURN); ex_tap(VK_F9);
    ex_shot(6000);
    ex_step(L"Tab, Space: reset hotkey"); ex_tap(VK_TAB); ex_tap(VK_SPACE);
    ex_step(L"Esc: Cancel button"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"RubraKey 설정", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed, .width_dip = 440, .height_dip = 320 };
    ExitProcess((UINT)ex_run(&d, script));
}
