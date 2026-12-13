# Windows, Popups, and Overlays

SlitGUI provides three window kinds from a single registered Win32 window class:

- **`SLIT_GUI_PANEL`**: standard top-level window with title bar and close/minimize controls. Shown
  immediately when `slit_gui_create` returns; defaults to touch spacing unless `SLIT_GUI_COMPACT`
  is set.
- **`SLIT_GUI_POPUP`**: borderless, topmost, non-activating window (`WS_EX_NOACTIVATE`) used for
  candidate lists, drop-down menus, and code-point inspectors. Starts hidden; defaults to compact
  spacing.
- **`SLIT_GUI_OVERLAY`**: borderless, topmost, non-activating, **click-through** window
  (`WS_EX_TRANSPARENT`) used for floating IME composition chips or passive badges. Starts hidden
  and never intercepts pointer input.

![Owner panel with an anchored POPUP and click-through OVERLAY](../../../../screenshots/comp-popup-overlay.png)

## Positioning at an anchor (`slit_gui_show_at`)

Unlike `SLIT_GUI_PANEL` (which can use default dimensions `360 x 240` DIPs when `width_dip` and
`height_dip` are `0`), `SLIT_GUI_POPUP` and `SLIT_GUI_OVERLAY` size tightly to fit their described
boxes whenever `width_dip == 0` or `height_dip == 0`.

Pass a screen-coordinate `RECT` anchor (for instance the caret rectangle in an editor, or a menu
button's bounding box converted with `GetWindowRect`) to `slit_gui_show_at(w, anchor)`:

```c
RECT r;
GetWindowRect(slit_gui_hwnd(owner_win), &r);
RECT anchor = { r.left + 12, r.top + 36, r.left + 120, r.top + 60 };
slit_gui_show_at(popup_win, anchor);
```

SlitGUI places the popup cleanly adjacent to `anchor` and clamps it inside the nearest monitor work
area so menus and candidate lists stay on screen near screen edges. Neither `POPUP` nor `OVERLAY`
steals keyboard focus from the foreground window.

## Show, hide, visibility, and invalidation

Use these lifecycle functions to toggle popups cleanly without tearing them down on every keystroke:

- `slit_gui_show(w)` / `slit_gui_hide(w)`: show at last position or hide without destroying.
- `slit_gui_visible(w)`: inspect current visibility safely (returns `false` for `NULL`).
- `slit_gui_invalidate(w)`: schedule a fresh `describe` call and repaint when external state
  (such as the current candidate page or chip glyph) changed.
- `slit_gui_close(w)`: destroy the window and trigger `on_close`.

![IME candidate POPUP, composition chip OVERLAY, and code-point POPUP](../../../../screenshots/app-ime-popups.png)

## Ownership and `SLIT_GUI_UNOWNED`

By default, `SLIT_GUI_POPUP` and `SLIT_GUI_OVERLAY` require a non-NULL `desc.owner` (`HWND`). An
owned popup automatically hides or closes when its owner closes and avoids appearing as a separate
taskbar button.

For system-wide display helpers — such as an IME candidate popup shown over another application's
focused window inside a text-service host — set **`SLIT_GUI_UNOWNED`** in `desc.flags` with
`owner = NULL`. Trying to create a `POPUP` or `OVERLAY` with `owner == NULL` without
`SLIT_GUI_UNOWNED` fails with `SLIT_GUI_E_ARG`.

## Complete owner + popup + overlay program (`WndProc` + `wWinMain`)

The owner `SLIT_GUI_PANEL` uses `slit_gui_attach` with an explicit `WndProc`, while the borderless
non-activating `SLIT_GUI_POPUP` and click-through `SLIT_GUI_OVERLAY` use `slit_gui_create` as a
convenience wrapper so `WS_EX_NOACTIVATE` / `WS_EX_TRANSPARENT` and auto-sizing are set cleanly:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    slit_gui_win *pop;
    slit_gui_win *ov;
} popup_app;

static void describe_pop(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"1 Candidate A", SLIT_GUI_NORMAL);
    slit_gui_text(w, L"2 Candidate B", SLIT_GUI_NORMAL);
}

static void describe_ov(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"IME ON", SLIT_GUI_HEADING);
}

static void describe_main(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Non-activating windows", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_button(w, 1, L"Toggle Popup", 0);
    slit_gui_button(w, 2, L"Toggle Overlay", 0); slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 3, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    popup_app *a = u;
    RECT r;
    GetWindowRect(slit_gui_hwnd(w), &r);
    if (e->id == 1) {
        if (!a->pop) {
            slit_gui_desc dp = { .kind = SLIT_GUI_POPUP, .owner = slit_gui_hwnd(w),
                                 .describe = describe_pop };
            if (slit_gui_create(&dp, &a->pop) != SLIT_GUI_OK) return false;
        }
        if (slit_gui_visible(a->pop)) slit_gui_hide(a->pop);
        else slit_gui_show_at(a->pop, (RECT){ r.left + 12, r.top + 48, r.left + 180, r.top + 72 });
    } else if (e->id == 2) {
        if (!a->ov) {
            slit_gui_desc dov = { .kind = SLIT_GUI_OVERLAY, .owner = slit_gui_hwnd(w),
                                  .describe = describe_ov };
            if (slit_gui_create(&dov, &a->ov) != SLIT_GUI_OK) return false;
        }
        if (slit_gui_visible(a->ov)) slit_gui_hide(a->ov);
        else slit_gui_show_at(a->ov, (RECT){ r.left + 200, r.top + 48, r.left + 280, r.top + 72 });
    } else if (e->id == 3) {
        slit_gui_close(w);
    }
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    popup_app *a = (popup_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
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
    popup_app app = { 0 };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitPopupDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 340, 170 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Popups and Overlays", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = { .kind = SLIT_GUI_PANEL, .describe = describe_main, .on_event = on_event, .user = &app };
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
