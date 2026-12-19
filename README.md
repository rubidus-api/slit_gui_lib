[한국어](README.ko.md) | **English** — **Slit GUI Library v0.0.13** — [Pages](https://rubidus-api.github.io/slit_gui_lib/) — [ZIP(Windows x64)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.13/slit_gui-0.0.13-win-x64.zip) · [PDF(en)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.13/slit-gui-manual-0.0.13-en.pdf) · [PDF(ko)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.13/slit-gui-manual-0.0.13-ko.pdf) · [HTML(en)](https://rubidus-api.github.io/slit_gui_lib/en/manual/)

# Slit GUI Library

A minimal, very simple GUI library for Windows, in C23, built on one primitive: the text span.
Version **0.0.13**.

![Slit GUI Library core controls](screenshots/comp-controls.png)

SlitGUI is for programs close to the system that talk to the user in a few words: input methods
(IMEs), the user-mode side of drivers, and very small tools, WinPE included.

## Background

SlitGUI is a library for building lightweight, fast Windows GUI programs with a tiny footprint.
Many practical utilities need nothing more than a handful of buttons, a few option toggles, short
text messages, or one or two edit controls to do their job. SlitGUI makes such programs simple and
safe to write — and when building small Windows tools with AI, it removes an entire layer of UI
layout and boilerplate.

As hardware has grown faster, it has become common to treat GUI resources as free — even shipping
simple utilities as JavaScript web apps bundled with Electron or Chromium. At global scale, that
adds up to an enormous waste of memory, energy, and hardware. Lightweight native programs that run
smoothly on modest or sluggish PCs let people get far more done on the machines they already have.

In the DOS era, 16-bit machines running around 8 MHz handled demanding professional work every day.
Once you know a tool, crisp and predictable tactile feel under your hands matters far more than
visual ornament. SlitGUI strips away heavy widget hierarchies and decorative chrome, using a uniform
flow of equal-height text spans over Win32 GDI to keep every interaction immediate and consistent.

SlitGUI exists alongside [gates](https://github.com/rubidus-api/gates_gui_lib) specifically to make
very small, straightforward tools even easier to build. Its uniform rows, predictable targets, and
consistent text-first controls are also designed to feel the same everywhere — letting you operate a
PC quickly and effortlessly even over Remote Desktop on a cramped smartphone touchscreen.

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

Preview of milestone M1: both symmetric standalone/child wrappers (`slit_gui_create_panel`,
`slit_gui_create_child`, `slit_gui_create_popup`, `slit_gui_create_overlay`, `slit_gui_create`,
and `slit_gui_run` with opt-in `SLIT_GUI_QUIT_ON_CLOSE`) and explicit Win32 window binding
(`slit_gui_attach` / `slit_gui_handle_msg` / `slit_gui_detach`), together with core boxes
(wrapping equal-height boxes, 4U tab-stop grid alignment, the bottom edit line, whole-line scrolling,
`PANEL` / `CHILD` / `POPUP` / `OVERLAY`, `SLIT_GUI_TOUCH`) behind [`src/slit_gui.h`](src/slit_gui.h), with 14
CRT-free examples in [`examples/`](examples/) that double as tests. Full component guide, complete
`WndProc` + `wWinMain` / CRT-free `start` examples, and API documentation live in [`docs/manual/`](docs/manual/en/README.md), online at
[rubidus-api.github.io/slit_gui_lib/en/manual/](https://rubidus-api.github.io/slit_gui_lib/en/manual/),
and as a [PDF manual](https://rubidus-api.github.io/slit_gui_lib/download/slit-gui-manual-0.0.13-en.pdf).
Lists, menus, values, dialogs, choosers and pictures come as modules later.

## Build and test

- `sh tests/run.sh` runs the host C tests (under ASan/UBSan), library size/budget checks, and the
  Windows x64 cross-compile + DLL import/isolation checks.
- `sh scripts/dist.sh` packages a Windows x64 build into `dist/`.

## Stack

C23, Win32 (GDI), built with gcc or clang (mingw-w64, llvm-mingw) for x64, x86 and arm64.
[MIT](LICENSE) license.
