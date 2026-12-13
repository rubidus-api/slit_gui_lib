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
