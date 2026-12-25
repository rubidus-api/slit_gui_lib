/* uses: src/core/base.c src/core/box.c src/mod/native.c */
/* Native module: the colour behind each kind of Win32 control, and that text is readable on it in
 * the dark look of every palette (contrast at least 4.5:1). The Win32 side is examples/native.c. */
#include "t.h"
#include "../src/core/mod_api.h"
#include <math.h>

int slit__native_back(unsigned msg, int is_edit);

static double lum(unsigned rgb) {
    double s = 0; static const double k[3] = { 0.2126, 0.7152, 0.0722 };
    for (int i = 0; i < 3; i++) {
        double v = (double)(rgb >> (16 - 8 * i) & 255u) / 255.0;
        s += k[i] * (v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4));
    }
    return s;
}
static double contrast(unsigned a, unsigned b) {
    double x = lum(a), y = lum(b);
    return x > y ? (x + 0.05) / (y + 0.05) : (y + 0.05) / (x + 0.05);
}

int main(void) {
    CHECK(slit__native_back(0x0133, 0) == SLIT__C_BG2, "an edit is a field");
    CHECK(slit__native_back(0x0134, 0) == SLIT__C_BG2, "a list is a field");
    CHECK(slit__native_back(0x0138, 1) == SLIT__C_BG2, "a read-only edit is a field");
    CHECK(slit__native_back(0x0138, 0) == SLIT__C_BG, "a label is on the window");
    CHECK(slit__native_back(0x0135, 0) == SLIT__C_BG, "a button is on the window");
    CHECK(slit__native_back(0x0136, 0) == -1 && slit__native_back(0x0137, 0) == -1 && slit__native_back(0x000F, 1) == -1,
          "dialog, scroll bar and other messages pass");
    for (int p = 0; p < SLIT__P_COUNT; p++) {
        const unsigned *c = slit__looks[p][1].c;
        for (int r = SLIT__C_BG; r <= SLIT__C_BG2; r++) {
            CHECK(contrast(c[SLIT__C_FG], c[r]) >= 4.5, "palette %d: text on %d", p, r);
            CHECK(contrast(c[SLIT__C_MUTED], c[r]) >= 4.5, "palette %d: muted on %d", p, r);
        }
    }
    return T_END("test_native");
}
