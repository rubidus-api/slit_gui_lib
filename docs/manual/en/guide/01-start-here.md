# Start Here

SlitGUI is a minimal, very simple GUI library for Windows written in C23 and backed by pure Win32
GDI. It is designed for programs that live close to the system — input methods (IMEs), the
user-mode side of drivers, WinPE utilities, and compact configuration tools.

Instead of hiding the Win32 message loop behind an opaque black box, SlitGUI follows an explicit
composition model: **you create and own the `HWND`, `WndProc`, and `GetMessageW` loop**, bind
SlitGUI to that window with `slit_gui_attach`, and route Windows messages explicitly via
`slit_gui_handle_msg`. Every paint, input, and DPI message flows cleanly in plain sight so you can
mix native `WM_TIMER`, `WM_APP`, custom menus, child controls, and custom GDI drawing without
fighting the library.

![Core controls rendered in a standard SlitGUI panel](../../../../screenshots/comp-controls.png)

## How a window works: two layers of control

SlitGUI separates **Win32 message ownership** from **UI description** (`slit_gui_desc`), and offers
two ways to open a window depending on how much Win32 control you need:

1. **Quick path (`slit_gui_create_panel` / `slit_gui_create` + `slit_gui_run`)** — syntactic sugar
   for most small utilities. One call registers the internal `"SlitGUI"` window class, creates and
   sizes the DPI-aware `HWND`, sets `SLIT_GUI_QUIT_ON_CLOSE` so closing exits the loop, and shows
   the window; `slit_gui_run()` runs the standard `GetMessageW` loop. If you want extra
   `slit_gui_desc` options (`font_dip`, `SLIT_GUI_COMPACT`, `edit_lines`, `on_close`), pass a
   filled `slit_gui_desc` with `SLIT_GUI_QUIT_ON_CLOSE` directly to `slit_gui_create`.
2. **Explicit Win32 control (`slit_gui_attach` + `slit_gui_handle_msg`)** — for fine-grained tuning.
   Register your own `WNDCLASSW`, store your state in `GWLP_USERDATA` (SlitGUI never touches
   `GWLP_USERDATA` in attached mode), create the `HWND`, bind with `slit_gui_attach(hwnd, &desc,
   &win)`, and forward messages in your `WndProc` via `slit_gui_handle_msg(win, h, m, wp, lp, &res)`.
   Anything SlitGUI does not consume falls straight through to your own `WM_TIMER`, `WM_APP+N`,
   custom menu, or `DefWindowProcW` handlers.

In both modes, `describe(w, user)` emits the current text spans (`slit_gui_put`, `slit_gui_break`,
`slit_gui_fill`, `slit_gui_check`, `slit_gui_button`), and `on_event(w, event, user)` updates your
state and returns `true` when the canvas should be described again. Every SlitGUI surface — top-level
`PANEL`, embedded `CHILD` control/pane, `POPUP`, and `OVERLAY` — is an ordinary Win32 `HWND`, with
matching `slit_gui_create_child`, `slit_gui_create_popup`, and `slit_gui_create_overlay` helpers
covered in Chapter 5.

![Three-layer window architecture showing what each SlitGUI wrapper hides and automates](../../figures/slit-layers-sugar-en.svg)

| Layer | Entry points | What it hides for you | Choose when |
|---|---|---|---|
| **Layer 2** | `slit_gui_create_{panel,child,popup,overlay}` + `slit_gui_run` | `slit_gui_desc` setup, `SLIT_GUI_QUIT_ON_CLOSE`, `WNDCLASSW`, `CreateWindowExW`, DPI sizing, `WndProc`, message loop | Most standalone panels, split sidebars, and simple popups/overlays |
| **Layer 1** | `slit_gui_create` (+ `slit_gui_run`) | `WNDCLASSW`, `CreateWindowExW`, DPI sizing, internal `win_proc`, `Esc` close | Same zero-`WndProc` flow plus custom `font_dip`, `SLIT_GUI_COMPACT`, `SLIT_GUI_UNOWNED`, `on_close`, or `edit_lines` |
| **Layer 0** | `slit_gui_attach` + `slit_gui_handle_msg` + `slit_gui_detach` | Nothing — you own the `HWND`, `GWLP_USERDATA`, and `WndProc`; SlitGUI handles only its canvas/input | Mixing `WM_TIMER`, `WM_APP+N`, custom menus, native controls, or IME/guest embedding |

![Plain Win32 message flow compared with a SlitGUI-attached application](../../figures/msg-flow-compare-en.svg)

![Event routing, describe rebuild, and GDI paint cycle inside slit_gui_handle_msg](../../figures/slit-event-cycle-en.svg)

## Quick start: minimal standalone program (`slit_gui_create_panel` + `slit_gui_run`)

Most standalone tools only need a single panel and a closing quit flag. Using the inline helpers in
[`src/slit_gui.h`](https://github.com/rubidus-api/slit_gui_lib/blob/main/src/slit_gui.h), the
entire program compiles with zero `WNDCLASSW` or `WndProc` boilerplate:

```c
#include "src/slit_gui.h"

static bool mute = false;

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Audio", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_check(w, 1, L"Mute output", mute);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 2, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    if (e->id == 1) {
        mute = e->value != 0;
        return true;
    }
    if (e->id == 2) {
        slit_gui_close(w);
    }
    return false;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    slit_gui_win *win = NULL;
    if (slit_gui_create_panel(L"SlitGUI Quick", describe, on_event, NULL,
                              320, 160, &win) != SLIT_GUI_OK) {
        return 1;
    }
    return slit_gui_run();
}
```

Every line inside `wWinMain` above maps straight onto Layer 1/0: `slit_gui_create_panel` fills
a `slit_gui_desc` with `SLIT_GUI_PANEL` + `SLIT_GUI_QUIT_ON_CLOSE`, calls `slit_gui_create`, and
`slit_gui_run()` drains `GetMessageW` until `WM_DESTROY` triggers `PostQuitMessage(0)`.

## Layer 1 example: unified factory with custom options (`slit_gui_create`)

When you want custom typography, compact spacing (`SLIT_GUI_COMPACT`), an `on_close` hook, or
non-default arena/edit limits without writing a `WNDCLASSW` or `WndProc`, fill `slit_gui_desc` with
`SLIT_GUI_QUIT_ON_CLOSE` and call `slit_gui_create` directly:

```c
#include "src/slit_gui.h"

typedef struct {
    wchar_t name[64];
    bool compact_note;
} factory_app;

static void describe(slit_gui_win *w, void *u) {
    factory_app *a = u;
    slit_gui_text(w, L"Layer 1: slit_gui_create", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_text(w, L"Name", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 1, 0, a->name, 64, 0);
    slit_gui_break(w);
    slit_gui_check(w, 2, L"Keep confirmation active", a->compact_note);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 3, L"Apply", SLIT_GUI_DEFAULT);
    slit_gui_button(w, 4, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    factory_app *a = u;
    if (e->id == 1) return true;
    if (e->id == 2) { a->compact_note = e->value != 0; return true; }
    if (e->id == 3) {
        slit_gui_set_status(w, a->name[0] ? a->name : L"(empty name)");
        return false;
    }
    if (e->id == 4) { slit_gui_close(w); }
    return false;
}

static void on_close(slit_gui_win *w, void *u) {
    (void)w;
    factory_app *a = u;
    a->compact_note = false;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    factory_app app = { .name = L"Slit GUI Library", .compact_note = true };
    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL,
        .title = L"Layer 1 Factory",
        .describe = describe,
        .on_event = on_event,
        .on_close = on_close,
        .user = &app,
        .flags = SLIT_GUI_COMPACT | SLIT_GUI_QUIT_ON_CLOSE,
        .font_dip = 14,
        .width_dip = 380,
        .height_dip = 180,
        .edit_lines = 1,
    };
    slit_gui_win *win = NULL;
    if (slit_gui_create(&desc, &win) != SLIT_GUI_OK) return 1;
    return slit_gui_run();
}
```

## Layer 0 example: explicit Win32 host (`wWinMain` + `WndProc`)

When you need timers, custom Win32 messages, child controls, or embedding inside another window, drop
down cleanly to `slit_gui_attach` + `slit_gui_handle_msg`:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    bool mute;
} app_state;

static void describe(slit_gui_win *w, void *u) {
    app_state *a = u;
    slit_gui_text(w, L"Audio", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_check(w, 1, L"Mute output", a->mute);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 2, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    app_state *a = u;
    if (e->id == 1) {
        a->mute = e->value != 0;
        return true;
    }
    if (e->id == 2) {
        slit_gui_close(w);
    }
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    app_state *a = (app_state *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }

    LRESULT res = 0;
    if (a && a->ui && slit_gui_handle_msg(a->ui, h, m, wp, lp, &res)) {
        return res;
    }
    if (m == WM_CLOSE) {
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev;
    (void)cmd;

    app_state app = { 0 };
    WNDCLASSW wc = {
        .lpfnWndProc = wnd_proc,
        .hInstance = inst,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = L"SlitStartDemo",
    };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 320, 160 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SlitGUI Minimal", style,
                                CW_USEDEFAULT, CW_USEDEFAULT,
                                rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL,
        .describe = describe,
        .on_event = on_event,
        .user = &app,
    };
    if (slit_gui_attach(hwnd, &desc, &app.ui) != SLIT_GUI_OK) {
        DestroyWindow(hwnd);
        return 1;
    }
    ShowWindow(hwnd, show);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
```

Note how `slit_gui_handle_msg` automatically tears down the attached `slit_gui_win` when
`WM_NCDESTROY` passes through `wnd_proc` (or you can detach earlier with `slit_gui_detach`).
Console entry points (`int main(void)`) follow the exact same body, while CRT-free `void start(void)`
builds are covered in Chapter 7.

## Sizes in DIPs and per-window DPI

Every size in `slit_gui_desc` and `slit_gui_box` — including `width_dip`, `height_dip`, `font_dip`,
and `box.width` — is measured in device-independent pixels (DIPs, 1/96 inch). Call `slit_gui_px(w, dip)`
when sizing a host window or positioning a popup in screen pixels.

SlitGUI never calls process-wide DPI configuration functions such as
`SetProcessDpiAwarenessContext`. That policy belongs solely to the host process so SlitGUI stays
safe when loaded inside an IME or another application.

## Identity and focus stability

Interactive boxes carry an `id` and optional `index`. Across `describe` passes, SlitGUI matches the
currently focused box by `(id, index)`. If that box still exists in the rebuilt description, focus
remains on it even when earlier items were added, filtered, or removed. Plain non-interactive text
(`SLIT_GUI_B_NONE`) leaves `id` and `index` at `0` and is skipped during keyboard navigation.
