# Examples

Each example is a small program on the public header (`src/slit_gui.h`) and also a test: run as
`example.exe auto <log>`, it presses real keys on itself (SendInput), logs every event, saves its
own shots beside the log, and closes. `tests/win/vmrun.sh` runs them on Windows and compares the
event lines with `expected/<name>.txt` (T008). `drive.h` holds the entry point (no C runtime) and
the auto mode.

| Example | Shows |
|---|---|
| `settings.c` | every core behaviour: check, radio, choice, range, one-line and multi-line edit, OK and Cancel, a wrapping note, the scroll bar |
| `candidates.c` | a Hanja candidate list: numbered boxes that wrap, pages of nine, page arrows, the Unicode glyph set |
| `palettes.c` | the design guide's palettes (inanis, plain, document, contrast, tile, catppuccin, gruvbox), light and dark, on a sample of every look role; a shot per look |
| `swatches.c` | a colour palette: swatch boxes with black or white text, a hex value typed in the edit line |
| `rows.c` | sixty rows with a switch each: whole-line scrolling, focus kept in view, boxes told apart by index |
| `popup.c` | an owned `POPUP` and `OVERLAY` shown at an anchor without stealing focus, plus owner-destruction cleanup |
| `tabs.c` | multi-page tabbed settings with `SLIT_GUI_TAB`, `SLIT_GUI_KEY`, `SLIT_GUI_ERROR`/`BOLD`, and dynamic `DISABLED` |
| `filter.c` | live-filtered checklist with `All`/`None`/`Clear` actions, right-aligned tags, and conditional `DEFAULT` |
| `table.c` | fixed-width multi-column service dashboard with ellipsis, `SWATCH` state pills, `CHOICE`, `RANGE`, and `PRESS` |
| `notepad.c` | line-numbered document viewer with programmatic `slit_gui_edit_open` and an 8-line multi-line edit area |
| `rk_ime_popups.c` | RubraKey IME shell: horizontal/vertical candidate `POPUP`, chip `OVERLAY`, code-point `POPUP`, and `SLIT_GUI_UNOWNED` |
| `rk_settings.c` | RubraKey settings shell: Input, Candidate, Hotkeys (key-capture shell), and Appearance tabs with Revert/Apply/Cancel |
| `rk_manager.c` | RubraKey management app shell: 5-item menu bar + drop-down `POPUP` with accelerators, `.jmt` multiline editor, and test `EDIT` |
| `rk_cleanup.c` | RubraKey cleanup tool shell: checklist, backup toggle, and Refresh/Clean/Close actions |
| `winapi_mix.c` | explicit host `WNDCLASSW` / `WndProc` with `GWLP_USERDATA`, `WM_TIMER`, `WM_APP+1`, `slit_gui_attach`, `slit_gui_handle_msg`, and `slit_gui_detach` |
| `native.c` | ordinary Win32 controls made dark with `slit_gui_native_attach` (`native.rc` and `native.manifest` ask for common controls 6) |
| `dialogs.c` | modal questions with `slit_gui_message`, `slit_gui_confirm`, `slit_gui_ask` and `slit_gui_ask_text`, in light and dark |
| `values.c` | a settings window from one table: rows, saving and loading, and a line to type `name value` |
| `choosers.c` | the colour and the font chooser, `slit_gui_ask_color` and `slit_gui_ask_font` |
| `pictures.c` | pictures before the text: pixels, a mask in the text's colour, icons of this program, of a DLL and of the system (`pictures.rc`) |

Build: `sh tests/win/build.sh` (into `build/win/`). Package: `sh scripts/dist.sh` (into `dist/`).
