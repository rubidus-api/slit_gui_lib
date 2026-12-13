# Layout and Flow

Every window lays out its boxes inside a single rectangular client area using an equal-height flow
model. Understanding four simple primitives — wrapping, `slit_gui_break`, `slit_gui_fill`, and the
tab-stop grid — covers every layout in SlitGUI.

## Equal-height wrapping flow

Boxes are placed left to right on the current line until the next box would exceed the available
content width, at which point it wraps onto the next line. Every line has the same height
(`line_h`), derived from the font metrics plus vertical padding.

- Use `slit_gui_break(w)` to end the current line immediately and move to the start of the next.
- Plain `SLIT_GUI_B_NONE` text wraps automatically at spaces when a single paragraph is wider than
  the window, keeping long explanatory notes readable on narrow panels.

## Alignment with `4U` tab stops

When `box.width` is `0` (the default), a box takes the natural width of its label plus horizontal
padding. To keep columns aligned across rows despite proportional variable-width fonts, SlitGUI
rounds cursor advancement after each auto-sized box up to a multiple of **4U**, where `1U` is the
font's standard grid cell width (`4 * cell`).

In practice, putting a label followed by a control on successive lines automatically aligns the
controls along predictable tab stops without hardcoding pixel widths:

```c
slit_gui_text(w, L"Host", SLIT_GUI_NORMAL); slit_gui_edit(w, 20, host, 64, 0); slit_gui_break(w);
slit_gui_text(w, L"Port", SLIT_GUI_NORMAL); slit_gui_edit(w, 21, port, 16, 0); slit_gui_break(w);
```

Because both `Host` and `Port` advance to the same `4U` stop, the two `EDIT` boxes start at the
exact same horizontal coordinate.

## Fixed columns and right-aligned fills

Two tools cover structured rows and toolbars:

- **Fixed-width boxes (`box.width > 0`)**: specify `width` in DIPs directly in `slit_gui_box` to
  build multi-column tables and aligned line numbers. If the text exceeds `width`, SlitGUI clips it
  with an ellipsis (`...`).
- **Expanding fill (`slit_gui_fill(w)`)**: consumes the remaining horizontal space on the current
  line. Place it between a left-side label and a right-side badge or button, or before `OK` /
  `Cancel` buttons at the bottom of a dialog.

![Fixed-width service table showing ellipsis, swatch pills, and action buttons](../../../../screenshots/comp-table.png)

## Whole-line scrolling and scrollbar

When the described lines exceed the visible viewport height, a vertical scrollbar appears on the
right (`16 DIPs` wide in compact mode, `32 DIPs` in touch mode) with up/down arrow buttons and a
draggable thumb. Scrolling always moves by whole lines so partial rows never clip awkwardly at the
top or bottom edge. Keyboard focus navigation automatically scrolls the newly focused box into view.

![Sixty rows with slit_gui_fill right-aligning switches and whole-line scrolling](../../../../screenshots/comp-scroll.png)

## Density modes: default vs `COMPACT` vs `TOUCH`

SlitGUI selects row spacing and scrollbar hit-target dimensions automatically based on window kind
and flags in `slit_gui_desc`:

| Mode | Row height (`line_h`) | Gap (`gap`) | Scrollbar width | Default for |
|---|---|---|---|---|
| Touch | `max(text_h + 8, 32)` DIPs | 8 DIPs | 32 DIPs | `SLIT_GUI_PANEL` |
| Compact | `text_h + 8` DIPs | 4 DIPs | 16 DIPs | `SLIT_GUI_POPUP`, `SLIT_GUI_OVERLAY` |

Pass `SLIT_GUI_COMPACT` on a `PANEL` when building dense dashboards or candidate lists, or pass
`SLIT_GUI_TOUCH` on a `POPUP` that needs larger finger targets. Passing both flags together is
rejected with `SLIT_GUI_E_ARG`.

## Complete layout program (`WndProc` + `wWinMain`)

This self-contained program binds SlitGUI inside a host `WndProc` and combines `4U` tab-stop
alignment (`Host` / `Port`), fixed-width columns with ellipsis clipping, `slit_gui_fill`,
whole-line scrolling, and `SLIT_GUI_COMPACT`:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    wchar_t host[64];
    wchar_t port[16];
    bool active[12];
} layout_app;

static void describe(slit_gui_win *w, void *u) {
    layout_app *a = u;
    slit_gui_text(w, L"Connection (4U aligned)", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_text(w, L"Host", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 1, a->host, 64, 0);
    slit_gui_break(w);
    slit_gui_text(w, L"Port", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 2, a->port, 16, 0);
    slit_gui_break(w);

    slit_gui_put(w, &(slit_gui_box){ .text = L"Endpoint Name (ellipsis when clipped)", .len = -1,
                                     .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 180 });
    slit_gui_fill(w);
    slit_gui_put(w, &(slit_gui_box){ .text = L"Enabled", .len = -1,
                                     .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 64 });
    slit_gui_break(w);

    for (int i = 0; i < 12; i++) {
        wchar_t label[32] = L"Worker-";
        label[7] = (wchar_t)(L'A' + i);
        slit_gui_put(w, &(slit_gui_box){ .text = label, .len = 8, .width = 180 });
        slit_gui_fill(w);
        slit_gui_put(w, &(slit_gui_box){ .id = 100, .index = i, .behaviour = SLIT_GUI_B_TOGGLE,
                                         .value = a->active[i] });
        slit_gui_break(w);
    }

    slit_gui_fill(w);
    slit_gui_button(w, 3, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    layout_app *a = u;
    if (e->id == 100 && e->index >= 0 && e->index < 12) {
        a->active[e->index] = e->value != 0;
        return true;
    }
    if (e->id == 3) slit_gui_close(w);
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    layout_app *a = (layout_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    LRESULT res = 0;
    if (a && a->ui && slit_gui_handle_msg(a->ui, h, m, wp, lp, &res)) return res;
    if (m == WM_CLOSE) { DestroyWindow(h); return 0; }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)cmd;
    layout_app app = { .host = L"127.0.0.1", .port = L"8080" };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitLayoutDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 360, 260 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SlitGUI Layout", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event,
        .user = &app, .flags = SLIT_GUI_COMPACT, .max_boxes = 128,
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
