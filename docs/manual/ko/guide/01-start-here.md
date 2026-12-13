# 시작하기

SlitGUI는 C23과 순수 Win32 GDI로 만든 아주 작고 단순한 Windows용 GUI 라이브러리입니다. 입력기(IME),
드라이버의 사용자 영역 도구, WinPE 유틸리티처럼 시스템 가까이에 놓여 크기가 작고 가벼워야 하는
프로그램에 맞추어 설계했습니다.

SlitGUI는 Win32 메시지 루프를 블랙박스 안에 숨기지 않고 명시적 합성 모델을 따릅니다. **호출자가
직접 `HWND`, `WndProc`, `GetMessageW` 루프를 만들고 소유하며**, `slit_gui_attach`로 창에 붙이고
`WndProc` 안에서 `slit_gui_handle_msg`로 메시지를 라우팅합니다. 모든 그리기·입력·DPI 메시지가
사용자 코드 위를 투명하게 지나가므로 `WM_TIMER`, `WM_APP`, 자체 메뉴, 자식 컨트롤, 커스텀 GDI
그리기를 라이브러리와 충돌 없이 섞어 쓸 수 있습니다.

![표준 SlitGUI 패널에 그려진 코어 컨트롤](../../../../screenshots/comp-controls.png)

## 창의 동작 방식

SlitGUI 창은 **Win32 메시지 소유권(`WndProc`)**과 **UI 서술(`slit_gui_desc`)**을 명확히 나눕니다:

1. **호출자가 Win32 창을 소유**: `WNDCLASSW`를 등록하고 `GWLP_USERDATA`에 애플리케이션 포인터를
   넣은 뒤(부착 모드에서 SlitGUI는 `GWLP_USERDATA`를 전혀 건드리지 않습니다), `CreateWindowExW`로
   창을 만들고 `slit_gui_attach(hwnd, &desc, &win)`을 호출합니다.
2. **`WndProc`에서 명시적 라우팅**: 메시지가 들어오면 `slit_gui_handle_msg(win, h, m, wp, lp, &res)`를
   부릅니다. SlitGUI가 소비한 메시지(`WM_PAINT`, `WM_LBUTTONDOWN`, 처리된 `WM_KEYDOWN` 등)면
   `res`를 돌려주고, 나머지는 `false`를 반환하므로 사용자 코드나 `DefWindowProcW`로 자연스럽게
   흘려보냅니다.
3. **서술과 이벤트**: `slit_gui_desc`의 `describe(w, user)`는 텍스트 조각을 나열하고,
   `on_event(w, event, user)`는 상태를 갱신한 뒤 화면을 다시 그릴지(`true`/`false`) 결정합니다.

후보 `POPUP`이나 click-through `OVERLAY`처럼 테두리 없는 보조 창에는 작은 편의 래퍼인
`slit_gui_create`도 함께 쓸 수 있습니다(5장 참조).

![일반 Win32 앱과 SlitGUI 부착 앱의 메시지 흐름 비교](../../figures/msg-flow-compare-ko.svg)

![slit_gui_handle_msg 내부의 이벤트·서술·GDI 그리기 순환](../../figures/slit-event-cycle-ko.svg)

## 완전한 최소 프로그램 (`wWinMain` + `WndProc`)

공개 헤더는 [`src/slit_gui.h`](https://github.com/rubidus-api/slit_gui_lib/blob/main/src/slit_gui.h) 하나입니다. 아래 코드는 `RegisterClassW`, `CreateWindowExW`, `slit_gui_attach`, `GetMessageW`, 그리고 `slit_gui_handle_msg`를 부르는 `WndProc`까지 Win32 전체 흐름이 그대로 드러난 단일 C23 프로그램입니다:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    bool mute;
} app_state;

static void describe(slit_gui_win *w, void *u) {
    app_state *a = u;
    slit_gui_text(w, L"오디오", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_check(w, 1, L"소리 끄기", a->mute);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 2, L"닫기", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    app_state *a = u;
    if (e->id == 1) {
        a->mute = e->value != 0;
        return true;
    }
    if (e->id == 2) {
        slit_gui_close(w);
    }
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    app_state *a = (app_state *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }

    LRESULT res = 0;
    if (a && a->ui && slit_gui_handle_msg(a->ui, h, m, wp, lp, &res)) {
        return res;
    }
    if (m == WM_CLOSE) {
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev;
    (void)cmd;

    app_state app = { 0 };
    WNDCLASSW wc = {
        .lpfnWndProc = wnd_proc,
        .hInstance = inst,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = L"SlitStartDemo",
    };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 320, 160 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SlitGUI 최소 예제", style,
                                CW_USEDEFAULT, CW_USEDEFAULT,
                                rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL,
        .describe = describe,
        .on_event = on_event,
        .user = &app,
    };
    if (slit_gui_attach(hwnd, &desc, &app.ui) != SLIT_GUI_OK) {
        DestroyWindow(hwnd);
        return 1;
    }
    ShowWindow(hwnd, show);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
```

창이 파괴될 때 `WM_NCDESTROY`가 `slit_gui_handle_msg`를 지나가면 부착된 `slit_gui_win` 자원이 자동
해제되며, 그 전에 미리 떼어 내려면 `slit_gui_detach`를 호출할 수 있습니다. 콘솔 `int main(void)`
진입점에서도 본문은 동일하며, C 런타임 없는 `void start(void)` 예제는 7장에서 다룹니다.

## DIP 단위와 창별 DPI

`slit_gui_desc`와 `slit_gui_box`의 모든 크기(`width_dip`, `height_dip`, `font_dip`, `box.width`)는
장치 독립적 픽셀(DIP, 1/96인치) 단위입니다. 호스트 창 크기나 팝업 기준 사각형을 픽셀로 변환할 때는
`slit_gui_px(w, dip)`를 씁니다.

SlitGUI는 `SetProcessDpiAwarenessContext`처럼 프로세스 전체 설정을 바꾸는 함수를 절대 호출하지
않습니다. 따라서 IME처럼 다른 응용 프로그램 프로세스 안에서 로드되어도 호스트를 건드리지 않습니다.

## 식별자와 포커스 유지

상호작용이 가능한 조각은 `id`와 선택적 `index`를 갖습니다. `describe`가 다시 호출되어 상자 배치가
바뀌더라도 SlitGUI는 이전 포커스를 `(id, index)` 쌍으로 찾아 유지합니다. 일반 텍스트(`SLIT_GUI_B_NONE`)는
`id`와 `index`를 `0`으로 두며 키보드 탭 이동에서 건너뜁니다.
