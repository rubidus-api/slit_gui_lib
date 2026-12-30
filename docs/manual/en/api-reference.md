# API Reference

Complete reference for the public core header [`src/slit_gui.h`](https://github.com/rubidus-api/slit_gui_lib/blob/main/src/slit_gui.h). All types,
functions, and macros assume **one UI thread** per window handle.

## Window kinds and status codes

```c
typedef struct slit_gui_win slit_gui_win;

typedef enum {
    SLIT_GUI_PANEL,
    SLIT_GUI_POPUP,
    SLIT_GUI_OVERLAY,
    SLIT_GUI_CHILD
} slit_gui_kind;

typedef enum {
    SLIT_GUI_OK,
    SLIT_GUI_E_ARG,
    SLIT_GUI_E_THREAD,
    SLIT_GUI_E_STATE,
    SLIT_GUI_E_FULL,
    SLIT_GUI_E_SYSTEM
} slit_gui_status;
```

| Status code | Meaning |
|---|---|
| `SLIT_GUI_OK` | Call succeeded |
| `SLIT_GUI_E_ARG` | Invalid argument, missing callback, conflicting flags, or unowned popup without `SLIT_GUI_UNOWNED` |
| `SLIT_GUI_E_THREAD` | Called from a thread other than the window's creator thread |
| `SLIT_GUI_E_STATE` | Operation invalid in the window's current state (for example `slit_gui_put` outside `describe`, or `slit_gui_detach` on an owned window) |
| `SLIT_GUI_E_FULL` | Static arena capacity (`max_boxes` or `text_units`) exceeded during `describe` |
| `SLIT_GUI_E_SYSTEM` | Underlying Win32 window/GDI allocation or creation failure |

## Behaviours, forms, styles, and flags

```c
typedef enum {
    SLIT_GUI_B_NONE,
    SLIT_GUI_B_PRESS,
    SLIT_GUI_B_TOGGLE,
    SLIT_GUI_B_PICK,
    SLIT_GUI_B_RANGE,
    SLIT_GUI_B_EDIT,
    SLIT_GUI_B_METER,
    SLIT_GUI_B_CAPTURE,
    SLIT_GUI_B_KEYS
} slit_gui_behaviour;

enum { SLIT_GUI_RADIO, SLIT_GUI_CHOICE, SLIT_GUI_TAB };
enum { SLIT_GUI_NORMAL, SLIT_GUI_MUTED, SLIT_GUI_HEADING, SLIT_GUI_ERROR, SLIT_GUI_KEY,
       SLIT_GUI_SUCCESS, SLIT_GUI_WARN, SLIT_GUI_BOLD = 0x10 };
enum { SLIT_GUI_DISABLED = 1, SLIT_GUI_DEFAULT = 2, SLIT_GUI_CANCEL = 4,
       SLIT_GUI_MULTILINE = 8, SLIT_GUI_SWATCH = 16,
       SLIT_GUI_ALIGN_LEFT = 32, SLIT_GUI_ALIGN_CENTER = 64,
       SLIT_GUI_ALIGN_RIGHT = 128,
       SLIT_GUI_EDIT_INLINE = 256, SLIT_GUI_EDIT_NOWRAP = 512,
       SLIT_GUI_EDIT_DOCKED = 1024, SLIT_GUI_EDIT_LIVE = 2048,
       SLIT_GUI_KEYS_UPPER = 4096, SLIT_GUI_EDIT_MASKED = 8192 };
```

## `slit_gui_box`

Describes one text span or interactive control emitted inside `describe`:

```c
typedef struct slit_gui_box {
    int id, index;
    const wchar_t *text; int len;
    int behaviour;
    int form;
    int style;
    unsigned flags;
    COLORREF swatch;
    int value, min, max, step;
    int group;
    const wchar_t *const *choices;
    wchar_t *buf; int cap;
    int width;
    const wchar_t *accept;
    const wchar_t *name;
} slit_gui_box;
```

| Field | Notes |
|---|---|
| `id`, `index` | Focus/event identity across rebuilds; leave `0` for `SLIT_GUI_B_NONE` |
| `text`, `len` | Label text (or `MUTED` placeholder for empty `EDIT`, or overlay label for `METER`); `len = -1` measures up to `0` |
| `behaviour` | One of `slit_gui_behaviour` |
| `form` | For `SLIT_GUI_B_PICK`: `SLIT_GUI_RADIO`, `SLIT_GUI_CHOICE`, or `SLIT_GUI_TAB` |
| `style` | Text style (`NORMAL`..`WARN`), optionally combined with `SLIT_GUI_BOLD` |
| `flags` | Bitmask of `DISABLED`, `DEFAULT`, `CANCEL`, `MULTILINE`, `SWATCH`, `ALIGN_*`, `EDIT_INLINE`, `EDIT_NOWRAP`, `EDIT_DOCKED`, `EDIT_LIVE`, `KEYS_UPPER` (`KEYS`: fold a-z to A-Z before the `accept` check), `EDIT_MASKED` (single-line `EDIT`: render `•` bullets, keep plain UTF-16 in `buf`, block copy/cut; rejected with `SLIT_GUI_E_ARG` if combined with `MULTILINE`) |
| `swatch` | `COLORREF` fill colour when `SLIT_GUI_SWATCH` is set |
| `value`, `min`, `max`, `step` | State value (`TOGGLE`/`RADIO`/`TAB`: 0 or 1; `CHOICE`: `min`..`max`; `RANGE`: bounds and increment; `METER`: `value`/`min`..`max`, or `max <= 0` for indeterminate) |
| `group` | Exclusive radio/tab group identifier |
| `choices` | Array of label pointers for `SLIT_GUI_CHOICE` covering `min`..`max`, kept by pointer until the next `describe`. The open list shows the first 256; the Left and Right keys reach the others |
| `buf`, `cap` | Caller-owned `wchar_t` buffer and capacity (in UTF-16 units) for `SLIT_GUI_B_EDIT` and `SLIT_GUI_B_KEYS` (`KEYS` needs `cap >= 1`) |
| `width` | Fixed box width in DIPs; `0` measures label content and advances to a `4U` stop |
| `accept` | `KEYS`: the characters the box takes, kept by pointer (not copied), so it must outlive the window's use; `NULL` takes any printable character |
| `name` | What a screen reader says in place of the text (copied). `NULL`: a label just before the box, or its text. See "Names for screen readers" in the components chapter |

## `slit_gui_event`

Passed to `on_event(w, e, user)`:

```c
typedef struct slit_gui_event {
    int id, index;
    int kind;
    int value;
    const wchar_t *text;
} slit_gui_event;
```

`kind` matches the box's `slit_gui_behaviour`. For `TOGGLE`, `PICK`, and `RANGE`, `value` holds
the new integer state. For `EDIT`, `value` is `0` on commit (`1` on opt-in live `SLIT_GUI_EDIT_LIVE`
change) and `text` points to the caller buffer `buf`. For `CAPTURE` (`src/mod/capture.c`), `value`
holds `(unsigned)vk_mods` (`SLIT_GUI_KEY_CODE(vk, SLIT_GUI_MOD_*)`) and `text` is the formatted
key name. For `KEYS` (`src/mod/keys.c`), `value` is `0` when the text changed, `1` on Enter (commit)
and `2` on Esc (cancel; the text is kept, the program decides whether to clear it or hide the
popup); `text` points to `buf`.

## `slit_gui_desc` and window flags

```c
enum {
    SLIT_GUI_UNICODE_GLYPHS = 1,
    SLIT_GUI_UNOWNED        = 2,
    SLIT_GUI_COMPACT        = 4,
    SLIT_GUI_TOUCH          = 8,
    SLIT_GUI_QUIT_ON_CLOSE  = 16,
    SLIT_GUI_NO_WRAP        = 32,
    SLIT_GUI_FOCUSABLE      = 64,
    SLIT_GUI_TIGHT          = 128,
    SLIT_GUI_HIDDEN         = 256,
    SLIT_GUI_INLINE_EDIT    = 512,
    SLIT_GUI_DOCKED_EDIT    = 1024
};
typedef enum { SLIT_GUI_THEME_SYSTEM, SLIT_GUI_THEME_LIGHT, SLIT_GUI_THEME_DARK } slit_gui_theme;
typedef enum { SLIT_GUI_PALETTE_INANIS, SLIT_GUI_PALETTE_PLAIN, SLIT_GUI_PALETTE_DOCUMENT, SLIT_GUI_PALETTE_CONTRAST,
               SLIT_GUI_PALETTE_TILE, SLIT_GUI_PALETTE_CATPPUCCIN, SLIT_GUI_PALETTE_GRUVBOX } slit_gui_palette;

typedef struct slit_gui_desc {
    slit_gui_kind kind;
    const wchar_t *title;
    void (*describe)(slit_gui_win *w, void *user);
    bool (*on_event)(slit_gui_win *w, const slit_gui_event *e, void *user);
    void (*on_close)(slit_gui_win *w, void *user);
    void *user;
    HWND owner;
    unsigned flags;
    int font_dip;
    int width_dip, height_dip;
    int max_boxes, text_units;
    int edit_lines, multi_lines;
    slit_gui_palette palette;
} slit_gui_desc;
```

## Window binding and lifecycle functions

| Signature | Purpose |
|---|---|
| `slit_gui_status slit_gui_attach(HWND hwnd, const slit_gui_desc *d, slit_gui_win **out)` | Bind SlitGUI to a caller-created `HWND` without touching `GWLP_USERDATA` |
| `bool slit_gui_handle_msg(slit_gui_win *w, HWND h, UINT msg, WPARAM wp, LPARAM lp, LRESULT *out)` | Route a message inside the caller's `WndProc`; returns `true` and fills `*out` if handled |
| `slit_gui_status slit_gui_detach(slit_gui_win *w)` | Unbind an attached `slit_gui_win` explicitly before `DestroyWindow`; auto-runs on `WM_NCDESTROY` otherwise |
| `slit_gui_status slit_gui_create(const slit_gui_desc *d, slit_gui_win **out)` | Convenience factory creating its own `HWND` (`PANEL`/`CHILD` ready unless `SLIT_GUI_HIDDEN`; `POPUP`/`OVERLAY` hidden). Pass `SLIT_GUI_QUIT_ON_CLOSE` in `d->flags` to call `PostQuitMessage(0)` on `WM_DESTROY` |
| `slit_gui_status slit_gui_create_panel(const wchar_t *title, describe, on_event, user, int width_dip, int height_dip, slit_gui_win **out)` | Inline syntactic sugar over `slit_gui_create` opening a `SLIT_GUI_PANEL` with `SLIT_GUI_QUIT_ON_CLOSE` |
| `slit_gui_status slit_gui_create_child(HWND parent, describe, on_event, user, slit_gui_win **out)` | Inline syntactic sugar opening a `WS_CHILD \| WS_TABSTOP` `SLIT_GUI_CHILD` pane inside `parent` (`edit_lines = 0`) |
| `slit_gui_status slit_gui_create_popup(HWND owner, describe, on_event, user, slit_gui_win **out)` | Inline syntactic sugar creating a hidden non-activating `SLIT_GUI_POPUP` owned by `owner` |
| `slit_gui_status slit_gui_create_overlay(HWND owner, describe, user, slit_gui_win **out)` | Inline syntactic sugar creating a hidden click-through `SLIT_GUI_OVERLAY` owned by `owner` |
| `int slit_gui_run(void)` | Inline standard Win32 `GetMessageW` / `TranslateMessage` / `DispatchMessageW` loop helper returning `(int)msg.wParam` |
| `slit_gui_status slit_gui_show_at(slit_gui_win *w, RECT anchor)` | Position and show `POPUP`/`OVERLAY` at screen-pixel `anchor`, or an in-window `CHILD` at parent client-pixel `anchor` |
| `slit_gui_status slit_gui_show(slit_gui_win *w)` | Show hidden window. `SLIT_GUI_E_STATE` inside `describe` and while an `EDIT` box is being committed; the same for `slit_gui_show_at` and `slit_gui_edit_open` |
| `slit_gui_status slit_gui_hide(slit_gui_win *w)` | Hide window without destroying |
| `bool slit_gui_visible(const slit_gui_win *w)` | Return whether `w` is currently visible |
| `slit_gui_status slit_gui_close(slit_gui_win *w)` | Destroy window and invoke `on_close`; `w` is invalid afterward. Once `on_close` has begun, `describe` and `on_event` are not called again. Text in an `EDIT` box that is still open is dropped without an event |
| `slit_gui_status slit_gui_invalidate(slit_gui_win *w)` | Ask for a fresh `describe` and a repaint. Many calls before the next paint describe once; a hidden window waits until it is shown. The data `describe` reads must live until then |
| `slit_gui_status slit_gui_set_status(slit_gui_win *w, const wchar_t *text)` | Set or clear the bottom idle status text |
| `slit_gui_status slit_gui_set_theme(slit_gui_win *w, slit_gui_theme theme)` | Override window palette (`SLIT_GUI_THEME_SYSTEM`, `LIGHT`, or `DARK`, including Win32 dark titlebar) |
| `slit_gui_status slit_gui_set_palette(slit_gui_win *w, slit_gui_palette palette)` | Choose the window's palette: `INANIS` (default), `PLAIN` (black and white), `DOCUMENT` (neutral, for reading), `CONTRAST` (high contrast without glare), `TILE` (flat, one strong accent), `CATPPUCCIN` or `GRUVBOX`; each has a light and a dark theme. `SLIT_GUI_E_ARG` for an unknown value |
| `slit_gui_status slit_gui_edit_open(slit_gui_win *w, int id, int index)` | Open the bottom `EDIT` bar for box `(id, index)` |
| `HWND slit_gui_hwnd(const slit_gui_win *w)` | Return underlying Win32 `HWND` |
| `int slit_gui_px(const slit_gui_win *w, int dip)` | Convert DIPs (1/96 in) to pixels for `w`'s current DPI |
| `bool slit_gui_box_rect(const slit_gui_win *w, int id, int index, RECT *out_rect)` | Query a visible box's client-pixel `RECT` by `(id, index)` (ignores `B_NONE` with `id == 0`; returns `false` if hidden or absent) |

## `describe` functions and inline helpers

| Function | Equivalent action inside `describe` |
|---|---|
| `slit_gui_put(w, &box)` | Copy `box` and its `text` into the window arena |
| `slit_gui_break(w)` | End the current flow line |
| `slit_gui_fill(w)` | Expand to consume the remainder of the current line |
| `slit_gui_text(w, text, style)` | Emit non-interactive `SLIT_GUI_B_NONE` text span |
| `slit_gui_button(w, id, label, flags)` | Emit `SLIT_GUI_B_PRESS` button |
| `slit_gui_check(w, id, label, on)` | Emit `SLIT_GUI_B_TOGGLE` check box |
| `slit_gui_radio(w, id, group, label, on)` | Emit `SLIT_GUI_RADIO` option |
| `slit_gui_tab(w, id, group, label, on)` | Emit `SLIT_GUI_TAB` tab header |
| `slit_gui_choice(w, id, name, choices, n, value)` | Emit `SLIT_GUI_CHOICE` inline picker over `0`..`n-1` |
| `slit_gui_range(w, id, name, value, lo, hi, step)` | Emit `SLIT_GUI_B_RANGE` 2-color slider bar (no text; pure bar) |
| `slit_gui_slider(w, id, name, text, value, lo, hi, step, width_dip)` | Emit `SLIT_GUI_B_RANGE` 2-color horizontal slider bar with caller-supplied `text` (`NULL` for pure bar), fixed 1-line height, fixed `width_dip`, and a taller vertical boundary marker bar |
| `slit_gui_edit(w, id, name, buf, cap, flags)` | Emit `SLIT_GUI_B_EDIT` box bound to `buf` |
| `slit_gui_meter(w, text, value, max, width_dip)` | Emit read-only `SLIT_GUI_B_METER` progress bar (`max <= 0` for indeterminate) |
| `slit_gui_capture(w, id, name, vk_mods, flags)` | *(Optional M2 `capture` module)* Emit `SLIT_GUI_B_CAPTURE` key-binding box displaying `vk_mods`; linked only when called |
| `slit_gui_key_name(vk_mods, out, cap)` | *(Optional M2 `capture` module)* Format `SLIT_GUI_KEY_CODE(vk, SLIT_GUI_MOD_*)` into `out` (`Ctrl+`, `Shift+`, `Alt+`, `Win+`, named keys, `Hangul`, `Right Ctrl`, etc.) |
| `slit_gui_keys(w, id, name, buf, cap, accept, flags)` | Emit a `SLIT_GUI_B_KEYS` box bound to `buf`: a field in a window that never takes focus (a `POPUP`), fed by the program. Shows `buf`, or `text` as a muted placeholder when empty (use `slit_gui_put` to set one); the window's first enabled `KEYS` box is drawn as live. Not a Tab stop, no mouse |
| `slit_gui_feed_char(w, ch)` | *(Optional M2 `keys` module)* Feed one character from the program's key sink to `w`'s first enabled `KEYS` box. Appends an accepted character (with `KEYS_UPPER`, a-z folded first) and reports a change; a refused character or a full buffer is still `SLIT_GUI_CONSUMED`, so nothing leaks to the app behind the popup. Control characters, and a window with no `KEYS` box, give `SLIT_GUI_PASS`. Linked only when called |
| `slit_gui_feed_key(w, vk, mods)` | *(Optional M2 `keys` module)* Feed one key: `VK_BACK` deletes the last character, `VK_RETURN` commits, `VK_ESCAPE` cancels (`SLIT_GUI_CONSUMED`). Any key held with `SLIT_GUI_MOD_CTRL`, `_ALT` or `_WIN`, and every other key, gives `SLIT_GUI_PASS` |
| `slit_gui_uia_enable(w)` | Screen reader support (UI Automation, `uia` module). `slit_gui_create` and `slit_gui_attach` already call it; only a program built with `SLIT_GUI_NO_UIA` calls it itself, for the windows that need it. Each box is an element of its own: its kind, name, value and place, and what can be done to it (press, switch, select, set a value, open the list). `UIAutomationCore.dll`, `oleaut32.dll` and `ole32.dll` are loaded when a reader first asks; COM is then started on the thread of the window (single-threaded) if the program has not done it. The text of a `SLIT_GUI_EDIT_MASKED` box is never told. Calling it again does nothing |
| `slit_gui_hook_nav(w, key_mask)` | *(Optional M2 `hook` module)* Enable or disable the low-level navigation hook (`WH_KEYBOARD_LL`, RFC-0001 D7, off by default) for disjoint key groups `SLIT_GUI_HOOK_ARROWS` / `_PAGE` / `_ENTER_ESC` / `_TAB` / `_DIGITS`. Auto-installs while `w` is visible, ignores injected keys and Ctrl/Alt/Win chords, pairs key-up to consumed key-down, posts keys to `w`'s router, and unhooks automatically on hide/destroy/detach (`key_mask == 0` disables). Linked only when called |
| `slit_gui_native_attach(hwnd, d)` | *(Optional `native` module)* Make a window of ordinary Win32 controls follow light or dark in SlitGUI's colours, until it is destroyed. Call it once the controls exist; call it again to change the settings or to cover new controls. `d` may be `NULL`; it holds `theme`, `palette`, `flags` (`SLIT_GUI_NATIVE_TITLE`: the title bar only) and `changed`, called on attach and after each change with the colours, for Rich Edit and your own painting. Buttons, check boxes and combo boxes need common controls 6 in the manifest. A child window does not hear of system changes. Popup menus and message boxes stay light. |
| `slit_gui_native_look_now(theme, palette, out)` | *(Optional `native` module)* The colours now in force: `dark`, `back`, `field`, `raised`, `text`, `muted`, `line`. In high contrast `dark` is false and the colours are the system's. |
| `slit_gui_ask(owner, d)` | *(Optional `dialogs` module)* Show a modal question and return the index of the button chosen; -1 if it could not be shown or its owner was destroyed. `d` holds `title`, `text` (`\n` ends a line), `style` of the first line (`SLIT_GUI_ERROR` and `SLIT_GUI_WARN` also play Windows' sound), 1 to 4 `buttons` with their `count` (0: one `OK`), `def`, `cancel`, `theme`, `palette` and `width_dip`. `cancel` is what Esc and the close button choose; -1, or the same as `def`, and they do nothing. Never call it from `describe`. |
| `slit_gui_ask_text(owner, d, buf, cap, edit_flags)` | *(Optional `dialogs` module)* The same with one text box, filled from `buf`. `true` when `def` was chosen (Enter in the box too) and `buf` holds the text; otherwise `buf` is unchanged. `edit_flags`: 0 or `SLIT_GUI_EDIT_MASKED`. |
| `slit_gui_message(owner, title, text, style)` | `slit_gui_ask` with one `OK` button |
| `slit_gui_confirm(owner, title, text, yes, no)` | `slit_gui_ask` with your two labels; `true` for `yes`. Esc and the close button mean `no` |
| `slit_gui_ask_color(owner, d, rgb)` | *(Optional `color` module, with `dialogs`)* A modal colour chooser: ready colours, sliders for red, green and blue, and a box for `#rrggbb`. `d` as in `slit_gui_ask`. `true` when `def` was chosen and `*rgb` holds the colour; otherwise `*rgb` is unchanged. |
| `slit_gui_ask_font(owner, d, face, cap, points)` | *(Optional `font` module, with `dialogs`)* A modal font chooser: the installed faces, each in itself, a size and a sample. `face` (`cap` at least 32) and `points` (1 to 999) hold the font now. `true` when `def` was chosen and they hold the new one. Bold and italic are not asked. |
| `slit_gui_put_picture(w, box, p)` | *(Optional `picture` module)* `slit_gui_put` with a small square picture before the text, for text, `SLIT_GUI_B_PRESS` and `SLIT_GUI_TAB` boxes. `p` is one of: an icon resource (`module`, `res`), an icon handle (`icon`), or square pictures of premultiplied BGRA pixels (`px`, `size`), with `SLIT_GUI_PICTURE_MASK` drawn in the text's colour. `SLIT_GUI_E_SYSTEM`: the picture could not be loaded and the box is there without it. |
| `slit_gui_values_put(w, id, t, n, label_dip, user)` | *(Optional `values` module)* A row for each value of the table `t`, with `id` and its place in the table as `index` |
| `slit_gui_values_event(e, id, t, n, user)` | *(Optional `values` module)* Hands a row's event to the value's `set`; `true`: describe again. `false`: the event is not the table's, or is a colour's or a font's button, which the program answers |
| `slit_gui_values_save(t, n, path, user)` | *(Optional `values` module)* Writes `name = value` lines in UTF-8 and replaces the file whole or not at all; it is a new file, with the folder's access rules. Read-only values (`set` 0) are left out |
| `slit_gui_values_load(t, n, path, user)` | *(Optional `values` module)* Calls `set` for each line it understands. Unknown names are passed over. `SLIT_GUI_E_ARG`: a known name had a bad value, and the others are loaded; `SLIT_GUI_E_SYSTEM`: the file could not be read; `SLIT_GUI_E_FULL`: it is larger than 1 MB |
| `slit_gui_values_command(t, n, line, out, cap, user)` | *(Optional `values` module)* `name value` sets, `name` shows, an empty line shows all; the start of a name is enough if only one name has it. `out` gets the value now, or with `SLIT_GUI_E_ARG` the values allowed or the names that fit |
