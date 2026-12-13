# Changelog

All notable changes to this project will be documented in this file.

This project follows Keep a Changelog.

## [Unreleased]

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

### Fixed

- Preserved column alignment and overflow bounds across variable-width fonts and tab-stop grids.

### Security
