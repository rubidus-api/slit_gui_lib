/* values: a settings window that is one table (the values module): its rows, its file, and a line to type
 * `name value`. "values.exe auto <log>" runs it as a test. */
#include "drive.h"

/* ---- the program's data and the table over it ---- */
static int sound = 1, volume = 30, speed = 1, ink = RGB(0x58, 0x45, 0x76), size_ = 12, width_ = 640;
static wchar_t name[40] = L"RubraKey", face[SLIT_GUI_VALUE_CAP] = L"Segoe UI";
static wchar_t name_box[40], ink_box[12], width_box[8];       /* for the rows that are typed */
static const wchar_t *const speeds[] = { L"slow", L"normal", L"fast" };

static bool get(const slit_gui_value *v, int *iv, wchar_t *tv, int cap, void *u);
static bool set(const slit_gui_value *v, int iv, const wchar_t *tv, void *u);
enum { SOUND, VOLUME, SPEED, NAME, INK, FONT, WIDTH, N };
static const slit_gui_value table[N] = {
    [SOUND]  = { .name = L"sound", .label = L"Key sound", .kind = SLIT_GUI_V_BOOL, .get = get, .set = set },
    [VOLUME] = { .name = L"volume", .label = L"Volume", .unit = L"%", .kind = SLIT_GUI_V_INT, .max = 100, .step = 10, .get = get, .set = set },
    [SPEED]  = { .name = L"speed", .label = L"Speed", .kind = SLIT_GUI_V_CHOICE, .choices = speeds, .choice_count = 3, .get = get, .set = set },
    [NAME]   = { .name = L"name", .label = L"Name", .kind = SLIT_GUI_V_TEXT, .buf = name_box, .cap = 40, .get = get, .set = set },
    [INK]    = { .name = L"ink", .label = L"Ink", .about = L"#rrggbb", .kind = SLIT_GUI_V_COLOR, .buf = ink_box, .cap = 12, .get = get, .set = set },
    [FONT]   = { .name = L"font", .label = L"Font", .kind = SLIT_GUI_V_FONT, .min = 6, .max = 72, .get = get },   /* read-only here */
    [WIDTH]  = { .name = L"width", .label = L"Width", .unit = L"px", .kind = SLIT_GUI_V_INT, .min = 200, .max = 4000, .buf = width_box, .cap = 8, .get = get, .set = set },
};
static int *const ints[N] = { &sound, &volume, &speed, 0, &ink, &size_, &width_ };
static bool get(const slit_gui_value *v, int *iv, wchar_t *tv, int cap, void *u) {
    int k = (int)(v - table); (void)u; (void)cap;
    if (ints[k]) *iv = *ints[k];
    if (k == NAME || k == FONT) tv[ex_cat(tv, 0, k == NAME ? name : face)] = 0;
    return true;
}
static bool set(const slit_gui_value *v, int iv, const wchar_t *tv, void *u) {
    int k = (int)(v - table); (void)u;
    if (k == NAME) {
        if (ex_len(tv) >= 40) return false;      /* refused: too long for name */
        name[ex_cat(name, 0, tv)] = 0;
    } else *ints[k] = iv;
    return true;
}

/* ---- the window ---- */
enum { ROWS = 1, LINE, SAVE, LOAD, CLOSE };
static wchar_t line[80], answer[400];

static void describe(slit_gui_win *w, void *u) {
    (void)u;
    slit_gui_values_put(w, ROWS, table, N, 72, NULL);
    slit_gui_break(w);
    slit_gui_put(w, &(slit_gui_box){ .id = LINE, .behaviour = SLIT_GUI_B_EDIT, .buf = line, .cap = 80, .text = L"type: vol 50", .len = -1, .width = 320 });
    slit_gui_break(w);
    slit_gui_text(w, answer[0] ? answer : L" ", SLIT_GUI_MUTED); slit_gui_break(w);
    slit_gui_fill(w);
    slit_gui_button(w, SAVE, L"Save", SLIT_GUI_DEFAULT); slit_gui_button(w, LOAD, L"Load", 0); slit_gui_button(w, CLOSE, L"Close", SLIT_GUI_CANCEL);
}
static void path(wchar_t *p) {                   /* beside the program */
    int n = (int)GetModuleFileNameW(NULL, p, MAX_PATH - 16);
    while (n && p[n - 1] != L'\\') n--;
    n = ex_cat(p, n, L"values-saved.txt"); p[n] = 0;
}
static void say(const wchar_t *what, int st, const wchar_t *text) {
    wchar_t s[600]; int n = ex_cat(s, 0, L"ASK "); n = ex_cat(s, n, what); n = ex_cat(s, n, L" "); n = ex_int(s, n, st);
    n = ex_cat(s, n, L" ");
    for (; *text; text++) if (*text != L'\r') s[n++] = *text == L'\n' ? L';' : *text;
    ex_logs(s, n);
}
static void show_all(const wchar_t *what, int st) {
    wchar_t all[400];
    slit_gui_values_command(table, N, L"", all, 400, NULL);
    say(what, st, all);
}
static bool on_event(slit_gui_win *w, const slit_gui_event *e, void *u) {
    wchar_t p[MAX_PATH]; (void)u;
    ex_event(w, e);
    if (slit_gui_values_event(e, ROWS, table, N, NULL)) return true;
    switch (e->id) {
    case LINE: say(L"typed", slit_gui_values_command(table, N, line, answer, 400, NULL), answer); line[0] = 0; break;
    case SAVE: path(p); show_all(L"save", slit_gui_values_save(table, N, p, NULL)); break;
    case LOAD: path(p); show_all(L"load", slit_gui_values_load(table, N, p, NULL)); break;
    case CLOSE: slit_gui_close(w); DestroyWindow(ex_h); return false;
    }
    return IsWindow(ex_h);
}

static void type(const char *s) {
    for (; *s; s++) ex_tap(*s == ' ' ? VK_SPACE : (WORD)*s);
    ex_tap(VK_RETURN);
}
static void script(void) {
    wchar_t p[MAX_PATH]; path(p); DeleteFileW(p);
    ex_step(L"no file yet"); show_all(L"load", slit_gui_values_load(table, N, p, NULL));
    ex_step(L"rows: check off, slider right, choice right"); ex_tap(VK_SPACE);
    ex_tap(VK_DOWN); ex_tap(VK_RIGHT); ex_tap(VK_DOWN); ex_tap(VK_RIGHT);
    ex_step(L"typed rows: the name; a colour that is none, then one"); ex_tap(VK_DOWN); ex_chord(VK_CONTROL, 'A'); type("SLIT");
    ex_tap(VK_DOWN); ex_chord(VK_CONTROL, 'A'); type("RED"); ex_shot(); ex_tap(VK_RETURN); ex_tap(VK_HOME); ex_tap(VK_RIGHT); ex_tap(VK_DELETE); type("0");
    ex_step(L"a number out of its range, then one with its unit"); ex_tap(VK_DOWN); ex_chord(VK_CONTROL, 'A'); type("90");
    ex_tap(VK_RETURN); ex_chord(VK_CONTROL, 'A'); type("800 PX");
    ex_step(L"a line: vol 70; s; speed 9; zz"); ex_tap(VK_DOWN); type("VOL 70");
    ex_tap(VK_RETURN); type("S"); ex_tap(VK_RETURN); type("SPEED 9"); ex_tap(VK_RETURN); type("ZZ");
    ex_shot();
    ex_step(L"save, change, load: the values are back"); ex_tap(VK_DOWN); ex_tap(VK_SPACE);
    sound = 1; volume = 1; speed = 0; ink = 0; width_ = 300; name[0] = 0; slit_gui_invalidate(ex_w);
    ex_tap(VK_RIGHT); ex_tap(VK_SPACE);
    ex_shot();
    DeleteFileW(p);
    ex_step(L"Esc: Close"); ex_tap(VK_ESCAPE);
}

void start(void) {
    slit_gui_desc d = { .title = L"SlitGUI values", .describe = describe, .on_event = on_event, .on_close = ex_closed,
                        .flags = SLIT_GUI_INLINE_EDIT, .width_dip = 380, .height_dip = 400 };
    ExitProcess((UINT)ex_run(&d, script));
}
