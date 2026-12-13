# Build and Constraints

SlitGUI targets clean C23 compilation with GCC (`mingw-w64`) and Clang (`llvm-mingw`) for Windows
x64, x86, and arm64. MSVC is not a supported toolchain.

## Compiling and linking without a C runtime

To link standalone tiny binaries with no dependency on `msvcrt.dll` or Universal CRT:

1. Include freestanding `memset`, `memcpy`, and `memmove` implementations (`examples/nocrt.c`),
   compiled with `-fno-tree-loop-distribute-patterns` so the optimizer keeps them standalone.
2. Compile objects with `-std=c2x -Os -fno-stack-protector -fno-stack-check -ffunction-sections -fdata-sections`.
3. Link with `-nostdlib -e start -Wl,--subsystem,windows -Wl,--gc-sections -s` against only the
   four required system import libraries:

```sh
x86_64-w64-mingw32-gcc -std=c2x -Os -fno-stack-protector -fno-stack-check \
  -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns \
  -c src/core/*.c examples/nocrt.c examples/settings.c

x86_64-w64-mingw32-gcc -nostdlib -e start -Wl,--subsystem,windows \
  -Wl,--gc-sections -s -o settings.exe settings.o nocrt.o *.o \
  -lkernel32 -luser32 -lgdi32 -ladvapi32
```

Built this way, every example binary weighs roughly **44–49 KB** and imports strictly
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
  `-fsanitize=address,undefined`, verifies library `.text` size and line budgets via
  `tests/lib-check.sh`, and cross-compiles all 13 Windows x64 examples while asserting import-table
  and module-isolation checks (`tests/win/build.sh`).
- `sh scripts/dist.sh`: packages a release archive for Windows x64 under `dist/`.
