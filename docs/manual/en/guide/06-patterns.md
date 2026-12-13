# Practical Patterns

Because `describe` rebuilds the description cleanly from current state on each invalidation, common
multi-component interfaces take very little code.

## Live-filtered checklist

Place a `SLIT_GUI_B_EDIT` box alongside `All` / `None` / `Clear` buttons at the top, loop over
visible matches inside `describe`, use `slit_gui_fill` to right-align category tags, and toggle
`SLIT_GUI_DISABLED` dynamically on `Clear` and `Apply` based on `query[0]` and selection count.

![Live-filtered checklist with right-aligned tags and dynamic Apply state](../../../../screenshots/comp-filter.png)

## Multi-column service table

Give each cell in a row the exact same fixed `width` (in DIPs) via `slit_gui_put`. Long text such
as `"Candidate Popup Service"` clips cleanly with `...`, `SLIT_GUI_SWATCH` creates high-contrast
status badges (`RUN`, `IDLE`, `STOP`), and shared `(id, index)` identifiers distinguish per-row
`RANGE` bars and `PRESS` buttons.

![Multi-column service dashboard with fixed widths, swatches, and ranges](../../../../screenshots/comp-table.png)

## Multi-tab settings window

Use `SLIT_GUI_TAB` boxes sharing one `group`, then switch on the active tab inside `describe` to
emit only the current page's controls. A bottom footer row keeps `Revert`, `fill`, `Apply`, and
`Cancel` anchored consistently across tabs.

![Multi-tab IME settings panel with bottom action bar](../../../../screenshots/app-settings.png)

## Menu bar with drop-down popup and file editor

A horizontal row of `PRESS` buttons paired with an owned `SLIT_GUI_POPUP` creates a crisp menu bar
without native menu Chrome. Inside `describe_drop`, `slit_gui_fill` pushes shortcut hints (`Ctrl+O`,
`F5`, `>`) to the right edge of the popup while `check` boxes support toggleable view options.

![Five-item menu bar with an anchored drop-down popup over a document viewer](../../../../screenshots/app-manager.png)

## Sizing the static arena (`max_boxes`, `text_units`)

SlitGUI allocates **zero heap memory** after `slit_gui_create` returns (`SLIT_GUI_OK`). Every box
record and string slice emitted by `describe` is copied into a fixed arena sized when the window is
created:

- `max_boxes`: maximum total puts (`put`, `break`, `fill`) per `describe` pass (`0` defaults to
  `128`). Increase this for long scrolling checklists (for example `256` or `512`).
- `text_units`: total UTF-16 code units across all labels in one pass (`0` defaults to `4096`).

If `describe` overflows either limit, `slit_gui_put` / `slit_gui_break` / `slit_gui_fill` returns
`SLIT_GUI_E_FULL`. Size both fields conservatively for your largest dynamic list.

## Mixing native WinAPI in `WndProc`

Because `slit_gui_attach` leaves `GWLP_USERDATA`, `WM_TIMER`, custom `WM_APP+...` messages,
sibling `WS_CHILD` windows, and host menu commands completely under your control, a single host
`WndProc` can combine standard Win32 timers, tray icons, or background worker notifications with
SlitGUI panels — and unbind explicitly with `slit_gui_detach` before destroying the window.

![Host WndProc mixing WM_TIMER, WM_APP+1, GWLP_USERDATA, and slit_gui_attach](../../../../screenshots/comp-winapi-mix.png)

## Complete service dashboard program (`WndProc` + `wWinMain`)

This self-contained program attaches SlitGUI to a host `HWND`, handles timers (`WM_TIMER`) and
menu/close messages in `wnd_proc`, and builds a multi-column table with a `CHOICE` filter,
fixed-width columns, `SLIT_GUI_SWATCH` pills, per-row `(id, index)` `RANGE` gauges and `PRESS`
buttons, and explicit `max_boxes = 256`:

```c
#include "src/slit_gui.h"

enum { SVC_COUNT = 3, ID_FILTER = 1, ID_LOAD = 100, ID_ACT = 200, ID_CLOSE = 9 };

typedef struct {
    slit_gui_win *ui;
    int filter;
    struct { const wchar_t *name; int running; int load; } rows[SVC_COUNT];
} table_app;

static const wchar_t *const filter_opts[] = { L"All", L"Running", L"Stopped" };

static void describe(slit_gui_win *w, void *u) {
    table_app *a = u;
    slit_gui_text(w, L"Services", SLIT_GUI_HEADING);
    slit_gui_choice(w, ID_FILTER, filter_opts, 3, a->filter);
    slit_gui_break(w);

    slit_gui_put(w, &(slit_gui_box){ .text = L"Service", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 140 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"State", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 56 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"Load", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 150 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"Action", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 64 });
    slit_gui_break(w);

    for (int i = 0; i < SVC_COUNT; i++) {
        if (a->filter == 1 && !a->rows[i].running) continue;
        if (a->filter == 2 && a->rows[i].running) continue;
        COLORREF bg = a->rows[i].running ? RGB(29, 110, 55) : RGB(155, 27, 48);
        slit_gui_put(w, &(slit_gui_box){ .text = a->rows[i].name, .len = -1, .width = 140 });
        slit_gui_put(w, &(slit_gui_box){ .text = a->rows[i].running ? L"RUN" : L"STOP", .len = -1,
                                         .flags = SLIT_GUI_SWATCH, .swatch = bg, .width = 56 });
        slit_gui_put(w, &(slit_gui_box){ .id = ID_LOAD, .index = i, .behaviour = SLIT_GUI_B_RANGE,
                                         .value = a->rows[i].load, .min = 0, .max = 100, .step = 20, .width = 150 });
        slit_gui_put(w, &(slit_gui_box){ .id = ID_ACT, .index = i, .text = a->rows[i].running ? L"Stop" : L"Start",
                                         .len = -1, .behaviour = SLIT_GUI_B_PRESS, .width = 64 });
        slit_gui_break(w);
    }
    slit_gui_fill(w);
    slit_gui_button(w, ID_CLOSE, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    table_app *a = u;
    if (e->id == ID_FILTER) { a->filter = e->value; return true; }
    if (e->id == ID_LOAD && e->index >= 0 && e->index < SVC_COUNT) {
        a->rows[e->index].load = e->value; return true;
    }
    if (e->id == ID_ACT && e->index >= 0 && e->index < SVC_COUNT) {
        a->rows[e->index].running = !a->rows[e->index].running;
        if (!a->rows[e->index].running) a->rows[e->index].load = 0;
        return true;
    }
    if (e->id == ID_CLOSE) slit_gui_close(w);
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    table_app *a = (table_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    LRESULT res = 0;
    if (a && a->ui && slit_gui_handle_msg(a->ui, h, m, wp, lp, &res)) return res;
    if (m == WM_CLOSE) {
        if (a && a->ui) { slit_gui_detach(a->ui); a->ui = NULL; }
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)cmd;
    table_app app = {
        .rows = {
            { L"Input Engine", 1, 60 },
            { L"Candidate Popup Service", 1, 40 },
            { L"UIA Bridge", 0, 0 },
        },
    };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitTableDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 500, 220 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Service Table", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event,
        .user = &app, .flags = SLIT_GUI_UNICODE_GLYPHS | SLIT_GUI_COMPACT, .max_boxes = 256,
    };
    if (slit_gui_attach(hwnd, &desc, &app.ui) != SLIT_GUI_OK) { DestroyWindow(hwnd); return 1; }
    ShowWindow(hwnd, show);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
```
