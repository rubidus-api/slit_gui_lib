# 구성요소

코어의 모든 화면 요소는 `slit_gui_put`(또는 `src/slit_gui.h`의 한 줄 편의 함수)으로 놓습니다.
`slit_gui_box` 구조체 하나로 글자, 시각 스타일, 플래그, 동작, 현재 값을 모두 표현합니다.

![한 창에 모인 코어 컨트롤과 스타일](../../../../screenshots/comp-controls.png)

## 일반 텍스트와 스타일 (`SLIT_GUI_B_NONE`)

동작이 없는 일반 텍스트(`SLIT_GUI_B_NONE`, 기본값 0)는 탭 이동 포커스를 받지 않으며 일곱 가지
스타일과 `SLIT_GUI_BOLD` 조합으로 화면 구조를 구분합니다:

| 스타일 상수 | 표시 모양 | 주요 용도 |
|---|---|---|
| `SLIT_GUI_NORMAL` | 기본 전경색 | 입력 항목 이름, 본문 |
| `SLIT_GUI_MUTED` | 흐린 보조색 | 도움말, 플레이스홀더, 줄바꿈 설명 |
| `SLIT_GUI_HEADING` | 강조된 제목 스타일 | 구역 제목 |
| `SLIT_GUI_ERROR` | 경고/오류 색 | 입력 검증 오류, 체크섬 불일치 |
| `SLIT_GUI_KEY` | 키캡/배지 강조 스타일 | 단축키 표기, 줄 번호, 분류 태그 |
| `SLIT_GUI_SUCCESS` | 대비가 확보된 녹색 | 최신 상태 배지, 완료 게이지 |
| `SLIT_GUI_WARN` | 대비가 확보된 주황/호박색 | 업데이트 알림, 주의 배지 |
| `... \| SLIT_GUI_BOLD` | 굵은 글꼴 조합 | 강조된 상태나 오류 문구 |

```c
slit_gui_text(w, L"연결 끝점", SLIT_GUI_HEADING);
slit_gui_text(w, L"포트는 1..65535 범위여야 합니다", SLIT_GUI_ERROR | SLIT_GUI_BOLD);
slit_gui_text(w, L"Ctrl+S", SLIT_GUI_KEY);
```

## 버튼 (`SLIT_GUI_B_PRESS`)

버튼 상자는 `Space`, `Enter` 또는 클릭 시 `SLIT_GUI_B_PRESS` 이벤트를 한 번 전달합니다. 세 가지
플래그로 버튼 역할을 지정할 수 있습니다:

- `SLIT_GUI_DEFAULT`: 강조색 배경으로 칠해지며, 편집 줄이 열려 있지 않고 다른 컨트롤이 `Enter`를
  가로채지 않을 때 `Enter` 키로 바로 실행됩니다.
- `SLIT_GUI_CANCEL`: 창 어디에서든 `Esc`를 누르면(단, 열린 편집 줄 취소가 우선) 이 버튼이 눌립니다.
- `SLIT_GUI_DISABLED`: 흐리게 그려지며 키보드 포커스와 마우스 클릭을 모두 건너뜁니다.

```c
slit_gui_button(w, 22, L"적용", SLIT_GUI_DEFAULT | (valid ? 0u : SLIT_GUI_DISABLED));
slit_gui_button(w, 30, L"닫기", SLIT_GUI_CANCEL);
```

## 체크 상자 (`SLIT_GUI_B_TOGGLE`)

레이블 앞에 가로폭이 동일한 속 빈 네모와 속 찬 네모(`□` / `■`, 또는 `SLIT_GUI_UNICODE_GLYPHS`
사용 시 `☐` / `☑`)를 그리고, 라벨이 있는 활성화된 항목 아래에는 클릭할 수 있음을 알리는 1 px 강조
밑줄을 넣습니다(라벨 없는 단독 체크 상자는 밑줄을 생략합니다). 활성화할 때마다 `value`가 `0`과
`1` 사이에서 토글되어 `on_event`에 `e->value`로 전달됩니다.

```c
slit_gui_check(w, 10, L"로그인 시 자동 실행", app->autostart);
```

## 선택 계열 (`SLIT_GUI_B_PICK`): 라디오·고르개·탭

`SLIT_GUI_B_PICK`은 `form` 필드로 세 가지 상호 배타 선택 방식을 제공합니다:

- **라디오 (`SLIT_GUI_RADIO`)**: 같은 `group`에 속한 항목 앞에 가로폭이 같은 원형 기호(`●` / `○`)와
  링크형 강조 밑줄을 표시합니다. `Left`/`Right` 키로 같은 줄의 선택지를 오갈 수 있으며 선택 시
  `value = 1`이 전달됩니다.
- **고르개 (`SLIT_GUI_CHOICE`)**: 테두리와 아래쪽 화살표(`▼`)가 있는 드롭다운 선택 상자를 그립니다.
  클릭하거나 `Space`, `Enter`, `F4`, `Alt+Down`을 누르면 항목 목록이 포커스 가능한 팝업 목록으로
  열려 위아래 방향키·`Enter`·`Esc`로 고를 수 있으며, `Left`/`Right` 키로는 팝업을 열지 않고도 값을
  바로 넘길 수 있습니다.
- **탭 (`SLIT_GUI_TAB`)**: 같은 `group`을 공유하는 상단 페이지 탭입니다. 선택된 탭은 굵은 글꼴과
  배경 강조 및 하단 강조선으로 구분됩니다.

![다중 페이지 탭, 오류 강조, 키 배지, 동적 비활성화 기본 버튼](../../../../screenshots/comp-tabs.png)

```c
slit_gui_tab(w, 1, 1, L"일반", tab == 0);
slit_gui_tab(w, 2, 1, L"네트워크", tab == 1);
slit_gui_break(w);

slit_gui_radio(w, 2, 1, L"왼손", hand == 2);
slit_gui_radio(w, 3, 1, L"오른손", hand == 3);

slit_gui_choice(w, 11, 0, themes, 3, theme_idx);
```

## 상자 안 텍스트 정렬 (`SLIT_GUI_ALIGN_*`)

기본값으로 클릭형 **동작 컨트롤**(`SLIT_GUI_B_PRESS` 버튼, `SLIT_GUI_TAB`, `SLIT_GUI_CHOICE`,
`SLIT_GUI_SWATCH`)은 텍스트를 가운데 정렬하고, 일반 텍스트·폼 행 컨트롤(`SLIT_GUI_B_NONE`, `TOGGLE`,
`RADIO`, `RANGE`, `EDIT`)은 왼쪽 정렬합니다. 풀다운 메뉴 항목을 왼쪽 정렬하거나 숫자 열을 오른쪽
정렬하고 싶을 때는 `box.flags`에 `SLIT_GUI_ALIGN_LEFT`, `SLIT_GUI_ALIGN_CENTER`,
`SLIT_GUI_ALIGN_RIGHT` 중 하나를 지정해 덮어쓸 수 있습니다.

## 범위 슬라이더 (`SLIT_GUI_B_RANGE`)와 진행률 미터 (`SLIT_GUI_B_METER`)

`SLIT_GUI_B_RANGE`(조절 가능한 슬라이더)와 `SLIT_GUI_B_METER`(읽기 전용 진행막대)는 고정 1줄
높이와 고정 `width`(`describe` 시 갱신, 자동 확장 없음, `width == 0`이면 기본 `12 * cell`)의 단일
2색 가로 막대 렌더러를 공유합니다.

- **텍스트**: 숫자·퍼센트 등 문구는 호출자가 `box.text`로 직접 넘깁니다(`NULL`이면 순수 2색
  막대). 채움 경계를 기준으로 클리핑해 색을 자동 반전시켜 대비를 유지합니다.
- **슬라이더(`SLIT_GUI_B_RANGE` / `slit_gui_slider`)**: 포커스를 받을 수 있으며
  `Left`/`Right`, `PgUp`/`PgDn`, `Home`/`End`, 막대 클릭·드래그로 `min`~`max` 사이를 `step`
  단위로 비례 조절합니다. 조작 가능함을 드러내도록 채움 경계선에 막대 트랙보다 살짝 높은 세로
  표시 막대(한 줄 영역 안)를 함께 그립니다.
- **진행막대(`SLIT_GUI_B_METER` / `slit_gui_meter`)**: Tab/포커스를 건너뜁니다. `max <= 0`이면
  불확정 작업 막대로 동작합니다.
- **색상**: 기본 `ACCENT`, 또는 `SLIT_GUI_SUCCESS`, `SLIT_GUI_WARN`, `SLIT_GUI_ERROR`,
  `SLIT_GUI_SWATCH`.

```c
slit_gui_text(w, L"음량", SLIT_GUI_NORMAL);
slit_gui_slider(w, 5, 0, L"50%", volume, 0, 100, 10, 160);

slit_gui_put(w, &(slit_gui_box){
    .text = L"42%  2.4 / 5.7 MB", .len = -1, .behaviour = SLIT_GUI_B_METER,
    .style = SLIT_GUI_SUCCESS, .value = 42, .max = 100, .width = 160
});
```

## 색상 견본 (`SLIT_GUI_SWATCH`)

`box.flags`에 `SLIT_GUI_SWATCH`를 켜면 상자 배경을 `box.swatch`(`COLORREF`) 색으로 채우고, 배경
밝기를 계산해 글자색을 검정 또는 흰색으로 자동 맞춰 대비를 유지합니다. 읽기 전용 배지(`B_NONE`)와
클릭 가능한 버튼(`B_PRESS`) 모두에 쓸 수 있습니다.

![배경 밝기에 따라 검정/흰색 글자가 자동 전환되는 색상 견본](../../../../screenshots/comp-swatches.png)

## 글자 앞의 작은 그림 (`slit_gui_put_picture`)

선택 모듈 `picture`는 일반 상자, 버튼, 탭의 글자 앞에 16 DIP짜리 정사각형 그림을 하나 붙입니다. `slit_gui_put`
대신 부르면 됩니다.

```c
slit_gui_picture open = { .res = MAKEINTRESOURCEW(IDI_OPEN) };      /* 이 프로그램의 아이콘 */
slit_gui_put_picture(w, &(slit_gui_box){ .id = ID_OPEN, .text = L"열기", .len = -1,
                                         .behaviour = SLIT_GUI_B_PRESS }, &open);
```

- **아이콘 리소스**(`module`, `res`)는 필요한 크기로 읽으므로, 여러 크기가 든 아이콘이면 어느 배율에서도 선명합니다.
  **아이콘 핸들**(`icon`)에는 한 크기만 들어 있어 Windows가 늘려 그립니다.
- **픽셀**(`px`, `size`)은 맨 윗줄부터 놓인 32비트 정사각형 BGRA이고 알파를 미리 곱해 둡니다. 100·150·200%에 맞춰
  16·24·32 px를 주세요. `SLIT_GUI_PICTURE_MASK`를 주면 알파만 쓰고 글자색으로 그리므로 밝은 색, 어두운 색, 고대비,
  비활성 상태를 그대로 따라갑니다.
- SlitGUI는 이미지 파일을 풀지 않습니다. 그림이 붙은 상자는 한 줄로만 놓이고, 너무 길면 말줄임표로 끝납니다. 버튼에는
  글자도 함께 넣으세요. 그림만 있으면 화면 읽기 프로그램이 읽을 것이 없습니다.

## 화면 낭독기가 읽는 이름

모든 창은 안에 있는 상자를 화면 낭독기에 하나씩 알립니다. 종류와 이름, 값이 전해지고, Windows에 있는 말("확인란",
"선택됨")은 사용자의 언어로 읽힙니다. 낭독기나 음성 제어·시험 프로그램은 상자를 누르고 바꾸고 값을 넣을 수도 있으며,
프로그램은 키보드로 했을 때와 같은 이벤트를 받습니다. 새로 나타난 `SLIT_GUI_ERROR`, `_WARN`, `_SUCCESS` 글자와
`slit_gui_set_status`로 바꾼 글자는 바로 읽힙니다.

상자의 이름은 다음 중 먼저 있는 것입니다.

1. `slit_gui_box`의 `name`, 또는 `slit_gui_choice`, `_range`, `_slider`, `_edit`, `_capture`, `_keys`의 `name` 인자
2. 바로 앞에 놓은 라벨(제목이 아닌 일반 텍스트, 사이에 채우기가 있어도 됨). 버튼에는 쓰지 않습니다.
3. 상자 자신의 글자. 버튼, 체크 상자, 라디오 버튼, 탭은 이것이 라벨보다 먼저입니다.

```c
slit_gui_text(w, L"음량", SLIT_GUI_NORMAL);
slit_gui_slider(w, 5, 0, L"50%", volume, 0, 100, 10, 160);           /* 0: 앞의 라벨이 이름 */
slit_gui_choice(w, 6, L"거르기", filters, 3, filter);                /* 라벨이 없으니 이름이 필요 */
slit_gui_put(w, &(slit_gui_box){ .id = 7, .text = L"\x00D7", .len = 1, .name = L"닫기", .behaviour = SLIT_GUI_B_PRESS });
```

포커스를 받을 수 있는데 셋 다 없는 컨트롤에는 위험 색의 테두리와 "?"가 그려지므로, 프로그램을 처음 실행할 때 바로
보입니다. 동작은 그대로 합니다. "X"나 라벨 없는 "50%"처럼 글자만으로 뜻을 알기 어려우면 이름을 붙이세요. SlitGUI는
이름이 있는지는 알 수 있어도 좋은 이름인지는 알 수 없습니다.

상자마다 `id`와 `index`의 짝을 다르게 주세요. 짝이 같은 두 상자는 화면 낭독기에는 하나로 보여서, 첫째에서 둘째로 옮겨
가도 아무 말이 없습니다.

복구 환경용 도구처럼 화면 낭독기 지원을 빼야 하는 프로그램은 `slit_gui.h`를 포함하기 전에 `SLIT_GUI_NO_UIA`를
정의합니다. 약 13 KB가 줄어듭니다. `slit_gui_ask`와 고르기 창에는 그대로 남습니다.

## 호버·클릭 반응, 키보드 및 `Alt` 액세스 키

추가 힙 할당 없이 마우스와 키보드 모두에서 즉각적인 조작감을 제공합니다:

- **마우스 호버와 클릭 반응**: 활성화된 컨트롤 위로 마우스를 올리면 연한 배경색, 1 px 테두리,
  2 px 하단 강조 밑줄이 표시됩니다. 왼쪽 버튼을 누르면 포인터를 캡처해 눌림 배경색과 강조 테두리를
  그리고 글자를 1 px 아래로 내려 누름감을 주며, 버튼 밖에서 떼면 실행이 안전하게 취소됩니다.
  `RANGE` 게이지는 드래그로 연속 조절됩니다.
- **기하 기호 세트**: 기본 모드에서도 체크 상자(`■`/`□`), 라디오(`●`/`○`), `RANGE` 게이지
  (`■`/`□`) 모두 속 찬/속 빈 도형으로 가로폭을 동일하게 맞추며, 고르개는 `< >`를 씁니다.
  `SLIT_GUI_UNICODE_GLYPHS`를 켜면 체크·라디오·고르개가 보조 유니코드 기호(`☑`/`☐`, `◉`, `◀`, `▶`)로
  전환됩니다.
- **`Alt` 액세스 키(필요 시에만 표시)**: 편집 줄이 닫힌 상태에서 `Alt` 키를 누르고 있으면 보이는 모든
  활성 컨트롤 위에 `SLIT_GUI_KEY` 글꼴의 단일 문자 키캡 배지가 표시되고 명시적 `&` 니모닉 밑줄이
  나타납니다. 상호작용 컨트롤 레이블에 `&Apply`처럼 `&X`를 넣으면 지정 키를 우선 배정하고, 문자
  `&` 자체는 `&&`로 이스케이프하며, 나머지 컨트롤에는 `1..9`, `0`, `A..Z`가 순서대로 자동 배정됩니다.
  일반 텍스트(`SLIT_GUI_B_NONE`)는 `"R&D"`처럼 `&`를 그대로 보존하기 위해 파싱하지 않습니다.

![SLIT_GUI_UNICODE_GLYPHS와 컴팩트 밀도를 적용한 한자 후보 목록](../../../../screenshots/comp-candidates.png)

편집 줄이 닫혀 있을 때의 키보드 조작 요약:

| 키 | 동작 |
|---|---|
| `Tab` / `Shift+Tab` | 다음 / 이전 활성화 컨트롤로 포커스 이동(순환, 수직·수평 자동 스크롤). `EDIT` 상자에 오면 바로 입력할 수 있게 열림(하단에 붙는 여러 줄 상자 제외) |
| `Alt` (누르고 있기) | 액세스 키 배지(`1..9`, `0`, `A..Z`, `&X`)와 `&` 밑줄 표시 |
| `Alt+<0..9 / A..Z>` | 일치하는 컨트롤로 즉시 포커스 이동 및 화면 스크롤 |
| `Up` / `Down` | 위 / 아래 컨트롤로 포커스 이동(열린 한 줄 `EDIT`에서는 확정 후 이동) |
| `Left` / `Right` | `RANGE` 증감, `CHOICE` 순환, `RADIO`/`TAB` 전환 |
| `Space` | `PRESS` 실행, `TOGGLE` 반전, `CHOICE` 순환, `RADIO`/`TAB` 선택 |
| `Enter` | 포커스된 채 닫힌 `EDIT` 다시 열기, 컨트롤 활성화, 또는 `DEFAULT` 버튼 실행 |
| `F2` | 포커스된 `EDIT` 상자의 편집 줄 열기 |
| `PgUp` / `PgDn` / `Ctrl+Home` / `Ctrl+End` | 한 화면 또는 맨 위/아래로 줄 스크롤 |
| `Esc` | `CANCEL` 버튼이 있으면 실행, 없으면 창 닫기 |

## 전체 구성요소 종합 예제 (`WndProc` + `wWinMain`)

아래 전체 소스는 명시적 Win32 `WndProc`에 부착된 창 안에서 코어의 모든 동작(`PRESS`, `TOGGLE`,
`RADIO`, `CHOICE`, `TAB`, `RANGE`, `EDIT`), 모든 스타일(`NORMAL`, `MUTED`, `HEADING`,
`ERROR | BOLD`, `KEY`), 색상 견본(`SLIT_GUI_SWATCH`), 그리고 `DEFAULT` / `CANCEL` / `DISABLED`
버튼을 한 번에 보여 줍니다:

```c
#include "src/slit_gui.h"

typedef struct {
    slit_gui_win *ui;
    int tab;
    bool mute;
    int hand;
    int layout;
    int volume;
    wchar_t name[64];
} showcase_app;

static const wchar_t *const layouts[] = { L"두벌식", L"세벌식", L"390" };

static void describe(slit_gui_win *w, void *u) {
    showcase_app *a = u;
    slit_gui_tab(w, 1, 1, L"컨트롤", a->tab == 0);
    slit_gui_tab(w, 2, 1, L"검증", a->tab == 1);
    slit_gui_break(w);

    if (a->tab == 0) {
        slit_gui_text(w, L"코어 컨트롤", SLIT_GUI_HEADING); slit_gui_break(w);
        slit_gui_check(w, 10, L"소리 끄기", a->mute); slit_gui_break(w);
        slit_gui_radio(w, 11, 2, L"왼손", a->hand == 0);
        slit_gui_radio(w, 12, 2, L"오른손", a->hand == 1); slit_gui_break(w);
        slit_gui_text(w, L"배열", SLIT_GUI_NORMAL);
        slit_gui_choice(w, 13, 0, layouts, 3, a->layout); slit_gui_break(w);
        slit_gui_text(w, L"음량", SLIT_GUI_NORMAL);
        slit_gui_range(w, 14, 0, a->volume, 0, 100, 10); slit_gui_break(w);
        slit_gui_text(w, L"강조색", SLIT_GUI_NORMAL);
        slit_gui_put(w, &(slit_gui_box){ .text = L"#9B1B30", .len = -1, .style = SLIT_GUI_KEY,
                                         .flags = SLIT_GUI_SWATCH, .swatch = RGB(155, 27, 48) });
        slit_gui_break(w);
    } else {
        bool valid = a->name[0] != 0;
        slit_gui_text(w, L"이름", SLIT_GUI_NORMAL);
        slit_gui_edit(w, 20, 0, a->name, 64, 0); slit_gui_break(w);
        if (!valid) slit_gui_text(w, L"이름을 비울 수 없습니다", SLIT_GUI_ERROR | SLIT_GUI_BOLD);
        else slit_gui_text(w, L"확인 버튼에 Enter를 눌러 적용", SLIT_GUI_MUTED);
        slit_gui_break(w);
    }

    slit_gui_fill(w);
    slit_gui_button(w, 30, L"확인", SLIT_GUI_DEFAULT | (a->name[0] ? 0u : SLIT_GUI_DISABLED));
    slit_gui_button(w, 31, L"취소", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    showcase_app *a = u;
    switch (e->id) {
    case 1: a->tab = 0; return true;
    case 2: a->tab = 1; return true;
    case 10: a->mute = e->value != 0; return true;
    case 11: a->hand = 0; return true;
    case 12: a->hand = 1; return true;
    case 13: a->layout = e->value; return true;
    case 14: a->volume = e->value; return true;
    case 20: return true;
    case 30: case 31: slit_gui_close(w); return false;
    }
    return false;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    showcase_app *a = (showcase_app *)GetWindowLongPtrW(h, GWLP_USERDATA);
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
    showcase_app app = { .volume = 50, .name = L"SlitGUI" };
    WNDCLASSW wc = { .lpfnWndProc = wnd_proc, .hInstance = inst,
                     .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"SlitCompDemo" };
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 380, 280 };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"구성요소 종합 예제", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, inst, &app);
    if (!hwnd) return 1;

    slit_gui_desc desc = {
        .kind = SLIT_GUI_PANEL, .describe = describe, .on_event = on_event,
        .user = &app, .flags = SLIT_GUI_UNICODE_GLYPHS,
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
