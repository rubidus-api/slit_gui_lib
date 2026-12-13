[한국어](README.ko.md) | **English** · [Pages](https://rubidus-api.github.io/slit_gui_lib/) · [Manual](https://rubidus-api.github.io/slit_gui_lib/en/manual/) · [PDF](https://rubidus-api.github.io/slit_gui_lib/download/slit-gui-manual-0.1.0-m1-en.pdf)

# SlitGUI

A minimal, very simple GUI library for Windows, in C23, built on one primitive: the text span.

![SlitGUI core controls](screenshots/comp-controls.png)

SlitGUI is for programs close to the system that talk to the user in a few words: input methods
(IMEs), the user-mode side of drivers, and very small tools, WinPE included.

## What it is

- **Everything is text.** A run of text with a behaviour is a button, a check box, a choice, a
  slider, a tab or a menu item. Its state is in the text as well as the colour: `[x]`, `< Dark >`,
  `50 %`.
- **Four things on screen:** text, fills, boxes and pictures. No bevels, no look-alikes of native
  controls.
- **Values are text.** The same value table feeds the settings window, a plain `name = value`
  file and typed commands.
- **Sizes in DIPs** (1/96 inch), scaled for each window's DPI.
- **Safe as a guest.** It can run inside another program's process (an IME), changes nothing
  process-wide, needs no C runtime and allocates nothing after a window is created.
- **Small.** Four system DLLs (kernel32, user32, gdi32, advapi32); everything else is optional.

## What it is not

Not a layout engine, a rich-text or chart widget set, a cross-platform toolkit, or a kernel-mode
library. It does not decode image files.

## Status

Preview of milestone M1: explicit Win32 window binding (`slit_gui_attach` / `slit_gui_handle_msg` /
`slit_gui_detach` plus `slit_gui_create` convenience wrapper for popups/overlays) and core boxes
(wrapping equal-height boxes, 4U tab-stop grid alignment, the bottom edit line, whole-line scrolling,
`PANEL` / `POPUP` / `OVERLAY`, `SLIT_GUI_TOUCH`) behind [`src/slit_gui.h`](src/slit_gui.h), with 14
CRT-free examples in [`examples/`](examples/) that double as tests. Full component guide, complete
`WndProc` + `wWinMain` / CRT-free `start` examples, and API documentation live in [`docs/manual/`](docs/manual/en/README.md), online at
[rubidus-api.github.io/slit_gui_lib/en/manual/](https://rubidus-api.github.io/slit_gui_lib/en/manual/),
and as a [PDF manual](https://rubidus-api.github.io/slit_gui_lib/download/slit-gui-manual-0.1.0-m1-en.pdf).
Lists, menus, values, dialogs, choosers and pictures come as modules later.

## Build and test

- `sh tests/run.sh` runs the host C tests (under ASan/UBSan), library size/budget checks, and the
  Windows x64 cross-compile + DLL import/isolation checks.
- `sh scripts/dist.sh` packages a Windows x64 build into `dist/`.

## Stack

C23, Win32 (GDI), built with gcc or clang (mingw-w64, llvm-mingw) for x64, x86 and arm64.
[MIT](LICENSE) license.
