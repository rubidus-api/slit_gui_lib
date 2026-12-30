# API 참조

공개 코어 헤더 [`src/slit_gui.h`](https://github.com/rubidus-api/slit_gui_lib/blob/main/src/slit_gui.h)의 전체 참조입니다. 모든 타입, 함수,
매크로는 창당 **단일 UI 스레드** 사용을 전제로 합니다.

## 창 종류와 상태 코드

```c
typedef struct slit_gui_win slit_gui_win;

typedef enum {
    SLIT_GUI_PANEL,
    SLIT_GUI_POPUP,
    SLIT_GUI_OVERLAY,
    SLIT_GUI_CHILD
} slit_gui_kind;

typedef enum {
    SLIT_GUI_OK,
    SLIT_GUI_E_ARG,
    SLIT_GUI_E_THREAD,
    SLIT_GUI_E_STATE,
    SLIT_GUI_E_FULL,
    SLIT_GUI_E_SYSTEM
} slit_gui_status;
```

| 상태 코드 | 의미 |
|---|---|
| `SLIT_GUI_OK` | 성공 |
| `SLIT_GUI_E_ARG` | 잘못된 인자, 필수 콜백 누락, 충돌 플래그(`COMPACT \| TOUCH`), 또는 `SLIT_GUI_UNOWNED` 없이 `owner == NULL`인 팝업 |
| `SLIT_GUI_E_THREAD` | 창을 생성한 스레드가 아닌 다른 스레드에서 호출함 |
| `SLIT_GUI_E_STATE` | 현재 상태에서 허용되지 않은 호출(예: `describe` 밖에서 `slit_gui_put`, 또는 소유 창에 `slit_gui_detach`) |
| `SLIT_GUI_E_FULL` | `describe` 중 정적 아레나 한도(`max_boxes` 또는 `text_units`) 초과 |
| `SLIT_GUI_E_SYSTEM` | Win32 창 또는 GDI 자원 할당·생성 실패 |

## 동작, 형태, 스타일, 플래그

```c
typedef enum {
    SLIT_GUI_B_NONE,
    SLIT_GUI_B_PRESS,
    SLIT_GUI_B_TOGGLE,
    SLIT_GUI_B_PICK,
    SLIT_GUI_B_RANGE,
    SLIT_GUI_B_EDIT,
    SLIT_GUI_B_METER,
    SLIT_GUI_B_CAPTURE,
    SLIT_GUI_B_KEYS
} slit_gui_behaviour;

enum { SLIT_GUI_RADIO, SLIT_GUI_CHOICE, SLIT_GUI_TAB };
enum { SLIT_GUI_NORMAL, SLIT_GUI_MUTED, SLIT_GUI_HEADING, SLIT_GUI_ERROR, SLIT_GUI_KEY,
       SLIT_GUI_SUCCESS, SLIT_GUI_WARN, SLIT_GUI_BOLD = 0x10 };
enum { SLIT_GUI_DISABLED = 1, SLIT_GUI_DEFAULT = 2, SLIT_GUI_CANCEL = 4,
       SLIT_GUI_MULTILINE = 8, SLIT_GUI_SWATCH = 16,
       SLIT_GUI_ALIGN_LEFT = 32, SLIT_GUI_ALIGN_CENTER = 64,
       SLIT_GUI_ALIGN_RIGHT = 128,
       SLIT_GUI_EDIT_INLINE = 256, SLIT_GUI_EDIT_NOWRAP = 512,
       SLIT_GUI_EDIT_DOCKED = 1024, SLIT_GUI_EDIT_LIVE = 2048,
       SLIT_GUI_KEYS_UPPER = 4096, SLIT_GUI_EDIT_MASKED = 8192 };
```

## `slit_gui_box`

`describe` 안에서 내보내는 텍스트 조각 또는 상호작용 컨트롤 하나를 기술합니다:

```c
typedef struct slit_gui_box {
    int id, index;
    const wchar_t *text; int len;
    int behaviour;
    int form;
    int style;
    unsigned flags;
    COLORREF swatch;
    int value, min, max, step;
    int group;
    const wchar_t *const *choices;
    wchar_t *buf; int cap;
    int width;
    const wchar_t *accept;
    const wchar_t *name;
} slit_gui_box;
```

| 필드 | 설명 |
|---|---|
| `id`, `index` | 재빌드 사이 포커스 및 이벤트 식별자 (`SLIT_GUI_B_NONE`은 `0` 사용) |
| `text`, `len` | 표시 문자열(빈 `EDIT`에서는 `MUTED` 플레이스홀더, `METER`에서는 오버레이 문구)과 길이 (`len = -1`이면 널 종료 문자까지 계산) |
| `behaviour` | `slit_gui_behaviour` 중 하나 |
| `form` | `SLIT_GUI_B_PICK`의 형태: `SLIT_GUI_RADIO`, `SLIT_GUI_CHOICE`, `SLIT_GUI_TAB` |
| `style` | 글자 스타일(`NORMAL`~`WARN`), 필요 시 `SLIT_GUI_BOLD` 비트 OR |
| `flags` | `DISABLED`, `DEFAULT`, `CANCEL`, `MULTILINE`, `SWATCH`, `ALIGN_*`, `EDIT_INLINE`, `EDIT_NOWRAP`, `EDIT_DOCKED`, `EDIT_LIVE`, `KEYS_UPPER`(`KEYS`: `accept` 검사 전에 a-z를 A-Z로 바꿈), `EDIT_MASKED`(한 줄 `EDIT`: `•` 문자로 가려 표시, `buf`는 평문 UTF-16 유지, 복사/잘라내기 차단; `MULTILINE`과 함께 쓰면 `SLIT_GUI_E_ARG`) 비트 마스크 |
| `swatch` | `SLIT_GUI_SWATCH`가 켜졌을 때 배경을 채울 `COLORREF` 색상 |
| `value`, `min`, `max`, `step` | 값 상태 (`TOGGLE`/`RADIO`/`TAB`: 0 또는 1, `CHOICE`: `min`~`max`, `RANGE`: 범위와 증감치, `METER`: `value`/`min`~`max`, `max <= 0`이면 불확정 상태) |
| `group` | 상호 배타 라디오·탭 그룹 번호 |
| `choices` | `SLIT_GUI_CHOICE`의 `min`..`max` 항목 문자열 배열. 다음 `describe`까지 포인터로 보관합니다. 펼친 목록은 앞의 256개만 보여 주고, 나머지는 왼쪽·오른쪽 화살표 키로 고릅니다 |
| `buf`, `cap` | `SLIT_GUI_B_EDIT`와 `SLIT_GUI_B_KEYS`용 호출자 버퍼와 UTF-16 단위 최대 용량 (`KEYS`는 `cap >= 1` 필요) |
| `width` | 고정 너비(DIP). `0`이면 글자 폭을 재고 `4U` 격자에 맞춰 커서 이동 |
| `accept` | `KEYS`: 상자가 받는 문자들. 복사하지 않고 포인터로 보관하므로 창이 쓰는 동안 살아 있어야 함. `NULL`이면 인쇄 가능한 모든 문자 |
| `name` | 화면 낭독기가 글자 대신 읽는 이름(복사됨). `NULL`이면 바로 앞의 라벨이나 상자의 글자. 구성요소 장의 "화면 낭독기가 읽는 이름" 참고 |

## `slit_gui_event`

`on_event(w, e, user)`로 전달됩니다:

```c
typedef struct slit_gui_event {
    int id, index;
    int kind;
    int value;
    const wchar_t *text;
} slit_gui_event;
```

`kind`는 해당 상자의 `slit_gui_behaviour`입니다. `TOGGLE`, `PICK`, `RANGE`에서는 `value`가 새
정수 값을 담습니다. `EDIT`에서는 확정 시 `value = 0`, `SLIT_GUI_EDIT_LIVE` 실시간 변경 시
`value = 1`이며 `text`가 호출자 버퍼 `buf`를 가리킵니다. `CAPTURE`(`src/mod/capture.c`)에서는
`value`가 `SLIT_GUI_KEY_CODE(vk, SLIT_GUI_MOD_*)`이고 `text`가 사람이 읽을 수 있는 키 이름입니다.
`KEYS`(`src/mod/keys.c`)에서는 글자가 바뀌면 `value = 0`, Enter(확정)는 `1`, Esc(취소)는 `2`이며
`text`가 `buf`를 가리킵니다. Esc에서도 글자는 그대로 두고, 지울지 팝업을 숨길지는 프로그램이 정합니다.

## `slit_gui_desc` 및 창 플래그

```c
enum {
    SLIT_GUI_UNICODE_GLYPHS = 1,
    SLIT_GUI_UNOWNED        = 2,
    SLIT_GUI_COMPACT        = 4,
    SLIT_GUI_TOUCH          = 8,
    SLIT_GUI_QUIT_ON_CLOSE  = 16,
    SLIT_GUI_NO_WRAP        = 32,
    SLIT_GUI_FOCUSABLE      = 64,
    SLIT_GUI_TIGHT          = 128,
    SLIT_GUI_HIDDEN         = 256,
    SLIT_GUI_INLINE_EDIT    = 512,
    SLIT_GUI_DOCKED_EDIT    = 1024
};
typedef enum { SLIT_GUI_THEME_SYSTEM, SLIT_GUI_THEME_LIGHT, SLIT_GUI_THEME_DARK } slit_gui_theme;
typedef enum { SLIT_GUI_PALETTE_INANIS, SLIT_GUI_PALETTE_PLAIN, SLIT_GUI_PALETTE_DOCUMENT, SLIT_GUI_PALETTE_CONTRAST,
               SLIT_GUI_PALETTE_TILE, SLIT_GUI_PALETTE_CATPPUCCIN, SLIT_GUI_PALETTE_GRUVBOX } slit_gui_palette;

typedef struct slit_gui_desc {
    slit_gui_kind kind;
    const wchar_t *title;
    void (*describe)(slit_gui_win *w, void *user);
    bool (*on_event)(slit_gui_win *w, const slit_gui_event *e, void *user);
    void (*on_close)(slit_gui_win *w, void *user);
    void *user;
    HWND owner;
    unsigned flags;
    int font_dip;
    int width_dip, height_dip;
    int max_boxes, text_units;
    int edit_lines, multi_lines;
    slit_gui_palette palette;
} slit_gui_desc;
```

## 창 부착 및 수명 함수

| 시그니처 | 용도 |
|---|---|
| `slit_gui_status slit_gui_attach(HWND hwnd, const slit_gui_desc *d, slit_gui_win **out)` | 호출자가 만든 `HWND`에 부착(`GWLP_USERDATA` 미사용) |
| `bool slit_gui_handle_msg(slit_gui_win *w, HWND h, UINT msg, WPARAM wp, LPARAM lp, LRESULT *out)` | 호출자 `WndProc`에서 메시지 라우팅; 소비 시 `*out` 설정 후 `true` 반환 |
| `slit_gui_status slit_gui_detach(slit_gui_win *w)` | `DestroyWindow` 전에 부착된 `slit_gui_win` 명시적 분리(`WM_NCDESTROY`에서도 자동 정리) |
| `slit_gui_status slit_gui_create(const slit_gui_desc *d, slit_gui_win **out)` | 자체 `HWND`를 여는 통합 팩토리(`PANEL`/`CHILD`는 `SLIT_GUI_HIDDEN`이 없으면 바로 표시, `POPUP`/`OVERLAY`는 숨김 생성). `d->flags`에 `SLIT_GUI_QUIT_ON_CLOSE`를 넣으면 `WM_DESTROY`에서 `PostQuitMessage(0)` 호출 |
| `slit_gui_status slit_gui_create_panel(const wchar_t *title, describe, on_event, user, int width_dip, int height_dip, slit_gui_win **out)` | `SLIT_GUI_QUIT_ON_CLOSE`를 켠 `SLIT_GUI_PANEL`을 바로 여는 인라인 문법 설탕 래퍼 |
| `slit_gui_status slit_gui_create_child(HWND parent, describe, on_event, user, slit_gui_win **out)` | `parent` 안에 `WS_CHILD \| WS_TABSTOP` 기반 `SLIT_GUI_CHILD` 자식 패널을 여는 인라인 문법 설탕(`edit_lines = 0`) |
| `slit_gui_status slit_gui_create_popup(HWND owner, describe, on_event, user, slit_gui_win **out)` | `owner`가 소유하는 숨겨진 비활성 `SLIT_GUI_POPUP`을 만드는 인라인 문법 설탕 |
| `slit_gui_status slit_gui_create_overlay(HWND owner, describe, user, slit_gui_win **out)` | `owner`가 소유하는 숨겨진 click-through `SLIT_GUI_OVERLAY`를 만드는 인라인 문법 설탕 |
| `int slit_gui_run(void)` | 표준 `GetMessageW` / `TranslateMessage` / `DispatchMessageW` 루프를 돌고 `(int)msg.wParam`을 반환하는 인라인 도우미 |
| `slit_gui_status slit_gui_show_at(slit_gui_win *w, RECT anchor)` | 화면 픽셀 `anchor` 옆에 `POPUP`/`OVERLAY` 표시, 또는 부모 클라이언트 픽셀 `anchor` 옆에 창 내부 `CHILD` 표시 |
| `slit_gui_status slit_gui_show(slit_gui_win *w)` | 숨겨진 창 다시 표시. `describe` 안에서나 `EDIT` 상자를 확정하는 중에는 `SLIT_GUI_E_STATE`를 반환합니다. `slit_gui_show_at`과 `slit_gui_edit_open`도 같습니다 |
| `slit_gui_status slit_gui_hide(slit_gui_win *w)` | 파괴하지 않고 창 숨기기 |
| `bool slit_gui_visible(const slit_gui_win *w)` | 현재 가시 상태 반환 |
| `slit_gui_status slit_gui_close(slit_gui_win *w)` | 창 파괴 및 `on_close` 호출(호출 후 `w` 무효). `on_close`가 시작된 뒤에는 `describe`와 `on_event`를 부르지 않습니다. 아직 열려 있는 `EDIT` 상자의 글자는 이벤트 없이 버려집니다 |
| `slit_gui_status slit_gui_invalidate(slit_gui_win *w)` | 새 `describe` 호출과 다시 그리기 예약. 다음에 그리기 전까지 여러 번 불러도 `describe`는 한 번만 실행됩니다. 숨긴 창은 다시 보일 때 실행됩니다. `describe`가 읽는 데이터는 그때까지 살아 있어야 합니다 |
| `slit_gui_status slit_gui_set_status(slit_gui_win *w, const wchar_t *text)` | 하단 유휴 상태 줄 설정 또는 비우기 |
| `slit_gui_status slit_gui_set_theme(slit_gui_win *w, slit_gui_theme theme)` | 창 팔레트 설정(`SLIT_GUI_THEME_SYSTEM`, `LIGHT`, `DARK` 및 다크 제목 표시줄 적용) |
| `slit_gui_status slit_gui_set_palette(slit_gui_win *w, slit_gui_palette palette)` | 창의 배색 고르기: `INANIS`(기본), `PLAIN`(흑백), `DOCUMENT`(읽기용 무채색), `CONTRAST`(눈이 덜 부신 고대비), `TILE`(평면, 강한 강조 하나), `CATPPUCCIN`, `GRUVBOX`. 배색마다 밝은 판과 어두운 판이 있음. 모르는 값은 `SLIT_GUI_E_ARG` |
| `slit_gui_status slit_gui_edit_open(slit_gui_win *w, int id, int index)` | `(id, index)` 상자의 하단 `EDIT` 편집 줄 열기 |
| `HWND slit_gui_hwnd(const slit_gui_win *w)` | 내부 Win32 `HWND` 핸들 반환 |
| `int slit_gui_px(const slit_gui_win *w, int dip)` | 창 현재 DPI 기준으로 DIP(1/96인치)를 픽셀로 변환 |
| `bool slit_gui_box_rect(const slit_gui_win *w, int id, int index, RECT *out_rect)` | 화면에 보이는 상자 `(id, index)`의 클라이언트 픽셀 `RECT` 조회(`id == 0`인 `B_NONE` 제외, 숨겨지거나 없으면 `false`) |

## `describe` 함수와 한 줄 편의 함수

| 함수 | `describe` 내부에서의 동작 |
|---|---|
| `slit_gui_put(w, &box)` | `box`와 `text`를 창 아레나에 복사 |
| `slit_gui_break(w)` | 현재 흐름 줄 마침 |
| `slit_gui_fill(w)` | 현재 줄의 남은 너비를 채움 |
| `slit_gui_text(w, text, style)` | 상호작용 없는 `SLIT_GUI_B_NONE` 텍스트 조각 추가 |
| `slit_gui_button(w, id, label, flags)` | `SLIT_GUI_B_PRESS` 버튼 추가 |
| `slit_gui_check(w, id, label, on)` | `SLIT_GUI_B_TOGGLE` 체크 상자 추가 |
| `slit_gui_radio(w, id, group, label, on)` | `SLIT_GUI_RADIO` 선택 항목 추가 |
| `slit_gui_tab(w, id, group, label, on)` | `SLIT_GUI_TAB` 탭 추가 |
| `slit_gui_choice(w, id, name, choices, n, value)` | `0`..`n-1` 범위의 `SLIT_GUI_CHOICE` 고르개 추가 |
| `slit_gui_range(w, id, name, value, lo, hi, step)` | 텍스트 없는 순수 2색 `SLIT_GUI_B_RANGE` 슬라이더 막대 추가 |
| `slit_gui_slider(w, id, name, text, value, lo, hi, step, width_dip)` | 호출자가 `text`를 넘기는(`NULL`이면 순수 2색 막대) 고정 1줄 높이·고정 폭 `width_dip` 2색 가로 슬라이더 막대(`SLIT_GUI_B_RANGE`, 채움 경계에 막대보다 약간 높은 세로 표시 막대 포함) 추가 |
| `slit_gui_edit(w, id, name, buf, cap, flags)` | `buf`에 연결된 `SLIT_GUI_B_EDIT` 편집 상자 추가 |
| `slit_gui_meter(w, text, value, max, width_dip)` | 읽기 전용 `SLIT_GUI_B_METER` 진행률 미터 추가(`max <= 0`이면 불확정 상태) |
| `slit_gui_capture(w, id, name, vk_mods, flags)` | *(선택 M2 `capture` 모듈)* `vk_mods` 키 조합을 입력받는 `SLIT_GUI_B_CAPTURE` 상자 추가(호출할 때만 링크) |
| `slit_gui_key_name(vk_mods, out, cap)` | *(선택 M2 `capture` 모듈)* `SLIT_GUI_KEY_CODE(vk, SLIT_GUI_MOD_*)` 값을 `Ctrl+`, `Shift+`, `Alt+`, `Win+` 및 키 이름으로 서식화 |
| `slit_gui_keys(w, id, name, buf, cap, accept, flags)` | `buf`에 연결된 `SLIT_GUI_B_KEYS` 상자 추가: 포커스를 받지 않는 창(`POPUP`)에서 프로그램이 글자를 넣어 주는 칸. `buf`를 보여 주고, 비었으면 `text`를 흐린 자리표시로 보여 줌(`slit_gui_put`으로 지정). 창의 첫 번째 활성 `KEYS` 상자가 입력 중으로 그려짐. Tab 이동·마우스 없음 |
| `slit_gui_feed_char(w, ch)` | *(선택 M2 `keys` 모듈)* 프로그램의 키 수신부에서 받은 글자 하나를 `w`의 첫 번째 활성 `KEYS` 상자에 넣음. 허용 문자면 덧붙이고(`KEYS_UPPER`면 a-z를 먼저 대문자로) 변경을 알림. 거부된 글자나 가득 찬 버퍼도 `SLIT_GUI_CONSUMED`라 팝업 뒤의 앱으로 새지 않음. 제어 문자와 `KEYS` 상자가 없는 창은 `SLIT_GUI_PASS`. 호출할 때만 링크 |
| `slit_gui_feed_key(w, vk, mods)` | *(선택 M2 `keys` 모듈)* 키 하나를 넣음: `VK_BACK`은 마지막 글자 삭제, `VK_RETURN`은 확정, `VK_ESCAPE`는 취소(`SLIT_GUI_CONSUMED`). `SLIT_GUI_MOD_CTRL`·`_ALT`·`_WIN`과 함께 누른 키와 그 밖의 키는 `SLIT_GUI_PASS` |
| `slit_gui_uia_enable(w)` | 화면 낭독기 지원(UI Automation, `uia` 모듈). `slit_gui_create`와 `slit_gui_attach`가 이미 호출하므로, `SLIT_GUI_NO_UIA`로 빌드한 프로그램만 필요한 창에 직접 호출합니다. 상자마다 요소가 하나씩 있어 종류, 이름, 값, 순서와 할 수 있는 동작(누르기, 켜고 끄기, 고르기, 값 넣기, 목록 펴기)을 알립니다. `UIAutomationCore.dll`, `oleaut32.dll`, `ole32.dll`은 낭독기가 처음 물을 때 읽어 들이며, 프로그램이 아직 COM을 시작하지 않았으면 그때 창의 스레드에서 단일 스레드 방식으로 시작합니다. `SLIT_GUI_EDIT_MASKED` 상자의 글자는 절대 알리지 않습니다. 다시 호출해도 아무 일도 없습니다 |
| `slit_gui_hook_nav(w, key_mask)` | *(선택 M2 `hook` 모듈)* 저수준 탐색 훅(`WH_KEYBOARD_LL`, RFC-0001 D7, 기본 비활성)을 설정/해제. `SLIT_GUI_HOOK_ARROWS`·`_PAGE`·`_ENTER_ESC`·`_TAB`·`_DIGITS` 중 선택한 키 그룹만 `w`가 표시된 동안 가로채 주입 키와 Ctrl/Alt/Win 조합은 통과시키고 key-down 소비 쌍에 맞춰 key-up을 소비하며 `w`의 키 라우터로 `PostMessageW` 전달. 숨김·파괴·분리 시 자동 언훅(`key_mask == 0`이면 즉시 해제). 호출 시에만 링크 |
| `slit_gui_native_attach(hwnd, d)` | *(선택 `native` 모듈)* 일반 Win32 컨트롤로 만든 창이 SlitGUI 색으로 밝은/어두운 설정을 따르게 합니다. 창이 없어질 때까지 유지됩니다. 컨트롤을 만든 뒤에 호출하고, 설정을 바꾸거나 새 컨트롤을 포함하려면 다시 호출합니다. `d`는 `NULL`이어도 되며 `theme`, `palette`, `flags`(`SLIT_GUI_NATIVE_TITLE`: 제목 표시줄만), `changed`를 담습니다. `changed`는 붙일 때와 바뀔 때마다 색과 함께 호출되며 Rich Edit나 직접 그리는 부분에 씁니다. 버튼·체크 상자·콤보 상자는 매니페스트에 공용 컨트롤 6이 있어야 어두워집니다. 자식 창에는 시스템 변경이 전달되지 않습니다. 팝업 메뉴와 메시지 상자는 밝게 남습니다. |
| `slit_gui_native_look_now(theme, palette, out)` | *(선택 `native` 모듈)* 지금 적용되는 색: `dark`, `back`, `field`, `raised`, `text`, `muted`, `line`. 고대비에서는 `dark`가 거짓이고 시스템 색입니다. |
| `slit_gui_ask(owner, d)` | *(선택 `dialogs` 모듈)* 모달 질문 창을 띄우고 고른 버튼의 번호를 돌려줍니다. 띄우지 못했거나 소유자 창이 없어지면 -1입니다. `d`에는 `title`, `text`(`\n`으로 줄 바꿈), 첫 줄의 `style`(`SLIT_GUI_ERROR`와 `SLIT_GUI_WARN`은 Windows 알림음도 냄), 버튼 1~4개 `buttons`와 그 수 `count`(0이면 `OK` 하나), `def`, `cancel`, `theme`, `palette`, `width_dip`를 담습니다. `cancel`은 Esc와 닫기 단추가 고르는 버튼이며, -1이거나 `def`와 같으면 둘 다 아무 일도 하지 않습니다. `describe` 안에서는 부르지 마세요. |
| `slit_gui_ask_text(owner, d, buf, cap, edit_flags)` | *(선택 `dialogs` 모듈)* 위와 같고, `buf`의 글이 든 입력 칸이 하나 있습니다. `def`를 고르면(칸에서 Enter를 눌러도) `true`이고 `buf`에 입력한 글이 들어갑니다. 아니면 `buf`는 그대로입니다. `edit_flags`는 0 또는 `SLIT_GUI_EDIT_MASKED`입니다. |
| `slit_gui_message(owner, title, text, style)` | `OK` 버튼 하나짜리 `slit_gui_ask` |
| `slit_gui_confirm(owner, title, text, yes, no)` | 버튼 글자 두 개를 직접 정하는 `slit_gui_ask`. `yes`를 고르면 `true`이고, Esc와 닫기 단추는 `no`입니다 |
| `slit_gui_ask_color(owner, d, rgb)` | *(선택 `color` 모듈, `dialogs`와 함께)* 색을 고르는 모달 창: 준비된 색, 빨강·초록·파랑 슬라이더, `#rrggbb` 입력 칸. `d`는 `slit_gui_ask`와 같습니다. `def`를 고르면 `true`이고 `*rgb`에 색이 들어갑니다. 아니면 `*rgb`는 그대로입니다. |
| `slit_gui_ask_font(owner, d, face, cap, points)` | *(선택 `font` 모듈, `dialogs`와 함께)* 글꼴을 고르는 모달 창: 설치된 글꼴을 각자의 모양으로 보여 주고 크기와 견본이 있습니다. `face`(`cap`은 32 이상)와 `points`(1~999)에 지금 글꼴을 넣어 부릅니다. `def`를 고르면 `true`이고 새 글꼴이 들어갑니다. 굵게와 기울임은 묻지 않습니다. |
| `slit_gui_put_picture(w, box, p)` | *(선택 `picture` 모듈)* 글자 앞에 작은 정사각형 그림을 붙이는 `slit_gui_put`. 일반 텍스트, `SLIT_GUI_B_PRESS`, `SLIT_GUI_TAB` 상자에 씁니다. `p`에는 아이콘 리소스(`module`, `res`), 아이콘 핸들(`icon`), 알파를 미리 곱한 BGRA 정사각형 픽셀(`px`, `size`) 중 하나를 넣습니다. 픽셀에 `SLIT_GUI_PICTURE_MASK`를 주면 글자색으로 그립니다. `SLIT_GUI_E_SYSTEM`은 그림을 읽지 못해 상자만 놓았다는 뜻입니다. |
| `slit_gui_values_put(w, id, t, n, label_dip, user)` | *(선택 `values` 모듈)* 표 `t`의 값마다 한 줄을 놓습니다. `id`는 같고 `index`는 표에서의 순서입니다 |
| `slit_gui_values_event(e, id, t, n, user)` | *(선택 `values` 모듈)* 줄에서 온 이벤트를 그 값의 `set`에 넘깁니다. `true`면 다시 그리면 됩니다. `false`는 이 표의 이벤트가 아니거나, 프로그램이 처리할 색·글꼴 버튼이라는 뜻입니다 |
| `slit_gui_values_save(t, n, path, user)` | *(선택 `values` 모듈)* `name = value` 줄을 UTF-8로 쓰고 파일을 통째로 바꿉니다. 실패하면 옛 파일이 그대로 남습니다. 새 파일이므로 접근 권한은 폴더의 것을 따릅니다. 읽기 전용 값(`set`이 0)은 쓰지 않습니다 |
| `slit_gui_values_load(t, n, path, user)` | *(선택 `values` 모듈)* 알아들은 줄마다 `set`을 부르고 모르는 이름은 건너뜁니다. `SLIT_GUI_E_ARG`: 아는 이름에 잘못된 값이 있었고 나머지는 읽었음. `SLIT_GUI_E_SYSTEM`: 파일을 읽지 못함. `SLIT_GUI_E_FULL`: 1 MB보다 큼 |
| `slit_gui_values_command(t, n, line, out, cap, user)` | *(선택 `values` 모듈)* `이름 값`은 바꾸고, `이름`은 보여 주고, 빈 줄은 모두 보여 줍니다. 하나로 정해지면 이름의 앞부분만 써도 됩니다. `out`에는 지금 값이, `SLIT_GUI_E_ARG`일 때는 쓸 수 있는 값이나 들어맞는 이름들이 들어갑니다 |
