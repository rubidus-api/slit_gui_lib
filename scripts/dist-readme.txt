SlitGUI @VERSION@ for Windows x64 (a preview: the core and all optional modules)

include/slit_gui.h   the public header
lib/libslit.a        the core and the modules (mingw-w64 gcc or clang); links kernel32, user32, gdi32, advapi32
examples/            examples that are also tests; each .exe runs as is
resources/           the icon that examples/pictures.rc uses

Modules, all in lib/libslit.a; one is linked only when the program calls it:

  capture           a box that takes a key combination
  keys              a box fed with keys, for a window that never takes the focus
  hook              navigation keys for a popup that is not active
  uia               the focused box told to screen readers (in every program, unless SLIT_GUI_NO_UIA)
  native            dark mode for ordinary Win32 controls
  dialogs           message, question and text input windows
  values            a table of settings: rows, a text file, typed commands
  color             a colour chooser
  font              a font chooser
  picture           a small picture before a box's text

Examples:

  settings.exe      every core behaviour: check, radio, choice, range, one-line and multi-line edit
  candidates.exe    a Hanja candidate list as flowing boxes, pages of nine
  swatches.exe      a colour palette; a hex value typed in an edit box
  rows.exe          sixty rows with a switch each; scrolling by whole lines
  popup.exe         owned POPUP and OVERLAY shown at an anchor without stealing focus
  tabs.exe          multi-page tabs with port validation, ERROR/KEY styles and disabled state
  filter.exe        live-filtered checklist with All/None/Clear and conditional Apply
  table.exe         fixed-width multi-column service dashboard with SWATCH pills and sliders
  notepad.exe       line-numbered document viewer with programmatic 8-line multiline edit
  rk_ime_popups.exe RubraKey IME shell: candidate POPUP, chip OVERLAY, code POPUP, UNOWNED
  rk_settings.exe   RubraKey settings shell: Input, Candidate, Hotkeys, Appearance tabs
  rk_manager.exe    RubraKey manager shell: menu bar + drop-down POPUP, .jmt editor, test EDIT
  rk_cleanup.exe    RubraKey cleanup tool shell: item checklist, backup toggle, Clean/Close
  winapi_mix.exe    Host WndProc mixing WM_TIMER, WM_APP+1, GWLP_USERDATA, and slit_gui_attach
  native.exe        ordinary Win32 controls in dark mode with slit_gui_native_attach
  palettes.exe      the seven palettes, light and dark, on every look role
  dialogs.exe       modal messages, questions and text input, light and dark
  values.exe        a settings window from one table: rows, save and load, typed commands
  choosers.exe      the colour chooser and the font chooser
  pictures.exe      pictures before the text: pixels, a mask, icons

Keys: Tab and Shift+Tab, Up and Down move; Space acts; Left and Right change a value; Enter or F2
opens a text box in its place, Enter (Ctrl+Enter for several lines) commits,
Esc cancels; Esc elsewhere runs Cancel or closes the window. The wheel and PgUp/PgDn scroll.

"example.exe auto <log>" makes an example press keys on itself and log its events (run it in an
interactive session and do not touch the keyboard meanwhile); examples/expected/ holds the
events it should log.

Build an example without a C runtime:
  x86_64-w64-mingw32-gcc -std=c2x -Os -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns \
    -nostdlib -e start -Wl,--subsystem,windows -Wl,--gc-sections -s -o settings.exe \
    examples/settings.c examples/nocrt.c lib/libslit.a -lkernel32 -luser32 -lgdi32 -ladvapi32

pictures.c and native.c also have a resource file: run x86_64-w64-mingw32-windres on the .rc file inside
examples/ and add the object to the command.

Not in this preview: list and menu modules.
MIT license (LICENSE); two palettes follow others' work (THIRD-PARTY.md).
