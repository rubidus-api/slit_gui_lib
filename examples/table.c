/* table: fixed-width multi-column service dashboard (ellipsis, SWATCH pills, CHOICE, RANGE,
 * PRESS) using compact density. "table.exe auto <log>" runs it as a test. */
#include "drive.h"

enum { ROWS = 6, FILTER = 1, LOAD = 200, ACT = 300 };
enum { ST_RUN, ST_IDLE, ST_STOP };
static struct { const wchar_t *name; int state, load; } svc[ROWS] = {
    { L"Input Engine",            ST_RUN,  60 },
    { L"Candidate Popup Service", ST_RUN,  40 },
    { L"Font Warmup Cache",       ST_IDLE, 20 },
    { L"UIA Bridge",              ST_STOP,  0 },
    { L"Nav Hook Worker",         ST_RUN,  80 },
    { L"Telemetry Sink",          ST_STOP,  0 },
};
static int filter;
static const wchar_t *const filters[] = { L"All", L"Running", L"Stopped" };

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Services", SLIT_GUI_HEADING);
    slit_gui_choice(w, FILTER, L"Filter", filters, 3, filter);
    slit_gui_break(w);

    slit_gui_put(w, &(slit_gui_box){ .text = L"Service", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 136 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"State",   .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 56 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"Load",    .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 148 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"Action",  .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 64 });
    slit_gui_break(w);

    for (int i = 0; i < ROWS; i++) {
        if (filter == 1 && svc[i].state != ST_RUN) continue;
        if (filter == 2 && svc[i].state != ST_STOP) continue;
        static const wchar_t *const st_txt[] = { L"RUN", L"IDLE", L"STOP" };
        static const COLORREF st_rgb[] = { RGB(29, 110, 55), RGB(150, 83, 15), RGB(155, 27, 48) };
        slit_gui_put(w, &(slit_gui_box){ .text = svc[i].name, .len = -1, .width = 136 });
        slit_gui_put(w, &(slit_gui_box){ .text = st_txt[svc[i].state], .len = -1,
                                         .flags = SLIT_GUI_SWATCH, .swatch = st_rgb[svc[i].state], .width = 56 });
        wchar_t lt[16]; int ln = ex_int(lt, 0, svc[i].load); lt[ln++] = L'%'; lt[ln] = 0;
        slit_gui_put(w, &(slit_gui_box){ .id = LOAD, .index = i, .name = svc[i].name, .text = lt, .len = -1, .behaviour = SLIT_GUI_B_RANGE,
                                         .value = svc[i].load, .min = 0, .max = 100, .step = 20, .width = 148 });
        slit_gui_put(w, &(slit_gui_box){ .id = ACT, .index = i, .text = svc[i].state == ST_RUN ? L"Stop" : L"Start",
                                         .len = -1, .behaviour = SLIT_GUI_B_PRESS, .width = 64 });
        slit_gui_break(w);
    }
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    ex_event(w, e);
    if (e->id == FILTER) filter = e->value;
    else if (e->id == LOAD && e->index >= 0 && e->index < ROWS) svc[e->index].load = e->value;
    else if (e->id == ACT && e->index >= 0 && e->index < ROWS) {
        if (svc[e->index].state == ST_RUN) { svc[e->index].state = ST_STOP; svc[e->index].load = 0; }
        else { svc[e->index].state = ST_RUN; if (!svc[e->index].load) svc[e->index].load = 20; }
    }
    return true;
}

static void script(void) {
    ex_step(L"Tab to row 0 Load, Right: 60 -> 80"); ex_tap(VK_TAB); ex_tap(VK_RIGHT);
    ex_step(L"Tab to row 0 Stop, Space"); ex_tap(VK_TAB); ex_tap(VK_SPACE);
    ex_step(L"Tab x6 to row 3 UIA Bridge Start, Space"); ex_taps(VK_TAB, 6); ex_tap(VK_SPACE);
    ex_shot();
    ex_step(L"Esc: close"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .kind = SLIT_GUI_PANEL, .title = L"SlitGUI table", .describe = describe,
                        .on_event = on_event, .on_close = ex_closed,
                        .flags = SLIT_GUI_UNICODE_GLYPHS | SLIT_GUI_COMPACT,
                        .width_dip = 540, .height_dip = 260 };
    ExitProcess((UINT)ex_run(&d, script));
}
