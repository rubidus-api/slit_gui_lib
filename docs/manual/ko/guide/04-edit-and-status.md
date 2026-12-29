# 편집 영역과 상태 줄

SlitGUI 창은 클라이언트 영역 맨 아래에 고정된 **단 하나의** 네이티브 Win32 `EDIT` 자식 창만
사용합니다. 본문 흐름 안의 `SLIT_GUI_B_EDIT` 상자들은 평소 일반 텍스트 조각처럼 그려지다가, 편집을
열 때만 아래쪽 네이티브 입력 줄로 내용을 옮겨 받습니다.

글자 입력이 자체 구현 키 핸들러가 아닌 실제 Win32 `EDIT` 컨트롤에서 이루어지므로, Windows에 설치된
한글·일본어·중국어 입력기(IME) 조합, 클립보드 단축키, `Ctrl+A` 전체 선택, 실행 취소가 별도 작업
없이 그대로 동작합니다. 한 줄 `EDIT`는 스크롤 막대 없이 가로 스크롤(`ES_AUTOHSCROLL`)되며,
여러 줄 `EDIT`는 기본적으로 자동 줄바꿈 + 세로 스크롤 막대를 쓰고 `SLIT_GUI_EDIT_NOWRAP`을 주면
자동 줄바꿈을 끄고 가로 스크롤 막대를 함께 켭니다.

## 한 줄 편집 (`SLIT_GUI_B_EDIT`)

호출자가 소유한 `wchar_t` 버퍼(`buf`, UTF-16 단위 길이 `cap`)를 `slit_gui_edit`에 넘깁니다. 닫혀
있을 때는 연한 배경 위에 현재 문자열이 표시되고 하단 상태 줄은 옅은 상단 구분선과 함께 대기합니다.
키보드 포커스가 상자에 오면(`Tab`, 화살표, `Alt+<키>`, 창이 처음 포커스를 받을 때) 바로 편집 모드가
열려 곧장 입력할 수 있습니다. 확정이나 `Esc` 뒤에는 `Enter`, `F2`, 또는 클릭으로 다시 엽니다. 닫힌 상자에 포커스가 있는 동안에는
상태 줄 오른쪽 끝에 `Enter: edit` 안내가 보입니다. 단, 하단에 붙는 여러 줄 상자는 포커스만으로는
열리지 않고(지나갈 때마다 영역이 커졌다 줄어들지 않도록) `Enter`, `F2`, 클릭으로만 엽니다. 편집 모드가 열리면 입력 칸이 페이지 배경색(`bg`)과 포커스 테두리로
전환되고 왼쪽 필드 라벨도 진한 전경색으로 표시되어, 현재 입력 포커스가 하단에 있음을 즉시 알아볼 수
있습니다(확정 또는 `Esc` 시 다시 유휴 상태 줄로 돌아갑니다):

![창 하단에 한 줄 편집 막대가 열린 상태](../../../../screenshots/comp-edit-single.png)

```c
static wchar_t name[64] = L"SlitGUI";

slit_gui_text(w, L"이름", SLIT_GUI_NORMAL);
slit_gui_edit(w, 6, 0, name, 64, 0);
```

상자에는 `cap - 1`단위까지만 들어가며, 그보다 더 치면 받지 않습니다. SlitGUI는 복사본이 아니라 포인터를
보관합니다. 그래서 `buf`는 그 상자를 빼고 그린 `describe`가 끝나고, 열려 있었다면 마지막 `EDIT` 이벤트까지
온 뒤에 해제해야 합니다. 선택 상자의 `choices` 배열과 그 글자들도 다음 `describe`까지 그대로 두어야 합니다.
다른 상자에 `slit_gui_edit_open`을 부르면 클릭했을 때처럼 열려 있던 상자를 먼저 확정합니다.

`Enter`(또는 `Tab`)로 확정하면 편집한 문자열을 `buf`에 복사한 뒤 편집 줄을 닫고, `on_event`에
`kind = SLIT_GUI_B_EDIT`, `e->value = 0`, `e->text = buf`를 보냅니다. `Enter`는 항상 이벤트를
보내고, `Tab`·화살표·다른 곳 클릭으로 빠져나갈 때는 상자를 연 뒤 내용이 바뀐 경우에만 보냅니다. 다른
컨트롤을 클릭하면 상자를 확정하고 그 클릭으로 바로 그 컨트롤이 동작합니다. `Esc`를 누르면 이벤트 없이
닫습니다(`SLIT_GUI_EDIT_LIVE`가 없으면 `buf`는 이전 값 그대로 유지됩니다).

### 플레이스홀더와 실시간 변경 알림 (`SLIT_GUI_EDIT_LIVE`)

- **빈 칸 플레이스홀더**: `SLIT_GUI_B_EDIT` 상자에 `buf`와 함께 `box.text`를 지정하면, 버퍼가 비어
  있는(`buf[0] == 0`) 닫힌 상태에서 `box.text`가 `SLIT_GUI_MUTED` 색으로 표시됩니다. 글자가 들어
  있으면 `buf`의 첫 줄이 정상 전경색으로 그려집니다.
- **실시간 `EN_CHANGE` 이벤트**: `box.flags`에 `SLIT_GUI_EDIT_LIVE`를 켜면 입력 도중 `EN_CHANGE`마다
  `buf`를 갱신하고 `on_event`로 `e->value = 1` 이벤트를 즉시 보냅니다(확정 시에는 `e->value = 0`).
  열려 있는 네이티브 `EDIT` 컨트롤을 닫거나 재생성하지 않으므로 실시간 `describe` 재빌드 중에도
  캐럿 위치와 IME 조합이 끊기지 않습니다. (`Esc` 복구가 필요한 필드는 열기 전에 백업하세요.)

### 가려진 비밀번호 입력 (`SLIT_GUI_EDIT_MASKED`)

한 줄 `SLIT_GUI_B_EDIT` 상자에 `SLIT_GUI_EDIT_MASKED`를 켜면 호출자 버퍼 `buf`에는 평문 UTF-16을
유지하면서 화면에는 `•`(`U+2022`) 문자로 가려 표시합니다:

- 버퍼가 비어 있을 때는 플레이스홀더(`box.text`)가 가려지지 않고 `SLIT_GUI_MUTED` 색으로 보입니다.
- 편집 중에는 네이티브 `EDIT`에 `ES_PASSWORD`와 `U+2022`를 적용하고 복사/잘라내기(`Ctrl+C`,
  `Ctrl+X`, `WM_COPY`, `WM_CUT`)를 차단합니다. 추가 스레드나 창 생성 후 힙 할당은 없고, 플래그
  전환 시 생기는 임시 사본도 해제 전에 지웁니다.
- `SLIT_GUI_MULTILINE`과 함께 지정하면 `SLIT_GUI_E_ARG`를 반환합니다. `SLIT_GUI_EDIT_LIVE`,
  `SLIT_GUI_EDIT_INLINE`, `SLIT_GUI_EDIT_DOCKED`와는 함께 쓸 수 있습니다.

## 여러 줄 편집 (`SLIT_GUI_MULTILINE`)

설정 파일이나 메모 등 여러 줄 텍스트에는 `box.flags`에 `SLIT_GUI_MULTILINE`을 추가합니다. 평소와
편집 시의 높이는 `slit_gui_desc`의 두 필드로 제어합니다:

- `edit_lines`: 한 줄 편집/유휴 상태의 줄 수 (`0`이면 기본 `1`줄).
- `multi_lines`: `MULTILINE` 상자가 열렸을 때 확장될 줄 수 (`0`이면 기본 `6`줄).

![메모장 예제에서 8줄 네이티브 EDIT 영역이 열린 모습](../../../../screenshots/comp-edit-multiline.png)

여러 줄 편집 중에는 `Enter`가 줄바꿈을 입력하고, **`Ctrl+Enter`**가 입력을 확정하여 `on_event`로
`SLIT_GUI_B_EDIT`를 전달합니다. `Tab`은 다음 칸으로 이동하므로 탭 문자는 **`Ctrl+Tab`**으로
입력합니다. `Esc`는 마찬가지로 변경 없이 취소합니다. 멀티라인 편집기 상단에는
**`[✓]`**(확정)·**`[×]`**(취소) 버튼이 달린 헤더 막대가 함께 표시됩니다. 하단 고정 멀티라인
편집기는 상단 헤더를 위아래로 끌어 높이를 조절하고, 제자리(`SLIT_GUI_EDIT_INLINE`) 멀티라인
편집기는 헤더로 위치를 옮기거나 오른쪽·아래 테두리 및 모서리 그립으로 크기를 조절할 수 있으며,
상위 창 크기가 줄어들면 편집기 위치와 크기가 자동으로 창 안쪽으로 다시 클램핑됩니다.

## 제자리 편집 기본값 및 하단 편집 바 (`SLIT_GUI_EDIT_DOCKED` / `SLIT_GUI_DOCKED_EDIT`)

기본값으로 모든 `SLIT_GUI_B_EDIT` 컨트롤은 하단 상태 표시줄을 건드리지 않고 클릭한 상자 위치에서
**제자리 편집**으로 열립니다. 대신 하단 편집 바에서 입력하게 하려면 개별 상자에
`SLIT_GUI_EDIT_DOCKED` 또는 창 플래그에 `SLIT_GUI_DOCKED_EDIT`를 지정하세요(왼쪽 고정 라벨과
오른쪽 입력 상자 프레임을 분리해 세로 중앙 정렬로 표시하며, `SLIT_GUI_MULTILINE`에서는 `[✓]`/`[×]`
상단 헤더와 높이 드래그 바가 제공됩니다). `SLIT_GUI_DOCKED_EDIT` 창 안에서도 특정 칸만 제자리에서
열고 싶다면 `SLIT_GUI_EDIT_INLINE`을 지정할 수 있고, `SLIT_GUI_EDIT_NOWRAP`으로 멀티라인 자동
줄바꿈 여부를 전환합니다.

## 다크 / 라이트 / 시스템 테마 설정 (`slit_gui_set_theme`)

`slit_gui_set_theme(w, theme)`에 `SLIT_GUI_THEME_SYSTEM`, `SLIT_GUI_THEME_LIGHT`,
`SLIT_GUI_THEME_DARK`를 넘겨 Windows 시스템 앱 테마 추종과 라이트/다크 팔레트 강제 적용을
전환할 수 있으며, 최상위 창 제목 표시줄도 다크 모드에 맞춰 함께 전환됩니다(OS 고대비 설정이 켜진
경우 시스템 고대비 색상이 우선합니다).

밝은 판과 어두운 판을 어느 배색에서 가져올지는 `slit_gui_set_palette(w, palette)`(만들 때는
`slit_gui_desc.palette`)로 고릅니다.

| 배색 | 모양 |
|---|---|
| `SLIT_GUI_PALETTE_INANIS` | 기본: 보라 바탕, 주황 초점 |
| `SLIT_GUI_PALETTE_PLAIN` | 흰 바탕 검은 글자와 그 반전. 흑백 화면·인쇄용으로, 뜻은 색이 아니라 글자와 기호로 전함 |
| `SLIT_GUI_PALETTE_DOCUMENT` | 읽기용 무채색 바탕에 파란 강조 |
| `SLIT_GUI_PALETTE_CONTRAST` | 눈이 덜 부신 고대비: 글자와 상태 색이 모두 7:1 이상, 순백·순흑 바탕은 쓰지 않음 |
| `SLIT_GUI_PALETTE_TILE` | 평면적인 흰색 또는 검정 계열에 강한 파랑 하나 |
| `SLIT_GUI_PALETTE_CATPPUCCIN` | Catppuccin의 Latte와 Mocha를 따름 |
| `SLIT_GUI_PALETTE_GRUVBOX` | Gruvbox의 라이트와 다크를 따름 |

값은 작업공간 디자인 가이드의 것이며, 마지막 두 배색은 글자가 잘 읽히도록 일부 색의 밝기를 옮겼습니다.
`examples/palettes.c`에서 모든 모양을 볼 수 있고, 원본의 저작권 표시는 `THIRD-PARTY.md`에 있습니다.

## 코드에서 편집 모드 직접 열기

읽기 전용 뷰어 위의 **편집** 버튼이나 메뉴에서 특정 `EDIT` 상자를 곧바로 열고 싶다면
`slit_gui_edit_open(w, id, index)`를 호출하세요:

```c
if (e->id == BTN_EDIT) {
    slit_gui_edit_open(w, ID_DOC_EDIT, 0);
    return false;
}
```

![여러 줄 편집 확정 후 줄 번호와 요약 배지가 갱신된 문서 뷰어](../../../../screenshots/comp-notepad.png)

## 유휴 상태 줄 (`slit_gui_set_status`)

편집 상자가 닫혀 있을 때 아래쪽 줄은 깔끔한 상태 표시줄 역할을 합니다. `on_event`나 명령 실행 뒤
`slit_gui_set_status(w, L"설정을 저장했습니다")`를 호출하면 레이아웃을 어지럽히지 않고 짧은 결과를
알릴 수 있으며, `NULL`을 넘기면 지워집니다.

## 완전한 편집 및 상태 줄 프로그램 (`WndProc` + `wWinMain`)

호스트 `HWND`에 SlitGUI를 부착한 뒤 한 줄 `EDIT` 제목 입력, `edit_lines = 1`·`multi_lines = 6`
설정의 `SLIT_GUI_MULTILINE` 노트 버퍼, `slit_gui_edit_open` 호출 버튼, `slit_gui_set_status`
상태 피드백을 모두 포함한 전체 코드입니다:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    wchar_t title[64];
    wchar_t notes[512];
} edit_app;

static void describe(slit_gui_win *w, void *u) {
    edit_app *a = u;
    slit_gui_button(w, 1, L"메모 편집", 0);
    slit_gui_button(w, 2, L"상태 지우기", 0);
    slit_gui_fill(w);
    slit_gui_button(w, 3, L"닫기", SLIT_GUI_CANCEL);
    slit_gui_break(w);

    slit_gui_text(w, L"제목", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 10, 0, a->title, 64, 0);
    slit_gui_break(w);

    slit_gui_text(w, L"메모", SLIT_GUI_NORMAL);
    slit_gui_edit(w, 11, 0, a->notes, 512, SLIT_GUI_MULTILINE);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    if (e->id == 1) { slit_gui_edit_open(w, 11, 0); return false; }
    if (e->id == 2) { slit_gui_set_status(w, NULL); return false; }
    if (e->id == 3) { slit_gui_close(w); return false; }
    if (e->kind == SLIT_GUI_B_EDIT) {
        slit_gui_set_status(w, e->id == 10 ? L"제목을 갱신했습니다" : L"메모를 반영했습니다");
        return true;
    }
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    edit_app *a = (edit_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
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
    edit_app app = { .title = L"config.ini", .notes = L"첫째 줄\r\n둘째 줄" };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitEditDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 380, 260 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"편집 및 상태 줄", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event,
        .user = &app, .edit_lines = 1, .multi_lines = 6,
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
