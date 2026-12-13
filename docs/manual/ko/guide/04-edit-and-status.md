# 편집 영역과 상태 줄

SlitGUI 창은 클라이언트 영역 맨 아래에 고정된 **단 하나의** 네이티브 Win32 `EDIT` 자식 창만
사용합니다. 본문 흐름 안의 `SLIT_GUI_B_EDIT` 상자들은 평소 일반 텍스트 조각처럼 그려지다가, 편집을
열 때만 아래쪽 네이티브 입력 줄로 내용을 옮겨 받습니다.

글자 입력이 자체 구현 키 핸들러가 아닌 실제 Win32 `EDIT` 컨트롤에서 이루어지므로, Windows에 설치된
한글·일본어·중국어 입력기(IME) 조합, 클립보드 단축키, 블록 지정, 실행 취소가 별도 작업 없이 그대로
동작합니다.

## 한 줄 편집 (`SLIT_GUI_B_EDIT`)

호출자가 소유한 `wchar_t` 버퍼(`buf`, UTF-16 단위 길이 `cap`)를 `slit_gui_edit`에 넘깁니다. 닫혀
있을 때는 연한 배경 위에 현재 문자열이 표시되며, `Enter`, `F2`, 또는 클릭으로 열면 왼쪽에 필드
이름과 함께 아래쪽 편집 줄이 열립니다:

![창 하단에 한 줄 편집 막대가 열린 상태](../../../../screenshots/comp-edit-single.png)

```c
static wchar_t name[64] = L"SlitGUI";

slit_gui_text(w, L"이름", SLIT_GUI_NORMAL);
slit_gui_edit(w, 6, name, 64, 0);
```

`Enter`(또는 `Tab`)로 확정하면 편집한 문자열을 `buf`에 복사한 뒤 편집 줄을 닫고, `on_event`에
`kind = SLIT_GUI_B_EDIT`, `e->text = buf`를 보냅니다. `Esc`를 누르면 변경 내용을 버리고 이벤트를
발생시키지 않은 채 닫습니다.

## 여러 줄 편집 (`SLIT_GUI_MULTILINE`)

설정 파일이나 메모 등 여러 줄 텍스트에는 `box.flags`에 `SLIT_GUI_MULTILINE`을 추가합니다. 평소와
편집 시의 높이는 `slit_gui_desc`의 두 필드로 제어합니다:

- `edit_lines`: 한 줄 편집/유휴 상태의 줄 수 (`0`이면 기본 `1`줄).
- `multi_lines`: `MULTILINE` 상자가 열렸을 때 확장될 줄 수 (`0`이면 기본 `6`줄).

![메모장 예제에서 8줄 네이티브 EDIT 영역이 열린 모습](../../../../screenshots/comp-edit-multiline.png)

여러 줄 편집 중에는 `Enter`가 줄바꿈을 입력하고, **`Ctrl+Enter`**가 입력을 확정하여 `on_event`로
`SLIT_GUI_B_EDIT`를 전달합니다. `Esc`는 마찬가지로 변경 없이 취소합니다.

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
