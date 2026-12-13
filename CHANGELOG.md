# Changelog

All notable changes to this project will be documented in this file.

This project follows Keep a Changelog.

## [Unreleased]

### Added

- The core (M1 preview): the public header `src/slit_gui.h`; boxes with press, toggle, pick
  (radio, choice, tab), range and edit behaviours, laid out as a flow that wraps or aligns to a
  `4U` tab-stop grid, with an edit line at the bottom, whole-line scrolling, `PANEL` / `POPUP` /
  `OVERLAY` windows, and `SLIT_GUI_TOUCH` sizing; Win32 GDI drawing; no C runtime.
- 13 CRT-free examples in `examples/` that double as integration tests (`hello`, `ime`, `settings`,
  `stress`, `tabs`, `filter`, `table`, `notepad`, `rk_ime_popups`, `rk_settings`, `rk_manager`,
  `rk_cleanup`, `longtext`).
- Host C unit tests (`tests/test_win_core.c`, plus `tests/run.sh` under ASan/UBSan) and
  `scripts/dist.sh` for a Windows x64 package.
- Bilingual developer manual (`docs/manual/en/`, `docs/manual/ko/`) with 14 live Windows 11
  component screenshots (`screenshots/`) and complete `wWinMain` / CRT-free `start` programs,
  published as both online web pages and printable EN/KO PDF editions on GitHub Pages.

### Changed

- Core state machine, bounds checking, and DPI/box layout hardened in `src/core/`.

### Deprecated

### Removed

### Fixed

- Preserved column alignment and overflow bounds across variable-width fonts and tab-stop grids.

### Security
