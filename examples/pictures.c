/* pictures: small pictures before the text (the picture module): pixels, one picture in the text's colour,
 * the system's icon, an icon resource of this program and of a DLL. "pictures.exe auto <log>" is a test. */
#include "drive.h"

enum { OPEN = 1, SAVE, OFF, ROW, TAB_, DARK, CLOSE };
static UINT32 dots[3][32 * 32], plus[3][32 * 32];           /* 16, 24 and 32 px, premultiplied BGRA */
static int off, dark, tab, chosen; static HMODULE dll;

static void draw(void) {
    for (int k = 0; k < 3; k++) {
        int n = 16 + 8 * k, m = n - 1;
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            int dx = 2 * x - m, dy = 2 * y - m, in = dx * dx + dy * dy <= m * m, bar = n / 8;
            dots[k][y * n + x] = !in ? 0 : dx * dx + dy * dy <= m * m / 4 ? 0xFFFFC040u : 0xFF2060C0u;
            plus[k][y * n + x] = (x >= n / 2 - bar && x < n / 2 + bar) || (y >= n / 2 - bar && y < n / 2 + bar) ? 0xFF000000u : 0;
        }
    }
}
static void describe(slit_gui_win *w, void *u) {
    slit_gui_picture dot = { .px = { dots[0], dots[1], dots[2] }, .size = { 16, 24, 32 } };
    slit_gui_picture add = { .px = { plus[0], plus[1], plus[2] }, .size = { 16, 24, 32 }, .flags = SLIT_GUI_PICTURE_MASK };
    slit_gui_picture big = { .px = { plus[0] }, .size = { 16 }, .flags = SLIT_GUI_PICTURE_MASK };
    slit_gui_picture sys = { .icon = LoadIconW(NULL, (LPCWSTR)IDI_INFORMATION) };
    slit_gui_picture own = { .res = MAKEINTRESOURCEW(1) }, far_ = { .module = dll, .res = MAKEINTRESOURCEW(16) }, none = { .res = L"NOSUCH" };
    unsigned dis = off ? SLIT_GUI_DISABLED : 0; (void)u;
#define PIC(p, ...) slit_gui_put_picture(w, &(slit_gui_box){ __VA_ARGS__ }, p)
    int bad = PIC(&add, .id = OPEN, .text = L"Add", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_DEFAULT) |
              PIC(&add, .id = SAVE, .text = L"Add", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = dis) |
              PIC(&dot, .id = SAVE, .index = 1, .text = L"Dot", .len = -1, .behaviour = SLIT_GUI_B_PRESS) |
              PIC(&add, .id = SAVE, .index = 2, .name = L"Add", .behaviour = SLIT_GUI_B_PRESS);
    slit_gui_break(w);
    bad |= PIC(&dot, .id = TAB_, .text = L"One", .len = -1, .behaviour = SLIT_GUI_B_PICK, .form = SLIT_GUI_TAB, .group = 1, .value = tab == 0) |
           PIC(&add, .id = TAB_, .index = 1, .text = L"Two", .len = -1, .behaviour = SLIT_GUI_B_PICK, .form = SLIT_GUI_TAB, .group = 1, .value = tab == 1);
    slit_gui_break(w);
    bad |= PIC(&own, .id = ROW, .text = L"this program's icon", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 300); slit_gui_break(w);
    bad |= PIC(&far_, .id = ROW, .index = 1, .text = L"an icon of shell32.dll", .len = -1, .behaviour = SLIT_GUI_B_PRESS, .flags = SLIT_GUI_ALIGN_LEFT, .width = 300); slit_gui_break(w);
    bad |= PIC(&sys, .text = L"the system's icon, before a text that is too long for its line and so ends in dots", .len = -1); slit_gui_break(w);
    bad |= PIC(&big, .text = L"16 px only", .len = -1, .style = SLIT_GUI_MUTED); slit_gui_break(w);
    int gone = PIC(&none, .text = L"no such picture", .len = -1); slit_gui_break(w);
    slit_gui_check(w, OFF, L"Second button off", off); slit_gui_check(w, DARK, L"Dark", dark); slit_gui_break(w);
    slit_gui_fill(w); slit_gui_button(w, CLOSE, L"Close", SLIT_GUI_CANCEL);
#undef PIC
    if (bad) ex_say(L"ABORT: a picture did not load");
    if (gone != SLIT_GUI_E_SYSTEM) ex_say(L"ABORT: a missing picture is not told");
}
static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    (void)u; ex_event(w, e);
    switch (e->id) {
    case ROW: chosen = e->index; break;
    case TAB_: tab = e->index; break;
    case OFF: off = e->value; break;
    case DARK: dark = e->value; slit_gui_set_theme(w, dark ? SLIT_GUI_THEME_DARK : SLIT_GUI_THEME_LIGHT); break;
    case CLOSE: slit_gui_close(w); DestroyWindow(ex_h); return false;
    }
    return IsWindow(ex_h);
}
static void script(void) {
    ex_step(L"press Add, the dot, the picture alone"); ex_tap(VK_SPACE); ex_taps(VK_RIGHT, 2); ex_tap(VK_SPACE); ex_tap(VK_RIGHT); ex_tap(VK_SPACE);
    ex_step(L"the second tab, a row"); ex_tap(VK_TAB); ex_tap(VK_RIGHT); ex_tap(VK_TAB); ex_tap(VK_SPACE);
    ex_step(L"the second button off, dark"); ex_taps(VK_TAB, 2); ex_tap(VK_SPACE); ex_tap(VK_TAB); ex_tap(VK_SPACE); ex_shot();
    ex_step(L"a hundred times again: GDI objects do not grow");
    int gdi = (int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (int i = 0; i < 100; i++) { slit_gui_invalidate(ex_w); UpdateWindow(ex_h); }
    if ((int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) > gdi) ex_say(L"ABORT: GDI objects grow");
    ex_step(L"Esc: Close"); ex_tap(VK_ESCAPE);
}

void start(void) {
    draw();
    dll = LoadLibraryExW(L"shell32.dll", NULL, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    slit_gui_desc d = { .title = L"SlitGUI pictures", .describe = describe, .on_event = on_event, .on_close = ex_closed,
                        .width_dip = 380, .height_dip = 300 };
    int code = ex_run(&d, script);
    if (dll) FreeLibrary(dll);
    ExitProcess((UINT)code);
}
