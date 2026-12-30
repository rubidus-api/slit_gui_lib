[한국어](README.ko.md) | **English** — **Slit GUI Library v0.0.22** — [Pages](https://rubidus-api.github.io/slit_gui_lib/) — [ZIP(Windows x64)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.22/slit_gui-0.0.22-win-x64.zip) · [PDF(en)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.22/slit-gui-manual-0.0.22-en.pdf) · [PDF(ko)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.22/slit-gui-manual-0.0.22-ko.pdf) · [HTML(en)](https://rubidus-api.github.io/slit_gui_lib/en/manual/)

# Slit GUI Library

<img src="docs/assets/icon.svg" alt="Slit GUI Library icon" width="128" height="128" align="right"> **A minimal GUI library for Windows, in C23, for programs close to the system that talk to the user in a few words: input methods (IMEs), the user-mode side of drivers and very small tools, WinPE included.** Everything on screen is built from one primitive, the text span; it needs no C runtime and four system DLLs.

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

## Download and install

The [release ZIP](https://github.com/rubidus-api/slit_gui_lib/releases/latest) for Windows x64 holds
`include/slit_gui.h`, `lib/libslit.a` (for mingw-w64 gcc or clang) and the examples, built and ready
to run. Or build from source: the library is the files in `src/core/`, compiled with your program.

## Quick start

A window with a heading, a check box and a Close button (`quick.c`, in the project root):

```c
#include "src/slit_gui.h"

static bool mute = false;

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Audio", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_check(w, 1, L"Mute output", mute);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 2, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    if (e->id == 1) {
        mute = e->value != 0;
        return true;
    }
    if (e->id == 2) {
        slit_gui_close(w);
    }
    return false;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    slit_gui_win *win = NULL;
    if (slit_gui_create_panel(L"SlitGUI Quick", describe, on_event, NULL,
                              320, 160, &win) != SLIT_GUI_OK) {
        return 1;
    }
    return slit_gui_run();
}
```

```sh
x86_64-w64-mingw32-gcc -std=c2x -Os -Wall -Wextra -Werror -mwindows -municode \
  -o quick.exe quick.c src/core/*.c -lkernel32 -luser32 -lgdi32 -ladvapi32
```

![The quick start window: Audio, Mute output, Close](screenshots/quick-start.png)

## Features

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

![Slit GUI Library core controls](screenshots/comp-controls.png)

## Stack

C23, Win32 (GDI), built with gcc or clang (mingw-w64, llvm-mingw).

## Non-goals

Not a layout engine, a rich-text or chart widget set, a cross-platform toolkit, or a kernel-mode
library. It does not decode image files.

## Status

A preview of milestone M1, the core: windows (`PANEL`, `CHILD`, `POPUP`, `OVERLAY`, or attached to
your own `WndProc`), the boxes (text, check, radio, choice, range, press, edit, tabs), the edit line,
whole-line scrolling, touch, light and dark palettes (`inanis`, `plain`,
`document`, `contrast`, `tile`, `catppuccin`, `gruvbox`),
`SLIT_GUI_EDIT_MASKED`, and the modules `capture`, `keys`, `hook` (navigation keys without the
focus), `uia` (screen readers), `native` (dark mode for ordinary Win32 windows) and `dialogs`
(message, question and text-input windows), `values` (settings from one table: rows, a file, typed
commands), `color` and `font` (choosers) and `picture` (small pictures before the text). The API may
still change before 1.0.

Tested: host unit tests under ASan/UBSan; Windows x64 builds (mingw-w64 gcc) with import and size
checks; every example in [`examples/`](examples/) runs as a test on Windows 11, pressing keys on
itself and comparing its events, as x64 and as x86 builds; the core's mouse input and DPI changes;
a display at 150 % and high contrast.
Not tested: arm64 builds, Windows 10 and older, real touch screens.

## Documentation

- Manual: [web (en)](https://rubidus-api.github.io/slit_gui_lib/en/manual/) ·
  [PDF (en)](https://github.com/rubidus-api/slit_gui_lib/releases/latest) · source in
  [`docs/manual/`](docs/manual/en/README.md): components, layout, windows, patterns, build, API
  reference.
- [`examples/`](examples/README.md): what each example shows.
- [CHANGELOG](CHANGELOG.md)

## Build

- `sh tests/run.sh` runs the host C tests (under ASan/UBSan), library checks (sizes, symbols, layers), and the
  Windows x64 cross-compile + DLL import/isolation checks.
- `sh scripts/dist.sh` packages a Windows x64 build into `dist/`.

Needs `x86_64-w64-mingw32-gcc` and a host C compiler; Python 3 for some checks.

## Copyright and license

Copyright (c) 2026 rubidus <rubidus [at] gmail.com>

MIT: use, copy, change and share it freely, keeping the notice. See [LICENSE](LICENSE).
Two palettes follow Catppuccin and Gruvbox: [THIRD-PARTY.md](THIRD-PARTY.md).
