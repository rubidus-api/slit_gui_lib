/* uses: src/core/base.c src/mod/values.c */
/* Values module (T016): each kind to words and back, the file's lines, typed commands, the rows and
 * their events. The file calls themselves run in examples/values.c. */
#include "t.h"
#include <string.h>
#include "../src/slit_gui.h"

int slit__value_text(const slit_gui_value *v, int iv, const wchar_t *tv, wchar_t *out, int cap);
int slit__value_parse(const slit_gui_value *v, const wchar_t *s, int n, int *iv, wchar_t *tv);
int slit__value_find(const slit_gui_value *t, int n, const wchar_t *s, int len, int whole);
int slit__value_line(const slit_gui_value *v, char *out, int cap, void *user);
slit_gui_status slit__values_read(const slit_gui_value *t, int n, const char *b, int len, void *user);

/* ---- the window: it only records what is put ---- */
static slit_gui_box put[32]; static wchar_t put_text[32][64]; static int puts_, breaks, room = 32;
slit_gui_status slit_gui_put(slit_gui_win *w, const slit_gui_box *b) {
    (void)w;
    if (puts_ >= room) return SLIT_GUI_E_FULL;
    put[puts_] = *b;
    int n = 0; while (b->text && b->text[n] && n < 63) { put_text[puts_][n] = b->text[n]; n++; }
    put_text[puts_++][n] = 0;
    return SLIT_GUI_OK;
}
slit_gui_status slit_gui_break(slit_gui_win *w) { (void)w; breaks++; return SLIT_GUI_OK; }

static int len(const wchar_t *s) { int n = 0; while (s[n]) n++; return n; }
static int same(const wchar_t *a, const wchar_t *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }

/* ---- the program ---- */
enum { SOUND, VOL, MODE, NAME, INK, FACE, VOLT, SIZE, N };
static int iv[N], sets; static wchar_t tv[N][SLIT_GUI_VALUE_CAP], typed[32], num[8];
static bool get(const slit_gui_value *v, int *i, wchar_t *s, int cap, void *user);
static bool set(const slit_gui_value *v, int i, const wchar_t *s, void *user);
static const wchar_t *const modes[] = { L"slow", L"fast", L"very fast" };
static const slit_gui_value t[N] = {
    { .name = L"sound", .label = L"Sound", .kind = SLIT_GUI_V_BOOL, .get = get, .set = set },
    { .name = L"volume", .label = L"Volume", .unit = L"%", .about = L"of the clicks", .kind = SLIT_GUI_V_INT, .max = 100, .step = 5, .get = get, .set = set },
    { .name = L"mode", .kind = SLIT_GUI_V_CHOICE, .choices = modes, .choice_count = 3, .get = get, .set = set },
    { .name = L"name", .kind = SLIT_GUI_V_TEXT, .buf = typed, .cap = 32, .get = get, .set = set },
    { .name = L"ink", .kind = SLIT_GUI_V_COLOR, .get = get, .set = set },
    { .name = L"face", .kind = SLIT_GUI_V_FONT, .min = 6, .max = 72, .get = get, .set = set },
    { .name = L"voltage", .kind = SLIT_GUI_V_INT, .get = get },
    { .name = L"size", .unit = L"px", .kind = SLIT_GUI_V_INT, .min = -5, .max = 4000, .buf = num, .cap = 8, .get = get, .set = set },
};
static bool get(const slit_gui_value *v, int *i, wchar_t *s, int cap, void *user) {
    int k = (int)(v - t); (void)cap; CHECK(user == &sets, "user comes along");
    *i = iv[k]; int n = 0; do s[n] = tv[k][n]; while (tv[k][n++]);
    return true;
}
static bool set(const slit_gui_value *v, int i, const wchar_t *s, void *user) {
    int k = (int)(v - t); (void)user;
    if (k == SIZE && i == 13) return false;
    sets++; iv[k] = i; int n = 0; do tv[k][n] = s[n]; while (s[n++]);
    return true;
}
static void reset(void) {
    memset(iv, 0, sizeof iv); memset(tv, 0, sizeof tv); sets = 0;
    iv[VOL] = 30; iv[FACE] = 12; memcpy(tv[FACE], L"Segoe UI", 9 * sizeof(wchar_t)); memcpy(tv[NAME], L"a", 2 * sizeof(wchar_t));
}
static int parse(int k, const wchar_t *s, int *i, wchar_t *o) { return slit__value_parse(&t[k], s, len(s), i, o); }
static slit_gui_status rd(const char *s) { reset(); return slit__values_read(t, N, s, (int)strlen(s), &sets); }
static slit_gui_status cmd(const wchar_t *s, wchar_t *o) { return slit_gui_values_command(t, N, s, o, 200, &sets); }

int main(void) {
    wchar_t o[SLIT_GUI_VALUE_CAP + 16], x[SLIT_GUI_VALUE_CAP]; int i; char b[1200];
    /* words */
    slit__value_text(&t[INK], (int)RGB(0x58, 0x45, 0x76), L"", o, 32); CHECK(same(o, L"#584576"), "a colour in words");
    CHECK(parse(INK, L" #584576 ", &i, x) && (COLORREF)i == RGB(0x58, 0x45, 0x76), "and back");
    CHECK(!parse(INK, L"#58457", &i, x) && !parse(INK, L"584576", &i, x) && !parse(INK, L"#58457g", &i, x), "bad colours");
    slit__value_text(&t[VOL], -2147483647 - 1, L"", o, 32); CHECK(same(o, L"-2147483648"), "the smallest number");
    CHECK(parse(VOLT, L"-2147483648", &i, x) && i == -2147483647 - 1, "and back");
    CHECK(!parse(VOLT, L"2147483648", &i, x) && !parse(VOLT, L"-2147483649", &i, x) && !parse(VOLT, L"99999999999999", &i, x), "too large");
    CHECK(parse(VOL, L"100 %", &i, x) && i == 100 && parse(VOL, L"7%", &i, x) && i == 7, "with its unit");
    CHECK(!parse(VOL, L"101", &i, x) && !parse(VOL, L"-1", &i, x) && !parse(VOL, L"", &i, x) && !parse(VOL, L"-", &i, x) && !parse(VOL, L"3 px", &i, x), "out of range, empty, another unit");
    CHECK(parse(SOUND, L"ON", &i, x) && i == 1 && parse(SOUND, L"false", &i, x) && i == 0 && !parse(SOUND, L"o", &i, x) && !parse(SOUND, L"", &i, x), "on and off");
    CHECK(parse(MODE, L"Very Fast", &i, x) && i == 2 && parse(MODE, L"1", &i, x) && i == 1, "a choice by its text or its number");
    CHECK(!parse(MODE, L"3", &i, x) && !parse(MODE, L"-1", &i, x) && !parse(MODE, L"very", &i, x) && !parse(MODE, L"", &i, x), "no such choice");
    CHECK(slit__value_text(&t[MODE], 3, L"", o, 32) == -1 && slit__value_text(&t[NAME], 0, L"abcd", o, 4) == -1, "no text for it, or no room");
    CHECK(parse(FACE, L"A, B , 11 pt", &i, x) && i == 11 && same(x, L"A, B"), "a face with a comma");
    CHECK(parse(FACE, L"Arial,9", &i, x) && i == 9 && same(x, L"Arial"), "pt may be left out");
    CHECK(!parse(FACE, L"Arial", &i, x) && !parse(FACE, L", 12 pt", &i, x) && !parse(FACE, L"Arial, 5 pt", &i, x), "no size, no face, too small");
    wchar_t lng[SLIT_GUI_VALUE_CAP + 1]; for (int k = 0; k <= SLIT_GUI_VALUE_CAP; k++) lng[k] = L'x';
    CHECK(slit__value_parse(&t[NAME], lng, SLIT_GUI_VALUE_CAP - 1, &i, x) && !slit__value_parse(&t[NAME], lng, SLIT_GUI_VALUE_CAP, &i, x), "the longest text");
    CHECK(!parse(NAME, L"a\nb", &i, x), "a line break is no text");
    /* names */
    CHECK(slit__value_find(t, N, L"volume", 6, 1) == VOL && slit__value_find(t, N, L"VOLT", 4, 0) == VOLT, "whole, or only its start");
    CHECK(slit__value_find(t, N, L"vol", 3, 0) == -2 && slit__value_find(t, N, L"vol", 3, 1) == -1 && slit__value_find(t, N, L"zz", 2, 0) == -1, "several, not whole, none");
    /* saving */
    reset();
    slit__value_line(&t[VOL], b, sizeof b, &sets); CHECK(!strcmp(b, "volume = 30"), "a line: %s", b);
    static const wchar_t *const odd[] = { L"", L" two  ", L"\"q\"", L"a = b", L"# 한글 \xD83D\xDE00", L"C:\\new\\t", L"\"", L"x\t" };
    for (int k = 0; k < (int)(sizeof odd / sizeof *odd); k++) {
        memcpy(tv[NAME], odd[k], (size_t)(len(odd[k]) + 1) * sizeof(wchar_t));
        int m = slit__value_line(&t[NAME], b, sizeof b, &sets);
        tv[NAME][0] = L'?'; tv[NAME][1] = 0;
        CHECK(m > 0 && slit__values_read(t, N, b, m, &sets) == SLIT_GUI_OK && same(tv[NAME], odd[k]), "text %d comes back: %s", k, b);
    }
    for (int k = 0; k < SLIT_GUI_VALUE_CAP - 1; k++) tv[NAME][k] = k ? L'한' : L' ';
    tv[NAME][SLIT_GUI_VALUE_CAP - 1] = 0;
    int m = slit__value_line(&t[NAME], b, sizeof b, &sets); tv[NAME][5] = 0;
    CHECK(m > 0 && slit__values_read(t, N, b, m, &sets) == SLIT_GUI_OK && len(tv[NAME]) == SLIT_GUI_VALUE_CAP - 1, "the longest comes back, in quotes");
    memcpy(tv[NAME], L"a\nb", 4 * sizeof(wchar_t)); CHECK(slit__value_line(&t[NAME], b, sizeof b, &sets) == -1, "a line break is not saved");
    iv[MODE] = 9; CHECK(slit__value_line(&t[MODE], b, sizeof b, &sets) == 0, "a choice out of range is left out");
    slit_gui_value bad = t[VOL]; bad.name = L"two words"; CHECK(slit__value_line(&bad, b, sizeof b, &sets) == -1, "a bad name");
    /* loading */
    CHECK(rd("\xEF\xBB\xBFvolume=5\r\n\r\n  MODE =  fast  \r\nfuture = 1\nnonsense\nink = #010203") == SLIT_GUI_OK, "BOM, CR LF, blanks, unknown names, no last line end");
    CHECK(iv[VOL] == 5 && iv[MODE] == 1 && (COLORREF)iv[INK] == RGB(1, 2, 3) && sets == 3, "are read");
    CHECK(rd("volume = 500\nsound = on\n") == SLIT_GUI_E_ARG && iv[VOL] == 30 && iv[SOUND] == 1, "a bad value is refused, the rest is loaded");
    CHECK(rd("volume = 10\nvolume = 20") == SLIT_GUI_OK && iv[VOL] == 20, "the last of two");
    CHECK(rd("volume") == SLIT_GUI_OK && rd("volume =") == SLIT_GUI_E_ARG && rd("=5") == SLIT_GUI_OK && rd("") == SLIT_GUI_OK && !sets, "cut lines set nothing");
    CHECK(rd("name = a\xFF") == SLIT_GUI_E_ARG && rd("name = a\xE2\x82") == SLIT_GUI_E_ARG && !sets, "bytes that are not UTF-8");
    CHECK(slit__values_read(t, N, "\xFF\xFEv\0o\0", 6, &sets) == SLIT_GUI_E_ARG && slit__values_read(t, N, "name = a\0b", 10, &sets) == SLIT_GUI_E_ARG && !sets, "UTF-16, and a 0 in a line");
    CHECK(rd("voltage = 3") == SLIT_GUI_OK && rd("size = 13") == SLIT_GUI_E_ARG && !sets, "read-only: passed over; refused by set: told");
    CHECK(slit__value_line(&t[VOLT], b, sizeof b, &sets) == 0, "nor is a read-only value saved");
    static char junk[1 << 20]; unsigned r = 1;
    for (int k = 0; k < (int)sizeof junk; k++) { r = r * 1103515245u + 12345u; junk[k] = (char)(r >> 16); }
    reset(); slit__values_read(t, N, junk, (int)sizeof junk, &sets);
    CHECK(!sets, "1 MB of junk sets nothing");
    memset(junk, '=', sizeof junk); memcpy(junk, "name ", 5); reset();
    CHECK(slit__values_read(t, N, junk, (int)sizeof junk, &sets) == SLIT_GUI_E_ARG && !sets, "a line of 1 MB");
    /* typed */
    reset();
    CHECK(cmd(L"volu 40", o) == SLIT_GUI_OK && same(o, L"volume = 40 %") && iv[VOL] == 40, "the start of a name and a value");
    CHECK(cmd(L"  Volume = 45 % ", o) == SLIT_GUI_OK && iv[VOL] == 45 && cmd(L"volume", o) == SLIT_GUI_OK && same(o, L"volume = 45 %"), "the file's way too; no value: show");
    CHECK(cmd(L"vol 1", o) == SLIT_GUI_E_ARG && same(o, L"volume voltage"), "two names fit");
    CHECK(cmd(L"zz 1", o) == SLIT_GUI_E_ARG && !o[0] && cmd(L"= 3", o) == SLIT_GUI_E_ARG && !o[0], "none fits");
    CHECK(cmd(L"volume 900", o) == SLIT_GUI_E_ARG && same(o, L"volume = 0 .. 100 %") && iv[VOL] == 45, "what is allowed");
    CHECK(cmd(L"mode x", o) == SLIT_GUI_E_ARG && same(o, L"mode = slow | fast | very fast"), "and for a choice");
    CHECK(cmd(L"size 13", o) == SLIT_GUI_E_STATE && same(o, L"size = 0 px") && cmd(L"voltage 1", o) == SLIT_GUI_E_STATE, "refused by the program: the old value");
    CHECK(cmd(L"name =", o) == SLIT_GUI_OK && !tv[NAME][0] && cmd(L"name  two words ", o) == SLIT_GUI_OK && same(tv[NAME], L"two words"), "an empty text, and one with a blank");
    CHECK(slit_gui_values_command(t, 2, L"", o, 200, &sets) == SLIT_GUI_OK && same(o, L"sound = off\r\nvolume = 45 %"), "nothing typed: all");
    CHECK(slit_gui_values_command(t, N, L"", o, 8, &sets) == SLIT_GUI_E_FULL && !o[7], "no room for the answer");
    /* rows */
    reset(); iv[INK] = (int)RGB(1, 2, 3);
    CHECK(slit_gui_values_put(0, 7, t, N, 90, &sets) == SLIT_GUI_OK && puts_ == 17 && breaks == 9, "rows: %d boxes, %d breaks", puts_, breaks);
    CHECK(put[0].behaviour == SLIT_GUI_B_TOGGLE && put[0].id == 7 && same(put_text[0], L"Sound"), "a check with its label");
    CHECK(put[1].width == 90 && put[2].behaviour == SLIT_GUI_B_RANGE && put[2].index == VOL && put[2].step == 5 && same(put_text[2], L"30 %") && same(put_text[3], L"of the clicks"), "label, slider, note");
    CHECK(same(put_text[4], L"mode") && put[5].form == SLIT_GUI_CHOICE && put[5].max == 2, "no label: the name; a choice");
    CHECK(put[7].behaviour == SLIT_GUI_B_EDIT && put[7].buf == typed && same(typed, L"a"), "a text to type");
    CHECK(put[9].behaviour == SLIT_GUI_B_PRESS && (put[9].flags & SLIT_GUI_SWATCH) && put[9].swatch == RGB(1, 2, 3) && put[11].behaviour == SLIT_GUI_B_PRESS && same(put_text[11], L"Segoe UI, 12 pt"), "colour and font are buttons");
    CHECK(put[13].behaviour == SLIT_GUI_B_NONE && (put[13].flags & SLIT_GUI_DISABLED), "read-only");
    CHECK(put[15].behaviour == SLIT_GUI_B_EDIT && same(num, L"0") && same(put_text[16], L"px"), "a number to type, its unit after it");
    for (int k = 0; k < 40; k++) tv[NAME][k] = k < 39 ? L'y' : 0;
    
    puts_ = 0; room = 3; CHECK(slit_gui_values_put(0, 7, t, N, 0, &sets) == SLIT_GUI_E_FULL, "a full window says so");
    puts_ = 0; room = 32; slit_gui_values_put(0, 7, t, N, 0, &sets); CHECK(put[7].behaviour == SLIT_GUI_B_NONE, "longer than its buffer: shown, not typed");
    /* events */
    reset();
    slit_gui_event e = { .id = 7, .index = VOL, .kind = SLIT_GUI_B_RANGE, .value = 55 };
    CHECK(slit_gui_values_event(&e, 7, t, N, &sets) && iv[VOL] == 55 && !slit_gui_values_event(&e, 8, t, N, &sets), "a slider moved");
    e = (slit_gui_event){ .id = 7, .index = SIZE, .kind = SLIT_GUI_B_EDIT, .text = L"12 px" };
    CHECK(slit_gui_values_event(&e, 7, t, N, &sets) && iv[SIZE] == 12, "a number typed");
    e.text = L"many"; sets = 0; CHECK(slit_gui_values_event(&e, 7, t, N, &sets) && iv[SIZE] == 12 && !sets, "no number: describe again, nothing set");
    e = (slit_gui_event){ .id = 7, .index = INK, .kind = SLIT_GUI_B_PRESS }; CHECK(!slit_gui_values_event(&e, 7, t, N, &sets), "a colour's button is the program's");
    e.index = N; CHECK(!slit_gui_values_event(&e, 7, t, N, &sets), "no such row");
    return T_END("test_values");
}
