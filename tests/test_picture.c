/* uses: src/mod/picture.c */
/* Picture module (T018): which of the sizes is taken, its side on the screen, and the tint of a MASK.
 * Loading and blending run in examples/pictures.c. */
#include "t.h"
#include "../src/slit_gui.h"
int slit__picture_pick(const int size[3], int px);
int slit__picture_side(int size, int px);
void slit__picture_tint(uint32_t *b, int n, unsigned rgb);

int main(void) {
    static const int all[3] = { 16, 24, 32 }, mixed[3] = { 48, 0, 20 }, none[3] = { 0, 0, 0 };
    CHECK(slit__picture_pick(all, 16) == 0 && slit__picture_pick(all, 24) == 1 && slit__picture_pick(all, 32) == 2, "exact");
    CHECK(slit__picture_pick(all, 20) == 0 && slit__picture_pick(all, 28) == 1 && slit__picture_pick(all, 64) == 2, "the largest that fits");
    CHECK(slit__picture_pick(all, 12) == 0 && slit__picture_pick(mixed, 16) == 2 && slit__picture_pick(mixed, 50) == 0 && slit__picture_pick(none, 16) == -1, "none fits: the smallest; any order; none at all");
    CHECK(slit__picture_side(16, 20) == 16 && slit__picture_side(16, 32) == 32 && slit__picture_side(16, 47) == 32 && slit__picture_side(32, 24) == 24, "whole steps larger, or shrunk");
    uint32_t b[4] = { 0xFF123456u, 0x80404040u, 0x00000000u, 0x01010101u };
    slit__picture_tint(b, 4, 0xFF8000u);
    CHECK(b[0] == 0xFFFF8000u && b[1] == 0x80804000u && b[2] == 0 && b[3] == 0x01010100u, "in the text's colour: %08x %08x %08x %08x", b[0], b[1], b[2], b[3]);
    slit__picture_tint(b, 4, 0x000000u); slit__picture_tint(b, 4, 0xFFFFFFu);
    CHECK(b[0] == 0xFFFFFFFFu && b[1] == 0x80808080u && b[2] == 0 && b[3] == 0x01010101u, "again and again, the alpha stays");
    for (unsigned a = 0; a < 256; a++) {
        uint32_t x = a << 24; slit__picture_tint(&x, 1, 0xC0FF01u);
        CHECK((x >> 16 & 255u) <= a && (x >> 8 & 255u) == a && (x & 255u) <= a, "premultiplied at %u", a);
    }
    return T_END("test_picture");
}
