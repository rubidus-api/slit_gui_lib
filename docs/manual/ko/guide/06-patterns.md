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
