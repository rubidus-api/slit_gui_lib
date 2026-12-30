# 빌드와 제약 사항

SlitGUI는 Windows x64, x86, arm64용 GCC(`mingw-w64`) 및 Clang(`llvm-mingw`) C23 빌드를 지원합니다.
MSVC는 지원 대상에서 제외합니다.

## 일반 `wWinMain` 프로그램 빌드하기

표준 C 런타임과 `wWinMain`(또는 콘솔 `main`) 진입점을 쓰는 일반적인 Windows 실행 파일은
`-mwindows -municode` 옵션으로 코어 파일과 함께 링크합니다:

```sh
x86_64-w64-mingw32-gcc -std=c2x -Os -Wall -Wextra -Werror -mwindows -municode \
  -o app.exe app.c src/core/*.c -lkernel32 -luser32 -lgdi32 -ladvapi32
```

## C 런타임 없이 컴파일·링크하기 (`start`)

`msvcrt.dll`이나 Universal CRT 의존성이 전혀 없는 소형 단독 실행 파일을 만들려면:

1. `wWinMain` 대신 `ExitProcess`로 끝나는 `void start(void)` 진입점을 씁니다.
2. 독립형 `memset`, `memcpy`, `memmove` 구현(`examples/nocrt.c`)을 포함하고
   `-fno-tree-loop-distribute-patterns` 옵션으로 컴파일해 자기 참조 호출 변환을 막습니다.
3. `-std=c2x -Os -fno-stack-protector -fno-stack-check -ffunction-sections -fdata-sections`로
   오브젝트를 컴파일합니다.
4. `-nostdlib -e start -Wl,--subsystem,windows -Wl,--gc-sections -s`로 필수 시스템 라이브러리 네
   개만 링크합니다:

```c
#include "src/slit_gui.h"

static slit_gui_win *g_win;

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"무 CRT SlitGUI", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 1, L"닫기", SLIT_GUI_CANCEL);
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
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SlitGUI 무 CRT", style,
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

이 방식으로 빌드한 각 예제 실행 파일은 약 **80~100 KB** 크기이며 임포트 DLL도 `KERNEL32.dll`,
`USER32.dll`, `GDI32.dll`, `ADVAPI32.dll` 네 개뿐입니다.

## 게스트 DLL 안전 불변식

SlitGUI는 TSF 텍스트 서비스(IME DLL)처럼 다른 프로그램 프로세스 안에서도 안전하게 동작하도록
설계했습니다:

- **프로세스 전역 상태 변경 금지**: DPI 인식 모드, 로캘, 전역 훅, COM 초기화를 건드리지 않습니다.
  고DPI API(`GetDpiForWindow`) 등은 필요 시 동적으로 조회합니다.
- **생성 이후 동적 할당 금지**: 그리기(`WM_PAINT`)와 입력 처리 경로에서 힙 할당을 하지 않습니다.
- **단일 스레드 소유권**: `slit_gui_win *`에 대한 모든 호출(`NULL` 점검 제외)은 창을 생성한
  스레드에서 실행해야 하며, 다른 스레드에서 부르면 `SLIT_GUI_E_THREAD`를 반환합니다.
- **모듈 격리**: 정적 아카이브에 번역 단위당 오브젝트 파일 하나로 넣고 `--gc-sections`로 링크해,
  코어만 쓰는 빌드에 미사용 모듈 코드나 외부 DLL 의존이 섞이지 않습니다.

## 저장소 시험과 패키징

저장소 루트에서 실행합니다:

- `sh tests/run.sh`: 플랫폼 독립 호스트 단위 시험(`test_*.c`)을 `-fsanitize=address,undefined`
  아래 실행하고, `tests/lib-check.sh`로 심벌과 계층을 검사하고 코드 크기를 알려 주며, `tests/win/build.sh`로
  모든 Windows x64 예제를 크로스 빌드해 DLL 임포트와 모듈 격리를 검증합니다.
- `sh scripts/dist.sh`: Windows x64용 패키지를 `dist/`에 묶습니다.
