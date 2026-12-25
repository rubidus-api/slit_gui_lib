/* M3 values module (RFC-0001 D2): one table of settings as rows, as a text file and as typed words.
 * The program keeps the data; everything here goes through its get and set. All but the file calls is
 * platform-free. Linked only by executables that call it. No CRT. */
#include "../slit_gui.h"
#include "../core/base.h"

enum { CAP = SLIT_GUI_VALUE_CAP, NAME_CAP = 64 };

typedef struct { wchar_t *o; int cap, n; } vout;
static void vadd(vout *d, const wchar_t *s) {
    for (; s && *s; s++) { if (d->n < d->cap - 1) d->o[d->n] = *s; d->n++; }
}
static int vend(vout *d) {                       /* the length, or -1 if it did not fit */
    if (d->cap < 1) return -1;
    d->o[d->n < d->cap ? d->n : d->cap - 1] = 0;
    return d->n < d->cap ? d->n : -1;
}
static void vint(vout *d, int v) {
    wchar_t s[12]; int k = 11; unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;
    s[k] = 0;
    do s[--k] = (wchar_t)(L'0' + u % 10u); while (u /= 10u);
    if (v < 0) s[--k] = L'-';
    vadd(d, s + k);
}
static int blank(wchar_t c) { return c == L' ' || c == L'\t'; }
static wchar_t low(wchar_t c) { return c >= L'A' && c <= L'Z' ? (wchar_t)(c + 32) : c; }
static int begins(const wchar_t *s, const wchar_t *with, int n) {   /* how far s goes on after with, or -1 */
    int i = 0;
    for (; i < n; i++) if (!s[i] || low(s[i]) != low(with[i])) return -1;
    while (s[i]) i++;
    return i - n;
}
static int is(const wchar_t *s, int n, const wchar_t *word) { return begins(word, s, n) == 0; }
static void trim(const wchar_t **s, int *n) {
    while (*n > 0 && blank(**s)) { ++*s; --*n; }
    while (*n > 0 && blank((*s)[*n - 1])) --*n;
}

/* A value in words. Returns its length, or -1: out is too small, or iv is no value of v. */
int slit__value_text(const slit_gui_value *v, int iv, const wchar_t *tv, wchar_t *out, int cap) {
    vout d = { out, cap, 0 };
    switch (v->kind) {
    case SLIT_GUI_V_BOOL: vadd(&d, iv ? L"on" : L"off"); break;
    case SLIT_GUI_V_INT: vint(&d, iv); break;
    case SLIT_GUI_V_CHOICE:
        if (!v->choices || iv < 0 || iv >= v->choice_count) return -1;
        vadd(&d, v->choices[iv]); break;
    case SLIT_GUI_V_TEXT: vadd(&d, tv); break;
    case SLIT_GUI_V_COLOR: {
        wchar_t s[8] = L"#";
        for (int k = 0; k < 6; k++) s[k + 1] = L"0123456789abcdef"[(unsigned)iv >> (k / 2 * 8 + (k % 2 ? 0 : 4)) & 15u];
        s[7] = 0; vadd(&d, s); break;
    }
    case SLIT_GUI_V_FONT: vadd(&d, tv); vadd(&d, L", "); vint(&d, iv); vadd(&d, L" pt"); break;
    default: return -1;
    }
    return vend(&d);
}

static int number(const wchar_t *s, int n, const wchar_t *unit, int lo, int hi, int *iv) {   /* hi <= lo: any */
    int i = 0, neg = n > 0 && s[0] == L'-', any = 0; unsigned u = 0, top = neg ? 0x80000000u : 0x7FFFFFFFu;
    if (neg || (n > 0 && s[0] == L'+')) i++;
    for (; i < n && s[i] >= L'0' && s[i] <= L'9'; i++, any = 1) {
        unsigned x = (unsigned)(s[i] - L'0');
        if (u > (top - x) / 10u) return 0;
        u = u * 10u + x;
    }
    if (!any) return 0;
    s += i; n -= i; trim(&s, &n);
    if (n && !(unit && is(s, n, unit))) return 0;
    *iv = neg ? (int)(0u - u) : (int)u;
    return hi <= lo || (*iv >= lo && *iv <= hi);
}
/* Words to a value: tv has CAP units. Returns 0 if they are no value of v; *iv and tv are then junk. */
int slit__value_parse(const slit_gui_value *v, const wchar_t *s, int n, int *iv, wchar_t *tv) {
    *iv = 0; tv[0] = 0;
    if (v->kind != SLIT_GUI_V_TEXT) trim(&s, &n);
    switch (v->kind) {
    case SLIT_GUI_V_BOOL:
        for (int k = 0; k < 8; k++) {
            static const wchar_t words[8][6] = { L"off", L"on", L"0", L"1", L"no", L"yes", L"false", L"true" };
            if (is(s, n, words[k])) { *iv = k & 1; return 1; }
        }
        return 0;
    case SLIT_GUI_V_INT: return number(s, n, v->unit, v->min, v->max, iv);
    case SLIT_GUI_V_CHOICE: {
        for (int k = 0; v->choices && k < v->choice_count; k++) {
            const wchar_t *c = v->choices[k]; int m = 0;
            while (c && c[m]) m++;
            if (c) trim(&c, &m);
            if (c && m == n && begins(s, c, n) >= 0) { *iv = k; return 1; }
        }
        /* else its number, for a file in another language */
        return number(s, n, 0, 0, 0, iv) && *iv >= 0 && *iv < v->choice_count;
    }
    case SLIT_GUI_V_COLOR: {
        unsigned c = 0;
        if (n != 7 || s[0] != L'#') return 0;
        for (int k = 0; k < 6; k++) {
            wchar_t x = low(s[k + 1]);
            int h = x >= L'0' && x <= L'9' ? x - L'0' : x >= L'a' && x <= L'f' ? x - L'a' + 10 : -1;
            if (h < 0) return 0;
            c |= (unsigned)h << (k / 2 * 8 + (k % 2 ? 0 : 4));
        }
        *iv = (int)c; return 1;
    }
    case SLIT_GUI_V_FONT: {
        int at = n - 1;
        while (at >= 0 && s[at] != L',') at--;
        if (at < 1) return 0;
        const wchar_t *p = s + at + 1; int m = n - at - 1;
        trim(&p, &m);
        if (!number(p, m, L"pt", v->min, v->max, iv) || *iv < 1) return 0;
        n = at; trim(&s, &n);
        if (!n) return 0;
        break;
    }
    case SLIT_GUI_V_TEXT: break;
    default: return 0;
    }
    if (n >= CAP) return 0;
    for (int k = 0; k < n; k++) {
        if ((unsigned)s[k] < 32u && s[k] != L'\t') return 0;
        tv[k] = s[k];
    }
    tv[n] = 0;
    return 1;
}

static int get_words(const slit_gui_value *v, wchar_t *out, int cap, int *iv, void *user) {
    wchar_t tv[CAP]; *iv = 0; tv[0] = 0;
    if (!v->get || !v->get(v, iv, tv, CAP, user)) return -1;
    tv[CAP - 1] = 0;
    return slit__value_text(v, *iv, tv, out, cap);
}
/* 1: set; 0: no value of v; -1: refused by the program. */
static int set_words(const slit_gui_value *v, const wchar_t *s, int n, void *user) {
    wchar_t tv[CAP]; int iv;
    if (!slit__value_parse(v, s, n, &iv, tv)) return 0;
    return v->set && v->set(v, iv, tv, user) ? 1 : -1;
}

/* A whole name, else the only one that begins so; -1 if none, -2 if several. */
int slit__value_find(const slit_gui_value *t, int n, const wchar_t *s, int len, int whole) {
    int found = -1;
    if (len < 1) return -1;
    for (int k = 0; k < n; k++) {
        int more = t[k].name ? begins(t[k].name, s, len) : -1;
        if (!more) return k;
        if (more > 0 && !whole) found = found == -1 ? k : -2;
    }
    return found;
}
static int good_name(const wchar_t *s) {
    int n = 0;
    for (; s && s[n]; n++) if ((unsigned)s[n] <= 32u || s[n] == L'=') return 0;
    return n > 0 && n < NAME_CAP;
}

/* One line of the file without its end, as UTF-8. Returns its length; 0: nothing to save; -1: it cannot be
 * saved. A value that begins or ends with a blank, or with a quote, goes into quotes. */
int slit__value_line(const slit_gui_value *v, char *out, int cap, void *user) {
    wchar_t s[CAP + 16], line[NAME_CAP + CAP + 32]; int iv;
    if (!good_name(v->name)) return -1;
    int n = get_words(v, s, CAP + 16, &iv, user);
    if (n < 0 || !v->set) return 0;              /* a read-only value could not be loaded again */
    for (int k = 0; k < n; k++) if ((unsigned)s[k] < 32u && s[k] != L'\t') return -1;
    const wchar_t *q = n && (blank(s[0]) || blank(s[n - 1]) || s[0] == L'"') ? L"\"" : 0;
    vout d = { line, NAME_CAP + CAP + 32, 0 };
    vadd(&d, v->name); vadd(&d, L" = "); vadd(&d, q); vadd(&d, s); vadd(&d, q);
    n = vend(&d);
    return n < 0 ? -1 : slit__utf8_from16(out, cap, line, n);
}
static void unquote(const wchar_t **s, int *n) {
    trim(s, n);
    if (*n >= 2 && (*s)[0] == L'"' && (*s)[*n - 1] == L'"') { ++*s; *n -= 2; }
}
/* The file's bytes. */
slit_gui_status slit__values_read(const slit_gui_value *t, int n, const char *b, int len, void *user) {
    slit_gui_status st = SLIT_GUI_OK;
    if (len >= 2 && ((b[0] == '\xFF' && b[1] == '\xFE') || (b[0] == '\xFE' && b[1] == '\xFF'))) return SLIT_GUI_E_ARG;   /* UTF-16 */
    int at = len >= 3 && b[0] == '\xEF' && b[1] == '\xBB' && b[2] == '\xBF' ? 3 : 0;
    while (at < len) {
        int from = at, eq = -1;
        for (; at < len && b[at] != '\n'; at++) if (eq < 0 && b[at] == '=') eq = at;
        int end = at++;
        if (end > from && b[end - 1] == '\r') end--;
        if (eq < 0) continue;
        wchar_t s[CAP + 32]; const wchar_t *p = s;            /* first the name, then the value */
        int m = slit__utf16_from8(s, CAP + 32, b + from, eq - from);
        trim(&p, &m);
        int k = slit__value_find(t, n, p, m, 1);
        if (k < 0 || !t[k].set) continue;
        p = s; m = slit__utf16_from8(s, CAP + 32, b + eq + 1, end - eq - 1);
        for (int i = 0; i < m; i++) if ((unsigned short)s[i] == 0xFFFD) m = -1;       /* not UTF-8 */
        if (m >= 0) unquote(&p, &m);
        if (m < 0 || set_words(&t[k], p, m, user) < 1) st = SLIT_GUI_E_ARG;
    }
    return st;
}

/* "name = value unit": the value now, or with allowed the values it may have. */
static __attribute__((noinline)) void answer(vout *d, const slit_gui_value *v, int allowed, void *user) {
    static const wchar_t *const words[] = { L"on | off", L"0", 0, L"...", L"#rrggbb", L"Segoe UI, 12 pt" };
    wchar_t s[CAP + 16]; int iv;
    vadd(d, v->name); vadd(d, L" = ");
    if (!allowed) { if (get_words(v, s, CAP + 16, &iv, user) < 0) return; vadd(d, s); }
    else if (v->kind == SLIT_GUI_V_CHOICE)
        for (int k = 0; v->choices && k < v->choice_count; k++) { if (k) vadd(d, L" | "); vadd(d, v->choices[k]); }
    else if (v->kind == SLIT_GUI_V_INT && v->max > v->min) { vint(d, v->min); vadd(d, L" .. "); vint(d, v->max); }
    else if ((unsigned)v->kind <= SLIT_GUI_V_FONT) vadd(d, words[v->kind]);
    if (v->unit) { vadd(d, L" "); vadd(d, v->unit); }
}
slit_gui_status slit_gui_values_command(const slit_gui_value *t, int n, const wchar_t *line, wchar_t *out, int cap, void *user) {
    if (!t || n < 0 || !line || !out || cap < 1) return SLIT_GUI_E_ARG;
    vout d = { out, cap, 0 };
    slit_gui_status st = SLIT_GUI_OK;
    int len = 0, more = 0, eq = 0;
    while (blank(*line)) line++;
    while (line[len] && !blank(line[len]) && line[len] != L'=') len++;
    const wchar_t *s = line + len;
    while (blank(*s) || (*s == L'=' && !eq)) eq |= *s++ == L'=';
    while (s[more]) more++;
    int k = slit__value_find(t, n, line, len, 0);
    if (!len && !eq) {
        for (k = 0; k < n; k++) { if (k) vadd(&d, L"\r\n"); answer(&d, &t[k], 0, user); }
    } else if (k < 0) {
        st = SLIT_GUI_E_ARG;
        for (int i = 0; k == -2 && i < n; i++)
            if (t[i].name && begins(t[i].name, line, len) >= 0) { if (d.n) vadd(&d, L" "); vadd(&d, t[i].name); }
    } else {
        int did = 1;
        if (more || eq) { unquote(&s, &more); did = set_words(&t[k], s, more, user); }
        answer(&d, &t[k], !did, user);
        if (did < 1) st = did ? SLIT_GUI_E_STATE : SLIT_GUI_E_ARG;
    }
    return vend(&d) < 0 && !st ? SLIT_GUI_E_FULL : st;
}

static void say(slit_gui_win *w, const wchar_t *text, int style, int width, slit_gui_status *st) {
    slit_gui_status r = slit_gui_put(w, &(slit_gui_box){ .text = text, .len = -1, .style = style, .width = width });
    if (!*st) *st = r;
}
slit_gui_status slit_gui_values_put(slit_gui_win *w, int id, const slit_gui_value *t, int n, int label_dip, void *user) {
    slit_gui_status st = SLIT_GUI_OK, r;
    if (!t || n < 0 || label_dip < 0) return SLIT_GUI_E_ARG;
    for (int k = 0; k < n; k++) {
        const slit_gui_value *v = &t[k]; wchar_t s[CAP + 48]; int iv;
        int len = get_words(v, s, CAP + 16, &iv, user);
        if (len < 0) continue;
        const wchar_t *label = v->label ? v->label : v->name;
        slit_gui_box b = { .id = id, .index = k, .text = s, .len = -1, .value = iv, .flags = v->set ? 0u : SLIT_GUI_DISABLED };
        int typed = v->buf && len < v->cap;      /* a value longer than buf is only shown: typing would cut it */
        if (typed) {
            for (int i = 0; i <= len; i++) v->buf[i] = s[i];
            b.behaviour = SLIT_GUI_B_EDIT; b.buf = v->buf; b.cap = v->cap; b.text = 0;
        } else switch (v->kind) {
        case SLIT_GUI_V_BOOL: b.behaviour = SLIT_GUI_B_TOGGLE; b.text = label; b.value = iv != 0; break;
        case SLIT_GUI_V_CHOICE:
            b.behaviour = SLIT_GUI_B_PICK; b.form = SLIT_GUI_CHOICE; b.text = 0;
            b.choices = v->choices; b.max = v->choice_count - 1; break;
        case SLIT_GUI_V_INT:
            if (v->unit) {                       /* on the slider itself */
                vout d = { s + len, 32, 0 }; vadd(&d, L" "); vadd(&d, v->unit); vend(&d);
            }
            if (v->max > v->min) { b.behaviour = SLIT_GUI_B_RANGE; b.min = v->min; b.max = v->max; b.step = v->step; }
            break;
        case SLIT_GUI_V_COLOR: b.flags |= SLIT_GUI_SWATCH; b.swatch = (COLORREF)iv; /* fallthrough */
        case SLIT_GUI_V_FONT: b.behaviour = SLIT_GUI_B_PRESS; break;
        }
        if (b.behaviour != SLIT_GUI_B_TOGGLE) say(w, label, 0, label_dip, &st);
        r = slit_gui_put(w, &b);
        if (!st) st = r;
        if (typed && v->unit) say(w, v->unit, SLIT_GUI_MUTED, 0, &st);
        if (v->about) { slit_gui_break(w); say(w, v->about, SLIT_GUI_MUTED, 0, &st); }
        slit_gui_break(w);
    }
    return st;
}
bool slit_gui_values_event(const slit_gui_event *e, int id, const slit_gui_value *t, int n, void *user) {
    if (!e || !t || e->id != id || e->index < 0 || e->index >= n) return false;
    const slit_gui_value *v = &t[e->index];
    switch (e->kind) {
    case SLIT_GUI_B_TOGGLE: case SLIT_GUI_B_PICK: case SLIT_GUI_B_RANGE:
        if (v->set) v->set(v, e->value, L"", user);
        return true;
    case SLIT_GUI_B_EDIT: {
        int len = 0;
        if (e->value || !e->text) return false;
        while (e->text[len]) len++;
        set_words(v, e->text, len, user);        /* refused: describe puts the old value back */
        return true;
    }
    }
    return false;
}

#ifdef _WIN32
enum { FILE_MAX = 1 << 20 };
slit_gui_status slit_gui_values_save(const slit_gui_value *t, int n, const wchar_t *path, void *user) {
    if (!t || n < 0 || !path || !path[0]) return SLIT_GUI_E_ARG;
    int len = 0; while (path[len]) len++;
    wchar_t *tmp = HeapAlloc(GetProcessHeap(), 0, ((SIZE_T)len + 10) * sizeof *tmp);
    if (!tmp) return SLIT_GUI_E_SYSTEM;
    vout d = { tmp, len + 10, 0 };
    vadd(&d, path); vadd(&d, L".slit-new"); vend(&d);
    slit_gui_status st = SLIT_GUI_E_SYSTEM;
    HANDLE f = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        st = SLIT_GUI_OK;
        for (int k = 0; k < n && st == SLIT_GUI_OK; k++) {
            char b[(NAME_CAP + CAP + 32) * 3]; DWORD wr = 0;
            int m = slit__value_line(&t[k], b, (int)sizeof b - 2, user);
            if (m < 0) st = SLIT_GUI_E_ARG;
            if (m <= 0) continue;
            b[m++] = '\r'; b[m++] = '\n';
            if (!WriteFile(f, b, (DWORD)m, &wr, NULL) || wr != (DWORD)m) st = SLIT_GUI_E_SYSTEM;
        }
        if (st == SLIT_GUI_OK && !FlushFileBuffers(f)) st = SLIT_GUI_E_SYSTEM;
        CloseHandle(f);
        if (st == SLIT_GUI_OK && !MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) st = SLIT_GUI_E_SYSTEM;
        if (st != SLIT_GUI_OK) DeleteFileW(tmp);
    }
    HeapFree(GetProcessHeap(), 0, tmp);
    return st;
}
slit_gui_status slit_gui_values_load(const slit_gui_value *t, int n, const wchar_t *path, void *user) {
    if (!t || n < 0 || !path) return SLIT_GUI_E_ARG;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return SLIT_GUI_E_SYSTEM;
    slit_gui_status st = SLIT_GUI_E_SYSTEM;
    DWORD hi = 0, size = GetFileSize(f, &hi), got = 0;
    if (hi || size > FILE_MAX) st = SLIT_GUI_E_FULL;           /* no settings file */
    else {
        char *b = HeapAlloc(GetProcessHeap(), 0, (SIZE_T)size + 1);
        if (b && ReadFile(f, b, size, &got, NULL) && got == size) st = slit__values_read(t, n, b, (int)size, user);
        if (b) HeapFree(GetProcessHeap(), 0, b);
    }
    CloseHandle(f);
    return st;
}
#endif
