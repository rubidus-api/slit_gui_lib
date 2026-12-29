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

## 창의 동작 방식: 두 단계 API 구성

SlitGUI는 **Win32 메시지 소유권**과 **UI 서술(`slit_gui_desc`)**을 나누며, 필요한 제어 수준에 따라
두 가지 방식으로 창을 열 수 있습니다:

1. **간편 경로 (`slit_gui_create_panel` / `slit_gui_create` + `slit_gui_run`)** — 대부분의 작은
   도구를 위한 문법 설탕입니다. 한 번의 호출로 내부 `"SlitGUI"` 창 클래스를 등록하고 DPI에 맞춰
   `HWND`를 생성·표시하며, `SLIT_GUI_QUIT_ON_CLOSE`로 창이 닫힐 때 메시지 루프를 끝내고
   `slit_gui_run()`이 표준 `GetMessageW` 루프를 돌립니다. `font_dip`, `SLIT_GUI_COMPACT`,
   `edit_lines`, `on_close` 같은 세세한 옵션만 추가하고 싶다면 `slit_gui_desc`에
   `SLIT_GUI_QUIT_ON_CLOSE`를 켜서 `slit_gui_create`에 바로 넘기면 됩니다.
2. **명시적 Win32 제어 (`slit_gui_attach` + `slit_gui_handle_msg`)** — 세심한 조율이 필요할 때
   사용합니다. 호출자가 직접 `WNDCLASSW`를 등록하고 `GWLP_USERDATA`에 앱 상태를 넣은 뒤(부착
   모드에서 SlitGUI는 `GWLP_USERDATA`를 건드리지 않습니다), `slit_gui_attach(hwnd, &desc, &win)`으로
   붙이고 `WndProc`에서 `slit_gui_handle_msg(win, h, m, wp, lp, &res)`로 라우팅합니다. SlitGUI가
   소비하지 않은 메시지는 `false`를 반환하므로 `WM_TIMER`, `WM_APP+N`, 자체 메뉴, `DefWindowProcW`로
   그대로 흐릅니다.

두 방식 모두 `describe(w, user)`는 텍스트 조각(`slit_gui_put`, `slit_gui_break`, `slit_gui_fill`,
`slit_gui_check`, `slit_gui_button`)을 나열하고, `on_event(w, event, user)`는 상태를 갱신한 뒤
다시 그릴지(`true`/`false`) 결정합니다. 최상위 `PANEL`, 부모 창 안의 `CHILD` 컨트롤 패널,
`POPUP`, `OVERLAY`는 모두 같은 Win32 `HWND`이며, 대칭인 `slit_gui_create_child`,
`slit_gui_create_popup`, `slit_gui_create_overlay` 래퍼는 5장에서 다룹니다.

![SlitGUI 각 래퍼가 감추고 자동화하는 3계층 창 아키텍처](../../figures/slit-layers-sugar-ko.svg)

| 계층 | 진입 함수 | 대신 감춰 주는 것 | 언제 선택하는가 |
|---|---|---|---|
| **2계층** | `slit_gui_create_{panel,child,popup,overlay}` + `slit_gui_run` | `slit_gui_desc` 조립, `SLIT_GUI_QUIT_ON_CLOSE`, `WNDCLASSW`, `CreateWindowExW`, DPI 크기, `WndProc`, 메시지 루프 | 대부분의 단독 도구, 분할 사이드바, 일반 팝업/오버레이 |
| **1계층** | `slit_gui_create` (+ `slit_gui_run`) | `WNDCLASSW`, `CreateWindowExW`, DPI 크기, 내부 `win_proc`, `Esc` 닫기 | `WndProc` 없이 `font_dip`, `SLIT_GUI_COMPACT`, `SLIT_GUI_UNOWNED`, `on_close`, `edit_lines` 등 세부 옵션 지정 시 |
| **0계층** | `slit_gui_attach` + `slit_gui_handle_msg` + `slit_gui_detach` | 아무것도 가리지 않음 — 호출자가 `HWND`·`GWLP_USERDATA`·`WndProc` 소유 | `WM_TIMER`, `WM_APP+N`, 자체 메뉴, 네이티브 컨트롤 혼합, 입력기/게스트 DLL 임베딩 시 |

![일반 Win32 앱과 SlitGUI 부착 앱의 메시지 흐름 비교](../../figures/msg-flow-compare-ko.svg)

![slit_gui_handle_msg 내부의 이벤트·서술·GDI 그리기 순환](../../figures/slit-event-cycle-ko.svg)

## 빠른 시작: 최소 독립 실행 프로그램 (`slit_gui_create_panel` + `slit_gui_run`)

대부분의 단순 도구는 단일 패널 하나와 종료 플래그만으로 충분합니다. [`src/slit_gui.h`](https://github.com/rubidus-api/slit_gui_lib/blob/main/src/slit_gui.h)의
문법 설탕 인라인 함수를 쓰면 `WNDCLASSW`나 `WndProc` 보일러플레이트 없이 곧바로 실행 프로그램을
만들 수 있습니다:

```c
#include "src/slit_gui.h"

static bool mute = false;

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"오디오", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_check(w, 1, L"소리 끄기", mute);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 2, L"닫기", SLIT_GUI_CANCEL);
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
    if (slit_gui_create_panel(L"SlitGUI 빠른 시작", describe, on_event, NULL,
                              320, 160, &win) != SLIT_GUI_OK) {
        return 1;
    }
    return slit_gui_run();
}
```

위 `wWinMain`의 두 줄은 투명하게 1계층/0계층으로 풀립니다. `slit_gui_create_panel`이
`SLIT_GUI_PANEL`과 `SLIT_GUI_QUIT_ON_CLOSE`를 채워 `slit_gui_create`를 부르고, `slit_gui_run()`은
창이 닫혀 `WM_DESTROY`가 `PostQuitMessage(0)`를 보낼 때까지 `GetMessageW` 루프를 돕니다.

## 1계층 예제: 세부 옵션을 지정하는 통합 팩토리 (`slit_gui_create`)

`WNDCLASSW`와 `WndProc`는 여전히 맡기되 글꼴 크기(`font_dip`), 컴팩트 간격(`SLIT_GUI_COMPACT`),
`on_close` 콜백, 편집 줄 수 등을 직접 고르고 싶다면 `slit_gui_desc`에 `SLIT_GUI_QUIT_ON_CLOSE`를
켜서 `slit_gui_create`를 호출합니다:

```c
#include "src/slit_gui.h"

typedef struct {
    wchar_t name[64];
    bool compact_note;
} factory_app;

static void describe(slit_gui_win *w, void *u) {
    factory_app *a = u;
    slit_gui_text(w, L"1계층: slit_gui_create", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_text(w, L"이름", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 1, 0, a->name, 64, 0);
    slit_gui_break(w);
    slit_gui_check(w, 2, L"확인 상태 유지", a->compact_note);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 3, L"적용", SLIT_GUI_DEFAULT);
    slit_gui_button(w, 4, L"닫기", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    factory_app *a = u;
    if (e->id == 1) return true;
    if (e->id == 2) { a->compact_note = e->value != 0; return true; }
    if (e->id == 3) {
        slit_gui_set_status(w, a->name[0] ? a->name : L"(이름 없음)");
        return false;
    }
    if (e->id == 4) { slit_gui_close(w); }
    return false;
}

static void on_close(slit_gui_win *w, void *u) {
    (void)w;
    factory_app *a = u;
    a->compact_note = false;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    factory_app app = { .name = L"Slit GUI Library", .compact_note = true };
    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL,
        .title = L"1계층 팩토리",
        .describe = describe,
        .on_event = on_event,
        .on_close = on_close,
        .user = &app,
        .flags = SLIT_GUI_COMPACT | SLIT_GUI_QUIT_ON_CLOSE,
        .font_dip = 14,
        .width_dip = 380,
        .height_dip = 180,
        .edit_lines = 1,
    };
    slit_gui_win *win = NULL;
    if (slit_gui_create(&desc, &win) != SLIT_GUI_OK) return 1;
    return slit_gui_run();
}
```

## 0계층 예제: 명시적 Win32 호스트 프로그램 (`wWinMain` + `WndProc`)

타이머, 커스텀 Win32 메시지, 자식 컨트롤, 또는 다른 창 안으로의 임베딩이 필요할 때는 아래와 같이
`slit_gui_attach` + `slit_gui_handle_msg` 모델로 내려와 세밀하게 제어합니다:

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
