/* filter: live-filtered checklist with dynamic enable/disable and summary count.
 * "filter.exe auto <log>" runs it as a test. */
#include "drive.h"

enum { ITEMS = 10, CHECK = 100 };
static const struct { const wchar_t *tag, *name; } items[ITEMS] = {
    { L"[IME]", L"Korean 2-set" },
    { L"[IME]", L"Korean 390" },
    { L"[IME]", L"Hanja dictionary" },
    { L"[UI]",  L"Dark theme" },
    { L"[UI]",  L"High contrast" },
    { L"[UI]",  L"Touch sizes" },
    { L"[UI]",  L"Overlay chip" },
    { L"[SYS]", L"Sound cue" },
    { L"[SYS]", L"Auto check" },
    { L"[SYS]", L"Debug log" },
};
static bool sel[ITEMS];
static wchar_t query[32];

static wchar_t low(wchar_t c) { return (c >= L'A' && c <= L'Z') ? (wchar_t)(c + 32) : c; }
static bool has_sub(const wchar_t *hay, const wchar_t *needle) {
    if (!needle[0]) return true;
    for (int i = 0; hay[i]; i++) {
        int k = 0;
        while (needle[k] && hay[i + k] && low(hay[i + k]) == low(needle[k])) k++;
        if (!needle[k]) return true;
    }
    return false;
}
static bool matches(int i) { return has_sub(items[i].tag, query) || has_sub(items[i].name, query); }

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Filter", SLIT_GUI_NORMAL);
    slit_gui_put(w, &(slit_gui_box){
        .id = 1, .text = L"Type to filter...", .len = -1,
        .behaviour = SLIT_GUI_B_EDIT, .flags = SLIT_GUI_EDIT_LIVE,
        .buf = query, .cap = 32
    });
    slit_gui_button(w, 2, L"Clear", query[0] ? 0u : SLIT_GUI_DISABLED);
    slit_gui_button(w, 3, L"All", 0);
    slit_gui_button(w, 4, L"None", 0);
    slit_gui_break(w);

    int shown = 0, picked = 0;
    for (int i = 0; i < ITEMS; i++) {
        if (sel[i]) picked++;
        if (!matches(i)) continue;
        shown++;
        slit_gui_box b = { .id = CHECK, .index = i, .text = items[i].name, .len = -1,
                           .behaviour = SLIT_GUI_B_TOGGLE, .value = sel[i] };
        slit_gui_put(w, &b);
        slit_gui_fill(w);
        slit_gui_text(w, items[i].tag, SLIT_GUI_KEY);
        slit_gui_break(w);
    }
    if (!shown) { slit_gui_text(w, L"No matching items.", SLIT_GUI_MUTED); slit_gui_break(w); }

    wchar_t sum[40]; int n = ex_cat(sum, 0, L"Selected: ");
    n = ex_int(sum, n, picked); n = ex_cat(sum, n, L" / "); n = ex_int(sum, n, ITEMS); sum[n] = 0;
    slit_gui_put(w, &(slit_gui_box){
        .text = sum, .len = -1, .behaviour = SLIT_GUI_B_METER,
        .style = !shown ? SLIT_GUI_WARN : picked > 0 ? SLIT_GUI_SUCCESS : SLIT_GUI_NORMAL,
        .value = picked, .max = ITEMS, .width = 150
    });
    slit_gui_fill(w);
    slit_gui_button(w, 5, L"Apply", SLIT_GUI_DEFAULT | (picked ? 0u : SLIT_GUI_DISABLED));
    slit_gui_button(w, 6, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id == 2) query[0] = 0;
    else if (e->id == 3) { for (int i = 0; i < ITEMS; i++) if (matches(i)) sel[i] = true; }
    else if (e->id == 4) { for (int i = 0; i < ITEMS; i++) if (matches(i)) sel[i] = false; }
    else if (e->id == CHECK && e->index >= 0 && e->index < ITEMS) sel[e->index] = e->value;
    else if (e->id == 5) { slit_gui_set_status(w, L"Applied selection"); return false; }
    else if (e->id == 6) { ex_code = 0; slit_gui_close(w); }
    return true;
}

static void script(void) {
    ex_step(L"Filter has the first focus and is open: type ui, Enter");
    ex_tap('U'); ex_tap('I'); ex_tap(VK_RETURN);
    ex_step(L"Tab x4 past Clear/All/None to first [UI] item, Space");
    ex_taps(VK_TAB, 4); ex_tap(VK_SPACE);
    ex_step(L"Down to next [UI] item, Space");
    ex_tap(VK_DOWN); ex_tap(VK_SPACE);
    ex_shot(6000);
    ex_step(L"Enter: Apply default button"); ex_tap(VK_RETURN);
    ex_step(L"Esc: Close button"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI filter", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed, .width_dip = 380, .height_dip = 300 };
    ExitProcess((UINT)ex_run(&d, script));
}
