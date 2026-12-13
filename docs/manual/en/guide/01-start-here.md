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

## How a window works

A SlitGUI panel separates **Win32 message ownership** (`WndProc`) from **UI description**
(`slit_gui_desc`):

1. **You own the Win32 window**: register your `WNDCLASSW`, store your application pointer in
   `GWLP_USERDATA` (SlitGUI never touches `GWLP_USERDATA` in attached mode), create the `HWND`,
   and call `slit_gui_attach(hwnd, &desc, &win)`.
2. **Explicit routing in `WndProc`**: forward incoming messages to
   `slit_gui_handle_msg(win, h, m, wp, lp, &res)`. When SlitGUI consumes a message (`WM_PAINT`,
   `WM_LBUTTONDOWN`, handled `WM_KEYDOWN`, etc.), return `res`. Everything else falls through to your
   own handlers or `DefWindowProcW`.
3. **Describe, then events**: inside `slit_gui_desc`, `describe(w, user)` emits the current text
   spans (`slit_gui_put`, `slit_gui_break`, `slit_gui_fill`, `slit_gui_check`, `slit_gui_button`),
   and `on_event(w, event, user)` updates your state and returns `true` when the canvas should be
   described again.

For borderless top-most helpers such as candidate `POPUP` and click-through `OVERLAY` windows,
`slit_gui_create` remains available as a small convenience wrapper (Chapter 5).

![Plain Win32 message flow compared with a SlitGUI-attached application](../../figures/msg-flow-compare-en.svg)

![Event routing, describe rebuild, and GDI paint cycle inside slit_gui_handle_msg](../../figures/slit-event-cycle-en.svg)

## Complete minimal program (`wWinMain` + `WndProc`)

The complete header is [`src/slit_gui.h`](https://github.com/rubidus-api/slit_gui_lib/blob/main/src/slit_gui.h). Below is a full, self-contained C23 program showing the entire Win32 lifecycle — `RegisterClassW`, `CreateWindowExW`, `slit_gui_attach`, `GetMessageW`, and `WndProc` calling `slit_gui_handle_msg`:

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
