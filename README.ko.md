**한국어** | [English](README.md) — **Slit GUI Library v0.0.22** — [Pages](https://rubidus-api.github.io/slit_gui_lib/) — [ZIP(Windows x64)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.22/slit_gui-0.0.22-win-x64.zip) · [PDF(en)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.22/slit-gui-manual-0.0.22-en.pdf) · [PDF(ko)](https://github.com/rubidus-api/slit_gui_lib/releases/download/v0.0.22/slit-gui-manual-0.0.22-ko.pdf) · [HTML(ko)](https://rubidus-api.github.io/slit_gui_lib/ko/manual/)

# Slit GUI Library

<img src="docs/assets/icon.svg" alt="Slit GUI Library icon" width="128" height="128" align="right"> **C23으로 쓴 Windows용 작은 GUI 라이브러리로, 시스템에 가까이 있으면서 사용자와는 몇 마디만 주고받는 프로그램을 위한 것입니다: 입력기(IME), 드라이버의 사용자 모드 쪽, WinPE에서도 도는 아주 작은 도구.** 화면의 모든 것을 텍스트 조각(text span) 하나로 만들며, C 런타임 없이 시스템 DLL 네 개만 씁니다.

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

## 받기와 설치

Windows x64용 [릴리스 ZIP](https://github.com/rubidus-api/slit_gui_lib/releases/latest)에는
`include/slit_gui.h`, `lib/libslit.a`(mingw-w64 gcc 또는 clang용), 바로 실행되는 예제가 들어 있습니다.
소스에서 빌드할 수도 있습니다: 라이브러리는 `src/core/`의 파일들이고, 프로그램과 함께 컴파일합니다.

## 빠른 사용

제목, 체크 상자, 닫기 버튼이 있는 창입니다(`quick.c`, 프로젝트 맨 위 폴더에 둡니다):

```c
#include "src/slit_gui.h"

static bool mute = false;

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_text(w, L"Audio", SLIT_GUI_HEADING);
    slit_gui_break(w);
    slit_gui_check(w, 1, L"Mute output", mute);
    slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, 2, L"Close", SLIT_GUI_CANCEL);
}

static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u;
    if (e->id == 1) {
        mute = e->value != 0;
        return true;
    }
    if (e->id == 2) {
        slit_gui_close(w);
    }
    return false;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    slit_gui_win *win = NULL;
    if (slit_gui_create_panel(L"SlitGUI Quick", describe, on_event, NULL,
                              320, 160, &win) != SLIT_GUI_OK) {
        return 1;
    }
    return slit_gui_run();
}
```

```sh
x86_64-w64-mingw32-gcc -std=c2x -Os -Wall -Wextra -Werror -mwindows -municode \
  -o quick.exe quick.c src/core/*.c -lkernel32 -luser32 -lgdi32 -ladvapi32
```

![빠른 사용 예제 창: Audio, Mute output, Close](screenshots/quick-start.png)

## 기능

- **모든 것이 텍스트입니다.** 동작이 붙은 텍스트가 버튼, 체크 상자, 선택, 슬라이더, 탭, 메뉴 항목이 됩니다. 상태는 색만이
  아니라 글자에도 나타납니다: `[x]`, `< Dark >`, `50 %`.
- **화면에는 네 가지만 있습니다:** 텍스트, 채움, 박스, 그림. 입체 테두리도, 기본 컨트롤 흉내도 없습니다.
- **값도 텍스트입니다.** 값 표 하나가 설정 창, `이름 = 값` 꼴의 텍스트 파일, 입력한 명령에 함께 쓰입니다.
- **크기는 DIP(1/96인치) 단위**이며, 창마다 그 DPI에 맞게 늘어납니다.
- **남의 프로세스 안에서도 안전합니다.** 입력기처럼 다른 프로그램 안에서 돌 수 있고, 프로세스 전체 설정을 바꾸지 않으며,
  C 런타임이 필요 없고, 창을 만든 뒤에는 메모리를 새로 잡지 않습니다.
- **작습니다.** 시스템 DLL 네 개(kernel32, user32, gdi32, advapi32)만 쓰고, 나머지는 있을 때만 씁니다.

![Slit GUI Library 코어 컨트롤](screenshots/comp-controls.png)

## 기술

C23, Win32(GDI). gcc 또는 clang(mingw-w64, llvm-mingw)으로 빌드합니다.

## 하지 않는 것

레이아웃 엔진, 서식 있는 텍스트나 차트 위젯 모음, 여러 운영체제용 툴킷, 커널 모드 라이브러리가 아닙니다. 그림 파일을 풀지
않습니다.

## 상태

마일스톤 M1(코어)의 미리보기입니다: 창(`PANEL`, `CHILD`, `POPUP`, `OVERLAY`, 또는 직접 쓴 `WndProc`에
붙이기), 상자(텍스트, 체크, 라디오, 선택, 범위, 누름, 편집, 탭), 편집 줄, 줄 단위 스크롤, 터치, 밝은/어두운
배색(`inanis`, `plain`, `document`, `contrast`, `tile`, `catppuccin`, `gruvbox`), `SLIT_GUI_EDIT_MASKED`, `capture`·`keys`·`hook`(포커스 없이 이동 키 받기)·`uia`(화면 읽기 프로그램)·`native`(일반 Win32 창의 다크 모드)·`dialogs`(알림·질문·입력 창)·`values`(표 하나로 만드는 설정 창·파일·명령)·`color`와 `font`(색·글꼴 고르기)·`picture`(글자 앞의 작은 그림) 모듈이 있습니다. 1.0 전까지는
API가 바뀔 수 있습니다.

시험한 것: ASan/UBSan 아래의 호스트 단위 시험, Windows x64 빌드(mingw-w64 gcc)와 임포트·크기 검사,
[`examples/`](examples/)의 모든 예제를 Windows 11에서 스스로 키를 눌러 이벤트를 대조하는 시험(x64와 x86 빌드),
코어의 마우스 입력과 DPI 변경, 150% 배율 화면, 고대비 시험. 시험하지 못한 것: arm64 빌드, Windows 10 이하, 실제 터치 화면.

## 문서

- 매뉴얼: [웹(ko)](https://rubidus-api.github.io/slit_gui_lib/ko/manual/) ·
  [PDF(ko)](https://github.com/rubidus-api/slit_gui_lib/releases/latest) · 원본
  [`docs/manual/`](docs/manual/ko/README.md): 구성요소, 배치, 창, 패턴, 빌드, API 참조.
- [`examples/`](examples/README.md): 예제마다 무엇을 보여 주는지.
- [CHANGELOG](CHANGELOG.md)

## 빌드

- `sh tests/run.sh`: 호스트 C 단위 시험(ASan/UBSan), 라이브러리 크기 검사, Windows x64 크로스 빌드와 DLL 임포트/격리 검사를 실행합니다.
- `sh scripts/dist.sh`: Windows x64 빌드를 `dist/`에 묶습니다.

`x86_64-w64-mingw32-gcc`와 호스트 C 컴파일러가 필요하고, 일부 검사에는 Python 3이 필요합니다.

## 저작권과 라이선스

Copyright (c) 2026 rubidus <rubidus [at] gmail.com>

MIT: 고지를 남기면 자유롭게 쓰고, 복사하고, 고치고, 나눌 수 있습니다. [LICENSE](LICENSE)를 보세요.
