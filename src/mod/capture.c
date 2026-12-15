/* M2 capture module (RFC-0001 D6): key-binding CAPTURE box and key-name formatter.
 * Platform-free formatter/state logic; Win32 public wrapper active on _WIN32 builds.
 * Linked only by executables that call slit_gui_capture or slit_gui_key_name. No CRT. */
#ifdef _WIN32
#include "../slit_gui.h"
#include "../core/mod_api.h"
#else
#include "../core/mod_api.h"
enum { SLIT_GUI_B_CAPTURE = SLIT__B_CAPTURE };
enum { SLIT_GUI_MOD_SHIFT = 0x00010000u, SLIT_GUI_MOD_CTRL = 0x00020000u,
       SLIT_GUI_MOD_ALT   = 0x00040000u, SLIT_GUI_MOD_WIN  = 0x00080000u };
int slit_gui_key_name(unsigned vk_mods, wchar_t *out, int cap);
#endif

typedef struct { wchar_t *o; int cap, n; } kout;
static void kadd(kout *w, const wchar_t *s) {
    if (!s) return;
    for (int i = 0; s[i]; i++) { if (w->n < w->cap) w->o[w->n] = s[i]; w->n++; }
}
static void kadd_u(kout *w, unsigned v) {
    wchar_t d[12]; int k = 12;
    do d[--k] = (wchar_t)(L'0' + v % 10u); while (v /= 10u);
    while (k < 12) { if (w->n < w->cap) w->o[w->n] = d[k]; w->n++; k++; }
}

static const struct { unsigned short vk; const wchar_t *name; } vk_names[] = {
    { 0x08, L"Backspace" }, { 0x09, L"Tab" }, { 0x0D, L"Enter" },
    { 0x10, L"Shift" }, { 0x11, L"Ctrl" }, { 0x12, L"Alt" },
    { 0x13, L"Pause" }, { 0x14, L"CapsLock" }, { 0x15, L"Hangul" },
    { 0x17, L"Junja" }, { 0x19, L"Hanja" }, { 0x1B, L"Esc" },
    { 0x20, L"Space" }, { 0x21, L"PgUp" }, { 0x22, L"PgDn" },
    { 0x23, L"End" }, { 0x24, L"Home" },
    { 0x25, L"Left" }, { 0x26, L"Up" }, { 0x27, L"Right" }, { 0x28, L"Down" },
    { 0x2C, L"PrintScreen" }, { 0x2D, L"Insert" }, { 0x2E, L"Delete" },
    { 0x5B, L"Left Win" }, { 0x5C, L"Right Win" }, { 0x5D, L"Apps" },
    { 0x6A, L"Num*" }, { 0x6B, L"Num+" }, { 0x6D, L"Num-" }, { 0x6E, L"Num." }, { 0x6F, L"Num/" },
    { 0x90, L"NumLock" }, { 0x91, L"ScrollLock" },
    { 0xA0, L"Left Shift" }, { 0xA1, L"Right Shift" },
    { 0xA2, L"Left Ctrl" }, { 0xA3, L"Right Ctrl" },
    { 0xA4, L"Left Alt" }, { 0xA5, L"Right Alt" },
    { 0xBA, L";" }, { 0xBB, L"=" }, { 0xBC, L"," }, { 0xBD, L"-" },
    { 0xBE, L"." }, { 0xBF, L"/" }, { 0xC0, L"`" },
    { 0xDB, L"[" }, { 0xDC, L"\\" }, { 0xDD, L"]" }, { 0xDE, L"'" },
};

int slit_gui_key_name(unsigned vk_mods, wchar_t *out, int cap) {
    if (!out || cap < 1) return -1;
    kout w = { out, cap - 1, 0 };
    unsigned vk = vk_mods & 0xFFFFu;
    if (!vk) {
        kadd(&w, L"(None)");
    } else {
        int is_shift = (vk == 0x10u || vk == 0xA0u || vk == 0xA1u);
        int is_ctrl  = (vk == 0x11u || vk == 0xA2u || vk == 0xA3u);
        int is_alt   = (vk == 0x12u || vk == 0xA4u || vk == 0xA5u);
        int is_win   = (vk == 0x5Bu || vk == 0x5Cu);
        if ((vk_mods & SLIT_GUI_MOD_CTRL)  && !is_ctrl)  kadd(&w, L"Ctrl+");
        if ((vk_mods & SLIT_GUI_MOD_SHIFT) && !is_shift) kadd(&w, L"Shift+");
        if ((vk_mods & SLIT_GUI_MOD_ALT)   && !is_alt)   kadd(&w, L"Alt+");
        if ((vk_mods & SLIT_GUI_MOD_WIN)   && !is_win)   kadd(&w, L"Win+");

        if ((vk >= L'0' && vk <= L'9') || (vk >= L'A' && vk <= L'Z')) {
            wchar_t ch[2] = { (wchar_t)vk, 0 };
            kadd(&w, ch);
        } else if (vk >= 0x60u && vk <= 0x69u) {
            kadd(&w, L"Num"); kadd_u(&w, vk - 0x60u);
        } else if (vk >= 0x70u && vk <= 0x87u) {
            kadd(&w, L"F"); kadd_u(&w, vk - 0x70u + 1u);
        } else {
            const wchar_t *found = 0;
            for (unsigned i = 0; i < sizeof vk_names / sizeof *vk_names; i++) {
                if (vk_names[i].vk == vk) { found = vk_names[i].name; break; }
            }
            if (found) {
                kadd(&w, found);
            } else {
                static const wchar_t hex[] = L"0123456789ABCDEF";
                wchar_t h[7] = { L'V', L'K', L'_', L'0', L'x', hex[(vk >> 4) & 15u], hex[vk & 15u] };
                for (int i = 0; i < 7; i++) { if (w.n < w.cap) w.o[w.n] = h[i]; w.n++; }
            }
        }
    }
    out[w.n <= w.cap ? w.n : w.cap] = 0;
    return w.n > w.cap ? -1 : w.n;
}

static int is_mod_vk(unsigned vk) {
    return vk == 0x10u || vk == 0x11u || vk == 0x12u || vk == 0x5Bu || vk == 0x5Cu ||
           (vk >= 0xA0u && vk <= 0xA5u);
}

static int cap_label(const slit__box *b, int active, wchar_t *out, int cap) {
    if (!b || !out || cap < 1) return -1;
    if (active) {
        const wchar_t *s = L"Press key...";
        int n = 0;
        while (s[n]) { if (n < cap - 1) out[n] = s[n]; n++; }
        out[n < cap ? n : cap - 1] = 0;
        return n >= cap ? -1 : n;
    }
    return slit_gui_key_name((unsigned)b->value, out, cap);
}

static int cap_activate(slit__panel *p, int b) {
    if (!p || b < 0 || b >= p->n) return 0;
    p->capturing = b;
    p->cid = p->box[b].id;
    p->cindex = p->box[b].index;
    p->cap_pending_mod = 0;
    p->show_keys = 0;
    return 1;
}

static void cap_cancel(slit__panel *p) {
    if (!p) return;
    p->capturing = -1;
    p->cap_pending_mod = 0;
}

static int cap_commit(slit__panel *p, unsigned code, slit__event *e) {
    int b = p->capturing;
    if (b < 0 || b >= p->n) return 0;
    p->box[b].value = (int)code;
    slit_gui_key_name(code, p->cap_text, (int)(sizeof p->cap_text / sizeof *p->cap_text));
    p->capturing = -1;
    p->cap_pending_mod = 0;
    if (e) *e = (slit__event){ SLIT__B_CAPTURE, p->box[b].id, p->box[b].index, (int)code, p->cap_text };
    return 1;
}

static int cap_key(slit__panel *p, unsigned vk, unsigned mods, int is_up, int extended, slit__event *e) {
    if (e) e->kind = 0;
    if (!p || p->capturing < 0 || p->capturing >= p->n) return 0;

    if (is_up) {
        unsigned pend = p->cap_pending_mod;
        if (pend == 0xA3u && (vk == 0x11u || vk == 0xA3u)) return cap_commit(p, pend, e);
        if (pend == 0xA5u && (vk == 0x12u || vk == 0xA5u)) return cap_commit(p, pend, e);
        return 1;
    }

    if (vk == 0x1Bu && mods == 0) {
        cap_cancel(p);
        return 1;
    }

    if (is_mod_vk(vk)) {
        if (((vk == 0x11u && extended) || vk == 0xA3u) && !(mods & (SLIT__M_SHIFT | SLIT__M_ALT | SLIT__M_WIN)))
            p->cap_pending_mod = 0xA3u;
        else if (((vk == 0x12u && extended) || vk == 0xA5u) && !(mods & (SLIT__M_SHIFT | SLIT__M_CTRL | SLIT__M_WIN)))
            p->cap_pending_mod = 0xA5u;
        else
            p->cap_pending_mod = 0;
        return 1;
    }

    p->cap_pending_mod = 0;
    unsigned gmods = 0;
    if (mods & SLIT__M_SHIFT) gmods |= SLIT_GUI_MOD_SHIFT;
    if (mods & SLIT__M_CTRL)  gmods |= SLIT_GUI_MOD_CTRL;
    if (mods & SLIT__M_ALT)   gmods |= SLIT_GUI_MOD_ALT;
    if (mods & SLIT__M_WIN)   gmods |= SLIT_GUI_MOD_WIN;
    return cap_commit(p, (vk & 0xFFFFu) | gmods, e);
}

static const slit__capture_ops capture_ops = {
    cap_label, cap_key, cap_activate, cap_cancel
};

const slit__capture_ops *slit__capture_ops_get(void) { return &capture_ops; }

#ifdef _WIN32
slit_gui_status slit_gui_capture(slit_gui_win *w, int id, unsigned vk_mods, unsigned flags) {
    slit__panel *p = slit__win_panel(w);
    if (p) p->cap_ops = &capture_ops;
    slit_gui_box b = { .id = id, .behaviour = SLIT_GUI_B_CAPTURE, .flags = flags, .value = (int)vk_mods };
    return slit_gui_put(w, &b);
}
#endif
