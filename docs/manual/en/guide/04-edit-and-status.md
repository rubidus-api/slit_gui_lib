# Edit Area and Status Line

Every SlitGUI window maintains **at most one** native Win32 `EDIT` child window, docked permanently at
the bottom of the client area. In-flow `SLIT_GUI_B_EDIT` boxes render just like any other text span
until activated; when opened, the user types into the native bottom bar while the layout stays
undisturbed.

Because typing always happens inside a genuine Win32 `EDIT` control rather than a custom synthetic
key handler, installed Windows IMEs (Hangul, Japanese, Chinese), clipboard shortcuts, selection, and
undo work out of the box.

## Single-line edit (`SLIT_GUI_B_EDIT`)

Define a caller-owned `wchar_t` buffer (`buf`, capacity `cap` in UTF-16 code units) and pass it to
`slit_gui_edit`. While closed, the box renders the current contents of `buf` on a soft shaded
surface. Pressing `Enter`, `F2`, or clicking the box opens it at the bottom with the field's label
shown to its left:

![Active single-line edit bar docked at the bottom of the window](../../../../screenshots/comp-edit-single.png)

```c
static wchar_t name[64] = L"SlitGUI";

slit_gui_text(w, L"Name", SLIT_GUI_NORMAL);
slit_gui_edit(w, 6, name, 64, 0);
```

When the user commits a single-line edit with `Enter` (or `Tab`), SlitGUI copies the trimmed text back
into `buf`, closes the bottom edit bar, and fires `on_event` with `kind = SLIT_GUI_B_EDIT` and
`e->text = buf`. Pressing `Esc` discards uncommitted edits and restores the previous value without
firing `on_event`.

## Multi-line edit (`SLIT_GUI_MULTILINE`)

Add `SLIT_GUI_MULTILINE` to `box.flags` for configuration files, notes, or scripts. You control the
idle and open heights via two fields in `slit_gui_desc`:

- `edit_lines`: height of the bottom bar in single-line / idle state (`0` defaults to `1` line).
- `multi_lines`: expanded height in lines while a `MULTILINE` box is open (`0` defaults to `6`).

![Active eight-line native EDIT control at the bottom of the notepad example](../../../../screenshots/comp-edit-multiline.png)

Inside a multi-line edit session, `Enter` inserts a newline as expected, while **`Ctrl+Enter`**
commits the buffer and sends `SLIT_GUI_B_EDIT` to `on_event`. `Esc` cancels without modifying `buf`.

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

## Complete edit and status program (`wWinMain`)

This self-contained program exposes a single-line title field, a `SLIT_GUI_MULTILINE` note buffer
with `edit_lines = 1` and `multi_lines = 6`, an **Edit Notes** button calling `slit_gui_edit_open`,
and status-bar feedback on commit:

```c
#include "src/slit_gui.h"

typedef struct {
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
    slit_gui_edit(w, 10, a->title, 64, 0);
    slit_gui_break(w);

    slit_gui_text(w, L"Notes", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 11, a->notes, 512, SLIT_GUI_MULTILINE);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    if (e->id == 1) {
        slit_gui_edit_open(w, 11, 0);
        return false;
    }
    if (e->id == 2) {
        slit_gui_set_status(w, NULL);
        return false;
    }
    if (e->id == 3) {
        slit_gui_close(w);
        return false;
    }
    if (e->kind == SLIT_GUI_B_EDIT) {
        slit_gui_set_status(w, e->id == 10 ? L"Title updated" : L"Notes committed");
        return true;
    }
    return false;
}

static void on_close(slit_gui_win *w, void *u) {
    (void)w; (void)u;
    PostQuitMessage(0);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    edit_app app = { .title = L"config.ini", .notes = L"line 1\r\nline 2" };
    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL,
        .title = L"Edit and Status",
        .describe = describe,
        .on_event = on_event,
        .on_close = on_close,
        .user = &app,
        .width_dip = 380,
        .height_dip = 260,
        .edit_lines = 1,
        .multi_lines = 6,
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
