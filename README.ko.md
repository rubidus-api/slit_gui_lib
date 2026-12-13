**한국어** | [English](README.md) · [Pages](https://rubidus-api.github.io/slit_gui_lib/) · [매뉴얼](https://rubidus-api.github.io/slit_gui_lib/ko/manual/) · [PDF](https://rubidus-api.github.io/slit_gui_lib/download/slit-gui-manual-0.1.0-m1-ko.pdf)

# SlitGUI

C23으로 쓴, Windows용 아주 작고 단순한 GUI 라이브러리입니다. 바탕은 단 하나, 텍스트 조각(text span)입니다.

![SlitGUI 코어 컨트롤](screenshots/comp-controls.png)

시스템에 가까이 있으면서 사용자와는 몇 마디만 주고받는 프로그램을 위한 것입니다. 입력기(IME), 드라이버의 사용자 모드 쪽,
WinPE에서도 도는 아주 작은 도구가 그 예입니다.

## 무엇인가

- **모든 것이 텍스트입니다.** 동작이 붙은 텍스트가 버튼, 체크 상자, 선택, 슬라이더, 탭, 메뉴 항목이 됩니다. 상태는 색만이
  아니라 글자에도 나타납니다: `[x]`, `< Dark >`, `50 %`.
- **화면에는 네 가지만 있습니다:** 텍스트, 채움, 박스, 그림. 입체 테두리도, 기본 컨트롤 흉내도 없습니다.
- **값도 텍스트입니다.** 값 표 하나가 설정 창, `이름 = 값` 꼴의 텍스트 파일, 입력한 명령에 함께 쓰입니다.
- **크기는 DIP(1/96인치) 단위**이며, 창마다 그 DPI에 맞게 늘어납니다.
- **남의 프로세스 안에서도 안전합니다.** 입력기처럼 다른 프로그램 안에서 돌 수 있고, 프로세스 전체 설정을 바꾸지 않으며,
  C 런타임이 필요 없고, 창을 만든 뒤에는 메모리를 새로 잡지 않습니다.
- **작습니다.** 시스템 DLL 네 개(kernel32, user32, gdi32, advapi32)만 쓰고, 나머지는 있을 때만 씁니다.

## 무엇이 아닌가

레이아웃 엔진, 서식 있는 텍스트나 차트 위젯 모음, 여러 운영체제용 툴킷, 커널 모드 라이브러리가 아닙니다. 그림 파일을 풀지
않습니다.

## 상태

마일스톤 M1 미리보기: [`src/slit_gui.h`](src/slit_gui.h) 아래에 명시적 Win32 창 부착 API
(`slit_gui_attach` / `slit_gui_handle_msg` / `slit_gui_detach` 및 팝업용 `slit_gui_create` 편의 래퍼)와
코어(줄바꿈되는 같은 높이의 상자들, 4U 탭 정지 격자 정렬, 아래쪽 편집 줄, 줄 단위 스크롤,
`PANEL` / `POPUP` / `OVERLAY`, `SLIT_GUI_TOUCH`)가 구현되어 있으며, [`examples/`](examples/)에 시험을
겸한 CRT 없는 예제 14종이 있습니다. 구성요소별 상세 스크린샷, 완전한 `WndProc` + `wWinMain`/무 CRT `start`
전체 소스 예제, API 문서는 [`docs/manual/`](docs/manual/ko/README.md), 온라인
[rubidus-api.github.io/slit_gui_lib/ko/manual/](https://rubidus-api.github.io/slit_gui_lib/ko/manual/),
[PDF 매뉴얼](https://rubidus-api.github.io/slit_gui_lib/download/slit-gui-manual-0.1.0-m1-ko.pdf)에서
볼 수 있습니다. 목록, 메뉴, 값, 대화상자, 고르개, 그림은 나중에 모듈로 들어옵니다.

## 빌드와 시험

- `sh tests/run.sh`: 호스트 C 단위 시험(ASan/UBSan), 라이브러리 크기 검사, Windows x64 크로스 빌드와 DLL 임포트/격리 검사를 실행합니다.
- `sh scripts/dist.sh`: Windows x64 빌드를 `dist/`에 묶습니다.

## 기술

C23, Win32(GDI). gcc 또는 clang(mingw-w64, llvm-mingw)으로 x64, x86, arm64용을 빌드합니다.
[MIT](LICENSE) 라이선스.
