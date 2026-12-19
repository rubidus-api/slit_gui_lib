**한국어** | [English](README.md) — **Slit GUI Library v0.0.13** — [Pages](https://rubidus-api.github.io/slit_gui_lib/) — [ZIP(Windows x64)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.13/slit_gui-0.0.13-win-x64.zip) · [PDF(en)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.13/slit-gui-manual-0.0.13-en.pdf) · [PDF(ko)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.13/slit-gui-manual-0.0.13-ko.pdf) · [HTML(ko)](https://rubidus-api.github.io/slit_gui_lib/ko/manual/)

# Slit GUI Library

C23으로 쓴, Windows용 아주 작고 단순한 GUI 라이브러리입니다. 바탕은 단 하나, 텍스트 조각(text span)입니다. 판은 **0.0.13**입니다.

![Slit GUI Library 코어 컨트롤](screenshots/comp-controls.png)

시스템에 가까이 있으면서 사용자와는 몇 마디만 주고받는 프로그램을 위한 것입니다. 입력기(IME), 드라이버의 사용자 모드 쪽,
WinPE에서도 도는 아주 작은 도구가 그 예입니다.

## 배경

SlitGUI는 아주 적은 용량으로 가볍고 빠르게 동작하는 Windows GUI 프로그램을 만들기 위한 라이브러리입니다. 실무에서 쓰이는
많은 도구는 버튼 몇 개, 옵션 설정, 짧은 텍스트 메시지, 많아야 에디트 컨트롤 한두 개만으로도 충분히 제 역할을 합니다.
SlitGUI는 이런 프로그램을 간단하고 안전하게 구현할 수 있도록 설계되었으며, AI와 함께 간단한 Windows용 도구를 만들 때도
복잡한 화면 구성과 보일러플레이트를 한 단계 더 덜어 줍니다.

컴퓨터 성능이 높아지면서 오늘날에는 간단한 도구조차 GUI 자원을 아끼지 않고, 심지어 Electron이나 Chromium 기반
브라우저 위에서 JavaScript 웹 앱으로 띄우는 일이 흔해졌습니다. 전 세계 규모로 보면 이는 막대한 메모리와 에너지, 하드웨어
자원의 낭비입니다. 반대로 성능이 낮거나 버벅대는 PC에서도 가볍고 민첩하게 돌아가는 프로그램이 있다면, 오래된 장비와 제한된
환경에서도 훨씬 더 많은 일을 해낼 수 있습니다.

DOS 시절을 떠올려 보면 8MHz 남짓한 16비트 컴퓨터로도 매우 전문적인 업무를 거뜬히 처리했습니다. 도구에 한 번 익숙해지고
나면, 화면을 꾸미는 화려한 장식보다 손끝으로 전해지는 즉각적이고 일관된 조작감이 훨씬 더 중요합니다. SlitGUI는 입체 장식과
무거운 위젯 계층을 덜어 내고, 같은 높이의 텍스트 조각(text span)과 Win32 GDI 렌더링만으로 예측 가능한 반응 속도와
조작감에 집중합니다.

[gates](https://github.com/rubidus-api/gates_gui_lib)가 있음에도 SlitGUI를 따로 만든 이유는, 아주 작고
단순한 도구를 더 가볍고 편하게 만들기 위함입니다. 또한 스마트폰 위의 원격 데스크톱처럼 화면이 매우 작고 터치 조작이 불편한
환경에서도, 규칙적인 줄 간격과 일관된 텍스트 인터페이스로 늘 같은 감각 그대로 컴퓨터를 빠르고 간편하게 다룰 수 있도록
지향합니다.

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

마일스톤 M1 미리보기: [`src/slit_gui.h`](src/slit_gui.h) 아래에 대칭 4종 생성 래퍼
(`slit_gui_create_panel`, `slit_gui_create_child`, `slit_gui_create_popup`,
`slit_gui_create_overlay`, `slit_gui_create`, `slit_gui_run`, 선택적 `SLIT_GUI_QUIT_ON_CLOSE`)와
명시적 Win32 창 부착 API(`slit_gui_attach` / `slit_gui_handle_msg` / `slit_gui_detach`)를 함께 제공하며,
코어(줄바꿈되는 같은 높이의 상자들, 4U 탭 정지 격자 정렬, 아래쪽 편집 줄, 줄 단위 스크롤,
`PANEL` / `CHILD` / `POPUP` / `OVERLAY`, `SLIT_GUI_TOUCH`)가 구현되어 있으며, [`examples/`](examples/)에 시험을
겸한 CRT 없는 예제 14종이 있습니다. 구성요소별 상세 스크린샷, 완전한 `WndProc` + `wWinMain`/무 CRT `start`
전체 소스 예제, API 문서는 [`docs/manual/`](docs/manual/ko/README.md), 온라인
[rubidus-api.github.io/slit_gui_lib/ko/manual/](https://rubidus-api.github.io/slit_gui_lib/ko/manual/),
[PDF 매뉴얼](https://rubidus-api.github.io/slit_gui_lib/download/slit-gui-manual-0.0.13-ko.pdf)에서
볼 수 있습니다. 목록, 메뉴, 값, 대화상자, 고르개, 그림은 나중에 모듈로 들어옵니다.

## 빌드와 시험

- `sh tests/run.sh`: 호스트 C 단위 시험(ASan/UBSan), 라이브러리 크기 검사, Windows x64 크로스 빌드와 DLL 임포트/격리 검사를 실행합니다.
- `sh scripts/dist.sh`: Windows x64 빌드를 `dist/`에 묶습니다.

## 기술

C23, Win32(GDI). gcc 또는 clang(mingw-w64, llvm-mingw)으로 x64, x86, arm64용을 빌드합니다.
[MIT](LICENSE) 라이선스.
