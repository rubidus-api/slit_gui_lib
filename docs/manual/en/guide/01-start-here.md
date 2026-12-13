# Start Here

SlitGUI is a minimal, very simple GUI library for Windows written in C23 and backed by pure Win32
GDI. It is designed for programs that live close to the system — input methods (IMEs), the
user-mode side of drivers, WinPE utilities, and compact configuration tools.

Instead of a widget tree or a native control hierarchy, a SlitGUI window draws four kinds of
visual elements onto one canvas: **text**, **fills**, **boxes**, and **pictures**. Every
interactive control in the core is simply a text span with a behaviour attached.

![Core controls rendered in a standard SlitGUI panel](../../../../screenshots/comp-controls.png)

## How a window works

A SlitGUI window uses an immediate description model driven by two callbacks in `slit_gui_desc`:

1. `describe(w, user)` emits the current contents of the window from top to bottom using
   `slit_gui_put`, `slit_gui_break`, `slit_gui_fill`, and the one-line helpers such as
   `slit_gui_check` or `slit_gui_button`. It must not mutate application state or show/close windows.
2. `on_event(w, event, user)` receives user actions (`PRESS`, `TOGGLE`, `PICK`, `RANGE`, `EDIT`),
   updates your application state, and returns `true` when the window should call `describe` again
   to reflect the new state (or `false` if only status text or another window changed).
3. `on_close(w, user)` runs after the window is torn down; for a main window, it typically calls
   `PostQuitMessage`.

Because the window runs a real Win32 message loop (`GetMessageW`, `TranslateMessage`,
`DispatchMessageW`), keyboard navigation, mouse input, DPI changes, and standard message routing
work without polling or background threads.

## Complete minimal program (`wWinMain`)

The complete header is [`src/slit_gui.h`](https://github.com/rubidus-api/slit_gui_lib/blob/main/src/slit_gui.h). Every caller uses one handle type (`slit_gui_win`) and operates on a single thread — the thread that created the window. Below is a full, self-contained C23 Win32 program from `#include` through `wWinMain` and its message loop (`int main(void)` in a console build uses the exact same body, while CRT-free builds use `void start(void)` shown in Chapter 7):

```c
#include "src/slit_gui.h"

typedef struct {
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

static void on_close(slit_gui_win *w, void *u) {
    (void)w;
    (void)u;
    PostQuitMessage(0);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst;
    (void)prev;
    (void)cmd;
    (void)show;

    app_state app = { 0 };
    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL,
        .title = L"SlitGUI Minimal",
        .describe = describe,
        .on_event = on_event,
        .on_close = on_close,
        .user = &app,
        .width_dip = 320,
        .height_dip = 160,
    };
    slit_gui_win *win = NULL;
    if (slit_gui_create(&desc, &win) != SLIT_GUI_OK) {
        return 1;
    }

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
```

Pass a `slit_gui_desc` structure to `slit_gui_create(&desc, &win)`. A `SLIT_GUI_PANEL` is shown
immediately when created; `SLIT_GUI_POPUP` and `SLIT_GUI_OVERLAY` start hidden until positioned
with `slit_gui_show_at`.

## Sizes in DIPs and per-window DPI

Every size in `slit_gui_desc` and `slit_gui_box` — including `width_dip`, `height_dip`, `font_dip`,
and `box.width` — is measured in device-independent pixels (DIPs, 1/96 inch).

- Leave `font_dip = 0` for the default 12 DIPs (9 pt).
- Leave `width_dip = 0` and `height_dip = 0` on `SLIT_GUI_PANEL` for 360 x 240 DIPs, or on
  `SLIT_GUI_POPUP` and `SLIT_GUI_OVERLAY` to size tightly around the described boxes.
- Call `slit_gui_px(w, dip)` when you need screen pixels for positioning an owned popup or computing
  an anchor rectangle.

SlitGUI never calls process-wide DPI configuration functions such as
`SetProcessDpiAwarenessContext`. That policy belongs solely to the host process so SlitGUI stays
safe when loaded inside an IME or another application.

## Identity and focus stability

Interactive boxes carry an `id` and optional `index`. Across `describe` passes, SlitGUI matches the
currently focused box by `(id, index)`. If that box still exists in the rebuilt description, focus
remains on it even when earlier items were added, filtered, or removed. Plain non-interactive text
(`SLIT_GUI_B_NONE`) leaves `id` and `index` at `0` and is skipped during keyboard navigation.
