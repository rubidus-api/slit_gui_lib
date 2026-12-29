# 실전 패턴

무효화 때마다 `describe`가 현재 상태로부터 화면을 새로 서술하므로, 흔한 다중 컴포넌트 화면도 짧은
코드로 깔끔하게 작성할 수 있습니다.

## 실시간 필터 목록

맨 위에 `SLIT_GUI_B_EDIT` 검색 칸과 `All` / `None` / `Clear` 버튼을 두고, `describe` 안에서 조건에
맞는 항목만 반복문으로 나열합니다. `slit_gui_fill`로 분류 태그를 오른쪽 끝에 붙이고, 검색어나 선택
개수에 따라 `Clear`와 `Apply`의 `SLIT_GUI_DISABLED`를 동적으로 토글합니다.

![실시간 필터링 체크 목록과 오른쪽 정렬 태그, 동적 Apply 버튼](../../../../screenshots/comp-filter.png)

## 고정 열 서비스 상태 표

각 행의 같은 열마다 `slit_gui_put`으로 동일한 고정 `width`(DIP)를 줍니다. `"Candidate Popup Service"`처럼
긴 문자열은 자동으로 `...` 처리되고, `SLIT_GUI_SWATCH`로 상태 배지(`RUN`, `IDLE`, `STOP`)를 만들며,
`(id, index)` 쌍으로 행별 `RANGE`와 `PRESS` 동작을 구분합니다.

![고정 너비 열, 색상 배지, 범위 게이지, 동작 버튼이 있는 서비스 대시보드](../../../../screenshots/comp-table.png)

## 다중 탭 설정 창

같은 `group`을 공유하는 `SLIT_GUI_TAB` 상자를 배치하고 `describe`에서 선택된 탭 번호에 따라 본문을
분기합니다. 아래쪽 행에 `되돌리기`, `fill`, `적용`, `취소` 버튼을 두면 탭 전환과 무관하게 일관된
바닥줄이 유지됩니다.

![다중 탭과 하단 공통 버튼 막대를 갖춘 IME 설정 창](../../../../screenshots/app-settings.png)

## 표 하나로 만드는 설정 (`slit_gui_values_*`)

선택 모듈 `values`는 표 하나로 설정 창, 설정 파일, 글자로 치는 명령을 모두 만듭니다. 데이터는 프로그램이 갖고 있고,
값마다 `get`과 `set`을 줍니다.

```c
#include "src/slit_gui.h"

static int volume = 30, sound = 1;
static wchar_t name[40] = L"손님", name_box[40];

static bool get(const slit_gui_value *v, int *iv, wchar_t *tv, int cap, void *user);
static bool set(const slit_gui_value *v, int iv, const wchar_t *tv, void *user);
static const slit_gui_value table[] = {
    { .name = L"sound", .label = L"키 소리", .kind = SLIT_GUI_V_BOOL, .get = get, .set = set },
    { .name = L"volume", .label = L"음량", .unit = L"%", .kind = SLIT_GUI_V_INT, .max = 100, .step = 5, .get = get, .set = set },
    { .name = L"name", .label = L"이름", .kind = SLIT_GUI_V_TEXT, .buf = name_box, .cap = 40, .get = get, .set = set },
};
enum { ROWS = 1, N = sizeof table / sizeof *table };

static bool get(const slit_gui_value *v, int *iv, wchar_t *tv, int cap, void *user) {
    (void)user;
    if (v == &table[0]) *iv = sound;
    else if (v == &table[1]) *iv = volume;
    else lstrcpynW(tv, name, cap);
    return true;
}
static bool set(const slit_gui_value *v, int iv, const wchar_t *tv, void *user) {
    (void)user;
    if (v == &table[0]) sound = iv;
    else if (v == &table[1]) volume = iv;
    else if (lstrlenW(tv) < 40) lstrcpyW(name, tv);
    else return false;                          /* 거절: 옛 값이 그대로 남음 */
    return true;
}

static void describe(slit_gui_win *w, void *user) {
    (void)user;
    slit_gui_values_put(w, ROWS, table, N, 80, NULL);
}
static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *user) {
    (void)w; (void)user;
    return slit_gui_values_event(e, ROWS, table, N, NULL);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    slit_gui_win *w;
    slit_gui_values_load(table, N, L"settings.txt", NULL);     /* 처음에는 파일이 없으므로 기본값 그대로 */
    if (slit_gui_create_panel(L"설정", describe, on_event, NULL, 340, 160, &w) != SLIT_GUI_OK) return 1;
    int code = slit_gui_run();
    slit_gui_values_save(table, N, L"settings.txt", NULL);
    return code;
}
```

- 파일에는 `volume = 30` 같은 줄이 들어가고 사람이 고칠 수 있습니다. 색은 `#rrggbb`, 글꼴은 `Segoe UI, 12 pt`로
  적습니다. 저장할 때는 새 파일(`settings.txt.slit-new`)을 다 쓴 뒤 옛 파일과 바꿉니다. 모르는 이름의 줄은 다시
  저장하면 사라집니다.
- `CHOICE`는 보이는 글자로 저장합니다. 글자를 번역하면 다른 언어에서 만든 파일과 맞지 않으니, 글자를 같게 두거나
  `INT`로 저장하세요. 고르개의 번호를 적어도 읽습니다.
- `buf`를 준 값은 글자로 입력합니다. 주지 않으면 숫자는 슬라이더가 되고, 색과 글꼴은 버튼이 됩니다. 그 버튼은
  여러분의 `on_event`에서 `slit_gui_ask_color` 등으로 처리합니다.
- `slit_gui_values_command`는 같은 표에 `vol 50` 같은 한 줄 명령을 실행합니다.
- 적용과 취소가 필요하면 `get`과 `set`이 복사본을 다루게 하세요.

## 메뉴 막대와 드롭다운 팝업

가로 `PRESS` 버튼 줄에 소유 `SLIT_GUI_POPUP`을 연결하면 네이티브 메뉴 크롬 없이도 간결한 메뉴
막대를 구성할 수 있습니다. 팝업의 `describe` 안에서는 `slit_gui_fill`로 단축키(`Ctrl+O`, `F5`,
`>`)를 오른쪽에 붙이고 `slit_gui_check`로 보기 옵션 토글을 넣을 수 있습니다.

![5개 메뉴 막대와 드롭다운 팝업이 함께 동작하는 관리 도구 화면](../../../../screenshots/app-manager.png)

## 정적 아레나 크기 산정 (`max_boxes`, `text_units`)

SlitGUI는 `slit_gui_create`가 `SLIT_GUI_OK`를 반환한 뒤 **힙 메모리를 전혀 할당하지 않습니다**.
`describe` 한 번에서 내보내는 상자 정보와 문자열은 창 생성 시 잡은 고정 아레나에 복사됩니다:

- `max_boxes`: 한 번의 `describe` 호출에서 허용할 최대 put(`put`, `break`, `fill`) 개수 (`0`이면
  기본 `128`). 긴 스크롤 목록에는 `256`이나 `512`처럼 넉넉히 지정하세요.
- `text_units`: 한 화면 전체 레이블이 쓰는 총 UTF-16 코드 단위 수 (`0`이면 기본 `4096`).

한도를 넘기면 `slit_gui_put` / `slit_gui_break` / `slit_gui_fill`이 `SLIT_GUI_E_FULL`을 반환합니다.

## `WndProc`에서 일반 WinAPI와 섞어 쓰기

`slit_gui_attach`는 `GWLP_USERDATA`, `WM_TIMER`, 사용자 정의 `WM_APP+...` 메시지, 형제
`WS_CHILD` 창, 호스트 `HMENU` 명령을 전혀 가로채지 않습니다. 따라서 호스트 `WndProc` 하나에서
Win32 타이머나 트레이 알림, 작업 스레드 통지를 직접 처리하면서 SlitGUI 패널을 함께 돌리고,
창을 닫기 전에 `slit_gui_detach`로 명시적으로 분리할 수 있습니다.

![WM_TIMER, WM_APP+1, GWLP_USERDATA, slit_gui_attach를 함께 쓴 호스트 WndProc](../../../../screenshots/comp-winapi-mix.png)

## 완전한 서비스 대시보드 프로그램 (`WndProc` + `wWinMain`)

호스트 `HWND`에 부착해 `wnd_proc`에서 `slit_gui_handle_msg`와 `slit_gui_detach`를 직접 호출하고,
`CHOICE` 필터, 고정 너비 열, `SLIT_GUI_SWATCH` 상태 배지, 행별 `(id, index)` `RANGE`·`PRESS`
동작 및 `max_boxes = 256` 설정을 포함한 전체 프로그램입니다:

```c
#include "src/slit_gui.h"

enum { SVC_COUNT = 3, ID_FILTER = 1, ID_LOAD = 100, ID_ACT = 200, ID_CLOSE = 9 };

typedef struct {
    slit_gui_win *ui;
    int filter;
    struct { const wchar_t *name; int running; int load; } rows[SVC_COUNT];
} table_app;

static const wchar_t *const filter_opts[] = { L"전체", L"실행 중", L"중지됨" };

static void describe(slit_gui_win *w, void *u) {
    table_app *a = u;
    slit_gui_text(w, L"서비스", SLIT_GUI_HEADING);
    slit_gui_choice(w, ID_FILTER, L"거르기", filter_opts, 3, a->filter);
    slit_gui_break(w);

    slit_gui_put(w, &(slit_gui_box){ .text = L"서비스", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 140 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"상태", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 56 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"부하", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 150 });
    slit_gui_put(w, &(slit_gui_box){ .text = L"동작", .len = -1, .style = SLIT_GUI_MUTED | SLIT_GUI_BOLD, .width = 64 });
    slit_gui_break(w);

    for (int i = 0; i < SVC_COUNT; i++) {
        if (a->filter == 1 && !a->rows[i].running) continue;
        if (a->filter == 2 && a->rows[i].running) continue;
        COLORREF bg = a->rows[i].running ? RGB(29, 110, 55) : RGB(155, 27, 48);
        slit_gui_put(w, &(slit_gui_box){ .text = a->rows[i].name, .len = -1, .width = 140 });
        slit_gui_put(w, &(slit_gui_box){ .text = a->rows[i].running ? L"RUN" : L"STOP", .len = -1,
                                         .flags = SLIT_GUI_SWATCH, .swatch = bg, .width = 56 });
        slit_gui_put(w, &(slit_gui_box){ .id = ID_LOAD, .index = i, .behaviour = SLIT_GUI_B_RANGE,
                                         .value = a->rows[i].load, .min = 0, .max = 100, .step = 20, .width = 150 });
        slit_gui_put(w, &(slit_gui_box){ .id = ID_ACT, .index = i, .text = a->rows[i].running ? L"중지" : L"시작",
                                         .len = -1, .behaviour = SLIT_GUI_B_PRESS, .width = 64 });
        slit_gui_break(w);
    }
    slit_gui_fill(w);
    slit_gui_button(w, ID_CLOSE, L"닫기", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    table_app *a = u;
    if (e->id == ID_FILTER) { a->filter = e->value; return true; }
    if (e->id == ID_LOAD && e->index >= 0 && e->index < SVC_COUNT) {
        a->rows[e->index].load = e->value; return true;
    }
    if (e->id == ID_ACT && e->index >= 0 && e->index < SVC_COUNT) {
        a->rows[e->index].running = !a->rows[e->index].running;
        if (!a->rows[e->index].running) a->rows[e->index].load = 0;
        return true;
    }
    if (e->id == ID_CLOSE) slit_gui_close(w);
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    table_app *a = (table_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE) {
        a = ((CREATESTRUCTW *)lp)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        return TRUE;
    }
    LRESULT res = 0;
    if (a && a->ui && slit_gui_handle_msg(a->ui, h, m, wp, lp, &res)) return res;
    if (m == WM_CLOSE) {
        if (a && a->ui) { slit_gui_detach(a->ui); a->ui = NULL; }
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)cmd;
    table_app app = {
        .rows = {
            { L"입력 엔진", 1, 60 },
            { L"후보 팝업 서비스", 1, 40 },
            { L"UIA 브리지", 0, 0 },
        },
    };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitTableDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 500, 220 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"서비스 표", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event,
        .user = &app, .flags = SLIT_GUI_UNICODE_GLYPHS | SLIT_GUI_COMPACT, .max_boxes = 256,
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
