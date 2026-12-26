/* M2 keys module (RFC-0001 D1, D6a, D7): feeds a KEYS box from the program's own key sink, for a
 * window that never takes focus. The box is painted by the core; this module takes the fed keys.
 * Platform-free feed logic; the Win32 public calls active on _WIN32 builds. No CRT. */
#ifdef _WIN32
#include "../slit_gui.h"
#endif
#include "../core/mod_api.h"

int slit__keys_feed(slit__panel *p, unsigned vk, unsigned ch, unsigned mods, slit__event *e);

static int ends(slit__event *e, const slit__box *b, int value) {
    *e = (slit__event){ SLIT__B_KEYS, b->id, b->index, value, b->buf };
    return 1;
}

/* vk 0: ch is a character (WM_CHAR); else vk is a key (WM_KEYDOWN). Returns 1 if consumed. */
int slit__keys_feed(slit__panel *p, unsigned vk, unsigned ch, unsigned mods, slit__event *e) {
    *e = (slit__event){ 0, 0, 0, 0, 0 };
    if (!p || p->keys_live < 0 || p->keys_live >= p->n) return 0;
    if (mods & (SLIT__M_CTRL | SLIT__M_ALT | SLIT__M_WIN)) return 0;      /* [J]: never those */
    slit__box *b = &p->box[p->keys_live];
    if (b->behaviour != SLIT__B_KEYS || !b->buf || b->cap < 1) return 0;
    int n = 0;
    while (n < b->cap - 1 && b->buf[n]) n++;
    if (vk) {
        if (vk == 0x08u) {                                                  /* Backspace */
            if (n == 0) return 1;
            n--;                                                            /* a pair goes whole */
            if (n > 0 && b->buf[n] >= 0xDC00u && b->buf[n] <= 0xDFFFu &&
                b->buf[n - 1] >= 0xD800u && b->buf[n - 1] <= 0xDBFFu) n--;
            b->buf[n] = 0;
            return ends(e, b, 0);
        }
        if (vk == SLIT__K_ENTER) return ends(e, b, 1);
        if (vk == SLIT__K_ESC) return ends(e, b, 2);
        return 0;
    }
    if (ch < 0x20u || ch == 0x7Fu) return 0;                                /* controls pass */
    if ((b->flags & SLIT__BF_KEYS_UPPER) && ch >= L'a' && ch <= L'z') ch -= L'a' - L'A';
    if (b->accept) {
        const wchar_t *a = b->accept;
        while (*a && (unsigned)*a != ch) a++;
        if (!*a) return 1;                                                  /* refused: eaten */
    }
    int low = ch >= 0xDC00u && ch <= 0xDFFFu;                              /* the second half goes only after a first */
    if (low && !(n > 0 && b->buf[n - 1] >= 0xD800u && b->buf[n - 1] <= 0xDBFFu)) return 1;
    int room = (ch >= 0xD800u && ch <= 0xDBFFu) ? 2 : 1;                   /* a first half keeps room for its second */
    if (n + room > b->cap - 1) return 1;                                    /* full: eaten */
    b->buf[n] = (wchar_t)ch; b->buf[n + 1] = 0;
    return ends(e, b, 0);
}

#ifdef _WIN32
static int feed(slit_gui_win *w, unsigned vk, unsigned ch, unsigned mods) {
    slit__panel *p = slit__win_idle_panel(w);                               /* 0 inside describe */
    slit__event e;
    unsigned m = (mods & SLIT_GUI_MOD_SHIFT ? SLIT__M_SHIFT : 0) | (mods & SLIT_GUI_MOD_CTRL ? SLIT__M_CTRL : 0) |
                 (mods & SLIT_GUI_MOD_ALT ? SLIT__M_ALT : 0) | (mods & SLIT_GUI_MOD_WIN ? SLIT__M_WIN : 0);
    if (!slit__keys_feed(p, vk, ch, m, &e)) return SLIT_GUI_PASS;
    slit__win_after(w, &e);
    return SLIT_GUI_CONSUMED;
}
int slit_gui_feed_char(slit_gui_win *w, wchar_t ch) { return feed(w, 0, (unsigned)ch, 0); }
int slit_gui_feed_key(slit_gui_win *w, unsigned vk, unsigned mods) { return vk ? feed(w, vk, 0, mods) : SLIT_GUI_PASS; }
#endif
