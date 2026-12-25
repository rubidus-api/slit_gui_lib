/* uses: src/mod/font.c */
/* Font module (T019): the rows shown and the jump to a letter. The chooser is examples/choosers.c. */
#include "t.h"
#include <wchar.h>
int slit__font_top(int top, int at, int rows, int count);
int slit__font_next(const wchar_t (*name)[32], int count, int from, wchar_t ch);

int main(void) {
    CHECK(slit__font_top(5, 7, 10, 100) == 5, "in view: stays");
    CHECK(slit__font_top(5, 4, 10, 100) == 4 && slit__font_top(5, 15, 10, 100) == 6, "one row up, one down");
    CHECK(slit__font_top(5, 99, 10, 100) == 90 && slit__font_top(95, -1, 10, 100) == 90 && slit__font_top(-9, -1, 10, 100) == 0, "kept inside");
    CHECK(slit__font_top(3, 1, 10, 4) == 0 && slit__font_top(3, -1, 10, 0) == 0, "fewer than a page, and none");
    static const wchar_t n[5][32] = { L"Arial", L"batang", L"Bell", L"Consolas", L"8bit" };
    CHECK(slit__font_next(n, 5, 0, L'B') == 1 && slit__font_next(n, 5, 1, L'B') == 2 && slit__font_next(n, 5, 2, L'B') == 1, "each in turn, then around");
    CHECK(slit__font_next(n, 5, 0, L'8') == 4 && slit__font_next(n, 5, 3, L'Q') == 3 && slit__font_next(n, 5, 0, L'A') == 0, "a digit, none, only itself");
    return T_END("test_font");
}
