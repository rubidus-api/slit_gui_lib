# Windows, Child Panes, Popups, and Overlays

In Win32, a top-level framed window, an embedded child control pane, and a floating popup are all
the exact same kernel object: an **`HWND`** differentiated by window styles and focus rules.
SlitGUI organizes all four standard `HWND` roles behind one three-layer design:

- **Layer 0 — Full WinAPI exposure**: create any `HWND` yourself (`WS_OVERLAPPEDWINDOW` or
  `WS_CHILD`) and attach with `slit_gui_attach` + `slit_gui_handle_msg` + `slit_gui_detach`.
- **Layer 1 — Unified factory**: pass a `slit_gui_desc` to `slit_gui_create` to let SlitGUI create
  and manage any of the four window kinds below.
- **Layer 2 — Symmetric syntactic sugar**: use `slit_gui_create_panel` (+ `slit_gui_run`),
  `slit_gui_create_child`, `slit_gui_create_popup`, and `slit_gui_create_overlay` for zero-boilerplate
  creation in most programs.

The four `slit_gui_kind` roles:

- **`SLIT_GUI_PANEL`**: standard top-level window with title bar and close/minimize controls. Shown
  immediately when created; defaults to touch spacing unless `SLIT_GUI_COMPACT` is set, and defaults
  to `edit_lines = 1`.
- **`SLIT_GUI_CHILD`**: embeddable `WS_CHILD | WS_TABSTOP` pane/control inside a parent `HWND`
  (`desc.owner`). Defaults to touch spacing and `edit_lines = 0` (no reserved bottom status bar
  unless requested), responds to `WM_GETDLGCODE`, acquires focus on click, and never destroys
  itself on `Esc`. Positioned by its parent via `MoveWindow` or `SetWindowPos`.
- **`SLIT_GUI_POPUP`**: bordered (`1 px` frame), topmost floating window used for candidate lists,
  code-point inspectors, and pull-down menus. Starts hidden; defaults to compact spacing and
  `edit_lines = 0`. By default it is non-activating (`WS_EX_NOACTIVATE`); add
  `SLIT_GUI_FOCUSABLE` in `desc.flags` to make it activate on `slit_gui_show_at`, accept keyboard
  navigation (`Tab`, arrows, `Alt`, `Enter`), and dismiss back to its owner on `Esc` or focus loss.
- **`SLIT_GUI_OVERLAY`**: borderless, topmost, non-activating, **click-through** window
  (`WS_EX_TRANSPARENT`) used for floating IME composition chips or passive badges. Starts hidden
  and never intercepts pointer input.

![Four Win32 HWND roles unified behind one SlitGUI engine](../../figures/slit-hwnd-roles-en.svg)

![Owner panel with an anchored POPUP and click-through OVERLAY](../../../../screenshots/comp-popup-overlay.png)

## Child panes and mixing with Win32 (`SLIT_GUI_CHILD`)

Instead of forcing an entire application into one layout engine, `SLIT_GUI_CHILD` lets you embed
SlitGUI panes directly inside an ordinary Win32 window alongside custom GDI/Direct2D canvases or
standard Win32 child controls. Calling `slit_gui_create_child(parent_hwnd, ...)` handles the
`WS_CHILD` window creation cleanly; if you ever need to intercept messages on the child `HWND`
itself, replace `slit_gui_create_child` with your own `CreateWindowExW(WS_CHILD...)` + `slit_gui_attach`.

Below is a complete, compilable C23 program hosting a `SLIT_GUI_CHILD` sidebar created with
`slit_gui_create_child` on the left half and a custom Win32 GDI canvas on the right half:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *side;
    int color_idx;
} split_app;

static const COLORREF palette[3] = {
    RGB(44, 110, 178),
    RGB(56, 142, 60),
    RGB(198, 72, 54),
};

static void describe_side(slit_gui_win *w, void *u) {
    split_app *a = u;
    slit_gui_text(w, L"Canvas Colour", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_radio(w, 1, 1, L"Cobalt", a->color_idx == 0); slit_gui_break(w);
    slit_gui_radio(w, 2, 1, L"Forest", a->color_idx == 1); slit_gui_break(w);
    slit_gui_radio(w, 3, 1, L"Terracotta", a->color_idx == 2); slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_text(w, L"Child pane: no bottom EDIT bar by default", SLIT_GUI_MUTED);
}

static bool on_side_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    split_app *a = u;
    if (e->id >= 1 && e->id <= 3) {
        a->color_idx = e->id - 1;
        InvalidateRect(GetParent(slit_gui_hwnd(w)), NULL, FALSE);
        return true;
    }
    return false;
}

static LRESULT CALLBACK host_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    split_app *a = (split_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    if (m == WM_CREATE && a) {
        slit_gui_create_child(h, describe_side, on_side_event, a, &a->side);
        return 0;
    }
    if (m == WM_SIZE && a && a->side) {
        int cw = (int)LOWORD(lp), ch = (int)HIWORD(lp);
        int side_w = cw < 220 ? cw : 220;
        MoveWindow(slit_gui_hwnd(a->side), 0, 0, side_w, ch, TRUE);
        return 0;
    }
    if (m == WM_PAINT && a) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        int side_w = rc.right < 220 ? rc.right : 220;
        RECT right = { side_w, 0, rc.right, rc.bottom };
        HBRUSH br = CreateSolidBrush(palette[a->color_idx]);
        if (br) {
            FillRect(dc, &right, br);
            DeleteObject(br);
        }
        EndPaint(h, &ps);
        return 0;
    }
    if (m == WM_CLOSE) { DestroyWindow(h); return 0; }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)cmd;
    split_app app = { 0 };
    WNDCLASSW wc = {
        .lpfnWndProc = host_proc, .hInstance = inst,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = L"SlitSplitHost",
    };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 520, 260 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SlitGUI Child + Custom GDI", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    return slit_gui_run();
}
```

## Layer 0 child control: custom `WS_CHILD` `WndProc` + native `EDIT` sibling

When even a `SLIT_GUI_CHILD` pane needs its own `WM_TIMER` or custom Win32 messages, create your
own `WS_CHILD` window (`CreateWindowExW`) and bind it with `slit_gui_attach`. The complete program
below hosts a `WS_CHILD` SlitGUI panel with its own timer-driven `child_proc` on the left side and
a standard Win32 multi-line `EDIT` control on the right side:

```c
#include "src/slit_gui.h"

enum { CHILD_TIMER = 1, ID_TOGGLE_TIMER = 1, ID_PUSH_TEXT = 2 };

typedef struct {
    HWND child_hwnd;
    HWND native_edit;
    slit_gui_win *child_ui;
    bool timer_on;
    int ticks;
} child_mix_app;

static void describe_child(slit_gui_win *w, void *u) {
    child_mix_app *a = u;
    wchar_t buf[32];
    int n = 0;
    const wchar_t *pfx = L"Ticks: ";
    while (pfx[n]) { buf[n] = pfx[n]; n++; }
    wchar_t rev[12]; int r = 0, v = a->ticks;
    do { rev[r++] = (wchar_t)(L'0' + (v % 10)); v /= 10; } while (v > 0);
    while (r > 0) buf[n++] = rev[--r];
    buf[n] = 0;

    slit_gui_text(w, L"Layer 0 WS_CHILD", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_text(w, buf, a->timer_on ? (SLIT_GUI_KEY | SLIT_GUI_BOLD) : SLIT_GUI_MUTED);
    slit_gui_break(w);
    slit_gui_check(w, ID_TOGGLE_TIMER, L"Child WM_TIMER active", a->timer_on);
    slit_gui_break(w);
    slit_gui_button(w, ID_PUSH_TEXT, L"Copy to native EDIT", SLIT_GUI_DEFAULT);
}

static bool on_child_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    child_mix_app *a = u;
    if (e->id == ID_TOGGLE_TIMER) {
        a->timer_on = e->value != 0;
        if (a->timer_on) SetTimer(slit_gui_hwnd(w), CHILD_TIMER, 250, NULL);
        else KillTimer(slit_gui_hwnd(w), CHILD_TIMER);
        return true;
    }
    if (e->id == ID_PUSH_TEXT && a->native_edit) {
        SetWindowTextW(a->native_edit,
                       a->timer_on ? L"Updated while child WM_TIMER is running.\r\n"
                                   : L"Updated while child WM_TIMER is paused.\r\n");
    }
    return false;
}

static LRESULT CALLBACK child_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    child_mix_app *a = (child_mix_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    if (m == WM_TIMER && wp == CHILD_TIMER && a && a->child_ui) {
        a->ticks++;
        slit_gui_invalidate(a->child_ui);
        return 0;
    }
    LRESULT res = 0;
    if (a && a->child_ui && slit_gui_handle_msg(a->child_ui, h, m, wp, lp, &res)) return res;
    return DefWindowProcW(h, m, wp, lp);
}

static LRESULT CALLBACK parent_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    child_mix_app *a = (child_mix_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    if (m == WM_CREATE && a) {
        HINSTANCE inst = ((CREATESTRUCTW *)lp)->hInstance;
        a->child_hwnd = CreateWindowExW(
            0, L"SlitLayer0Child", L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_TABSTOP,
            0, 0, 220, 240, h, NULL, inst, a);
        slit_gui_desc cd = {
            .kind = SLIT_GUI_CHILD, .describe = describe_child,
            .on_event = on_child_event, .user = a,
        };
        if (a->child_hwnd && slit_gui_attach(a->child_hwnd, &cd, &a->child_ui) == SLIT_GUI_OK) {
            a->timer_on = true;
            SetTimer(a->child_hwnd, CHILD_TIMER, 250, NULL);
        }
        a->native_edit = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"Native Win32 EDIT control beside SLIT_GUI_CHILD.\r\n",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP,
            220, 0, 300, 240, h, NULL, inst, NULL);
        return 0;
    }
    if (m == WM_SIZE && a) {
        int cw = (int)LOWORD(lp), ch = (int)HIWORD(lp);
        int left_w = cw < 240 ? cw / 2 : 240;
        if (a->child_hwnd) MoveWindow(a->child_hwnd, 0, 0, left_w, ch, TRUE);
        if (a->native_edit) MoveWindow(a->native_edit, left_w, 0, cw - left_w, ch, TRUE);
        return 0;
    }
    if (m == WM_CLOSE) {
        if (a && a->child_hwnd) KillTimer(a->child_hwnd, CHILD_TIMER);
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)cmd;
    child_mix_app app = { 0 };
    WNDCLASSW cwc = {
        .lpfnWndProc = child_proc, .hInstance = inst,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = L"SlitLayer0Child",
    };
    WNDCLASSW pwc = {
        .lpfnWndProc = parent_proc, .hInstance = inst,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = L"SlitLayer0Parent",
    };
    RegisterClassW(&cwc);
    RegisterClassW(&pwc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 560, 260 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, pwc.lpszClassName, L"Layer 0 Child + Native EDIT", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    return slit_gui_run();
}
```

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

SlitGUI places `POPUP` and `OVERLAY` windows cleanly adjacent to screen-coordinate `anchor` and
clamps them inside the nearest monitor work area so menus and candidate lists stay on screen near
screen edges. `slit_gui_show_at` also accepts `SLIT_GUI_CHILD` windows (`SLIT_GUI_HIDDEN`) with a
**parent-client-coordinate** `RECT` (such as `slit_gui_box_rect` output): ideal for drop-down menus
that stay clipped, minimized, and moved strictly inside their owner window and can be dismissed from
the host `WndProc` on outside clicks, `WM_ACTIVATE(WA_INACTIVE)`, `WM_SIZE`, or `Esc`. Neither
non-focusable `POPUP`/`OVERLAY` nor non-focusable `CHILD` steals keyboard focus.

Every SlitGUI panel also supports `Left`/`Right` arrow navigation across `B_PRESS` buttons and
other controls (except value-stepping `RANGE`/`RADIO`/`TAB`/`CHOICE`), and passes `PgUp`/`PgDn`/
`Home`/`End` through to the host `WndProc` whenever the panel has no vertical scroll range so
host windows (such as candidate lists) can handle page keys and `1`–`9` hotkeys directly.

## Show, hide, visibility, and invalidation

Use these lifecycle functions to toggle popups cleanly without tearing them down on every keystroke:

- `slit_gui_show(w)` / `slit_gui_hide(w)`: show at last position or hide without destroying.
- `slit_gui_visible(w)`: inspect current visibility safely (returns `false` for `NULL`).
- `slit_gui_invalidate(w)`: schedule a fresh `describe` call and repaint when external state
  (such as the current candidate page or chip glyph) changed. Call it as often as you like: `describe`
  runs once, just before the next paint, or earlier if a click, a key or `slit_gui_box_rect` needs the
  new boxes. So keep the data it reads alive after the call. A hidden window is described when it is
  shown; a window whose edit box is open is described at once.
- `slit_gui_close(w)`: destroy the window and trigger `on_close`.
- Dragging any non-interactive label or empty margin of a `SLIT_GUI_POPUP` repositions it
  without stealing focus from the owner window.

- `slit_gui_box_rect(w, id, index, &rc)`: query a visible control's client-pixel `RECT` (clipped to the viewport and excluding `SLIT_GUI_B_NONE` with `id == 0`), e.g. to update Win32 `TOOLTIPS_CLASSW` tool rectangles without reimplementing flow math.

![IME candidate POPUP, composition chip OVERLAY, and code-point POPUP](../../../../screenshots/app-ime-popups.png)

## Deferred window reveal (`SLIT_GUI_HIDDEN`) and wait feedback

Create top-level or child surfaces hidden before exposing them to the user so uninitialized frames never flash on screen:

1. **Create hidden → Prepare → First frame → Show**: pass `SLIT_GUI_HIDDEN` in `slit_gui_desc.flags` (or create your own `HWND` without `WS_VISIBLE` and bind with `slit_gui_attach`), restore window placement/state, ensure the first layout/paint frame is populated, and only then call `slit_gui_show(w)` or `ShowWindow`.
2. **Immediate lightweight wait feedback**: before slow startup work or potentially blocking I/O (network paths, archives, font enumeration, directory scans, child processes), show a lightweight, non-activating GDI wait card (`SLIT_GUI_POPUP` / `SLIT_GUI_OVERLAY` with `UpdateWindow`) so the UI never appears frozen, then close or hide it as soon as the main content is ready.
3. **Never synchronously `stat` remote/UNC paths on startup**: when restoring recent folders or session layout at boot, avoid blocking `GetFileAttributes` / `stat` calls on network or UNC targets on the UI thread.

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
non-activating `SLIT_GUI_POPUP` and click-through `SLIT_GUI_OVERLAY` are created with
`slit_gui_create_popup` and `slit_gui_create_overlay` (use `slit_gui_create` directly when you need
extra `slit_gui_desc` flags such as `SLIT_GUI_UNOWNED`):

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

static RECT button_anchor(slit_gui_win *w, int id) {
    RECT br;
    HWND hw = slit_gui_hwnd(w);
    if (slit_gui_box_rect(w, id, 0, &br)) {
        POINT p1 = { br.left, br.top }, p2 = { br.right, br.bottom + 2 };
        ClientToScreen(hw, &p1);
        ClientToScreen(hw, &p2);
        return (RECT){ p1.x, p1.y, p2.x, p2.y };
    }
    RECT r;
    GetWindowRect(hw, &r);
    return (RECT){ r.left + 12, r.top + 72, r.left + 180, r.bottom };
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    popup_app *a = u;
    if (e->id == 1) {
        if (!a->pop) {
            if (slit_gui_create_popup(slit_gui_hwnd(w), describe_pop, NULL, NULL, &a->pop) != SLIT_GUI_OK) return false;
        }
        if (slit_gui_visible(a->pop)) slit_gui_hide(a->pop);
        else slit_gui_show_at(a->pop, button_anchor(w, 1));
    } else if (e->id == 2) {
        if (!a->ov) {
            if (slit_gui_create_overlay(slit_gui_hwnd(w), describe_ov, NULL, &a->ov) != SLIT_GUI_OK) return false;
        }
        if (slit_gui_visible(a->ov)) slit_gui_hide(a->ov);
        else slit_gui_show_at(a->ov, button_anchor(w, 2));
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

## Interactive pull-down menus (`SLIT_GUI_POPUP | SLIT_GUI_FOCUSABLE`)

When a popup needs to act like a pull-down menu or selectable palette — moving keyboard focus into
its items and hiding when an item is chosen, `Esc` is pressed, or the user clicks outside — pass
`SLIT_GUI_FOCUSABLE` in `slit_gui_desc.flags` and `SLIT_GUI_ALIGN_LEFT` on menu items:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *main, *menu;
} menu_app;

static void describe_menu(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_put(w, &(slit_gui_box){ .id = 10, .text = L"&New",  .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 120 });
    slit_gui_break(w);
    slit_gui_put(w, &(slit_gui_box){ .id = 11, .text = L"&Open", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 120 });
    slit_gui_break(w);
    slit_gui_put(w, &(slit_gui_box){ .id = 12, .text = L"&Quit", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 120 });
}

static bool on_menu_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    menu_app *a = u;
    if (e->id == 12) slit_gui_close(a->main);
    else slit_gui_set_status(a->main, e->id == 10 ? L"Selected New" : L"Selected Open");
    slit_gui_hide(w);
    return false;
}

static void describe_main(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_button(w, 1, L"&File menu", 0);
}

static bool on_main_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    menu_app *a = u;
    if (e->id == 1) {
        if (!a->menu) {
            slit_gui_desc md = {
                .kind = SLIT_GUI_POPUP, .owner = slit_gui_hwnd(w),
                .describe = describe_menu, .on_event = on_menu_event, .user = a,
                .flags = SLIT_GUI_COMPACT | SLIT_GUI_FOCUSABLE,
            };
            if (slit_gui_create(&md, &a->menu) != SLIT_GUI_OK) return false;
        }
        RECT br;
        if (slit_gui_box_rect(w, 1, 0, &br)) {
            POINT p1 = { br.left, br.top }, p2 = { br.right, br.bottom + 2 };
            ClientToScreen(slit_gui_hwnd(w), &p1); ClientToScreen(slit_gui_hwnd(w), &p2);
            slit_gui_show_at(a->menu, (RECT){ p1.x, p1.y, p2.x, p2.y });
        } else {
            RECT r; GetWindowRect(slit_gui_hwnd(w), &r);
            slit_gui_show_at(a->menu, (RECT){ r.left + 8, r.top + 72, r.left + 128, r.top + 96 });
        }
    }
    return false;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    menu_app app = { 0 };
    if (slit_gui_create_panel(L"Pull-Down Menu", describe_main, on_main_event, &app, 300, 160, &app.main) != SLIT_GUI_OK)
        return 1;
    return slit_gui_run();
}
```

## Modal questions (`slit_gui_confirm`, `slit_gui_ask`)

The optional `dialogs` module replaces `MessageBoxW` with windows in SlitGUI's look, light or dark,
whose buttons carry your own words:

```c
if (e->id == ID_DELETE &&
    slit_gui_confirm(slit_gui_hwnd(w), L"Files", L"Delete 3 files?\nThis cannot be undone.",
                     L"&Delete", L"&Cancel"))
    delete_files();
```

- The owner is disabled until the call returns, and the call runs its own message loop: timers and
  paints of your other windows go on, so your callbacks can run in the meantime.
- Call it from `on_event` or your own code, never from `describe`.
- Left, Right and Tab move between the buttons; Enter and Space press. A letter marked with `&`
  presses its button, with or without Alt. Ctrl+C copies the text.
- For three or four buttons, another default or a dark dialog, fill a `slit_gui_dialog` and call
  `slit_gui_ask`. For one line of text or a password, call `slit_gui_ask_text`.
- Not covered: icons and help buttons. A screen reader is told the focused button, but not the message text by itself
  yet; use `MessageBoxW` where that matters.

## Choosing a colour or a font (`slit_gui_ask_color`, `slit_gui_ask_font`)

Two more optional modules put a chooser into the same kind of window. They take the title, the button
words, the theme and the palette from a `slit_gui_dialog`:

```c
static const wchar_t *const words[] = { L"&OK", L"Cancel" };
slit_gui_dialog d = { .title = L"Font", .buttons = words, .count = 2, .cancel = 1 };
if (slit_gui_ask_font(slit_gui_hwnd(w), &d, face, LF_FACESIZE, &points)) use_font(face, points);
```

- In the font list the arrows, PgUp, PgDn, Home, End, the wheel and a first letter or digit move; Tab
  leaves it. A face is first drawn in the window's font and changes to its own a moment later, because
  Windows takes 20 to 30 ms to ready each one.
- In the colour chooser, Enter in the `#rrggbb` box accepts the colour and the window. A text that is no
  colour goes back to the last one and the window stays.
- Both leave your variables alone unless the default button was chosen. A window with a single button
  has no way to cancel, so give two.
