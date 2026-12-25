/* Just enough of <windows.h> for src/slit_gui.h in a host test. Nothing here is defined or called:
 * a test of a module includes the public header for its types. */
#ifndef SLIT_HOST_WINDOWS_H
#define SLIT_HOST_WINDOWS_H
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>
typedef void *HWND, *HICON, *HINSTANCE, *HMENU, *LPVOID;
typedef unsigned UINT, COLORREF;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM, LRESULT;
typedef struct { int left, top, right, bottom; } RECT;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; } MSG;
int GetMessageW(MSG *m, HWND h, UINT a, UINT b);
int TranslateMessage(const MSG *m);
LRESULT DispatchMessageW(const MSG *m);
#define RGB(r, g, b) ((COLORREF)((unsigned)(r) | (unsigned)(g) << 8 | (unsigned)(b) << 16))
#endif
