# 창, 자식 패널, 팝업, 오버레이

Win32에서 제목 표시줄이 있는 최상위 창, 부모 창 안의 자식 컨트롤, 떠 있는 팝업은 모두 본질적으로
똑같은 **`HWND` 하나**이며 창 스타일과 포커스 규칙만 다릅니다. SlitGUI는 이 네 가지 표준 `HWND`
역할을 하나의 3계층 구조로 정리합니다:

- **0계층 — WinAPI 완전 노출**: `WS_OVERLAPPEDWINDOW`든 `WS_CHILD`든 호출자가 직접 `HWND`를 만들고
  `slit_gui_attach` + `slit_gui_handle_msg` + `slit_gui_detach`로 붙입니다.
- **1계층 — 통합 팩토리**: `slit_gui_desc`를 채워 `slit_gui_create`에 넘기면 네 가지 역할의
  `HWND`를 모두 동일한 인터페이스로 생성합니다.
- **2계층 — 대칭 문법 설탕**: 대부분의 경우 `slit_gui_create_panel`(+ `slit_gui_run`),
  `slit_gui_create_child`, `slit_gui_create_popup`, `slit_gui_create_overlay`로 보일러플레이트
  없이 바로 생성할 수 있습니다.

네 가지 `slit_gui_kind` 역할은 다음과 같습니다:

- **`SLIT_GUI_PANEL`**: 제목 표시줄과 최소화/닫기 버튼이 있는 일반 최상위 창입니다.
  생성 직후 바로 보이며, `SLIT_GUI_COMPACT`를 주지 않으면 터치 친화 간격과 `edit_lines = 1`을 씁니다.
- **`SLIT_GUI_CHILD`**: 부모 `HWND`(`desc.owner`) 안에 붙는 `WS_CHILD | WS_TABSTOP` 자식 패널
  컨트롤입니다. 터치 친화 간격과 `edit_lines = 0`(하단 편집 줄 없음)이 기본이며, `WM_GETDLGCODE`에
  응답하고 클릭 시 포커스를 얻지만 `Esc`를 눌러도 스스로 파괴되지 않습니다. 크기와 위치는 부모가
  `MoveWindow` / `SetWindowPos`로 제어합니다.
- **`SLIT_GUI_POPUP`**: 1 px 외곽 테두리가 있고 항상 위에 뜨는 창입니다. 후보창, 코드 포인트
  창, 풀다운 메뉴에 쓰며 처음에는 숨겨져 있고 컴팩트 간격과 `edit_lines = 0`이 기본입니다.
  기본적으로는 포커스를 훔치지 않지만(`WS_EX_NOACTIVATE`), `desc.flags`에 `SLIT_GUI_FOCUSABLE`을
  넣으면 `slit_gui_show_at` 시 포커스가 팝업으로 이동해 방향키·`Tab`·`Alt`·`Enter`로 항목을
  선택할 수 있고, `Esc` 또는 바깥 클릭 시 자동으로 숨겨져 소유 창으로 포커스를 돌려줍니다.
- **`SLIT_GUI_OVERLAY`**: 포커스를 훔치지 않을 뿐 아니라 마우스 클릭도 뒤 창으로 통과시키는
  (`WS_EX_TRANSPARENT`) 오버레이 창입니다. 조합 칩이나 수동 배지에 적합합니다.

![하나의 SlitGUI 엔진으로 통합된 Win32 HWND 네 가지 역할](../../figures/slit-hwnd-roles-ko.svg)

![소유 패널 위에 포커스를 훔치지 않고 뜬 POPUP과 click-through OVERLAY](../../../../screenshots/comp-popup-overlay.png)

## 자식 패널과 Win32 혼합 (`SLIT_GUI_CHILD`)

애플리케이션 전체를 하나의 레이아웃 엔진에 가두는 대신, `SLIT_GUI_CHILD`를 쓰면 일반 Win32 창
안에 SlitGUI 패널을 자식 컨트롤로 넣고 옆에 커스텀 GDI/Direct2D 캔버스나 표준 Win32 컨트롤을
자유롭게 나란히 배치할 수 있습니다. `slit_gui_create_child(parent_hwnd, ...)`를 호출하면
`WS_CHILD` 창 생성이 한 번에 끝나며, 자식 `HWND`의 메시지까지 직접 가로채고 싶을 때는
`CreateWindowExW(WS_CHILD...)` + `slit_gui_attach`로 그대로 내려가면 됩니다.

아래는 왼쪽에 `slit_gui_create_child`로 붙인 `SLIT_GUI_CHILD` 사이드바를 두고, 오른쪽에는 호스트
창이 직접 Win32 GDI 사각형을 그리는 완전한 C23 분할 화면 예제입니다:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *side;
    int color_idx;
} split_app;

static const COLORREF palette[3] = {
    RGB(44, 110, 178),
    RGB(56, 142, 60),
    RGB(198, 72, 54),
};

static void describe_side(slit_gui_win *w, void *u) {
    split_app *a = u;
    slit_gui_text(w, L"캔버스 색상", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_radio(w, 1, 1, L"코발트", a->color_idx == 0); slit_gui_break(w);
    slit_gui_radio(w, 2, 1, L"포레스트", a->color_idx == 1); slit_gui_break(w);
    slit_gui_radio(w, 3, 1, L"테라코타", a->color_idx == 2); slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_text(w, L"자식 패널: 기본 하단 EDIT 줄 없음", SLIT_GUI_MUTED);
}

static bool on_side_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    split_app *a = u;
    if (e->id >= 1 && e->id <= 3) {
        a->color_idx = e->id - 1;
        InvalidateRect(GetParent(slit_gui_hwnd(w)), NULL, FALSE);
        return true;
    }
    return false;
}

static LRESULT CALLBACK host_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    split_app *a = (split_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    if (m == WM_CREATE && a) {
        slit_gui_create_child(h, describe_side, on_side_event, a, &a->side);
        return 0;
    }
    if (m == WM_SIZE && a && a->side) {
        int cw = (int)LOWORD(lp), ch = (int)HIWORD(lp);
        int side_w = cw < 220 ? cw : 220;
        MoveWindow(slit_gui_hwnd(a->side), 0, 0, side_w, ch, TRUE);
        return 0;
    }
    if (m == WM_PAINT && a) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        int side_w = rc.right < 220 ? rc.right : 220;
        RECT right = { side_w, 0, rc.right, rc.bottom };
        HBRUSH br = CreateSolidBrush(palette[a->color_idx]);
        if (br) {
            FillRect(dc, &right, br);
            DeleteObject(br);
        }
        EndPaint(h, &ps);
        return 0;
    }
    if (m == WM_CLOSE) { DestroyWindow(h); return 0; }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)cmd;
    split_app app = { 0 };
    WNDCLASSW wc = {
        .lpfnWndProc = host_proc, .hInstance = inst,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = L"SlitSplitHost",
    };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 520, 260 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"SlitGUI 자식 패널 + 커스텀 GDI", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    return slit_gui_run();
}
```

## 0계층 자식 컨트롤: 직접 만든 `WS_CHILD` `WndProc` + 네이티브 `EDIT`

`SLIT_GUI_CHILD` 패널에서도 자체 `WM_TIMER`나 고유한 Win32 메시지를 직접 처리해야 할 때는,
`CreateWindowExW`로 만든 `WS_CHILD` 창에 `slit_gui_attach`를 붙입니다. 아래 완전한 예제는 왼쪽에
타이머가 도는 커스텀 `child_proc` + SlitGUI 자식 패널을, 오른쪽에는 표준 Win32 여러 줄
`EDIT` 컨트롤을 나란히 배치합니다:

```c
#include "src/slit_gui.h"

enum { CHILD_TIMER = 1, ID_TOGGLE_TIMER = 1, ID_PUSH_TEXT = 2 };

typedef struct {
    HWND child_hwnd;
    HWND native_edit;
    slit_gui_win *child_ui;
    bool timer_on;
    int ticks;
} child_mix_app;

static void describe_child(slit_gui_win *w, void *u) {
    child_mix_app *a = u;
    wchar_t buf[32];
    int n = 0;
    const wchar_t *pfx = L"틱 수: ";
    while (pfx[n]) { buf[n] = pfx[n]; n++; }
    wchar_t rev[12]; int r = 0, v = a->ticks;
    do { rev[r++] = (wchar_t)(L'0' + (v % 10)); v /= 10; } while (v > 0);
    while (r > 0) buf[n++] = rev[--r];
    buf[n] = 0;

    slit_gui_text(w, L"0계층 WS_CHILD", SLIT_GUI_HEADING); slit_gui_break(w);
    slit_gui_text(w, buf, a->timer_on ? (SLIT_GUI_KEY | SLIT_GUI_BOLD) : SLIT_GUI_MUTED);
    slit_gui_break(w);
    slit_gui_check(w, ID_TOGGLE_TIMER, L"자식 WM_TIMER 켜기", a->timer_on);
    slit_gui_break(w);
    slit_gui_button(w, ID_PUSH_TEXT, L"네이티브 EDIT에 쓰기", SLIT_GUI_DEFAULT);
}

static bool on_child_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    child_mix_app *a = u;
    if (e->id == ID_TOGGLE_TIMER) {
        a->timer_on = e->value != 0;
        if (a->timer_on) SetTimer(slit_gui_hwnd(w), CHILD_TIMER, 250, NULL);
        else KillTimer(slit_gui_hwnd(w), CHILD_TIMER);
        return true;
    }
    if (e->id == ID_PUSH_TEXT && a->native_edit) {
        SetWindowTextW(a->native_edit,
                       a->timer_on ? L"자식 WM_TIMER 동작 중에 기록했습니다.\r\n"
                                   : L"자식 WM_TIMER 일시 정지 상태에서 기록했습니다.\r\n");
    }
    return false;
}

static LRESULT CALLBACK child_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    child_mix_app *a = (child_mix_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    if (m == WM_TIMER && wp == CHILD_TIMER && a && a->child_ui) {
        a->ticks++;
        slit_gui_invalidate(a->child_ui);
        return 0;
    }
    LRESULT res = 0;
    if (a && a->child_ui && slit_gui_handle_msg(a->child_ui, h, m, wp, lp, &res)) return res;
    return DefWindowProcW(h, m, wp, lp);
}

static LRESULT CALLBACK parent_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    child_mix_app *a = (child_mix_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    if (m == WM_CREATE && a) {
        HINSTANCE inst = ((CREATESTRUCTW *)lp)->hInstance;
        a->child_hwnd = CreateWindowExW(
            0, L"SlitLayer0Child", L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_TABSTOP,
            0, 0, 220, 240, h, NULL, inst, a);
        slit_gui_desc cd = {
            .kind = SLIT_GUI_CHILD, .describe = describe_child,
            .on_event = on_child_event, .user = a,
        };
        if (a->child_hwnd && slit_gui_attach(a->child_hwnd, &cd, &a->child_ui) == SLIT_GUI_OK) {
            a->timer_on = true;
            SetTimer(a->child_hwnd, CHILD_TIMER, 250, NULL);
        }
        a->native_edit = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"SLIT_GUI_CHILD 옆에 놓인 네이티브 Win32 EDIT.\r\n",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP,
            220, 0, 300, 240, h, NULL, inst, NULL);
        return 0;
    }
    if (m == WM_SIZE && a) {
        int cw = (int)LOWORD(lp), ch = (int)HIWORD(lp);
        int left_w = cw < 240 ? cw / 2 : 240;
        if (a->child_hwnd) MoveWindow(a->child_hwnd, 0, 0, left_w, ch, TRUE);
        if (a->native_edit) MoveWindow(a->native_edit, left_w, 0, cw - left_w, ch, TRUE);
        return 0;
    }
    if (m == WM_CLOSE) {
        if (a && a->child_hwnd) KillTimer(a->child_hwnd, CHILD_TIMER);
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)cmd;
    child_mix_app app = { 0 };
    WNDCLASSW cwc = {
        .lpfnWndProc = child_proc, .hInstance = inst,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = L"SlitLayer0Child",
    };
    WNDCLASSW pwc = {
        .lpfnWndProc = parent_proc, .hInstance = inst,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = L"SlitLayer0Parent",
    };
    RegisterClassW(&cwc);
    RegisterClassW(&pwc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 560, 260 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, pwc.lpszClassName, L"0계층 자식 + 네이티브 EDIT", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    return slit_gui_run();
}
```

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

SlitGUI는 `POPUP`/`OVERLAY`를 화면 좌표 기준 `anchor` 바로 옆에 배치하고 가장 가까운 모니터의 작업
영역 안으로 자동 보정합니다. 또한 `SLIT_GUI_CHILD`(`SLIT_GUI_HIDDEN`) 창에도 **부모 클라이언트
좌표계** `RECT`(예: `slit_gui_box_rect` 결과)를 넘겨 `slit_gui_show_at`을 호출할 수 있습니다. 이를
사용하면 풀다운 메뉴가 주 창 내부에 속해 주 창을 최소화하거나 옮겨도 함께 숨겨지거나 따라다니며,
호스트 `WndProc`에서 바깥 클릭·비활성화(`WM_ACTIVATE`)·창 크기 변경·`Esc`에 맞춰 깔끔하게 닫을 수
있습니다. `SLIT_GUI_FOCUSABLE`이 없는 한 키보드 포커스도 빼앗지 않습니다.

일반 패널에서는 `Left`/`Right` 화살표로 버튼(`B_PRESS`)과 컨트롤 사이를 이동할 수 있고(`RANGE`/
`RADIO`/`TAB`/`CHOICE`는 기존 값 조절 유지), 세로 스크롤이 없는 패널에서는 `PgUp`/`PgDn`/`Home`/
`End`가 소비되지 않고 호스트 `WndProc`로 전달되어 후보창 페이지 넘김이나 숫자키 `1`~`9` 단축 선택을
직접 처리할 수 있습니다.

## 보이기, 숨기기, 가시성, 무효화

타자마다 창을 파괴하고 다시 만들지 않으려면 다음 수명 함수를 쓰세요:

- `slit_gui_show(w)` / `slit_gui_hide(w)`: 파괴하지 않고 마지막 위치에 보이거나 숨깁니다.
- `slit_gui_visible(w)`: 현재 보이는 상태인지 안전하게 확인합니다(`NULL`이면 `false`).
- `slit_gui_invalidate(w)`: 외부 상태(후보 페이지 번호나 칩 글자 등)가 바뀌었을 때 `describe`와 다시 그리기를
  예약합니다. 여러 번 불러도 됩니다. `describe`는 다음에 그리기 직전에 한 번만 실행되고, 그 전에 클릭이나 키 입력,
  `slit_gui_box_rect`가 새 상자를 필요로 하면 그때 먼저 실행됩니다. 그러니 `describe`가 읽는 데이터는 이 함수를 부른
  뒤에도 살아 있어야 합니다. 숨긴 창은 다시 보일 때, 편집 칸이 열려 있는 창은 곧바로 실행됩니다.
- `slit_gui_close(w)`: 창을 파괴하고 `on_close`를 호출합니다.
- `SLIT_GUI_POPUP`의 비대화형 라벨이나 빈 여백을 마우스로 끌면 소유 창의 포커스를 빼앗지 않은 채
  팝업 위치를 옮길 수 있습니다.

- `slit_gui_box_rect(w, id, index, &rc)`: 화면에 보이는 컨트롤 `(id, index)`의 클라이언트 픽셀 `RECT`를 얻습니다(스크롤 막대/뷰포트 기준 클리핑, `id == 0`인 `SLIT_GUI_B_NONE` 제외). 네이티브 Win32 `TOOLTIPS_CLASSW` 영역을 계산할 때 흐름 배치를 재구현하지 않고 바로 쓸 수 있습니다.

![IME 후보 POPUP, 조합 칩 OVERLAY, 코드 포인트 POPUP 구성 예제](../../../../screenshots/app-ime-popups.png)

## 창 표시 지연(`SLIT_GUI_HIDDEN`) 및 대기 안내 지침

최초 초기화나 데이터 준비 도중 내용이 빈 창 테두리가 번쩍이지 않도록 수명주기를 다음과 같이 분리합니다:

1. **숨김 생성 → 준비 → 첫 프레임 → 표시**: `slit_gui_desc.flags`에 `SLIT_GUI_HIDDEN`을 지정하거나(또는 `WS_VISIBLE` 없이 `HWND`를 만들어 `slit_gui_attach`), 위치·크기 복원, 데이터 수집, 첫 프레임 렌더링까지 끝낸 뒤 `slit_gui_show(w)` 또는 `ShowWindow`로 드러냅니다.
2. **블로킹 I/O 직전 즉각적인 경량 대기 안내**: 시작 단계나 느린 경로·네트워크·아카이브·하위 폴더 탐색·글꼴 로딩·자식 프로세스 기동 등 블로킹 가능성이 있는 작업 앞에서는 포커스를 빼앗지 않는 순수 GDI 경량 대기 카드(`SLIT_GUI_POPUP` / `SLIT_GUI_OVERLAY` + `UpdateWindow`)를 먼저 띄우고, 결과가 준비되면 즉시 닫아 본 화면으로 전환합니다.
3. **시작 경로에서 원격/UNC 동기 `stat` 금지**: 직전 경로나 설정 복원 시 네트워크/UNC 경로에 대해 UI 스레드에서 동기 `stat`/`GetFileAttributes`를 호출해 시작이 멈추지 않도록 합니다.

## 소유 창 관계와 `SLIT_GUI_UNOWNED`

기본적으로 `SLIT_GUI_POPUP`과 `SLIT_GUI_OVERLAY`는 `NULL`이 아닌 `desc.owner`(`HWND`)를 요구합니다.
소유 창이 지정된 팝업은 작업 표시줄에 별도 단추가 생기지 않으며, 소유 창이 닫힐 때 함께 정리됩니다.

입력기(IME)의 후보창처럼 다른 응용 프로그램 창 위에서 동작하는 전역 표시 도우미는 `owner = NULL`과
함께 **`SLIT_GUI_UNOWNED`** 플래그를 설정해야 합니다. `SLIT_GUI_UNOWNED` 없이 `owner == NULL`인
`POPUP`/`OVERLAY`를 만들면 `SLIT_GUI_E_ARG`를 반환합니다.

## 완전한 소유 창 + 팝업 + 오버레이 프로그램 (`WndProc` + `wWinMain`)

주 `SLIT_GUI_PANEL`은 명시적 `WndProc`에서 `slit_gui_attach`로 붙이고, 테두리 없이 포커스를
훔치지 않는 `SLIT_GUI_POPUP`과 click-through `SLIT_GUI_OVERLAY`는 `slit_gui_create_popup` 및
`slit_gui_create_overlay`로 생성합니다(`SLIT_GUI_UNOWNED` 같은 추가 플래그가 필요하면
`slit_gui_create`를 직접 호출합니다):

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

static RECT button_anchor(slit_gui_win *w, int id) {
    RECT br;
    HWND hw = slit_gui_hwnd(w);
    if (slit_gui_box_rect(w, id, 0, &br)) {
        POINT p1 = { br.left, br.top }, p2 = { br.right, br.bottom + 2 };
        ClientToScreen(hw, &p1);
        ClientToScreen(hw, &p2);
        return (RECT){ p1.x, p1.y, p2.x, p2.y };
    }
    RECT r;
    GetWindowRect(hw, &r);
    return (RECT){ r.left + 12, r.top + 72, r.left + 180, r.bottom };
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    popup_app *a = u;
    if (e->id == 1) {
        if (!a->pop) {
            if (slit_gui_create_popup(slit_gui_hwnd(w), describe_pop, NULL, NULL, &a->pop) != SLIT_GUI_OK) return false;
        }
        if (slit_gui_visible(a->pop)) slit_gui_hide(a->pop);
        else slit_gui_show_at(a->pop, button_anchor(w, 1));
    } else if (e->id == 2) {
        if (!a->ov) {
            if (slit_gui_create_overlay(slit_gui_hwnd(w), describe_ov, NULL, &a->ov) != SLIT_GUI_OK) return false;
        }
        if (slit_gui_visible(a->ov)) slit_gui_hide(a->ov);
        else slit_gui_show_at(a->ov, button_anchor(w, 2));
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

## 포커스 가능한 풀다운 메뉴 (`SLIT_GUI_POPUP | SLIT_GUI_FOCUSABLE`)

후보창이나 드롭다운 메뉴처럼 팝업이 열릴 때 포커스를 팝업 안으로 옮겨 항목을 이동·선택하고,
항목 선택·`Esc`·바깥 클릭 시 자동으로 숨겨져 소유 창으로 돌아가게 하려면 `slit_gui_desc.flags`에
`SLIT_GUI_FOCUSABLE`을, 메뉴 항목에는 `SLIT_GUI_ALIGN_LEFT`를 지정합니다:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *main, *menu;
} menu_app;

static void describe_menu(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_put(w, &(slit_gui_box){ .id = 10, .text = L"&New",  .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 120 });
    slit_gui_break(w);
    slit_gui_put(w, &(slit_gui_box){ .id = 11, .text = L"&Open", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 120 });
    slit_gui_break(w);
    slit_gui_put(w, &(slit_gui_box){ .id = 12, .text = L"&Quit", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 120 });
}

static bool on_menu_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    menu_app *a = u;
    if (e->id == 12) slit_gui_close(a->main);
    else slit_gui_set_status(a->main, e->id == 10 ? L"새 파일 선택" : L"열기 선택");
    slit_gui_hide(w);
    return false;
}

static void describe_main(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_button(w, 1, L"&File menu", 0);
}

static bool on_main_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    menu_app *a = u;
    if (e->id == 1) {
        if (!a->menu) {
            slit_gui_desc md = {
                .kind = SLIT_GUI_POPUP, .owner = slit_gui_hwnd(w),
                .describe = describe_menu, .on_event = on_menu_event, .user = a,
                .flags = SLIT_GUI_COMPACT | SLIT_GUI_FOCUSABLE,
            };
            if (slit_gui_create(&md, &a->menu) != SLIT_GUI_OK) return false;
        }
        RECT br;
        if (slit_gui_box_rect(w, 1, 0, &br)) {
            POINT p1 = { br.left, br.top }, p2 = { br.right, br.bottom + 2 };
            ClientToScreen(slit_gui_hwnd(w), &p1); ClientToScreen(slit_gui_hwnd(w), &p2);
            slit_gui_show_at(a->menu, (RECT){ p1.x, p1.y, p2.x, p2.y });
        } else {
            RECT r; GetWindowRect(slit_gui_hwnd(w), &r);
            slit_gui_show_at(a->menu, (RECT){ r.left + 8, r.top + 72, r.left + 128, r.top + 96 });
        }
    }
    return false;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    menu_app app = { 0 };
    if (slit_gui_create_panel(L"풀다운 메뉴", describe_main, on_main_event, &app, 300, 160, &app.main) != SLIT_GUI_OK)
        return 1;
    return slit_gui_run();
}
```

## 모달 질문 창 (`slit_gui_confirm`, `slit_gui_ask`)

선택 모듈 `dialogs`는 `MessageBoxW` 대신 SlitGUI 모양의 창을 띄웁니다. 밝은 색과 어두운 색을 모두 쓸 수 있고,
버튼 글자도 직접 정합니다.

```c
if (e->id == ID_DELETE &&
    slit_gui_confirm(slit_gui_hwnd(w), L"파일", L"파일 3개를 지울까요?\n되돌릴 수 없습니다.",
                     L"삭제", L"취소"))
    delete_files();
```

- 함수가 돌아올 때까지 소유자 창은 비활성 상태입니다. 자체 메시지 루프가 돌기 때문에 다른 창의 타이머와 그리기는
  계속되고, 그동안 여러분의 콜백이 불릴 수 있습니다.
- `on_event`나 여러분의 코드에서 부르세요. `describe` 안에서는 안 됩니다.
- 왼쪽·오른쪽 화살표와 Tab으로 버튼을 옮기고 Enter나 Space로 누릅니다. `&`로 표시한 영문자나 숫자는 Alt 없이도
  그 버튼을 누릅니다. Ctrl+C는 내용을 복사합니다.
- 버튼이 서너 개이거나 기본 버튼을 바꾸거나 어두운 창이 필요하면 `slit_gui_dialog`를 채워 `slit_gui_ask`를 부릅니다.
  글 한 줄이나 암호를 받을 때는 `slit_gui_ask_text`를 씁니다.
- 지원하지 않는 것: 아이콘, 도움말 버튼. 화면 낭독기에는 포커스가 있는 버튼만 알리고 본문은 아직 스스로 읽어 주지 않습니다.
  꼭 필요한 곳에는 `MessageBoxW`를 쓰세요.

## 색과 글꼴 고르기 (`slit_gui_ask_color`, `slit_gui_ask_font`)

선택 모듈 두 개가 같은 모양의 창에 색과 글꼴을 고르는 화면을 넣어 줍니다. 제목, 버튼 글자, 테마, 배색은
`slit_gui_dialog`로 정합니다.

```c
static const wchar_t *const words[] = { L"확인", L"취소" };
slit_gui_dialog d = { .title = L"글꼴", .buttons = words, .count = 2, .cancel = 1 };
if (slit_gui_ask_font(slit_gui_hwnd(w), &d, face, LF_FACESIZE, &points)) use_font(face, points);
```

- 글꼴 목록에서는 화살표, PgUp, PgDn, Home, End, 마우스 휠로 움직이고, 영문자나 숫자를 누르면 그 글자로 시작하는
  글꼴로 갑니다. Tab은 목록을 벗어납니다. 글꼴 이름은 처음에 창 글꼴로 보였다가 곧 제 모양으로 바뀝니다. Windows가
  글꼴 하나를 준비하는 데 20~30 ms가 걸리기 때문입니다.
- 색 창의 `#rrggbb` 칸에서 Enter를 누르면 그 색으로 창을 닫습니다. 색이 아닌 글이면 직전 색으로 되돌리고 창은
  그대로 둡니다.
- 기본 버튼을 고르지 않으면 여러분의 변수는 바뀌지 않습니다. 버튼이 하나뿐이면 취소할 방법이 없으니 두 개를 주세요.
