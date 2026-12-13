# 창, 팝업, 오버레이

SlitGUI는 하나의 등록된 Win32 창 클래스에서 세 종류의 창을 제공합니다:

- **`SLIT_GUI_PANEL`**: 제목 표시줄과 최소화/닫기 버튼이 있는 일반 최상위 창입니다.
  `slit_gui_create` 직후 바로 보이며, `SLIT_GUI_COMPACT`를 주지 않으면 터치 친화 간격을 씁니다.
- **`SLIT_GUI_POPUP`**: 테두리 없이 항상 위에 뜨지만 포커스를 훔치지 않는(`WS_EX_NOACTIVATE`)
  창입니다. 후보창, 드롭다운 메뉴, 코드 포인트 창에 쓰며, 처음에는 숨겨져 있고 컴팩트 간격이
  기본입니다.
- **`SLIT_GUI_OVERLAY`**: 포커스를 훔치지 않을 뿐 아니라 마우스 클릭도 뒤 창으로 통과시키는
  (`WS_EX_TRANSPARENT`) 오버레이 창입니다. 조합 칩이나 수동 배지에 적합합니다.

![소유 패널 위에 포커스를 훔치지 않고 뜬 POPUP과 click-through OVERLAY](../../../../screenshots/comp-popup-overlay.png)

## 기준 위치에 띄우기 (`slit_gui_show_at`)

`SLIT_GUI_PANEL`과 달리 `SLIT_GUI_POPUP`과 `SLIT_GUI_OVERLAY`는 `width_dip == 0` 또는
`height_dip == 0`이면 나열된 상자 크기에 딱 맞게 자동으로 창 크기를 맞춥니다.

화면 픽셀 좌표계의 기준 `RECT`(예: 캐럿 위치 사각형이나 `GetWindowRect`로 구한 메뉴 버튼 영역)를
`slit_gui_show_at(w, anchor)`에 넘기세요:

```c
RECT r;
GetWindowRect(slit_gui_hwnd(owner_win), &r);
RECT anchor = { r.left + 12, r.top + 36, r.left + 120, r.top + 60 };
slit_gui_show_at(popup_win, anchor);
```

SlitGUI는 기준 사각형 바로 옆에 창을 배치하고, 화면 가장자리에서도 잘리지 않도록 가장 가까운 모니터의
작업 영역 안으로 위치를 자동 보정합니다. `POPUP`과 `OVERLAY` 모두 현재 활성 창의 포커스를 빼앗지
않습니다.

## 보이기, 숨기기, 가시성, 무효화

타자마다 창을 파괴하고 다시 만들지 않으려면 다음 수명 함수를 쓰세요:

- `slit_gui_show(w)` / `slit_gui_hide(w)`: 파괴하지 않고 마지막 위치에 보이거나 숨깁니다.
- `slit_gui_visible(w)`: 현재 보이는 상태인지 안전하게 확인합니다(`NULL`이면 `false`).
- `slit_gui_invalidate(w)`: 외부 상태(후보 페이지 번호나 칩 글자 등)가 바뀌었을 때 `describe`와
  다시 그리기를 요청합니다.
- `slit_gui_close(w)`: 창을 파괴하고 `on_close`를 호출합니다.

![IME 후보 POPUP, 조합 칩 OVERLAY, 코드 포인트 POPUP 구성 예제](../../../../screenshots/app-ime-popups.png)

## 소유 창 관계와 `SLIT_GUI_UNOWNED`

기본적으로 `SLIT_GUI_POPUP`과 `SLIT_GUI_OVERLAY`는 `NULL`이 아닌 `desc.owner`(`HWND`)를 요구합니다.
소유 창이 지정된 팝업은 작업 표시줄에 별도 단추가 생기지 않으며, 소유 창이 닫힐 때 함께 정리됩니다.

입력기(IME)의 후보창처럼 다른 응용 프로그램 창 위에서 동작하는 전역 표시 도우미는 `owner = NULL`과
함께 **`SLIT_GUI_UNOWNED`** 플래그를 설정해야 합니다. `SLIT_GUI_UNOWNED` 없이 `owner == NULL`인
`POPUP`/`OVERLAY`를 만들면 `SLIT_GUI_E_ARG`를 반환합니다.

## 완전한 소유 창 + 팝업 + 오버레이 프로그램 (`WndProc` + `wWinMain`)

주 `SLIT_GUI_PANEL`은 명시적 `WndProc`에서 `slit_gui_attach`로 붙이고, 테두리 없이 포커스를
훔치지 않는 `SLIT_GUI_POPUP`과 click-through `SLIT_GUI_OVERLAY`는 확장 스타일(`WS_EX_NOACTIVATE`
/ `WS_EX_TRANSPARENT`)과 자동 크기 맞춤을 처리하는 편의 래퍼 `slit_gui_create`로 생성합니다:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    slit_gui_win *pop;
    slit_gui_win *ov;
} popup_app;

static void describe_pop(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"1 후보 가", SLIT_GUI_NORMAL);
    slit_gui_text(w, L"2 후보 나", SLIT_GUI_NORMAL);
}

static void describe_ov(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"한", SLIT_GUI_HEADING);
}

static void describe_main(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"비활성 보조 창", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_button(w, 1, L"팝업 토글", 0);
    slit_gui_button(w, 2, L"오버레이 토글", 0); slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 3, L"닫기", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    popup_app *a = u;
    RECT r;
    GetWindowRect(slit_gui_hwnd(w), &r);
    if (e->id == 1) {
        if (!a->pop) {
            slit_gui_desc dp = { .kind = SLIT_GUI_POPUP, .owner = slit_gui_hwnd(w),
                                 .describe = describe_pop };
            if (slit_gui_create(&dp, &a->pop) != SLIT_GUI_OK) return false;
        }
        if (slit_gui_visible(a->pop)) slit_gui_hide(a->pop);
        else slit_gui_show_at(a->pop, (RECT){ r.left + 12, r.top + 48, r.left + 180, r.top + 72 });
    } else if (e->id == 2) {
        if (!a->ov) {
            slit_gui_desc dov = { .kind = SLIT_GUI_OVERLAY, .owner = slit_gui_hwnd(w),
                                  .describe = describe_ov };
            if (slit_gui_create(&dov, &a->ov) != SLIT_GUI_OK) return false;
        }
        if (slit_gui_visible(a->ov)) slit_gui_hide(a->ov);
        else slit_gui_show_at(a->ov, (RECT){ r.left + 200, r.top + 48, r.left + 280, r.top + 72 });
    } else if (e->id == 3) {
        slit_gui_close(w);
    }
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    popup_app *a = (popup_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    LRESULT res = 0;
    if (a && a->ui && slit_gui_handle_msg(a->ui, h, m, wp, lp, &res)) return res;
    if (m == WM_CLOSE) { DestroyWindow(h); return 0; }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)cmd;
    popup_app app = { 0 };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitPopupDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 340, 170 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"팝업과 오버레이", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = { .kind = SLIT_GUI_PANEL, .describe = describe_main, .on_event = on_event, .user = &app };
    if (slit_gui_attach(hwnd, &desc, &app.ui) != SLIT_GUI_OK) { DestroyWindow(hwnd); return 1; }
    ShowWindow(hwnd, show);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
```
