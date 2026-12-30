# Changelog

All notable changes to this project will be documented in this file.

This project follows Keep a Changelog.

## [Unreleased]

## [0.0.22] - 2026-12-30

### Changed

- Screen readers get every control of a window as an element of its own, with its kind, name, value, state and place, in place of
  one line in English about the focused one. "Check box" and "checked" are now said in the user's language, and a change is
  told alone ("60%"). Programs change nothing; they grow by about 6 KB (x64).
- A screen reader, voice control or a test program can act on controls: press, switch, select, set a slider or a text, open and
  close a list. The program gets the same events as from the keyboard. Nothing can be done to a window under a dialog.

### Added

- `ERROR`, `WARN` and `SUCCESS` text that appears, and a new `slit_gui_set_status` text, are read at once.

### Fixed

- With a screen reader, the open list of a `CHOICE` was silent, the title and message of a dialog were not read, and a multi-line
  `EDIT` box had no name.
- "&" was lost from what a screen reader says ("R&D" as "RD"), and on the screen from the words in the open list of a `CHOICE`.
- "&" was drawn on a button, check box, radio button or tab that is `SLIT_GUI_DISABLED` ("&Save"). It is a mark there too.
- When a list or a dialog closed, a screen reader did not say where the focus was again.

## [0.0.21] - 2026-12-29

### Changed

- **Sources must change:** `slit_gui_choice`, `slit_gui_range`, `slit_gui_slider`, `slit_gui_edit`, `slit_gui_capture` and
  `slit_gui_keys` take a `name` after `id`: what a screen reader calls the box. Pass 0 where a label stands just before it.
- Screen reader support is on in every window, dialogs and choosers included; a program no longer calls
  `slit_gui_uia_enable`. Programs grow by about 6 KB; `SLIT_GUI_NO_UIA` before the header leaves it out.
- A screen reader hears the label of a slider and its text ("Volume, 60%"), not the text and the bare number.

### Added

- `name` in `slit_gui_box`, for a box whose text is not enough.
- A control that can take the focus and has no name is marked with a frame and a "?" on the screen.

### Fixed

- Reads of memory that is gone: `describe` could run after `on_close`; the hidden list of a `CHOICE` kept the texts of an older
  `describe`; a paint while an edit box closes used the old layout; the keyboard hook switched off inside `describe`.
- A DLL loaded again at the address of an unloaded one no longer gets the window procedure of the old one.
- A screen reader's name is read no further than the `cap` of a buffer without an end.
- A `CHOICE` in a `FOCUSABLE` popup opens its list without hiding the popup.
- The list of a `CHOICE` has room for long texts; before, 100 choices of 60 characters showed only 68.
- What is typed is not lost: when Windows cannot make the edit box at once, and when Enter comes while `describe` runs.
- A click that closes an edit box and brings up a dialog no longer leaves a button pressed.
- An edit box whose control becomes disabled is committed and closed; half a character at the limit is dropped.
- `slit_gui_show`, `slit_gui_show_at` and `slit_gui_edit_open` return `SLIT_GUI_E_STATE` while an edit box is being committed.
- `examples/drive.h` ran `on_close` twice.

## [0.0.20] - 2026-12-27

### Added

- Four palettes, each light and dark: `SLIT_GUI_PALETTE_CONTRAST` (high contrast without glare), `SLIT_GUI_PALETTE_TILE`
  (flat, one strong accent), `SLIT_GUI_PALETTE_CATPPUCCIN` and `SLIT_GUI_PALETTE_GRUVBOX`. `THIRD-PARTY.md` has the
  notices of the last two.

### Fixed

- The focus ring on the default button is seen in high contrast and in the `plain` palette; ring and button were one
  colour. The ring is now drawn inside the button in the colour of its text, also on a chosen tab in high contrast.
- A new `PANEL` on a monitor whose scale is not the system's has the client size it asked for (Windows 10 1607 and later).

## [0.0.19] - 2026-12-26

### Security

- `dwmapi.dll`, `shcore.dll` and `imm32.dll` are taken from the system folder only. Before, a file of that name
  beside the program would have been loaded.

### Fixed

- Crashes when the program lets go of a window in the middle of a call: `slit_gui_detach` while the list of a choice
  is open or closing, a window destroyed by a handler that `slit_gui_hide` reaches by moving the focus, and a window
  destroyed in the `changed` callback of the `native` module.
- A window is no longer blank when a buffer or a choice is longer than `text_units` allows for, or when a long text
  takes more lines than there was room for: what fits is shown.
- An edit box takes no more than its buffer holds; before, the rest was cut at the commit without a word.
- `slit_gui_edit_open` while another box is open commits that one first; its text was lost. On the box that is open
  it changes nothing.
- The program's buffer keeps its text if Windows cannot make the native edit box.
- If `describe` changes the list while the mouse button is down, the release no longer presses the box that is now
  at that place. A box of another kind that takes the id of the edited box closes the edit.
- A child window follows the DPI of its parent window when that moves to another monitor.
- A `describe` that lets messages run no longer mixes old and new boxes.
- A dialog ends at once when its owner is destroyed by a message from another thread. Dialogs with a text box or a
  list are at least 160 DIPs wide.
- The font chooser follows the small steps of a precise touchpad.
- A `KEYS` box with room for one more unit no longer keeps the second half of a character that needs two.
- The package's `README.txt` names the modules and every example; it still said that only the core was in it.

## [0.0.18] - 2026-12-26

### Changed

- A window remembers the width of each text it has measured, so an update with many boxes is much faster: one
  changed box among 5,000 in a small window took about 69 ms before, 2.4 ms now. A window takes 24 bytes more
  for each of `max_boxes`, up to twice that. Nothing looks different.
- Drawing is faster: about half the time for Latin text, about a quarter less for Korean, with the same pixels.

## [0.0.17] - 2026-12-25

### Added

- Optional `values` module (`src/mod/values.c`): one table of settings as rows in a window
  (`slit_gui_values_put`, `slit_gui_values_event`), as a UTF-8 text file (`slit_gui_values_save`,
  `slit_gui_values_load`) and as typed commands (`slit_gui_values_command`) (`examples/values.c`).
- Optional `color` and `font` modules (`slit_gui_ask_color`, `slit_gui_ask_font`): modal choosers in
  SlitGUI's look, in place of `ChooseColorW` and `ChooseFontW` (`examples/choosers.c`).
- Optional `picture` module (`slit_gui_put_picture`): a small picture before the text of a plain box, a
  button or a tab, from an icon or from pixels, also in the text's colour (`examples/pictures.c`).

### Changed

- `slit_gui_invalidate` no longer runs `describe` before it returns: many calls describe once, just
  before the next paint, or earlier if input or `slit_gui_box_rect` needs the new boxes. A hidden window
  is described when it is shown. A program that frees the data `describe` reads right after the call must
  now keep it. While an edit box is open, `describe` still runs at once.

## [0.0.16] - 2026-12-25

### Added

- Optional `dialogs` module (`src/mod/dialogs.c`): `slit_gui_message`, `slit_gui_confirm`,
  `slit_gui_ask` (1 to 4 buttons with your own words) and `slit_gui_ask_text` (one line or a
  password), modal windows in SlitGUI's look in place of `MessageBoxW` (`examples/dialogs.c`).

### Fixed

- High contrast: the text of the chosen tab, of a hovered or pressed button and of a hovered scroll
  arrow was in the window's text colour on the highlight and hard to read; a slider being dragged
  hid its value.

## [0.0.15] - 2026-12-25

### Added

- Optional `native` module (`src/mod/native.c`, `slit_gui_native_attach`, `slit_gui_native_look_now`):
  a window of ordinary Win32 controls follows the system's light or dark setting in SlitGUI's
  colours, also while open; high contrast keeps the system's colours; `SLIT_GUI_NATIVE_TITLE` for
  the title bar alone. Buttons, check boxes and combo boxes need common controls 6 in the
  program's manifest. Popup menus and message boxes stay light (`examples/native.c`).
- Optional M2 `hook` module (`src/mod/hook.c`, `slit_gui_hook_nav`, `SLIT_GUI_HOOK_*`,
  RFC-0001 D7): `WH_KEYBOARD_LL` navigation hook off by default, ignoring injected keys and
  Ctrl/Alt/Win chords, pairing key-up strictly to consumed key-down, posting to the window's
  UI-thread router, auto-unhooking on hide/destroy/detach, and 0-byte isolation when unused
  (`examples/rk_ime_popups.c` wired).
- Optional M2 `uia` module (`src/mod/uia.c`, `slit_gui_uia_enable`, RFC-0001 D12):
  single-provider `IRawElementProviderSimple` loaded on demand on first
  `WM_GETOBJECT(UiaRootObjectId)`, `SLIT_GUI_EDIT_MASKED` non-leakage + `IsPassword`, external
  refcounted lifetime with `UiaDisconnectProvider`, and 0-byte isolation when unused
  (`examples/rk_settings.c` wired).
- `slit_gui_slider(w, id, text, value, lo, hi, step, width_dip)` inline helper for
  `SLIT_GUI_B_RANGE`.

### Changed

- Unified `SLIT_GUI_B_RANGE` and `SLIT_GUI_B_METER` on one 2-color horizontal bar renderer
  (`paint_bar`, `slit__bar_fill_px`, `slit__bar_value_at`), replacing the 10-cell glyph gauge:
  fixed 1-line height, fixed `width` (default `12 * cell`, updated via `describe`),
  caller-supplied `text` (`NULL` = pure 2-color bar), pixel-proportional click/drag with
  overflow-safe `INT_MIN..INT_MAX` math, and a protruding vertical boundary marker bar on sliders.
  Examples `settings`, `palettes`, `rk_settings`, and `table` updated to pass formatted labels.
- The PDF manuals show the project icon on the cover; the web pages have a home button in the top
  bar and a larger icon on the home page.

## [0.0.14] - 2026-12-20

### Added

- `SLIT_GUI_EDIT_MASKED` (`8192`) box flag for single-line `SLIT_GUI_B_EDIT` password inputs: renders
  `•` (`U+2022`) bullets while keeping plain UTF-16 in `buf`, shows empty placeholders unmasked,
  uses native `ES_PASSWORD`, suppresses clipboard copy/cut (`Ctrl+C`, `Ctrl+X`, `WM_COPY`,
  `WM_CUT`), scrubs temporary copies, and returns `SLIT_GUI_E_ARG` with `SLIT_GUI_MULTILINE`.
- Palettes: `slit_gui_set_palette` and `slit_gui_desc.palette` choose `SLIT_GUI_PALETTE_INANIS`
  (default), `PLAIN` (black and white, high contrast) or `DOCUMENT` (neutral, for reading), each
  with a light and a dark theme; `slit_gui_set_theme` and Windows high contrast work on top.
  The values are generated from the workspace design guide. `examples/palettes.c` shows all six.

### Changed

- The READMEs follow the workspace's common outline: download, a quick start with its window,
  features, status (what is and is not tested), documentation, build, copyright and license.
- The large icon moved from `resources/slit_gui.svg` to `docs/assets/icon.svg`, the one file the
  READMEs and the web pages use.
- A click on another control while a text box is open commits the box and acts on that control in
  the same click (before, the first click only closed the box).

### Fixed

- A PANEL made by `slit_gui_create` shows its `.title` (the caption and taskbar name were empty).
- inanis success and warning colours now match the design guide (they had drifted), and an open
  edit box's background uses `bg` per the design guide (N-C3).
- The status line hides `Enter: edit` while an inline edit box is open.

## [0.0.13] - 2026-12-19

### Changed

- A text box opens for typing as soon as keyboard focus reaches it (`Tab`, arrows, `Alt+<key>`,
  or the window's first focus); `Enter`, `F2` or a click are needed only to reopen it after a
  commit or `Esc`. In an open one-line box `Up` / `Down` commit and move focus, like `Tab`.
  A multi-line box docked at the bottom opens only by `Enter`, `F2` or a click. Leaving a box by
  `Tab`, the arrows or a click elsewhere reports `SLIT_GUI_B_EDIT` only if the text changed
  (`Enter` always does). While a closed box has focus, the status line shows `Enter: edit`.
  `Ctrl+Tab` types a tab character in a multi-line box.

- Simpler icon: two wavefronts per slit (one at 16-32 px), no incoming light or fading; the
  wavefronts stop short of the slit wall with a gap, so the wall reads clearly.

### Added

- Optional M2 `keys` module (`src/mod/keys.c`, `656 B` `.text` at x64 `-Os`): `SLIT_GUI_B_KEYS`
  box (`slit_gui_keys`, `slit_gui_box.accept`, `SLIT_GUI_KEYS_UPPER`) for windows that never take
  focus, fed by the program's key sink through `slit_gui_feed_char` / `slit_gui_feed_key`
  (`SLIT_GUI_CONSUMED` / `SLIT_GUI_PASS`); events report change (`0`), Enter (`1`) and Esc (`2`).
- `examples/rk_ime_popups.c`: the code-point popup is a live `U+` `KEYS` box fed as an IME would.
- Icon SVGs in `resources/`: `slit_gui.svg` and pixel-fitted `slit_gui-16/20/24/32.svg`.

## [0.0.12] - 2026-12-16

### Added

- Optional M2 `capture` module (`src/mod/capture.c`, `1,712 B` `.text` at x64 `-Os`) behind a
  zero-overhead core plugin hook (`src/core/mod_api.h`, `slit__capture_ops`), adding
  `SLIT_GUI_B_CAPTURE`, `SLIT_GUI_MOD_*`, `SLIT_GUI_KEY_CODE`, `slit_gui_capture`, and
  `slit_gui_key_name` (unused binaries still link zero bytes of `src/mod/`).
- Wired `examples/rk_settings.c` Hotkeys tab (`단축키`) directly to live `slit_gui_capture`
  controls.

### Changed

- New icon: the double-slit experiment (two slits, crossing wavefronts and the computed bright and
  dark fringes), white on `#9b1b30`, fitted per size in `resources/slit_gui.ico` (16-256) and as SVG
  (`icon.svg` plus pixel-fitted 16/20/24/32 SVGs), drawn by `ops/scripts/make-icon.py`.

## [0.0.11] - 2026-12-15

### Added

- `SLIT_GUI_B_METER` behaviour and `slit_gui_meter` helper for read-only proportional progress and
  indeterminate busy bars (`max <= 0`) with auto-contrasted overlaid text.
- `SLIT_GUI_EDIT_LIVE` (`2048`) box flag for live `EN_CHANGE` notifications (`e->value = 1`) without
  recreating the native `EDIT` control or interrupting caret/IME composition.
- Empty `SLIT_GUI_B_EDIT` placeholder rendering (`box.text` in `SLIT_GUI_MUTED` when `buf[0] == 0`)
  and `SLIT_GUI_SUCCESS` / `SLIT_GUI_WARN` semantic styles.
- `tests/lib-check.sh` modular core/module budgets (`1-C`: core `<= 56 KiB` / `<= 4,200` lines, per
  module `<= 6 KiB`, RubraKey set `<= 68 KiB`) and `slit__edit_commit_if_gone` L3 unit test.

### Changed

- Rebranded `examples/settings.c` from `Jamotong` to `RubraKey` and updated `examples/filter.c` to
  demonstrate live filtering (`SLIT_GUI_EDIT_LIVE`), placeholder text, and `SLIT_GUI_B_METER`.
- Modernized `ops/CONTEXT.md`, `ops/BACKLOGS.md`, and `ops/MAP.md` (`sot-check` 0 findings) and
  refreshed official Windows 11 manual/README screenshots.

## [0.0.10] - 2026-12-14

### Added

- `slit_gui_theme` (`SLIT_GUI_THEME_SYSTEM`, `SLIT_GUI_THEME_LIGHT`, `SLIT_GUI_THEME_DARK`) and
  `slit_gui_set_theme(w, theme)` with runtime palette switching and optional `dwmapi.dll` dark
  titlebar support (`DwmSetWindowAttribute`), wired into `examples/rk_settings.c`.
- `SLIT_GUI_EDIT_DOCKED` (`1024`, box flag) and `SLIT_GUI_DOCKED_EDIT` (`1024`, window flag) for
  opt-in bottom-bar editing.

### Changed

- In-place editing over the clicked field is now the default for `SLIT_GUI_B_EDIT` controls across
  all windows while keeping opt-in bottom-bar editing intact.
- Label-less checkboxes (`TOGGLE` with no text, such as `examples/rows.c`) omit the link-style
  accent underline beneath the box glyph.

### Fixed

- Vertically centered single-line native `EDIT` child controls using `GetTextMetricsW` (`tmHeight`)
  and separated the docked bottom bar's calm bold left label (`BG2`) from the framed right
  `EDIT_BG` + `RING` input box.
- Corrected the DOS-era machine description in README and Pages background from 8-bit to 16-bit.

## [0.0.9] - 2026-12-14

### Added

- Horizontal arrow (`Left`/`Right`) focus navigation across buttons and controls (`RANGE`, `RADIO`,
  `TAB`, and `CHOICE` keep their value-stepping behavior), plus host `WndProc` message-hook
  passthrough for `PgUp`/`PgDn`/`Home`/`End` when no vertical scrollbar is active (demonstrated with
  `PgUp`/`PgDn`, `Enter`/`Space`, arrows, and `1`–`9` selection in `examples/candidates.c`).
- `slit_gui_show_at` support for `SLIT_GUI_CHILD` windows using parent client-pixel `RECT` anchors,
  used by `examples/rk_manager.c` so pull-down menus live inside the owner window, minimize/move with
  it, and close on outside click, resize/minimize, or `Esc`.
- Multiline editor header bar with `[✓]` commit and `[×]` cancel buttons, vertical height dragging
  on docked multiline bars, header drag-to-move and edge/corner resize grips on inline multiline
  editors, move/resize cursors, and automatic clamping inside parent bounds on resize.

### Changed

- Refreshed all 15 live Windows 11 manual/README screenshots with the updated in-window `CHILD`
  menu and multiline editor header UI.

## [0.0.8] - 2026-12-14

### Added

- In-place editing support via `SLIT_GUI_EDIT_INLINE` (`256`, box flag), `SLIT_GUI_INLINE_EDIT`
  (`512`, window flag), or `edit_lines == 0`, opening the native `EDIT` control directly over the
  clicked field without moving down to the bottom bar.
- `SLIT_GUI_EDIT_NOWRAP` (`512`, box flag) for multiline `EDIT` boxes: toggles word-wrap off and
  enables Win32 horizontal scrolling/scrollbar (`WS_HSCROLL | ES_AUTOHSCROLL`) live without losing
  unsaved text or caret selection.
- `Ctrl+A` select-all support (`EM_SETSEL(0, -1)`) inside native single-line and multiline `EDIT`
  controls.
- `examples/rk_manager.c` updated with in-place single-line/multiline editing, a working word-wrap
  toggle in both the `View` menu and panel, and box-anchored menu popups.

### Changed

- Refreshed all 15 live Windows 11 manual/README screenshots (and hardened `Capture-EditShot`
  foreground focus so active edit captures are unoccluded).

### Fixed

- Vertical clipping in the bottom edit bar and status line: inner vertical padding now uses the focus
  ring thickness (`edit_vpad`) rather than full horizontal `m.pad`, giving single-line controls and
  status labels full `line_h - 4 px` height.

## [0.0.7] - 2026-12-14

### Added

- Focus-preserving drag-to-move on non-interactive space of `SLIT_GUI_POPUP` windows.
- Clickable `×` close button, `SLIT_GUI_TIGHT` candidate strip, and `slit_gui_box_rect`-based
  below-button anchoring in `examples/popup.c` so `pop`, `overlay`, and `menu` never cover toggle
  buttons.

### Changed

- Default `TOGGLE` (`■`/`□`) and `RADIO` (`●`/`○`) indicators now use equal-width filled/hollow
  geometric shapes with accent/line indicator coloring and a subtle 1 px link-style accent underline
  on enabled items so clickability stays clear without heavy box chrome.

### Fixed

- Single 1 px `BG3` hairline dividers between framed `SLIT_GUI_POPUP` menu rows (eliminating 2 px
  doubled borders between stacked boxes), plus 1 px vertical inset at compact `line_h` 21–23 px.

## [0.0.6] - 2026-12-14

### Added

- `SLIT_GUI_TIGHT` window flag (`128`) for compact horizontal toolbars: omits `cell` width rounding
  and `4U` tab-stop snapping so adjacent controls pack by `gap` alone while retaining internal
  anti-jitter presizing.
- `SLIT_GUI_HIDDEN` window flag (`256`) so `SLIT_GUI_PANEL` and `SLIT_GUI_CHILD` windows stay hidden
  after `slit_gui_create` until caller preparation completes and `slit_gui_show` runs.
- `slit_gui_box_rect(w, id, index, &out_rect)` public helper (backed by `slit__panel_find_box_rect`)
  returning the viewport-clipped client-pixel `RECT` of a visible control for Win32 tooltips and
  anchors.

### Changed

- Default `TOGGLE` (`■`/`□`) and `RADIO` (`●`/`○`) indicators now use equal-width filled/hollow
  geometric shapes with accent/line indicator coloring and a subtle 1 px link-style accent underline
  on enabled items so clickability stays clear without heavy box chrome.

### Fixed

- Clamped vertical mouse-wheel scroll step to `min(visible, 3)` lines per notch so wrapped 1-row
  (`visible == 1`) toolbars step cleanly one row at a time.
- Clamped short vertical and horizontal scrollbar layouts when viewport size is smaller than two
  arrow buttons so up/down (or left/right) arrows split available space cleanly without overlapping
  or negative coordinates.

## [0.0.5] - 2026-12-14

### Added

- Built-in focusable drop-down list popup (`SLIT_GUI_POPUP | SLIT_GUI_FOCUSABLE`) for every
  `SLIT_GUI_CHOICE` selector: clicking the combo box or pressing `Space`, `Enter`, `F4`, or
  `Alt+Down` opens a keyboard-navigable list anchored to the control (`Left`/`Right` continue quick
  inline stepping).
- Outer viewport margins (`pad_x`, `pad_y`) and `slit__panel_box_rect` helper.
- Explicit box text alignment flags (`SLIT_GUI_ALIGN_LEFT = 32`, `SLIT_GUI_ALIGN_CENTER = 64`,
  `SLIT_GUI_ALIGN_RIGHT = 128`) and centered default text alignment for buttons (`PRESS`), `TAB`,
  `CHOICE`, and `SWATCH` pills.
- Interactive focusable popup flag `SLIT_GUI_FOCUSABLE = 64` (allows `SLIT_GUI_POPUP` pull-down
  menus to acquire focus on `slit_gui_show_at`, accept keyboard navigation, auto-hide on `Esc` or
  `WA_INACTIVE`, and return focus cleanly to the owner), plus 1 px outer `LINE` framing on `POPUP`s.
- Fixed `Toggle overlay` in `examples/popup.c` to hide on second click and added a `Menu...`
  (`SLIT_GUI_FOCUSABLE`) pull-down menu demo.

### Changed

- Zero-resource minimalist visual polish: vertical pill inset between stacked controls (`line_h >= 22`),
  1 px `LINE` borders on buttons/inputs/keycaps/combo boxes, bottom indicator bar on active tabs,
  hairline rule beneath headings, geometric downward caret (`▼`) on `CHOICE` boxes, and accent- vs
  muted-coloured equal-width `■`/`□` cells on `RANGE` sliders.
- Refined touch target metrics (`max(text_h + 6, 26)` DIP row height, `6` DIP gap, `22` DIP
  scrollbar) for cleaner minimal proportions.

## [0.0.4] - 2026-12-14

### Added

- Hover highlight state (`SLIT__ST_HOVER`) with subtle tint, 1 px line border, 2 px bottom accent
  underline, and scrollbar thumb/arrow hover emphasis tracked via `WM_MOUSEMOVE` +
  `TrackMouseEvent(TME_LEAVE)` + `WM_MOUSELEAVE` (repainting only on state transitions).
- Tactile press-and-release mouse state machine (`slit__panel_down`, `slit__panel_move`,
  `slit__panel_up`, `slit__panel_cancel_press`) with capture, depressed selection fill, accent
  border, 1 px text offset, release-outside cancellation, and smooth pointer dragging on
  `SLIT_GUI_B_RANGE` sliders.
- On-demand `Alt` access keys (`&X` explicit mnemonics on focusable boxes, `&&` escaped literals,
  plain `SLIT_GUI_B_NONE` `&` preservation, and sequential `1..9`, `0`, `A..Z` auto-assignment)
  with high-contrast `SLIT__FONT_KEY` badges and `&` mnemonic underlines displayed only while
  `Alt` is held (`WM_SYSKEYDOWN`/`WM_SYSKEYUP`/`WM_KILLFOCUS`).
- Horizontal scrollbar support (`slit__hscrollbar`, `SLIT_GUI_NO_WRAP = 32`, natural overflow from
  wide fixed-width boxes, mutual V+H corner junction, `Shift + mouse wheel`, `WM_MOUSEHWHEEL`,
  and 2D vertical + horizontal reveal in `slit__panel_reveal`).

### Changed

- Replaced scrollbar text arrow glyphs (`^` / `v`) with DPI-scaled geometric rectangles and
  stepped-pixel arrow triangles painted via `port->fill`, using zero extra GDI objects or runtime
  allocations.

## [0.0.3] - 2026-12-14

### Changed

- Distinct visual cue for active bottom edit mode: added `SLIT__C_EDIT_BG` (warm cream in light
  theme, elevated warm tone in dark theme, matching `WM_CTLCOLOREDIT`), painted the focus ring
  around `edit_area` while editing, elevated the edit prompt label to full foreground colour, and
  added a 1px top divider line on the idle status bar.

## [0.0.2] - 2026-12-13

### Added

- Unified Win32 `HWND` window-role model: added `SLIT_GUI_CHILD` (`WS_CHILD | WS_TABSTOP`,
  default `edit_lines = 0`, `WM_GETDLGCODE` support, `Esc` passed to parent, positioned via parent
  `MoveWindow`/`SetWindowPos`) alongside `PANEL`, `POPUP`, and `OVERLAY`.
- Opt-in window flag `SLIT_GUI_QUIT_ON_CLOSE` plus symmetric 4-role inline syntactic sugar helpers
  `slit_gui_create_panel`, `slit_gui_create_child`, `slit_gui_create_popup`,
  `slit_gui_create_overlay`, and `slit_gui_run` in `src/slit_gui.h`, while preserving the raw
  `slit_gui_attach` + `slit_gui_handle_msg` + `slit_gui_detach` layer for full Win32 control.
- Bilingual architecture SVG diagrams (`slit-layers-sugar-{en,ko}.svg` and
  `slit-hwnd-roles-{en,ko}.svg`) in `docs/manual/figures/` and expanded Chapters 1 and 5
  (`01-start-here.md`, `05-windows-and-popups.md`) with 22 compilable single-file C23 examples
  spanning Layer 2 inline sugar, Layer 1 `slit_gui_create`, and Layer 0 `slit_gui_attach` (both
  top-level and `WS_CHILD` controls).

### Changed

- Harmonized project headings and top-bar title style (`Slit GUI Library`) and updated release
  download links to match the `gates_gui_lib` layout.

## [0.0.1] - 2026-12-13

### Added

- The core (M1 preview): the public header `src/slit_gui.h`; boxes with press, toggle, pick
  (radio, choice, tab), range and edit behaviours, laid out as a flow that wraps or aligns to a
  `4U` tab-stop grid, with an edit line at the bottom, whole-line scrolling, `PANEL` / `POPUP` /
  `OVERLAY` windows, and `SLIT_GUI_TOUCH` sizing; Win32 GDI drawing; no C runtime.
- 14 CRT-free examples in `examples/` that double as integration tests (`settings`, `candidates`,
  `swatches`, `rows`, `popup`, `tabs`, `filter`, `table`, `notepad`, `rk_ime_popups`,
  `rk_settings`, `rk_manager`, `rk_cleanup`, `winapi_mix`).
- Explicit Win32 host-binding API (`slit_gui_attach`, `slit_gui_handle_msg`, `slit_gui_detach`) so
  callers own `HWND`, `WndProc`, `GWLP_USERDATA`, `WM_TIMER`, and message loops directly alongside
  `slit_gui_create` for borderless `POPUP`/`OVERLAY` windows; verified by `examples/winapi_mix.c`.
- Host C unit tests (`tests/test_win_core.c`, plus `tests/run.sh` under ASan/UBSan) and
  `scripts/dist.sh` for a Windows x64 package.
- Bilingual developer manual (`docs/manual/en/`, `docs/manual/ko/`) with 15 live Windows 11
  component screenshots (`screenshots/`), bilingual SVG message-flow diagrams (`docs/manual/figures/`),
  and complete `WndProc` + `wWinMain` / CRT-free `start` programs, published as both online web
  pages and printable EN/KO PDF editions on GitHub Pages.
- Added the `Background` / `배경` section to `README.md`, `README.ko.md`, and the GitHub Pages
  landing pages explaining the purpose, anti-bloat design, DOS-era tactile philosophy, and
  mobile Remote Desktop usability.

### Changed

- Core state machine, bounds checking, and DPI/box layout hardened in `src/core/`.

### Deprecated

### Removed

### Changed

- Default `TOGGLE` (`■`/`□`) and `RADIO` (`●`/`○`) indicators now use equal-width filled/hollow
  geometric shapes with accent/line indicator coloring and a subtle 1 px link-style accent underline
  on enabled items so clickability stays clear without heavy box chrome.

### Fixed

- Preserved column alignment and overflow bounds across variable-width fonts and tab-stop grids.

### Security
