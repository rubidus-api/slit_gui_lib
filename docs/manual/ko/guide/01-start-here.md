# 시작하기

SlitGUI는 C23과 순수 Win32 GDI로 만든 아주 작고 단순한 Windows용 GUI 라이브러리입니다. 입력기(IME),
드라이버의 사용자 영역 도구, WinPE 유틸리티처럼 시스템 가까이에 놓여 크기가 작고 가벼워야 하는
프로그램에 맞추어 설계했습니다.

무거운 위젯 트리나 네이티브 컨트롤 계층 대신, 창 하나 위에 **텍스트**, **채움**, **박스**, **그림** 네
가지만 그립니다. 코어의 모든 상호작용 컨트롤은 단순히 동작(behaviour)이 붙은 텍스트 조각입니다.

![표준 SlitGUI 패널에 그려진 코어 컨트롤](../../../../screenshots/comp-controls.png)

## 창의 동작 방식

SlitGUI 창은 `slit_gui_desc`의 콜백으로 구동되는 즉각 서술(immediate description) 모델을 씁니다.

1. `describe(w, user)`는 `slit_gui_put`, `slit_gui_break`, `slit_gui_fill` 및 `slit_gui_check`,
   `slit_gui_button` 같은 한 줄 편의 함수로 창의 현재 내용을 위에서 아래로 나열합니다. 이 안에서
   프로그램 상태를 바꾸거나 창을 열고 닫아서는 안 됩니다.
2. `on_event(w, event, user)`는 사용자 입력(`PRESS`, `TOGGLE`, `PICK`, `RANGE`, `EDIT`)을 받아
   응용 프로그램 상태를 갱신한 뒤, 화면을 다시 그려야 하면 `true`를 돌려주고 상태 줄이나 다른 창만
   고쳤다면 `false`를 돌려줍니다.
3. `on_close(w, user)`는 창이 닫힌 뒤 호출됩니다. 주 창에서는 보통 `PostQuitMessage`를 부릅니다.

표준 Win32 메시지 루프(`GetMessageW`, `TranslateMessage`, `DispatchMessageW`) 위에서 돌므로
키보드 이동, 마우스 입력, DPI 변경이 백그라운드 스레드나 폴링 없이 자연스럽게 동작합니다.

## 완전한 최소 프로그램 (`wWinMain`)

공개 헤더는 [`src/slit_gui.h`](https://github.com/rubidus-api/slit_gui_lib/blob/main/src/slit_gui.h) 하나입니다. 모든 호출은 `slit_gui_win` 포인터 하나를 통해 이루어지며, 창을 만든 스레드에서만 호출해야 합니다. 아래는 `#include`부터 `wWinMain`과 메시지 루프까지 곧바로 컴파일해 실행할 수 있는 전체 C23 Win32 코드입니다(콘솔 `int main(void)`에서도 본문은 동일하며, C 런타임 없는 `void start(void)` 진입점은 7장에서 다룹니다):

```c
#include "src/slit_gui.h"

typedef struct {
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

static void on_close(slit_gui_win *w, void *u) {
    (void)w;
    (void)u;
    PostQuitMessage(0);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst;
    (void)prev;
    (void)cmd;
    (void)show;

    app_state app = { 0 };
    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL,
        .title = L"SlitGUI 최소 예제",
        .describe = describe,
        .on_event = on_event,
        .on_close = on_close,
        .user = &app,
        .width_dip = 320,
        .height_dip = 160,
    };
    slit_gui_win *win = NULL;
    if (slit_gui_create(&desc, &win) != SLIT_GUI_OK) {
        return 1;
    }

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
```

`slit_gui_create(&desc, &win)`으로 창을 만듭니다. `SLIT_GUI_PANEL`은 생성 직후 화면에 나타나며,
`SLIT_GUI_POPUP`과 `SLIT_GUI_OVERLAY`는 숨겨진 상태로 만들어져 `slit_gui_show_at`으로 위치를 잡아
보여 줍니다.

## DIP 단위와 창별 DPI

`slit_gui_desc`와 `slit_gui_box`의 모든 크기(`width_dip`, `height_dip`, `font_dip`, `box.width`)는
장치 독립적 픽셀(DIP, 1/96인치) 단위입니다.

- `font_dip = 0`이면 기본값인 12 DIP(9 pt)를 씁니다.
- `width_dip = 0`, `height_dip = 0`이면 `SLIT_GUI_PANEL`은 `360 x 240` DIP, `POPUP`/`OVERLAY`는
  내용에 딱 맞는 크기를 자동으로 잡습니다.
- 소유한 팝업을 기준 사각형(anchor)에 띄우기 위해 화면 픽셀이 필요하면 `slit_gui_px(w, dip)`를 씁니다.

SlitGUI는 `SetProcessDpiAwarenessContext`처럼 프로세스 전체 설정을 바꾸는 함수를 절대 호출하지
않습니다. 따라서 IME처럼 다른 응용 프로그램 프로세스 안에서 로드되어도 호스트를 건드리지 않습니다.

## 식별자와 포커스 유지

상호작용이 가능한 조각은 `id`와 선택적 `index`를 갖습니다. `describe`가 다시 호출되어 상자 배치가
바뀌더라도 SlitGUI는 이전 포커스를 `(id, index)` 쌍으로 찾아 유지합니다. 일반 텍스트(`SLIT_GUI_B_NONE`)는
`id`와 `index`를 `0`으로 두며 키보드 탭 이동에서 건너뜁니다.
