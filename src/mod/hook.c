/* M2 hook module (RFC-0001 D7): optional low-level navigation hook (WH_KEYBOARD_LL, off by
 * default). While its window is visible, intercepts selected disjoint navigation key groups,
 * ignores injected keys and Ctrl/Alt/Win chords, pairs key-up consumption strictly to consumed
 * key-downs, and posts keys to the window's UI-thread router. Linked only when called. No CRT. */
#ifdef _WIN32
#include "../slit_gui.h"
#endif
#include "../core/mod_api.h"

typedef struct { unsigned consumed[8]; } slit__hook_state;
enum { SLIT__HK_PASS = 0, SLIT__HK_DOWN = 1, SLIT__HK_UP = 2 };
enum {
    SLIT__HK_ARROWS    = 1,
    SLIT__HK_PAGE      = 2,
    SLIT__HK_ENTER_ESC = 4,
    SLIT__HK_TAB       = 8,
    SLIT__HK_DIGITS    = 16,
    SLIT__HK_ALL_MASK  = 31,
};

void slit__hook_reset(slit__hook_state *st);
int  slit__hook_decide(slit__hook_state *st, unsigned vk, int is_up, int injected, unsigned mods, unsigned mask);
int  slit__hook_digit(slit__panel *p, unsigned vk, slit__event *e);

void slit__hook_reset(slit__hook_state *st) {
    if (!st) return;
    for (int i = 0; i < 8; i++) st->consumed[i] = 0;
}

static int vk_in_mask(unsigned vk, unsigned mask) {
    if ((mask & SLIT__HK_ARROWS) && vk >= 0x25u && vk <= 0x28u) return 1;
    if ((mask & SLIT__HK_PAGE) && vk >= 0x21u && vk <= 0x24u) return 1;
    if ((mask & SLIT__HK_ENTER_ESC) && (vk == 0x0Du || vk == 0x1Bu)) return 1;
    if ((mask & SLIT__HK_TAB) && vk == 0x09u) return 1;
    if ((mask & SLIT__HK_DIGITS) && ((vk >= '0' && vk <= '9') || (vk >= 0x60u && vk <= 0x69u))) return 1;
    return 0;
}

int slit__hook_decide(slit__hook_state *st, unsigned vk, int is_up, int injected, unsigned mods, unsigned mask) {
    if (!st || vk >= 256u || injected) return SLIT__HK_PASS;
    unsigned bit = 1u << (vk & 31u);
    if (is_up) {
        if (st->consumed[vk >> 5] & bit) {
            st->consumed[vk >> 5] &= ~bit;
            return SLIT__HK_UP;
        }
        return SLIT__HK_PASS;
    }
    if (mods & (SLIT__M_CTRL | SLIT__M_ALT | SLIT__M_WIN)) return SLIT__HK_PASS;
    if (!vk_in_mask(vk, mask)) return SLIT__HK_PASS;
    st->consumed[vk >> 5] |= bit;
    return SLIT__HK_DOWN;
}

int slit__hook_digit(slit__panel *p, unsigned vk, slit__event *e) {
    if (!p || !e) return 0;
    *e = (slit__event){ 0, 0, 0, 0, 0 };
    unsigned ch;
    if (vk >= '0' && vk <= '9') ch = vk;
    else if (vk >= 0x60u && vk <= 0x69u) ch = '0' + (vk - 0x60u);
    else return 0;

    int hit = -1;
    for (int i = 0; i < p->n; i++) {
        if (p->box[i].kind == SLIT__BOX && p->box[i].behaviour == SLIT__B_PRESS &&
            slit__box_focusable(&p->box[i]) && p->items && p->items[i].key == (unsigned char)ch) {
            hit = i;
            break;
        }
    }
    if (hit < 0) {
        int want = (ch == '0') ? 9 : (int)(ch - '1'), seen = 0;
        for (int i = 0; i < p->n; i++) {
            if (p->box[i].kind == SLIT__BOX && p->box[i].behaviour == SLIT__B_PRESS &&
                slit__box_focusable(&p->box[i])) {
                if (seen == want) { hit = i; break; }
                seen++;
            }
        }
    }
    if (hit < 0) return 0;
    p->focus = hit; p->fid = p->box[hit].id; p->findex = p->box[hit].index;
    *e = (slit__event){ SLIT__B_PRESS, p->box[hit].id, p->box[hit].index, 0, 0 };
    return 1;
}

#ifdef _WIN32
enum { SLIT__WM_HOOK_KEY = WM_APP + 0x1A47 };

typedef struct {
    slit_gui_win *win;
    HWND hwnd;
    DWORD thread;
    unsigned mask;
    HHOOK hhook;
    slit__hook_state st;
} slit__hook_slot;

/* One hook in the process. Its thread is taken first and given back last; only that thread uses the slot. */
static volatile LONG g_hook_thread;
static slit__hook_slot *volatile g_hook;

static void hook_uninstall(slit__hook_slot *s) {
    if (!s || !s->hhook) return;
    UnhookWindowsHookEx(s->hhook); s->hhook = NULL;
    g_hook = NULL;
    InterlockedExchange(&g_hook_thread, 0);
}

static LRESULT CALLBACK hook_proc(int nCode, WPARAM wp, LPARAM lp) {
    slit__hook_slot *s = g_hook;
    if (nCode != HC_ACTION || !s || !s->hhook || !s->win || !s->hwnd || !s->mask || !IsWindowVisible(s->hwnd))
        return CallNextHookEx(s ? s->hhook : NULL, nCode, wp, lp);
    int is_down = (wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN);
    int is_up = (wp == WM_KEYUP || wp == WM_SYSKEYUP);
    if (!is_down && !is_up) return CallNextHookEx(s->hhook, nCode, wp, lp);
    const KBDLLHOOKSTRUCT *k = (const KBDLLHOOKSTRUCT *)lp;
    int injected = (k->flags & (LLKHF_INJECTED | 0x00000002u)) != 0;
    unsigned m = (GetAsyncKeyState(VK_SHIFT) < 0 ? SLIT__M_SHIFT : 0) |
                 (GetAsyncKeyState(VK_CONTROL) < 0 ? SLIT__M_CTRL : 0) |
                 (((k->flags & LLKHF_ALTDOWN) || GetAsyncKeyState(VK_MENU) < 0) ? SLIT__M_ALT : 0) |
                 ((GetAsyncKeyState(VK_LWIN) < 0 || GetAsyncKeyState(VK_RWIN) < 0) ? SLIT__M_WIN : 0);
    int act = slit__hook_decide(&s->st, (unsigned)k->vkCode, is_up, injected, m, s->mask);
    if (act == SLIT__HK_PASS) return CallNextHookEx(s->hhook, nCode, wp, lp);
    if (act == SLIT__HK_DOWN) PostMessageW(s->hwnd, SLIT__WM_HOOK_KEY, (WPARAM)k->vkCode, (LPARAM)m);
    return (LRESULT)1;
}

static slit_gui_status hook_install(slit__hook_slot *s) {
    if (s->hhook) return SLIT_GUI_OK;
    LONG has;
    while ((has = InterlockedCompareExchange(&g_hook_thread, (LONG)s->thread, 0)) != 0) {
        if (has != (LONG)s->thread) return SLIT_GUI_E_STATE;
        hook_uninstall(g_hook);                  /* another window of this thread had it */
    }
    HMODULE hm = NULL;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)(const void *)hook_proc, &hm);
    slit__hook_reset(&s->st);
    s->hhook = SetWindowsHookExW(WH_KEYBOARD_LL, hook_proc, hm, 0);
    if (!s->hhook) { InterlockedExchange(&g_hook_thread, 0); return SLIT_GUI_E_SYSTEM; }
    g_hook = s;
    return SLIT_GUI_OK;
}

static int hook_msg(void *ctx, unsigned m, uintptr_t wp, intptr_t lp) {
    if (m != SLIT__WM_HOOK_KEY) return 0;
    slit__hook_slot *s = ctx;
    if (!s || !s->win || !s->hwnd || !s->mask || !IsWindowVisible(s->hwnd)) return 1;
    unsigned vk = (unsigned)wp, mods = (unsigned)lp;
    slit_gui_win *w = s->win;                    /* the program may switch the hook off in there: s is gone then */
    if ((s->mask & SLIT_GUI_HOOK_DIGITS) && ((vk >= '0' && vk <= '9') || (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9))) {
        slit__panel *p = slit__win_idle_panel(w);
        slit__event e;
        if (slit__hook_digit(p, vk, &e)) slit__win_after(w, &e);
    } else {
        slit__win_route_key(w, vk, mods);
    }
    return 1;
}

static void hook_show(void *ctx, int visible) {
    slit__hook_slot *s = ctx;
    if (!s || !s->mask) return;
    if (visible) hook_install(s);
    else hook_uninstall(s);
}

static void hook_destroy(void *ctx) {
    slit__hook_slot *s = ctx;
    if (!s) return;
    hook_uninstall(s);
    s->win = NULL; s->hwnd = NULL;
    HeapFree(GetProcessHeap(), 0, s);
}

static const slit__hook_ops hook_ops = { hook_msg, hook_show, hook_destroy };

slit_gui_status slit_gui_hook_nav(slit_gui_win *w, unsigned key_mask) {
    if (key_mask & ~SLIT__HK_ALL_MASK) return SLIT_GUI_E_ARG;
    slit_gui_status st = (slit_gui_status)slit__win_check(w);
    if (st != SLIT_GUI_OK) return st;
    slit__hook_slot *s = slit__win_hook_ctx(w);
    if (key_mask == 0) {
        if (s) { slit__win_set_hook(w, NULL, NULL); hook_destroy(s); }
        return SLIT_GUI_OK;
    }
    int fresh = (s == NULL);
    if (!s) {
        HWND h = (HWND)slit__win_hwnd(w);
        if (!h) return SLIT_GUI_E_STATE;
        s = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *s);
        if (!s) return SLIT_GUI_E_SYSTEM;
        s->win = w; s->hwnd = h; s->thread = GetCurrentThreadId();
        slit__win_set_hook(w, &hook_ops, s);
    }
    s->mask = key_mask;
    if (IsWindowVisible(s->hwnd)) {
        slit_gui_status ist = hook_install(s);
        if (ist != SLIT_GUI_OK) {
            if (fresh) { slit__win_set_hook(w, NULL, NULL); hook_destroy(s); }
            return ist;
        }
    }
    return SLIT_GUI_OK;
}
#endif
