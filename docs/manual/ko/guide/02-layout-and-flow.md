# 배치와 흐름

모든 창은 클라이언트 영역 하나에 같은 높이의 흐름(equal-height flow) 모델로 상자를 배치합니다.
줄바꿈, `slit_gui_break`, `slit_gui_fill`, 그리고 `4U` 탭 정지 격자 네 가지 개념만으로 SlitGUI의
대부분의 화면을 구성할 수 있습니다.

## 같은 높이의 줄바꿈 흐름

상자는 현재 줄의 왼쪽에서 오른쪽으로 놓이다가 남은 너비를 넘치면 다음 줄로 넘어갑니다. 모든 줄은
글꼴 높이와 수직 여백으로 계산된 동일한 높이(`line_h`)를 갖습니다.

- `slit_gui_break(w)`를 부르면 즉시 줄을 끊고 다음 줄 처음으로 이동합니다.
- 일반 텍스트(`SLIT_GUI_B_NONE`)가 창 폭보다 길면 공백 경계에서 자동으로 여러 줄로 감싸져 안내
  문구도 자연스럽게 표시됩니다.

## `4U` 탭 정지 격자 정렬

`box.width`가 `0`(기본값)이면 상자는 글자 폭과 여백만큼의 너비를 차지합니다. 가변폭 글꼴을 쓰면
앞 라벨 길이에 따라 뒤 컨트롤의 x 좌표가 들쭉날쭉해지기 쉬운데, SlitGUI는 각 자동 폭 상자 뒤의
커서 위치를 글꼴 기준 셀 너비 `cell`의 4배인 **4U** 배수로 올림 정렬합니다.

덕분에 별도 너비를 계산하지 않아도 연속한 줄의 입력 칸이 일정한 탭 위치에 맞춰집니다:

```c
slit_gui_text(w, L"Host", SLIT_GUI_NORMAL); slit_gui_edit(w, 20, 0, host, 64, 0); slit_gui_break(w);
slit_gui_text(w, L"Port", SLIT_GUI_NORMAL); slit_gui_edit(w, 21, 0, port, 16, 0); slit_gui_break(w);
```

`Host`와 `Port`가 모두 같은 `4U` 경계까지 커서를 밀어 두므로 두 `EDIT` 상자는 정확히 같은 세로선에
정렬됩니다.

## 고정 열과 오른쪽 맞춤 채움

표 형식 행이나 도구 막대에는 다음 두 도구를 씁니다:

- **고정 너비 상자 (`box.width > 0`)**: `slit_gui_box.width`에 DIP 너비를 지정하면 열이 엄격하게
  고정된 표나 줄 번호 여백을 만들 수 있습니다. 글자가 넘치면 자동으로 말줄임표(`...`)로 줄여 줍니다.
- **확장 채움 (`slit_gui_fill(w)`)**: 현재 줄에 남은 여백을 전부 차지합니다. 왼쪽 라벨과 오른쪽
  상태 태그 사이, 또는 대화상자 맨 아래 `확인` / `취소` 버튼을 오른쪽으로 밀 때 씁니다.

![고정 너비 열, 말줄임표, 상태 배지, 동작 버튼이 포함된 서비스 표](../../../../screenshots/comp-table.png)

## 수직·수평 줄 스크롤과 기하학 스크롤 막대

스크롤 막대는 텍스트 글자 대신 정밀한 사각형 트랙, 안쪽 막대 썸, DPI에 맞춰 그려지는 삼각형 화살표
버튼(호버 및 클릭 강조 포함)으로 렌더링됩니다:

- **수직 스크롤 막대**: 전체 줄 수가 보이는 영역보다 많아지면 오른쪽에 나타납니다(컴팩트 `16 DIP`,
  터치 `22 DIP`). 스크롤은 항상 한 줄 단위로 움직이며(마우스 휠은 한 노치당 `min(visible, 3)`줄씩
  이동해 `1`줄 높이 툴바가 줄바꿈된 경우에도 한 줄씩 정확히 이동), 화살표 버튼, 트랙 페이지 클릭,
  썸 드래그를 모두 지원합니다. 높이가 화살표 두 개보다 짧은 창에서는 위·아래 화살표가 높이를
  절반씩 나눠 겹치지 않게 유지합니다.
- **수평 스크롤 막대 (`SLIT_GUI_NO_WRAP`)**: 고정 너비 열(`box.width`)이 창 폭을 넘거나
  `slit_gui_desc.flags`에 `SLIT_GUI_NO_WRAP`을 주어 줄바꿈을 끌 때 아래쪽에 수평 스크롤 막대가
  나타납니다. 좌우 화살표, 트랙 클릭, 썸 드래그, 수평 휠(`WM_MOUSEHWHEEL`), `Shift + 휠`로
  스크롤할 수 있으며 두 막대가 동시에 보일 때는 오른쪽 아래 모서리를 깔끔하게 맞춥니다.
- **2차원 포커스 자동 노출**: `Tab` / `Shift+Tab`, 방향키, `Alt+<키>`로 포커스를 옮기면 대상
  컨트롤이 수직·수평 모두 화면 안에 들어오도록 자동으로 스크롤됩니다.

![slit_gui_fill로 오른쪽 끝에 스위치를 맞춘 60행 목록과 줄 스크롤](../../../../screenshots/comp-scroll.png)

## 밀도 모드: 기본 vs `COMPACT` vs `TOUCH`

창 종류와 `slit_gui_desc.flags`에 따라 줄 간격과 스크롤 막대 크기가 결정됩니다:

| 모드 | 줄 높이 (`line_h`) | 간격 (`gap`) | 스크롤 막대 폭 | 기본 창 종류 |
|---|---|---|---|---|
| Touch | `max(text_h + 6, 26)` DIP | 6 DIP | 22 DIP | `SLIT_GUI_PANEL`, `SLIT_GUI_CHILD` |
| Compact | `text_h + 6` DIP | 4 DIP | 16 DIP | `SLIT_GUI_POPUP`, `SLIT_GUI_OVERLAY` |

촘촘한 표나 후보 목록을 `PANEL`에 담을 때는 `SLIT_GUI_COMPACT`를, 손가락으로 누르기 쉬운 팝업이
필요할 때는 `SLIT_GUI_TOUCH`를 지정하세요. 두 플래그를 함께 넘기면 `SLIT_GUI_E_ARG` 오류가 반환됩니다.

가로형 임베디드 툴바(`SLIT_GUI_CHILD | SLIT_GUI_COMPACT | SLIT_GUI_TIGHT`)에는 **`SLIT_GUI_TIGHT`**
플래그를 함께 줄 수 있습니다. `SLIT_GUI_TIGHT`는 `cell` 올림과 `4U` 탭 정지 스냅을 꺼서 인접한
버튼과 체크 상자를 `gap` 간격만으로 촘촘히 붙이되, 동적 컨트롤 내부의 글리프 흔들림 방지 폭은
그대로 유지합니다.

## 완전한 배치 프로그램 (`WndProc` + `wWinMain`)

호스트 `WndProc` 안에 SlitGUI를 부착해 `4U` 탭 격자 정렬(`Host` / `Port`), 말줄임표가 적용되는
고정 열, `slit_gui_fill`, 줄 스크롤, `SLIT_GUI_COMPACT`를 함께 쓴 전체 소스입니다:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    wchar_t host[64];
    wchar_t port[16];
    bool active[12];
} layout_app;

static void describe(slit_gui_win *w, void *u) {
    layout_app *a = u;
    slit_gui_text(w, L"연결 (4U 정렬)", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_text(w, L"Host", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 1, 0, a->host, 64, 0);
    slit_gui_break(w);
    slit_gui_text(w, L"Port", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 2, 0, a->port, 16, 0);
    slit_gui_break(w);

    slit_gui_put(w, &(slit_gui_box){ .text = L"작업자 이름 (넘치면 말줄임표 표시)", .len = -1,
                                     .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 180 });
    slit_gui_fill(w);
    slit_gui_put(w, &(slit_gui_box){ .text = L"사용", .len = -1,
                                     .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 64 });
    slit_gui_break(w);

    for (int i = 0; i < 12; i++) {
        wchar_t label[32] = L"Worker-";
        label[7] = (wchar_t)(L'A' + i);
        slit_gui_put(w, &(slit_gui_box){ .text = label, .len = 8, .width = 180 });
        slit_gui_fill(w);
        slit_gui_put(w, &(slit_gui_box){ .id = 100, .index = i, .behaviour = SLIT_GUI_B_TOGGLE,
                                         .value = a->active[i] });
        slit_gui_break(w);
    }

    slit_gui_fill(w);
    slit_gui_button(w, 3, L"닫기", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    layout_app *a = u;
    if (e->id == 100 && e->index >= 0 && e->index < 12) {
        a->active[e->index] = e->value != 0;
        return true;
    }
    if (e->id == 3) slit_gui_close(w);
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    layout_app *a = (layout_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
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
    layout_app app = { .host = L"127.0.0.1", .port = L"8080" };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitLayoutDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 360, 260 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SlitGUI 배치 예제", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event,
        .user = &app, .flags = SLIT_GUI_COMPACT, .max_boxes = 128,
    };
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

## `SLIT_GUI_NO_WRAP` 넓은 격자와 가로 스크롤 예제

열이 많은 표나 도구 모음을 줄바꿈 없이 한 줄씩 유지하려면 `slit_gui_desc.flags`에
`SLIT_GUI_NO_WRAP`을 지정합니다. `Alt` 액세스 키와 결합한 완전한 단일 C23 예제입니다:

```c
#include "src/slit_gui.h"

typedef struct {
    int selected;
} wide_grid_state;

static void describe(slit_gui_win *w, void *u) {
    wide_grid_state *st = u;
    slit_gui_text(w, L"넓은 격자 (SLIT_GUI_NO_WRAP)", SLIT_GUI_HEADING);
    slit_gui_break(w);
    for (int r = 0; r < 14; r++) {
        for (int c = 0; c < 6; c++) {
            wchar_t lbl[16] = L"셀 R0C0";
            lbl[3] = (wchar_t)(L'0' + (r % 10));
            lbl[5] = (wchar_t)(L'0' + c);
            int id = 100 + r * 10 + c;
            slit_gui_put(w, &(slit_gui_box){
                .id = id, .text = lbl, .len = -1, .behaviour = SLIT_GUI_B_PRESS,
                .flags = (st->selected == id) ? SLIT_GUI_DEFAULT : 0u, .width = 108
            });
        }
        slit_gui_break(w);
    }
    slit_gui_button(w, 1, L"&Reset", 0);
    slit_gui_button(w, 2, L"&Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    wide_grid_state *st = u;
    if (e->id == 2) { slit_gui_close(w); return false; }
    st->selected = (e->id == 1) ? 0 : e->id;
    return true;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    wide_grid_state st = { 0 };
    slit_gui_win *w = NULL;
    slit_gui_desc d = {
        .kind = SLIT_GUI_PANEL, .title = L"SlitGUI 넓은 격자",
        .describe = describe, .on_event = on_event, .user = &st,
        .flags = SLIT_GUI_COMPACT | SLIT_GUI_QUIT_ON_CLOSE | SLIT_GUI_NO_WRAP,
        .width_dip = 320, .height_dip = 200, .max_boxes = 256,
    };
    if (slit_gui_create(&d, &w) != SLIT_GUI_OK) return 1;
    return slit_gui_run();
}
```
