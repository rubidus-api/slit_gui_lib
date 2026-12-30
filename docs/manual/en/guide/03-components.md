# Components

Every visible element in the core is emitted with `slit_gui_put` (or one of the inline helpers in
`src/slit_gui.h`). A `slit_gui_box` describes its text, optional style, flags, behaviour, and
value.

![All core behaviours and styles in one window](../../../../screenshots/comp-controls.png)

## Plain text and visual styles (`SLIT_GUI_B_NONE`)

Plain text has `behaviour = SLIT_GUI_B_NONE` (the zero default). It renders without a focus stop and
communicates structure through seven styles combined optionally with `SLIT_GUI_BOLD`:

| Style constant | Appearance | Typical use |
|---|---|---|
| `SLIT_GUI_NORMAL` | Standard foreground colour | Field labels, body text |
| `SLIT_GUI_MUTED` | Subdued secondary colour | Hints, counts, placeholders, wrapping notes |
| `SLIT_GUI_HEADING` | Emphasized section header | Group titles |
| `SLIT_GUI_ERROR` | Danger / alert colour | Validation messages, checksum mismatch |
| `SLIT_GUI_KEY` | Keycap / badge emphasis | Shortcut hints, line numbers, tags |
| `SLIT_GUI_SUCCESS` | Accessible green status colour | Up-to-date status, completed meter fill |
| `SLIT_GUI_WARN` | Accessible amber warning colour | Update notices, caution badges |
| `... \| SLIT_GUI_BOLD` | Bold font variant | Emphasized status or errors |

```c
slit_gui_text(w, L"Endpoint", SLIT_GUI_HEADING);
slit_gui_text(w, L"Port must be 1..65535", SLIT_GUI_ERROR | SLIT_GUI_BOLD);
slit_gui_text(w, L"Ctrl+S", SLIT_GUI_KEY);
```

## Buttons (`SLIT_GUI_B_PRESS`)

A press box triggers a single `SLIT_GUI_B_PRESS` event when activated with `Space`, `Enter`, or a
mouse click. Three optional `flags` tailor button roles:

- `SLIT_GUI_DEFAULT`: filled with the accent colour; also triggered by pressing `Enter` when no
  text edit is open and another non-edit box is not capturing `Enter`.
- `SLIT_GUI_CANCEL`: triggered by pressing `Esc` from anywhere in the window (except while cancelling
  an open edit session, which first cancels the edit).
- `SLIT_GUI_DISABLED`: renders dimmed and is skipped by keyboard focus and pointer clicks.

```c
slit_gui_button(w, 22, L"Apply", SLIT_GUI_DEFAULT | (valid ? 0u : SLIT_GUI_DISABLED));
slit_gui_button(w, 30, L"Close", SLIT_GUI_CANCEL);
```

## Check boxes (`SLIT_GUI_B_TOGGLE`)

A toggle displays a fixed-width geometric indicator before its label (`□` / `■` by default, or
`☐` / `☑` with `SLIT_GUI_UNICODE_GLYPHS`) and a subtle 1 px accent underline beneath enabled
labeled spans to signal clickability (standalone label-less checkboxes omit the underline).
Activating it flips `value` between `0` and `1` and delivers `e->value` to `on_event`.

```c
slit_gui_check(w, 10, L"Start automatically", app->autostart);
```

## Pickers (`SLIT_GUI_B_PICK`): Radio, Choice, and Tab

`SLIT_GUI_B_PICK` covers three mutually exclusive selection patterns via `form`:

- **Radio (`SLIT_GUI_RADIO`)**: renders equal-width circle glyphs (`●` / `○`) with a subtle
  link-style accent underline on enabled options sharing the same `group`. `Left`/`Right` arrow keys
  move between choices in the row, and activating one sets its `value` to `1`.
- **Choice (`SLIT_GUI_CHOICE`)**: renders an outlined inline dropdown selector displaying the
  active string and a downward caret (`▼`) over an array of strings (`min`..`max`). Clicking it
  or pressing `Space`, `Enter`, `F4`, or `Alt+Down` opens a focusable drop-down list popup aligned
  underneath (`Up`/`Down`/`Enter`/`Esc`), while `Left`/`Right` step values directly without
  opening the list.
- **Tab (`SLIT_GUI_TAB`)**: renders horizontal page tabs sharing a `group`; the active tab shows a
  bold title, selected surface tint, and crisp bottom accent bar.

![Multi-page tabs, inline error style, key badges, and disabled Default button](../../../../screenshots/comp-tabs.png)

```c
slit_gui_tab(w, 1, 1, L"General", tab == 0);
slit_gui_tab(w, 2, 1, L"Network", tab == 1);
slit_gui_break(w);

slit_gui_radio(w, 2, 1, L"Left hand", hand == 2);
slit_gui_radio(w, 3, 1, L"Right hand", hand == 3);

slit_gui_choice(w, 11, 0, themes, 3, theme_idx);
```

## Text alignment inside boxes (`SLIT_GUI_ALIGN_*`)

By default, clickable **action-style controls** (`SLIT_GUI_B_PRESS` buttons, `SLIT_GUI_TAB`,
`SLIT_GUI_CHOICE`, and `SLIT_GUI_SWATCH` pills) center their text horizontally, while prose and
form-row items (`SLIT_GUI_B_NONE`, `TOGGLE`, `RADIO`, `RANGE`, `EDIT`) align left. Override any box
explicitly with one of `SLIT_GUI_ALIGN_LEFT`, `SLIT_GUI_ALIGN_CENTER`, or `SLIT_GUI_ALIGN_RIGHT`
in `box.flags` (especially useful for left-aligned menu rows inside pull-down popups or right-aligned
numeric columns).

## Numeric range slider (`SLIT_GUI_B_RANGE`) and progress meter (`SLIT_GUI_B_METER`)

`SLIT_GUI_B_RANGE` (interactive slider) and `SLIT_GUI_B_METER` (read-only progress bar) share one
2-color horizontal bar renderer at a fixed 1-line height and fixed `width` (updated on the next
`describe`; never auto-expands; defaults to `12 * cell` when `width == 0`).

- **Text**: supplied explicitly by the caller via `box.text` (`NULL` draws a pure 2-color bar).
  Text colour flips automatically across the fill boundary using a clipped dual-pass redraw.
- **Interactive slider (`SLIT_GUI_B_RANGE` / `slit_gui_slider`)**: focusable and adjustable with
  `Left`/`Right`, `PgUp`/`PgDn`, `Home`/`End`, pixel-proportional clicks, or smooth dragging in
  increments of `step`. Drawn with a vertical boundary marker bar protruding slightly above and
  below the bar track (staying inside the 1-line row) so it reads clearly as draggable.
- **Read-only meter (`SLIT_GUI_B_METER` / `slit_gui_meter`)**: skipped by Tab/focus; pass
  `max <= 0` for an indeterminate busy segment.
- **Colors**: `ACCENT` by default, or `SLIT_GUI_SUCCESS`, `SLIT_GUI_WARN`, `SLIT_GUI_ERROR`, or
  `SLIT_GUI_SWATCH`.

```c
slit_gui_text(w, L"Volume", SLIT_GUI_NORMAL);
slit_gui_slider(w, 5, 0, L"50%", volume, 0, 100, 10, 160);

slit_gui_put(w, &(slit_gui_box){
    .text = L"42%  2.4 / 5.7 MB", .len = -1, .behaviour = SLIT_GUI_B_METER,
    .style = SLIT_GUI_SUCCESS, .value = 42, .max = 100, .width = 160
});
```

## Colour swatches (`SLIT_GUI_SWATCH`)

Setting `SLIT_GUI_SWATCH` in `box.flags` fills the box background with `box.swatch` (`COLORREF`) and
automatically switches the foreground text to black or white based on relative luminance so labels
always stay legible. Swatches work both on plain read-only state badges (`SLIT_GUI_B_NONE`) and on
clickable buttons (`SLIT_GUI_B_PRESS`).

![Colour swatches demonstrating automatic black and white text contrast](../../../../screenshots/comp-swatches.png)

## Small pictures before the text (`slit_gui_put_picture`)

The optional `picture` module puts one square picture, 16 DIPs wide, before the text of a plain box, a
button or a tab. Call it in place of `slit_gui_put`:

```c
slit_gui_picture open = { .res = MAKEINTRESOURCEW(IDI_OPEN) };      /* an icon of this program */
slit_gui_put_picture(w, &(slit_gui_box){ .id = ID_OPEN, .text = L"Open", .len = -1,
                                         .behaviour = SLIT_GUI_B_PRESS }, &open);
```

- **An icon resource** (`module`, `res`) is loaded at the size needed, so an icon with several sizes
  stays sharp at every scale. **An icon handle** (`icon`) holds one size, which Windows stretches.
- **Pixels** (`px`, `size`) are square, 32-bit, premultiplied BGRA, from the top row down. Give 16, 24
  and 32 px for 100, 150 and 200 %. With `SLIT_GUI_PICTURE_MASK` only the alpha counts and the picture
  takes the text's colour, so it follows light, dark, high contrast and disabled boxes.
- SlitGUI decodes no image files. A box with a picture stays on one line and ends in dots if it is too
  long. Give a button some text: a picture alone tells a screen reader nothing.

## Names for screen readers

Every window tells screen readers what is in it: each box with its kind, name and value, in the user's language where
Windows has words for it ("check box", "checked"). A reader, or a program for voice control or tests, can also press, switch
and set the boxes; your program gets the same events as from the keyboard. A text in `SLIT_GUI_ERROR`, `_WARN` or `_SUCCESS`
that appears, and a new `slit_gui_set_status` text, are read at once.

A box is called by the first of these that it has:

1. `name` in `slit_gui_box`, or the `name` argument of `slit_gui_choice`, `_range`, `_slider`, `_edit`, `_capture` and `_keys`;
2. a label (plain text, not a heading) put just before it, a fill between them allowed; not for a button;
3. its own text. For a button, a check box, a radio button and a tab this comes before the label.

```c
slit_gui_text(w, L"Volume", SLIT_GUI_NORMAL);
slit_gui_slider(w, 5, 0, L"50%", volume, 0, 100, 10, 160);           /* 0: the label is its name */
slit_gui_choice(w, 6, L"Filter", filters, 3, filter);                /* no label: the name is needed */
slit_gui_put(w, &(slit_gui_box){ .id = 7, .text = L"\x00D7", .len = 1, .name = L"Close", .behaviour = SLIT_GUI_B_PRESS });
```

A control that can take the focus and has none of them is drawn with a frame and a "?" in the danger colour, so you see
it the first time you run the program. It still works. Give a name to text that says little by itself, such as "X" or
"50%" without a label: SlitGUI can see that a name is there, not that it is a good one.

Give every control its own pair of `id` and `index`. Two controls with the same pair are one to a screen reader: moving from
the first to the second says nothing.

A program that must do without screen reader support, such as a tool for a recovery system, defines `SLIT_GUI_NO_UIA`
before it includes `slit_gui.h`. That saves about 13 KB. Windows of `slit_gui_ask` and the choosers keep it.

## Hover, press feedback, keyboard & `Alt` access keys

Interactive controls provide immediate tactile feedback under both pointer and keyboard navigation
with zero dynamic allocation:

- **Pointer hover and press**: moving across any enabled box applies a subtle tint, crisp 1 px
  frame, and a 2 px bottom accent bar. Pressing the left mouse button captures the pointer, fills
  with the selection colour and accent ring, and shifts the label downward by 1 px; releasing
  outside cancels safely, while `RANGE` bars smoothly drag across cells.
- **Geometric vs alternate Unicode glyphs**: by default, check boxes (`■` / `□`), radio buttons
  (`●` / `○`), and `RANGE` bars (`■` / `□`) all use equal-width filled and hollow geometric shapes
  while `CHOICE` labels stay plain (`< >`). Setting `SLIT_GUI_UNICODE_GLYPHS` in `slit_gui_desc.flags`
  switches toggles, radios, and pickers to alternate symbols (`☑`/`☐`, `◉`, `◀`, `▶`).
- **On-demand `Alt` access keys**: hold `Alt` (outside an active bottom edit box) to reveal
  high-contrast single-character badges (`SLIT_GUI_KEY` font) on every visible focusable control
  and underline any explicit `&` mnemonic. Prefix `&` in interactive labels (for example `L"&Apply"`)
  to claim a custom key; write `&&` for a literal `&`; remaining controls automatically receive
  sequential `1..9`, `0`, `A..Z` keys. Plain `SLIT_GUI_B_NONE` text never parses `&` so literal text
  such as `"R&D"` stays untouched.

![Candidate picker using SLIT_GUI_UNICODE_GLYPHS and compact layout](../../../../screenshots/comp-candidates.png)

Summary of keyboard interaction when no edit session is active:

| Key | Action |
|---|---|
| `Tab` / `Shift+Tab` | Move focus to the next / previous enabled control (wrapping, scrolling into view in 2D); landing on an `EDIT` box opens it for typing (not a docked multi-line one) |
| `Alt` (hold) | Show access-key badges (`1..9`, `0`, `A..Z`, `&X`) and underline explicit `&` mnemonics |
| `Alt+<0..9 / A..Z>` | Jump focus directly to the matching control and scroll it into view |
| `Up` / `Down` | Move focus to the previous / next control (in an open one-line `EDIT`: commit, then move) |
| `Left` / `Right` | Adjust `RANGE`, cycle `CHOICE`, or switch `RADIO` / `TAB` |
| `Space` | Activate `PRESS`, flip `TOGGLE`, cycle `CHOICE`, or select `RADIO`/`TAB` |
| `Enter` | Reopen a focused, closed `EDIT`, activate focused control, or trigger `DEFAULT` |
| `F2` | Open the focused `EDIT` box for typing |
| `PgUp` / `PgDn` / `Ctrl+Home` / `Ctrl+End` | Scroll vertically by page or jump to top/bottom |
| `Esc` | Trigger `CANCEL` button if present, otherwise close the window |

## Complete component showcase (`WndProc` + `wWinMain`)

The full program below combines every core behaviour (`PRESS`, `TOGGLE`, `RADIO`, `CHOICE`, `TAB`,
`RANGE`, `EDIT`), every text style (`NORMAL`, `MUTED`, `HEADING`, `ERROR | BOLD`, `KEY`), a colour
swatch (`SLIT_GUI_SWATCH`), and `DEFAULT` / `CANCEL` / `DISABLED` button flags bound inside an
explicit Win32 `WndProc`:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    int tab;
    bool mute;
    int hand;
    int layout;
    int volume;
    wchar_t name[64];
} showcase_app;

static const wchar_t *const layouts[] = { L"2-set", L"3-set", L"390" };

static void describe(slit_gui_win *w, void *u) {
    showcase_app *a = u;
    slit_gui_tab(w, 1, 1, L"Controls", a->tab == 0);
    slit_gui_tab(w, 2, 1, L"Validation", a->tab == 1);
    slit_gui_break(w);

    if (a->tab == 0) {
        slit_gui_text(w, L"Core Controls", SLIT_GUI_HEADING); slit_gui_break(w);
        slit_gui_check(w, 10, L"Mute sound", a->mute); slit_gui_break(w);
        slit_gui_radio(w, 11, 2, L"Left hand", a->hand == 0);
        slit_gui_radio(w, 12, 2, L"Right hand", a->hand == 1); slit_gui_break(w);
        slit_gui_text(w, L"Layout", SLIT_GUI_NORMAL);
        slit_gui_choice(w, 13, 0, layouts, 3, a->layout); slit_gui_break(w);
        slit_gui_text(w, L"Volume", SLIT_GUI_NORMAL);
        slit_gui_range(w, 14, 0, a->volume, 0, 100, 10); slit_gui_break(w);
        slit_gui_text(w, L"Accent", SLIT_GUI_NORMAL);
        slit_gui_put(w, &(slit_gui_box){ .text = L"#9B1B30", .len = -1, .style = SLIT_GUI_KEY,
                                         .flags = SLIT_GUI_SWATCH, .swatch = RGB(155, 27, 48) });
        slit_gui_break(w);
    } else {
        bool valid = a->name[0] != 0;
        slit_gui_text(w, L"Name", SLIT_GUI_NORMAL);
        slit_gui_edit(w, 20, 0, a->name, 64, 0); slit_gui_break(w);
        if (!valid) slit_gui_text(w, L"Name cannot be empty", SLIT_GUI_ERROR | SLIT_GUI_BOLD);
        else slit_gui_text(w, L"Press Enter on OK to apply", SLIT_GUI_MUTED);
        slit_gui_break(w);
    }

    slit_gui_fill(w);
    slit_gui_button(w, 30, L"OK", SLIT_GUI_DEFAULT | (a->name[0] ? 0u : SLIT_GUI_DISABLED));
    slit_gui_button(w, 31, L"Cancel", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    showcase_app *a = u;
    switch (e->id) {
    case 1: a->tab = 0; return true;
    case 2: a->tab = 1; return true;
    case 10: a->mute = e->value != 0; return true;
    case 11: a->hand = 0; return true;
    case 12: a->hand = 1; return true;
    case 13: a->layout = e->value; return true;
    case 14: a->volume = e->value; return true;
    case 20: return true;
    case 30: case 31: slit_gui_close(w); return false;
    }
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    showcase_app *a = (showcase_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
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
    showcase_app app = { .volume = 50, .name = L"SlitGUI" };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitCompDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 380, 280 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Component Showcase", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event,
        .user = &app, .flags = SLIT_GUI_UNICODE_GLYPHS,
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
