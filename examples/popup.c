/* popup: an owned POPUP (candidate-style) and an OVERLAY (click-through chip), shown at an
 * anchor without stealing focus, hidden/closed and destroyed with the owner. "popup.exe auto <log>"
 * runs it as a test. */
#include "drive.h"

static slit_gui_win *pop, *ov, *menu;

static void describe_main(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Owner panel", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_button(w, 1, L"Toggle &popup", 0);
    slit_gui_button(w, 2, L"Toggle &overlay", 0);
    slit_gui_button(w, 3, L"&Menu...", 0);
    slit_gui_break(w);
    slit_gui_text(w, L"Drag popups or click \x00D7 to close; Menu... (FOCUSABLE) takes focus.", SLIT_GUI_MUTED);
}

static void describe_pop(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"1 \x97D3", SLIT_GUI_NORMAL);
    slit_gui_text(w, L"2 \x6F22", SLIT_GUI_NORMAL);
    slit_gui_text(w, L"3 \x5BD2", SLIT_GUI_NORMAL);
    slit_gui_put(w, &(slit_gui_box){ .id = 1, .text = L"\x00D7", .len = 1, .name = L"Close", .behaviour = SLIT_GUI_B_PRESS });
}

static void describe_ov(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"\xD55C", SLIT_GUI_HEADING);
}

static void describe_menu(slit_gui_win *w, void *u) {
    (void)u;
    static const wchar_t *const items[] = { L"&New", L"&Open...", L"&Save", L"&Close menu" };
    for (int i = 0; i < 4; i++) {
        slit_gui_put(w, &(slit_gui_box){
            .id = 10 + i, .text = items[i], .len = -1,
            .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 120
        });
        if (i < 3) slit_gui_break(w);
    }
}

static bool on_menu_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    slit_gui_win *owner = u;
    static const wchar_t *const names[] = { L"Menu: New", L"Menu: Open...", L"Menu: Save", L"Menu: Closed" };
    int k = e->id - 10;
    if (k >= 0 && k < 4) slit_gui_set_status(owner, names[k]);
    slit_gui_hide(w);
    return false;
}

static bool on_pop_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    slit_gui_win *owner = u;
    if (e->id == 1) {
        slit_gui_hide(w);
        slit_gui_set_status(owner, L"Popup closed");
    }
    return false;
}

static RECT anchor_of(slit_gui_win *w, int id) {
    RECT br;
    HWND hw = slit_gui_hwnd(w);
    if (slit_gui_box_rect(w, id, 0, &br)) {
        POINT p1 = { br.left, br.top }, p2 = { br.right, br.bottom + 2 };
        ClientToScreen(hw, &p1);
        ClientToScreen(hw, &p2);
        return (RECT){ p1.x, p1.y, p2.x, p2.y };
    }
    RECT r; GetWindowRect(hw, &r);
    return (RECT){ r.left + 12, r.top + 72, r.left + 160, r.bottom };
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id == 1) {
        if (!pop) {
            slit_gui_win *bad = NULL;
            slit_gui_desc db = { .kind = SLIT_GUI_POPUP, .describe = describe_pop };
            if (slit_gui_create(&db, &bad) != SLIT_GUI_E_ARG) { ex_say(L"ABORT: unowned flag check"); ExitProcess(4); }
            slit_gui_desc dc = { .kind = SLIT_GUI_PANEL, .describe = describe_pop, .flags = SLIT_GUI_COMPACT | SLIT_GUI_TOUCH };
            if (slit_gui_create(&dc, &bad) != SLIT_GUI_E_ARG) { ex_say(L"ABORT: compact+touch flag check"); ExitProcess(4); }
            slit_gui_desc dp = { .kind = SLIT_GUI_POPUP, .owner = slit_gui_hwnd(w), .describe = describe_pop,
                                 .on_event = on_pop_event, .user = w,
                                 .flags = SLIT_GUI_COMPACT | SLIT_GUI_TIGHT };
            if (slit_gui_create(&dp, &pop) != SLIT_GUI_OK) { ex_say(L"ABORT: popup create"); ExitProcess(4); }
        }
        if (slit_gui_visible(pop)) {
            slit_gui_hide(pop);
            if (slit_gui_visible(pop)) { ex_say(L"ABORT: popup still visible"); ExitProcess(4); }
            slit_gui_close(pop);
            pop = NULL;
        } else {
            slit_gui_show_at(pop, anchor_of(w, 1));
            if (!slit_gui_visible(pop)) { ex_say(L"ABORT: popup not visible"); ExitProcess(4); }
            if (GetForegroundWindow() != ex_h) { ex_say(L"ABORT: popup stole focus"); ExitProcess(4); }
        }
    } else if (e->id == 2) {
        if (!ov) {
            slit_gui_desc do_ = { .kind = SLIT_GUI_OVERLAY, .owner = slit_gui_hwnd(w), .describe = describe_ov };
            if (slit_gui_create(&do_, &ov) != SLIT_GUI_OK) { ex_say(L"ABORT: overlay create"); ExitProcess(4); }
        }
        if (slit_gui_visible(ov)) {
            slit_gui_hide(ov);
        } else {
            slit_gui_show_at(ov, anchor_of(w, 2));
            if (!slit_gui_visible(ov)) { ex_say(L"ABORT: overlay not visible"); ExitProcess(4); }
            if (GetForegroundWindow() != ex_h) { ex_say(L"ABORT: overlay stole focus"); ExitProcess(4); }
        }
    } else if (e->id == 3) {
        if (!menu) {
            slit_gui_desc dm = { .kind = SLIT_GUI_POPUP, .owner = slit_gui_hwnd(w), .describe = describe_menu,
                                 .on_event = on_menu_event, .user = w,
                                 .flags = SLIT_GUI_COMPACT | SLIT_GUI_FOCUSABLE };
            if (slit_gui_create(&dm, &menu) != SLIT_GUI_OK) { ex_say(L"ABORT: menu create"); ExitProcess(4); }
        }
        if (slit_gui_visible(menu)) {
            slit_gui_hide(menu);
        } else {
            slit_gui_show_at(menu, anchor_of(w, 3));
        }
    }
    return false;
}

static void script(void) {
    ex_step(L"Space: open popup"); ex_tap(VK_SPACE);
    ex_step(L"Tab, Space: open overlay"); ex_tap(VK_TAB); ex_tap(VK_SPACE);
    ex_shot();
    ex_step(L"Shift+Tab, Space: hide and close popup (overlay stays for owner-close)");
    ex_chord(VK_SHIFT, VK_TAB); ex_tap(VK_SPACE);
    ex_step(L"Esc: close owner panel (overlay dies with owner)"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI popup", .describe = describe_main,
                        .on_event = on_event, .on_close = ex_closed, .width_dip = 420, .height_dip = 170 };
    ExitProcess((UINT)ex_run(&d, script));
}
