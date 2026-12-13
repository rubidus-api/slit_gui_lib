/* rk_ime_popups: RubraKey IME non-activating surfaces in one shell (horizontal/vertical
 * candidate POPUP, composition chip OVERLAY, code-point POPUP, and UNOWNED display-helper toggle).
 * "rk_ime_popups.exe auto <log>" runs it as a test. */
#include "drive.h"

enum { CAND_BTN = 1, LAYOUT_CH = 2, PAGE_RG = 3, CHIP_BTN = 4, CHIP_CH = 5, CODE_BTN = 6, CODE_CH = 7, UNOWN_TG = 8 };
static slit_gui_win *cand, *chip, *code_pop;
static int layout_mode, page_no = 1, chip_idx, code_idx;
static bool unowned_mode;

static const wchar_t *const layouts[] = { L"가로", L"세로" };
static const wchar_t *const chips[] = { L"한", L"글", L"키" };
static const wchar_t *const codes[] = { L"U+D55C", L"U+97D3", L"U+2605" };
static const struct { const wchar_t *ch, *gloss; } hanjas[] = {
    { L"韓", L"나라 한" }, { L"漢", L"한수 한" }, { L"寒", L"찰 한" }, { L"限", L"한정 한" }, { L"恨", L"한탄 한" },
};

static void describe_cand(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"한", SLIT_GUI_HEADING);
    slit_gui_text(w, L"한자 후보", SLIT_GUI_MUTED);
    slit_gui_break(w);
    for (int i = 0; i < 5; i++) {
        wchar_t row[8] = { (wchar_t)(L'1' + i), L' ', hanjas[i].ch[0], 0 };
        slit_gui_text(w, row, SLIT_GUI_NORMAL);
        if (layout_mode == 1) {
            slit_gui_fill(w);
            slit_gui_text(w, hanjas[i].gloss, SLIT_GUI_MUTED);
            slit_gui_break(w);
        }
    }
    if (layout_mode == 0) slit_gui_break(w);
    wchar_t pg[16]; int n = ex_int(pg, 0, page_no); n = ex_cat(pg, n, L"/3"); pg[n] = 0;
    slit_gui_fill(w);
    slit_gui_text(w, L"\x25C0", SLIT_GUI_MUTED);
    slit_gui_text(w, pg, SLIT_GUI_MUTED);
    slit_gui_text(w, L"\x25B6", SLIT_GUI_MUTED);
    slit_gui_fill(w);
}

static void describe_chip(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, chips[chip_idx], SLIT_GUI_HEADING);
}

static void describe_code(slit_gui_win *w, void *u) {
    (void)u;
    static const wchar_t *const glyphs[] = { L"한", L"韓", L"★" };
    static const wchar_t *const names[] = { L"HANGUL SYLLABLE HAN", L"CJK UNIFIED IDEOGRAPH-97D3", L"BLACK STAR" };
    slit_gui_text(w, codes[code_idx], SLIT_GUI_KEY | SLIT_GUI_BOLD);
    slit_gui_text(w, glyphs[code_idx], SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_text(w, names[code_idx], SLIT_GUI_MUTED);
}

static void show_win(slit_gui_win *owner_w, slit_gui_win **target, slit_gui_kind kind,
                     void (*desc_fn)(slit_gui_win *, void *), unsigned extra_flags, int dx, int dy) {
    if (!*target) {
        HWND own = (extra_flags & SLIT_GUI_UNOWNED) ? NULL : slit_gui_hwnd(owner_w);
        slit_gui_desc d = { .kind = kind, .describe = desc_fn, .owner = own,
                            .flags = SLIT_GUI_UNICODE_GLYPHS | extra_flags };
        if (slit_gui_create(&d, target) != SLIT_GUI_OK) { ex_say(L"ABORT: popup create"); ExitProcess(4); }
    }
    RECT r; GetWindowRect(slit_gui_hwnd(owner_w), &r);
    RECT a = { r.left + dx, r.top + dy, r.left + dx + 80, r.top + dy + 24 };
    slit_gui_show_at(*target, a);
    if (!slit_gui_visible(*target)) { ex_say(L"ABORT: popup not visible"); ExitProcess(4); }
    if (GetForegroundWindow() != ex_h) { ex_say(L"ABORT: popup stole focus"); ExitProcess(4); }
}

static void describe_main(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"RubraKey IME 껍데기", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_button(w, CAND_BTN, L"후보창", 0);
    slit_gui_choice(w, LAYOUT_CH, layouts, 2, layout_mode);
    slit_gui_range(w, PAGE_RG, page_no, 1, 3, 1);
    slit_gui_break(w);

    slit_gui_button(w, CHIP_BTN, L"조합 칩", 0);
    slit_gui_choice(w, CHIP_CH, chips, 3, chip_idx);
    slit_gui_break(w);

    slit_gui_button(w, CODE_BTN, L"코드 입력", 0);
    slit_gui_choice(w, CODE_CH, codes, 3, code_idx);
    slit_gui_break(w);

    slit_gui_check(w, UNOWN_TG, L"표시 도우미 (UNOWNED)", unowned_mode);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    switch (e->id) {
    case CAND_BTN:
        if (slit_gui_visible(cand)) slit_gui_hide(cand);
        else show_win(w, &cand, SLIT_GUI_POPUP, describe_cand, unowned_mode ? SLIT_GUI_UNOWNED : 0, 12, 200);
        break;
    case LAYOUT_CH:
        layout_mode = e->value;
        if (slit_gui_visible(cand)) show_win(w, &cand, SLIT_GUI_POPUP, describe_cand, unowned_mode ? SLIT_GUI_UNOWNED : 0, 12, 200);
        break;
    case PAGE_RG:
        page_no = e->value;
        if (slit_gui_visible(cand)) slit_gui_invalidate(cand);
        break;
    case CHIP_BTN:
        if (slit_gui_visible(chip)) slit_gui_hide(chip);
        else show_win(w, &chip, SLIT_GUI_OVERLAY, describe_chip, 0, 260, 200);
        break;
    case CHIP_CH:
        chip_idx = e->value;
        if (slit_gui_visible(chip)) slit_gui_invalidate(chip);
        break;
    case CODE_BTN:
        if (slit_gui_visible(code_pop)) slit_gui_hide(code_pop);
        else show_win(w, &code_pop, SLIT_GUI_POPUP, describe_code, 0, 320, 200);
        break;
    case CODE_CH:
        code_idx = e->value;
        if (slit_gui_visible(code_pop)) slit_gui_invalidate(code_pop);
        break;
    case UNOWN_TG:
        unowned_mode = e->value;
        if (cand) { slit_gui_close(cand); cand = NULL; }
        break;
    }
    return true;
}

static void on_close_main(slit_gui_win *w, void *u) {
    if (cand && unowned_mode) { slit_gui_close(cand); cand = NULL; }
    ex_closed(w, u);
}

static void script(void) {
    ex_step(L"Space: show candidate popup"); ex_tap(VK_SPACE);
    ex_step(L"Tab, Right: vertical candidates"); ex_tap(VK_TAB); ex_tap(VK_RIGHT);
    ex_step(L"Tab x2, Space: show composition chip overlay"); ex_taps(VK_TAB, 2); ex_tap(VK_SPACE);
    ex_step(L"Tab x2, Space: show code-point popup"); ex_taps(VK_TAB, 2); ex_tap(VK_SPACE);
    ex_shot(6000);
    ex_step(L"Esc: close"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"RubraKey IME Popups", .describe = describe_main,
                        .on_event = on_event, .on_close = on_close_main, .width_dip = 420, .height_dip = 230 };
    ExitProcess((UINT)ex_run(&d, script));
}
