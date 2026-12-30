# Build and Constraints

SlitGUI targets clean C23 compilation with GCC (`mingw-w64`) and Clang (`llvm-mingw`) for Windows
x64, x86, and arm64. MSVC is not a supported toolchain.

## Building standard `wWinMain` applications

For typical Windows executables using the standard C runtime and a `wWinMain` (or console `main`)
entry point, compile the core files and link with `-mwindows -municode`:

```sh
x86_64-w64-mingw32-gcc -std=c2x -Os -Wall -Wextra -Werror -mwindows -municode \
  -o app.exe app.c src/core/*.c -lkernel32 -luser32 -lgdi32 -ladvapi32
```

## Compiling and linking without a C runtime (`start`)

To link standalone tiny binaries with no dependency on `msvcrt.dll` or Universal CRT:

1. Use `void start(void)` calling `ExitProcess` instead of `wWinMain`.
2. Include freestanding `memset`, `memcpy`, and `memmove` implementations (`examples/nocrt.c`),
   compiled with `-fno-tree-loop-distribute-patterns` so the optimizer keeps them standalone.
3. Compile objects with `-std=c2x -Os -fno-stack-protector -fno-stack-check -ffunction-sections -fdata-sections`.
4. Link with `-nostdlib -e start -Wl,--subsystem,windows -Wl,--gc-sections -s` against only the
   four required system import libraries:

```c
#include "src/slit_gui.h"

static slit_gui_win *g_win;

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"CRT-free SlitGUI", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 1, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    if (e->id == 1) slit_gui_close(w);
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    LRESULT res = 0;
    if (g_win && slit_gui_handle_msg(g_win, h, m, wp, lp, &res)) return res;
    if (m == WM_CLOSE) { DestroyWindow(h); return 0; }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

void start(void) {
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitNoCrt" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SlitGUI No-CRT", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, 300, 180, NULL, NULL, inst, NULL);
    if (!hwnd) ExitProcess(1);

    slit_gui_desc desc = { .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event };
    if (slit_gui_attach(hwnd, &desc, &g_win) != SLIT_GUI_OK) { DestroyWindow(hwnd); ExitProcess(1); }
    ShowWindow(hwnd, SW_SHOW);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    ExitProcess((UINT)msg.wParam);
}
```

```sh
x86_64-w64-mingw32-gcc -std=c2x -Os -fno-stack-protector -fno-stack-check \
  -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns \
  -c src/core/*.c examples/nocrt.c app.c

x86_64-w64-mingw32-gcc -nostdlib -e start -Wl,--subsystem,windows \
  -Wl,--gc-sections -s -o app.exe app.o nocrt.o *.o \
  -lkernel32 -luser32 -lgdi32 -ladvapi32
```

Built this way, every example binary weighs roughly **80–100 KB** and imports strictly
`KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, and `ADVAPI32.dll`.

## Guest-DLL and embedding invariants

SlitGUI is engineered so it can run safely inside another program's process (such as a TSF text
service / IME DLL):

- **No process-wide side effects**: SlitGUI never alters process DPI awareness, locale, global window
  hooks, or COM initialization. Optional HiDPI helpers (`GetDpiForWindow`) are resolved dynamically.
- **No dynamic allocation after creation**: neither painting (`WM_PAINT`) nor event routing allocates
  on the heap.
- **Single-thread ownership**: every call on a `slit_gui_win *` (except `NULL` inspection) must
  run on the thread that created that window; cross-thread calls return `SLIT_GUI_E_THREAD`.
- **Module isolation**: dead-code elimination (`--gc-sections` over one object file per translation
  unit in static archives) prevents unused optional modules from pulling extra dependencies or code
  into core-only builds.

## Repository tests and packaging

From the repository root:

- `sh tests/run.sh`: builds and runs all platform-free host unit tests (`test_*.c`) under
  `-fsanitize=address,undefined`, checks the library's symbols and layers and tells its sizes via
  `tests/lib-check.sh`, and cross-compiles every Windows x64 example while asserting import-table
  and module-isolation checks (`tests/win/build.sh`).
- `sh scripts/dist.sh`: packages a release archive for Windows x64 under `dist/`.
