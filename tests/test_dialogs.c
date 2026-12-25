/* uses: src/core/base.c src/mod/dialogs.c */
/* Dialogs module (T014): the text's lines, which button Esc and close choose, the place on the
 * screen, and the copied text. The Win32 side is examples/dialogs.c. */
#include "t.h"
#include "../src/core/mod_api.h"

int slit__dialog_line(const wchar_t *s, int from, int len, int *next);
int slit__dialog_cancel(int count, int def, int cancel);
slit__rect slit__dialog_place(slit__rect over, int w, int h, slit__rect work);
int slit__dialog_copy(const wchar_t *title, const wchar_t *text, int len,
                      const wchar_t *const *buttons, int count, wchar_t *out, int cap);

static int same(const wchar_t *a, const wchar_t *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }

int main(void) {
    int nx = 0;
    CHECK(slit__dialog_line(L"ab\r\ncd", 0, 6, &nx) == 2 && nx == 4, "CR LF ends a line");
    CHECK(slit__dialog_line(L"ab\r\ncd", 4, 6, &nx) == 2 && nx == 6, "the last line");
    CHECK(slit__dialog_line(L"a\n\nb", 2, 4, &nx) == 0 && nx == 3, "an empty line");
    CHECK(slit__dialog_line(L"a\n", 2, 2, &nx) == 0 && nx == 2, "after the last break");

    CHECK(slit__dialog_cancel(2, 0, 1) == 1, "the program's cancel");
    CHECK(slit__dialog_cancel(2, 0, -1) == -1 && slit__dialog_cancel(3, 0, 3) == -1, "none, or out of range: none");
    CHECK(slit__dialog_cancel(2, 0, 0) == -1 && slit__dialog_cancel(2, 1, 0) == 0, "Esc never chooses the default");
    CHECK(slit__dialog_cancel(1, 0, -1) == 0, "a single button is its own cancel");

    slit__rect work = { 0, 0, 1000, 700 };
    slit__rect r = slit__dialog_place((slit__rect){ 100, 100, 500, 500 }, 200, 100, work);
    CHECK(r.l == 200 && r.t == 250 && r.r == 400 && r.b == 350, "centred on the owner");
    r = slit__dialog_place((slit__rect){ 900, 600, 1200, 900 }, 200, 100, work);
    CHECK(r.r == 1000 && r.b == 700, "kept inside the work area");
    r = slit__dialog_place((slit__rect){ -300, -300, -100, -100 }, 200, 100, work);
    CHECK(r.l == 0 && r.t == 0, "and at its start");
    r = slit__dialog_place(work, 1200, 800, work);
    CHECK(r.l == 0 && r.t == 0, "larger than the work area: its corner stays in view");

    static const wchar_t *const b[] = { L"&Delete", L"A && B", L"&확인" };
    wchar_t o[128];
    int n = slit__dialog_copy(L"T", L"one\ntwo", 7, b, 2, o, 128);
    CHECK(same(o, L"T\r\n\r\none\r\ntwo\r\n\r\nDelete   A & B\r\n"), "copied text");
    CHECK(slit__dialog_copy(L"T", L"one\ntwo", 7, b, 2, 0, 0) == n, "the length without a buffer");
    CHECK(slit__dialog_copy(L"T", L"one\ntwo", 7, b, 2, o, 5) == n && o[4] == 0, "a short buffer is ended");
    slit__dialog_copy(L"", L"", 0, b + 2, 1, o, 128);
    CHECK(same(o, L"\r\n\r\n\r\n&확인\r\n"), "& before anything else stays, as on the button");
    return T_END("test_dialogs");
}
