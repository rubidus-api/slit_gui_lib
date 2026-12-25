/* uses: src/mod/color.c */
/* Color module (T017): a colour in words and back. The chooser itself is examples/choosers.c. */
#include "t.h"
#include "../src/slit_gui.h"
int slit__color_parse(const wchar_t *s);
void slit__color_text(COLORREF c, wchar_t out[8]);

int main(void) {
    wchar_t s[8]; unsigned r = 7; int bad = 0;
    CHECK(slit__color_parse(L"#584576") == (int)RGB(0x58, 0x45, 0x76), "red comes first");
    CHECK(slit__color_parse(L"  FFffFE ") == (int)RGB(255, 255, 254), "no #, capitals, blanks");
    CHECK(slit__color_parse(L"") == -1 && slit__color_parse(L"#") == -1 && slit__color_parse(L"#12345") == -1 &&
          slit__color_parse(L"#1234567") == -1 && slit__color_parse(L"#12345g") == -1 && slit__color_parse(L"##12345") == -1 &&
          slit__color_parse(L"#12 345") == -1 && slit__color_parse(L"\x0410" L"bcdef") == -1 && slit__color_parse(L"\x11\x12\x13\x14\x15\x16") == -1, "no colours");
    for (int k = 0; k < 5000; k++) {
        r = r * 1103515245u + 12345u; COLORREF c = r >> 8 & 0xFFFFFFu;
        slit__color_text(c, s); bad += slit__color_parse(s) != (int)c || s[7];
    }
    CHECK(!bad, "%d of 5000 did not come back", bad);
    return T_END("test_color");
}
