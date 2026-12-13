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
