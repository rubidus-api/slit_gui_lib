# Edit Area and Status Line

Every SlitGUI window maintains **at most one** native Win32 `EDIT` child window, docked permanently at
the bottom of the client area. In-flow `SLIT_GUI_B_EDIT` boxes render just like any other text span
until activated; when opened, the user types into the native bottom bar while the layout stays
undisturbed.

Because typing always happens inside a genuine Win32 `EDIT` control rather than a custom synthetic
key handler, installed Windows IMEs (Hangul, Japanese, Chinese), clipboard shortcuts, `Ctrl+A`
select-all, and undo work out of the box. Single-line `EDIT` boxes scroll horizontally without a
scrollbar (`ES_AUTOHSCROLL`); multiline `EDIT` boxes word-wrap with a vertical scrollbar by
default, or enable horizontal scrolling and a horizontal scrollbar when `SLIT_GUI_EDIT_NOWRAP` is
set.

## Single-line edit (`SLIT_GUI_B_EDIT`)

Define a caller-owned `wchar_t` buffer (`buf`, capacity `cap` in UTF-16 code units) and pass it to
`slit_gui_edit`. While closed, the box renders the current contents of `buf` on a soft shaded
surface and the idle bottom status bar carries a subtle top rule. Keyboard focus reaching the box
(`Tab`, the arrows, `Alt+<key>`, or the window's first focus) opens it at once, so typing goes
straight in; `Enter`, `F2`, or a click reopen it after a commit or `Esc`, and while a closed box
has the focus the right end of the status line says `Enter: edit`. A multi-line box docked at the
bottom is the exception: focus alone does not open it (its area would grow and shrink as focus
passes), only `Enter`, `F2`, or a click. Edit mode: the open input field uses the page background
(`bg`) with the focus ring around its frame and the field's label in full foreground contrast,
returning to the muted idle status bar on commit or `Esc`:

![Active single-line edit bar docked at the bottom of the window](../../../../screenshots/comp-edit-single.png)

```c
static wchar_t name[64] = L"SlitGUI";

slit_gui_text(w, L"Name", SLIT_GUI_NORMAL);
slit_gui_edit(w, 6, 0, name, 64, 0);
```

The box takes at most `cap - 1` units; further typing is refused. SlitGUI keeps the pointer, not a copy:
`buf` must stay valid until a `describe` that leaves the box out has returned and the box's last `EDIT`
event, if it was open, has come. A choice's `choices` array and its texts are kept in the same way until the
next `describe`. `slit_gui_edit_open` on another box commits the open one first, as a click there does.

When the user commits a single-line edit with `Enter` (or `Tab`), SlitGUI copies the trimmed text back
into `buf`, closes the bottom edit bar, and fires `on_event` with `kind = SLIT_GUI_B_EDIT`,
`e->value = 0`, and `e->text = buf`. `Enter` always fires the event; leaving the box by `Tab`, the
arrows, or a click elsewhere fires it only if the text changed since the box opened. A click on
another control commits the box and acts on that control in the same click. Pressing
`Esc` closes the editor and fires no event (when `SLIT_GUI_EDIT_LIVE` is not set, `buf` keeps its
previous value).

### Placeholders and live change events (`SLIT_GUI_EDIT_LIVE`)

- **Placeholder hint**: set `box.text` alongside `buf` on a `SLIT_GUI_B_EDIT` box. Whenever
  `buf[0] == 0` while closed, the box renders `box.text` in `SLIT_GUI_MUTED`; as soon as `buf` is
  non-empty, `box.text` is ignored and the buffer's first line renders instead.
- **Live `EN_CHANGE` updates**: add `SLIT_GUI_EDIT_LIVE` to `box.flags` for instant search or URL
  preview fields. Each `EN_CHANGE` copies the current text into `buf` and fires `on_event` with
  `e->value = 1` without destroying the native `EDIT` control or interrupting caret placement and
  IME composition (`e->value = 0` still fires when committed). Note that because live changes write
  directly into `buf`, copy a backup before opening if you need `Esc` to revert live edits.

### Masked password input (`SLIT_GUI_EDIT_MASKED`)

Add `SLIT_GUI_EDIT_MASKED` to a single-line `SLIT_GUI_B_EDIT` box to hide passwords, tokens, or
keys behind bullet glyphs (`•`, `U+2022`) while `buf` keeps the plain UTF-16 text:

- Empty boxes still render their `box.text` placeholder unmasked in `SLIT_GUI_MUTED`.
- While open, the native `EDIT` uses `ES_PASSWORD` with `U+2022` and suppresses clipboard copy/cut
  (`Ctrl+C`, `Ctrl+X`, `WM_COPY`, `WM_CUT`), with zero extra threads or post-create heap
  allocations. Temporary copies created on flag changes are scrubbed before returning/freeing.
- Combining `SLIT_GUI_EDIT_MASKED` with `SLIT_GUI_MULTILINE` returns `SLIT_GUI_E_ARG`. It can be
  combined with `SLIT_GUI_EDIT_LIVE`, `SLIT_GUI_EDIT_INLINE`, and `SLIT_GUI_EDIT_DOCKED`.

## Multi-line edit (`SLIT_GUI_MULTILINE`)

Add `SLIT_GUI_MULTILINE` to `box.flags` for configuration files, notes, or scripts. You control the
idle and open heights via two fields in `slit_gui_desc`:

- `edit_lines`: height of the bottom bar in single-line / idle state (`0` defaults to `1` line).
- `multi_lines`: expanded height in lines while a `MULTILINE` box is open (`0` defaults to `6`).

![Active eight-line native EDIT control at the bottom of the notepad example](../../../../screenshots/comp-edit-multiline.png)

Inside a multi-line edit session, `Enter` inserts a newline as expected, while **`Ctrl+Enter`**
commits the buffer and sends `SLIT_GUI_B_EDIT` to `on_event`. `Tab` still moves on, so
**`Ctrl+Tab`** types a tab character. `Esc` cancels without modifying `buf`.
Multi-line editors also display a top header bar with **`[✓]`** (commit) and **`[×]`** (cancel)
buttons: drag the docked header bar to resize height vertically, or drag an in-place multi-line
editor's header bar to move it and its right/bottom edge or corner grip to resize it. Resizing the
parent window automatically clamps custom position and size back inside the visible client area so
the editor never disappears off-screen.

## In-place default & docked bottom bar (`SLIT_GUI_EDIT_DOCKED` / `SLIT_GUI_DOCKED_EDIT`)

By default, every `SLIT_GUI_B_EDIT` control opens **in place** directly over its box while leaving
any bottom status strip undisturbed. Pass `SLIT_GUI_EDIT_DOCKED` in `box.flags` (per field) or
`SLIT_GUI_DOCKED_EDIT` in `slit_gui_desc.flags` (per window) to edit inside the bottom bar instead —
showing a calm left label beside a framed right input box with vertical centering (or top `[✓]`/`[×]`
header + height-drag bar for `SLIT_GUI_MULTILINE`). Use `SLIT_GUI_EDIT_INLINE` when an individual
field inside a `SLIT_GUI_DOCKED_EDIT` window should still open in place, and combine
`SLIT_GUI_MULTILINE` with or without `SLIT_GUI_EDIT_NOWRAP` to toggle word-wrap on demand.

## Theme selection (`slit_gui_set_theme`)

Call `slit_gui_set_theme(w, theme)` with `SLIT_GUI_THEME_SYSTEM`, `SLIT_GUI_THEME_LIGHT`, or
`SLIT_GUI_THEME_DARK` to switch between following the Windows app theme and forcing a light or dark
palette (updating top-level Win32 titlebars via `DwmSetWindowAttribute` when supported). OS High
Contrast colors still take precedence automatically.

`slit_gui_set_palette(w, palette)` (or `slit_gui_desc.palette` at creation) picks which palette
the light and dark themes come from:

| Palette | Look |
|---|---|
| `SLIT_GUI_PALETTE_INANIS` | the default: purple surfaces, orange focus |
| `SLIT_GUI_PALETTE_PLAIN` | black on white and its inverse, for monochrome screens and print; meaning is carried by text and symbols, not colour |
| `SLIT_GUI_PALETTE_DOCUMENT` | neutral surfaces with a blue accent, for reading |
| `SLIT_GUI_PALETTE_CONTRAST` | high contrast without glare: every text and state colour at least 7:1, no pure white or black page |
| `SLIT_GUI_PALETTE_TILE` | flat white or near-black with one strong blue |
| `SLIT_GUI_PALETTE_CATPPUCCIN` | after Catppuccin Latte and Mocha |
| `SLIT_GUI_PALETTE_GRUVBOX` | after Gruvbox light and dark |

The values are the workspace design guide's, which moved some shades of the last two to keep text readable;
`examples/palettes.c` shows every look. `THIRD-PARTY.md` has the notices of the originals.

## Opening edit mode programmatically

To open a specific `EDIT` box directly from a toolbar button or menu command (for example an **Edit**
button above a read-only viewer), call `slit_gui_edit_open(w, id, index)`:

```c
if (e->id == BTN_EDIT) {
    slit_gui_edit_open(w, ID_DOC_EDIT, 0);
    return false;
}
```

![Line-numbered document viewer with status badge updated after multi-line commit](../../../../screenshots/comp-notepad.png)

## Idle status line (`slit_gui_set_status`)

When no edit box is open, the bottom bar acts as a clean single-line status strip. Call
`slit_gui_set_status(w, L"Saved configuration")` from `on_event` or after any command to give brief
feedback without adding layout clutter inside `describe`. Calling `slit_gui_set_status(w, NULL)`
clears the status text.

## Complete edit and status program (`WndProc` + `wWinMain`)

This self-contained program attaches SlitGUI to a host `HWND` and exposes a single-line title
field, a `SLIT_GUI_MULTILINE` note buffer with `edit_lines = 1` and `multi_lines = 6`, an
**Edit Notes** button calling `slit_gui_edit_open`, and status-bar feedback on commit:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    wchar_t title[64];
    wchar_t notes[512];
} edit_app;

static void describe(slit_gui_win *w, void *u) {
    edit_app *a = u;
    slit_gui_button(w, 1, L"Edit Notes", 0);
    slit_gui_button(w, 2, L"Clear Status", 0);
    slit_gui_fill(w);
    slit_gui_button(w, 3, L"Close", SLIT_GUI_CANCEL);
    slit_gui_break(w);

    slit_gui_text(w, L"Title", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 10, 0, a->title, 64, 0);
    slit_gui_break(w);

    slit_gui_text(w, L"Notes", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 11, 0, a->notes, 512, SLIT_GUI_MULTILINE);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    if (e->id == 1) { slit_gui_edit_open(w, 11, 0); return false; }
    if (e->id == 2) { slit_gui_set_status(w, NULL); return false; }
    if (e->id == 3) { slit_gui_close(w); return false; }
    if (e->kind == SLIT_GUI_B_EDIT) {
        slit_gui_set_status(w, e->id == 10 ? L"Title updated" : L"Notes committed");
        return true;
    }
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    edit_app *a = (edit_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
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
    edit_app app = { .title = L"config.ini", .notes = L"line 1\r\nline 2" };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitEditDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 380, 260 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Edit and Status", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event,
        .user = &app, .edit_lines = 1, .multi_lines = 6,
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
