/* M2 uia module (RFC-0001 D12): optional single-provider UI Automation bridge loaded on demand
 * on the first WM_GETOBJECT(UiaRootObjectId). Platform-free name builder; Win32 COM provider
 * active on _WIN32 builds. Linked only when slit_gui_uia_enable is called. No CRT. */
#ifdef _WIN32
#include "../slit_gui.h"
#include <uiautomationcore.h>
#include <uiautomationcoreapi.h>
#include <uiautomationclient.h>
#endif
#include "text.h"
#include "../core/mod_api.h"

int slit__uia_name(const slit__panel *p, wchar_t *out, int cap);
int slit__uia_is_password(const slit__panel *p);

typedef struct { wchar_t *o; int cap, n; } uout;
static void uput(uout *w, wchar_t c) { if (w->n < w->cap) w->o[w->n++] = c; }
static void uadd(uout *w, const wchar_t *s) { if (s) while (*s && w->n < w->cap) w->o[w->n++] = *s++; }
static void uadd_sep(uout *w, const wchar_t *s) {
    if (!s || !*s) return;
    if (w->n > 0) uadd(w, L", ");
    uadd(w, s);
}
static void uadd_strip(uout *w, const wchar_t *s, int len) {
    if (!s) return;
    for (int i = 0; (len < 0 ? s[i] != 0 : i < len) && w->n < w->cap; i++) {
        if (s[i] == L'&') {
            int more = (len < 0 ? s[i + 1] != 0 : i + 1 < len);
            if (more && s[i + 1] == L'&') { uput(w, L'&'); i++; }
            continue;
        }
        uput(w, (s[i] == L'\r' || s[i] == L'\n') ? L' ' : s[i]);
    }
}
static void uadd_flat(uout *w, const wchar_t *s) {
    if (!s) return;
    for (int i = 0; s[i] && w->n < w->cap; i++) {
        wchar_t c = s[i];
        if (c == L'\r') { uput(w, L' '); if (s[i + 1] == L'\n') i++; }
        else if (c == L'\n') uput(w, L' ');
        else uput(w, c);
    }
}
static void uadd_int(uout *w, int v) { wchar_t d[12]; slit__int_text(v, d); uadd(w, d); }
static void uadd_pos(uout *w, int pos, int total) {
    if (total <= 1) return;
    if (w->n > 0) uadd(w, L", ");
    uadd_int(w, pos); uadd(w, L" of "); uadd_int(w, total);
}

static int box_is_focusable(const slit__box *b) {
    return b && b->kind == SLIT__BOX && slit__box_focusable(b);
}
static const slit__box *prev_label(const slit__panel *p, int idx) {
    if (idx <= 0) return 0;
    const slit__box *pr = &p->box[idx - 1];
    if (pr->kind == SLIT__BOX && pr->behaviour == SLIT__B_NONE && pr->style != SLIT__S_HEADING &&
        pr->text && pr->len > 0) return pr;
    return 0;
}
static void add_prev_or_own(uout *w, const slit__panel *p, int idx, const slit__box *b) {
    if (b->text && b->len > 0) uadd_strip(w, b->text, b->len);
    else {
        const slit__box *pr = prev_label(p, idx);
        if (pr) uadd_strip(w, pr->text, pr->len);
    }
}
static void group_pos(const slit__panel *p, int idx, int form, int group, int *pos, int *tot) {
    int k = 0, t = 0;
    for (int i = 0; i < p->n; i++) {
        const slit__box *x = &p->box[i];
        if (x->kind != SLIT__BOX || x->behaviour != SLIT__B_PICK || x->form != form || x->group != group) continue;
        t++;
        if (i == idx) k = t;
    }
    *pos = k; *tot = t;
}
static void focus_pos(const slit__panel *p, int idx, int *pos, int *tot) {
    int k = 0, t = 0;
    for (int i = 0; i < p->n; i++) {
        if (i == idx || box_is_focusable(&p->box[i])) {
            t++;
            if (i == idx) k = t;
        }
    }
    *pos = k; *tot = t;
}

int slit__uia_is_password(const slit__panel *p) {
    if (!p || p->focus < 0 || p->focus >= p->n) return 0;
    const slit__box *b = &p->box[p->focus];
    return b->behaviour == SLIT__B_EDIT && (b->flags & SLIT__BF_EDIT_MASKED) != 0;
}

int slit__uia_name(const slit__panel *p, wchar_t *out, int cap) {
    if (!out || cap < 1) return -1;
    out[0] = 0;
    if (!p || p->focus < 0 || p->focus >= p->n) return 0;
    const slit__box *b = &p->box[p->focus];
    uout w = { out, cap - 1, 0 };
    int pos = 0, tot = 0, has_pos = 0;

    switch (b->behaviour) {
    case SLIT__B_PRESS:
        uadd_strip(&w, b->text, b->len);
        uadd_sep(&w, L"button");
        break;
    case SLIT__B_TOGGLE:
        uadd_strip(&w, b->text, b->len);
        uadd_sep(&w, b->value ? L"check box, checked" : L"check box, not checked");
        break;
    case SLIT__B_PICK:
        if (b->form == SLIT__PICK_RADIO) {
            uadd_strip(&w, b->text, b->len);
            uadd_sep(&w, b->value ? L"radio button, selected" : L"radio button, not selected");
            group_pos(p, p->focus, SLIT__PICK_RADIO, b->group, &pos, &tot);
            has_pos = 1;
        } else if (b->form == SLIT__PICK_TAB) {
            uadd_strip(&w, b->text, b->len);
            uadd_sep(&w, b->value ? L"tab, selected" : L"tab");
            group_pos(p, p->focus, SLIT__PICK_TAB, b->group, &pos, &tot);
            has_pos = 1;
        } else {
            add_prev_or_own(&w, p, p->focus, b);
            if (b->choices && b->max >= b->min && b->value >= b->min && b->value <= b->max) {
                unsigned idx = (unsigned)b->value - (unsigned)b->min;
                unsigned cnt = (unsigned)b->max - (unsigned)b->min + 1u;
                uadd_sep(&w, b->choices[idx]);
                pos = (int)idx + 1; tot = (int)cnt;
            }
            uadd_sep(&w, L"combo box");
            has_pos = 1;
        }
        break;
    case SLIT__B_RANGE:
        add_prev_or_own(&w, p, p->focus, b);
        if (w.n > 0) uadd(&w, L", ");
        uadd_int(&w, b->value);
        uadd_sep(&w, L"slider");
        break;
    case SLIT__B_EDIT:
        if (b->flags & SLIT__BF_EDIT_MASKED) {
            /* Privacy invariant: never read b->buf for a masked edit box. */
            add_prev_or_own(&w, p, p->focus, b);
            uadd_sep(&w, L"password edit");
        } else {
            const slit__box *pr = prev_label(p, p->focus);
            if (pr) uadd_strip(&w, pr->text, pr->len);
            if (b->buf && b->buf[0]) {
                if (w.n > 0) uadd(&w, L", ");
                uadd_flat(&w, b->buf);
            } else if (b->text && b->len > 0) {
                if (w.n > 0) uadd(&w, L", ");
                uadd_strip(&w, b->text, b->len);
            }
            uadd_sep(&w, L"edit");
        }
        break;
    case SLIT__B_CAPTURE: {
        const slit__box *pr = prev_label(p, p->focus);
        if (pr) uadd_strip(&w, pr->text, pr->len);
        if (p->capturing == p->focus) {
            uadd_sep(&w, L"Press key...");
            uadd_sep(&w, L"key capture");
        } else if (p->cap_ops && p->cap_ops->label) {
            wchar_t tmp[64] = { 0 };
            if (p->cap_ops->label(b, 0, tmp, 64) >= 0 && tmp[0]) uadd_sep(&w, tmp);
            uadd_sep(&w, L"hotkey");
        } else {
            if (b->text && b->len > 0) {
                if (w.n > 0) uadd(&w, L", ");
                uadd_strip(&w, b->text, b->len);
            }
            uadd_sep(&w, L"hotkey");
        }
        break;
    }
    case SLIT__B_KEYS: {
        const slit__box *pr = prev_label(p, p->focus);
        if (pr) uadd_strip(&w, pr->text, pr->len);
        if (b->buf && b->buf[0]) {
            if (w.n > 0) uadd(&w, L", ");
            uadd_flat(&w, b->buf);
        } else if (b->text && b->len > 0) {
            if (w.n > 0) uadd(&w, L", ");
            uadd_strip(&w, b->text, b->len);
        }
        uadd_sep(&w, L"key input");
        break;
    }
    default:
        uadd_strip(&w, b->text, b->len);
        break;
    }

    if (!has_pos) focus_pos(p, p->focus, &pos, &tot);
    if (tot > 1 && pos > 0) uadd_pos(&w, pos, tot);
    if (b->flags & SLIT__BF_DISABLED) uadd_sep(&w, L"disabled");
    out[w.n] = 0;
    return w.n;
}

#ifdef _WIN32
typedef LRESULT (WINAPI *uia_ret_fn)(HWND, WPARAM, LPARAM, IRawElementProviderSimple *);
typedef HRESULT (WINAPI *uia_host_fn)(HWND, IRawElementProviderSimple **);
typedef HRESULT (WINAPI *uia_raise_fn)(IRawElementProviderSimple *, EVENTID);
typedef HRESULT (WINAPI *uia_prop_fn)(IRawElementProviderSimple *, PROPERTYID, VARIANT, VARIANT);
typedef BOOL    (WINAPI *uia_listen_fn)(void);
typedef HRESULT (WINAPI *uia_disc_fn)(IRawElementProviderSimple *);
typedef BSTR    (WINAPI *uia_bstr_fn)(const OLECHAR *);
typedef void    (WINAPI *uia_free_fn)(BSTR);

static struct {
    HMODULE dll, ole;
    uia_ret_fn ret;
    uia_host_fn host;
    uia_raise_fn raise;
    uia_prop_fn prop;
    uia_listen_fn listening;
    uia_disc_fn disconnect;
    uia_bstr_fn alloc;
    uia_free_fn free;
} g_uia;
/* 0: unloaded, 1: loading, 2: ready, -1: unavailable */
static volatile LONG g_uia_state;

static const GUID uia_iid_unk =
    { 0x00000000u, 0x0000u, 0x0000u, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const GUID uia_iid_simple =
    { 0xD6DD68D1u, 0x86FDu, 0x4332u, { 0x86, 0x66, 0x9A, 0xBE, 0xDE, 0xA2, 0xD2, 0x4C } };

static int guid_eq(const GUID *a, const GUID *b) {
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    for (unsigned i = 0; i < sizeof *a; i++) if (x[i] != y[i]) return 0;
    return 1;
}
static unsigned fnv1a_w(const wchar_t *s, int n) {
    unsigned h = 2166136261u;
    for (int i = 0; i < n; i++) { h ^= (unsigned short)s[i]; h *= 16777619u; }
    return h;
}
static int wcopy(wchar_t *dst, const wchar_t *src, int n) {
    for (int i = 0; i < n; i++) dst[i] = src[i];
    dst[n] = 0;
    return n;
}
static int uia_load(void) {
    LONG st = g_uia_state;
    if (st == 2) return 1;
    if (st == -1) return 0;
    if (InterlockedCompareExchange(&g_uia_state, 1, 0) != 0) {
        while ((st = g_uia_state) == 1) Sleep(0);
        return st == 2;
    }
    HMODULE dll = LoadLibraryExW(L"UIAutomationCore.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    HMODULE ole = dll ? LoadLibraryExW(L"oleaut32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) : NULL;
    if (!dll || !ole) {
        g_uia.dll = dll; g_uia.ole = ole;
        InterlockedExchange(&g_uia_state, -1);
        return 0;
    }
    g_uia.dll = dll; g_uia.ole = ole;
    g_uia.ret = (uia_ret_fn)(void *)GetProcAddress(dll, "UiaReturnRawElementProvider");
    g_uia.host = (uia_host_fn)(void *)GetProcAddress(dll, "UiaHostProviderFromHwnd");
    g_uia.raise = (uia_raise_fn)(void *)GetProcAddress(dll, "UiaRaiseAutomationEvent");
    g_uia.prop = (uia_prop_fn)(void *)GetProcAddress(dll, "UiaRaiseAutomationPropertyChangedEvent");
    g_uia.listening = (uia_listen_fn)(void *)GetProcAddress(dll, "UiaClientsAreListening");
    g_uia.disconnect = (uia_disc_fn)(void *)GetProcAddress(dll, "UiaDisconnectProvider");
    g_uia.alloc = (uia_bstr_fn)(void *)GetProcAddress(ole, "SysAllocString");
    g_uia.free = (uia_free_fn)(void *)GetProcAddress(ole, "SysFreeString");
    int ok = g_uia.ret && g_uia.host && g_uia.alloc && g_uia.free;
    InterlockedExchange(&g_uia_state, ok ? 2 : -1);
    return ok;
}

typedef struct {
    IRawElementProviderSimple iface;
    volatile LONG refs;
    slit_gui_win *win;
    HWND hwnd;
    DWORD thread;
    int served;
    int last_fid, last_fidx;
    unsigned last_hash;
    wchar_t last_name[256];
} slit__uia_prov;

static ULONG STDMETHODCALLTYPE uia_addref(IRawElementProviderSimple *t) {
    return (ULONG)InterlockedIncrement(&((slit__uia_prov *)t)->refs);
}
static ULONG STDMETHODCALLTYPE uia_release(IRawElementProviderSimple *t) {
    slit__uia_prov *p = (slit__uia_prov *)t;
    LONG r = InterlockedDecrement(&p->refs);
    if (r == 0) HeapFree(GetProcessHeap(), 0, p);
    return (ULONG)r;
}
static HRESULT STDMETHODCALLTYPE uia_qi(IRawElementProviderSimple *t, REFIID riid, void **out) {
    if (!out) return E_POINTER;
    if (guid_eq(riid, &uia_iid_unk) || guid_eq(riid, &uia_iid_simple)) {
        *out = t; uia_addref(t); return S_OK;
    }
    *out = NULL; return E_NOINTERFACE;
}
static HRESULT STDMETHODCALLTYPE uia_options(IRawElementProviderSimple *t, enum ProviderOptions *o) {
    (void)t;
    if (!o) return E_POINTER;
    *o = ProviderOptions_ServerSideProvider | ProviderOptions_UseComThreading;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE uia_pattern(IRawElementProviderSimple *t, PATTERNID id, IUnknown **out) {
    slit__uia_prov *p = (slit__uia_prov *)t;
    (void)id;
    if (!out) return E_POINTER;
    *out = NULL;
    return (!p->win || !p->hwnd) ? (HRESULT)UIA_E_ELEMENTNOTAVAILABLE : S_OK;
}
static HRESULT STDMETHODCALLTYPE uia_property(IRawElementProviderSimple *t, PROPERTYID id, VARIANT *v) {
    slit__uia_prov *p = (slit__uia_prov *)t;
    if (!v) return E_POINTER;
    *v = (VARIANT){ 0 };
    slit__panel *pan = GetCurrentThreadId() == p->thread && p->win && p->hwnd ? slit__win_panel(p->win) : NULL;
    if (!pan) return (HRESULT)UIA_E_ELEMENTNOTAVAILABLE;
    switch (id) {
    case UIA_NamePropertyId: {
        wchar_t buf[256];
        slit__uia_name(pan, buf, 256);
        v->bstrVal = g_uia.alloc(buf);
        if (!v->bstrVal) return E_OUTOFMEMORY;
        v->vt = VT_BSTR;
        break;
    }
    case UIA_ControlTypePropertyId:
        v->vt = VT_I4; v->lVal = UIA_PaneControlTypeId;
        break;
    case UIA_AutomationIdPropertyId:
        v->bstrVal = g_uia.alloc(L"slitgui-panel");
        if (!v->bstrVal) return E_OUTOFMEMORY;
        v->vt = VT_BSTR;
        break;
    case UIA_IsKeyboardFocusablePropertyId:
    case UIA_IsControlElementPropertyId:
    case UIA_IsContentElementPropertyId:
        v->vt = VT_BOOL; v->boolVal = VARIANT_TRUE;
        break;
    case UIA_HasKeyboardFocusPropertyId:
        v->vt = VT_BOOL; v->boolVal = (GetFocus() == p->hwnd) ? VARIANT_TRUE : VARIANT_FALSE;
        break;
    case UIA_IsPasswordPropertyId:
        v->vt = VT_BOOL; v->boolVal = slit__uia_is_password(pan) ? VARIANT_TRUE : VARIANT_FALSE;
        break;
    default:
        break;
    }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE uia_hostprov(IRawElementProviderSimple *t, IRawElementProviderSimple **out) {
    slit__uia_prov *p = (slit__uia_prov *)t;
    if (!out) return E_POINTER;
    *out = NULL;
    if (!p->win || !p->hwnd) return (HRESULT)UIA_E_ELEMENTNOTAVAILABLE;
    return g_uia.host ? g_uia.host(p->hwnd, out) : E_FAIL;
}
static IRawElementProviderSimpleVtbl uia_vtbl = {
    uia_qi, uia_addref, uia_release, uia_options, uia_pattern, uia_property, uia_hostprov
};

static int uia_read_state(const slit__panel *pan, wchar_t *name, int *fid, int *fidx, unsigned *hash) {
    int n = slit__uia_name(pan, name, 256);
    if (n < 0) n = 0;
    *fid = (pan && pan->focus >= 0 && pan->focus < pan->n) ? pan->box[pan->focus].id : -1;
    *fidx = (pan && pan->focus >= 0 && pan->focus < pan->n) ? pan->box[pan->focus].index : -1;
    *hash = fnv1a_w(name, n);
    return n;
}
static int uia_getobject(void *ctx, void *hwnd, uintptr_t wp, intptr_t lp, intptr_t *out) {
    slit__uia_prov *p = ctx;
    if (!p || !p->win || (LONG)lp != UiaRootObjectId) return 0;
    if (!uia_load()) return 0;
    if (!p->served) {
        slit__panel *pan = slit__win_panel(p->win);
        if (pan) uia_read_state(pan, p->last_name, &p->last_fid, &p->last_fidx, &p->last_hash);
        p->served = 1;
    }
    *out = (intptr_t)g_uia.ret((HWND)hwnd, (WPARAM)wp, (LPARAM)lp, &p->iface);
    return 1;
}
static void uia_notify(void *ctx) {
    slit__uia_prov *p = ctx;
    if (!p || !p->served || !p->win || !p->hwnd || g_uia_state != 2) return;
    if (g_uia.listening && !g_uia.listening()) return;
    slit__panel *pan = slit__win_panel(p->win);
    if (!pan) return;
    wchar_t name[256]; int fid, fidx; unsigned hash;
    int n = uia_read_state(pan, name, &fid, &fidx, &hash);
    if (fid == p->last_fid && fidx == p->last_fidx && hash == p->last_hash) return;
    wchar_t old_name[256];
    int ol = 0; while (ol < 255 && p->last_name[ol]) ol++;
    wcopy(old_name, p->last_name, ol);
    wcopy(p->last_name, name, n);
    p->last_fid = fid; p->last_fidx = fidx; p->last_hash = hash;
    uia_addref(&p->iface);                       /* raising may let other messages in, and the window go */
    if (g_uia.prop) {
        VARIANT ov = { .vt = VT_BSTR, .bstrVal = g_uia.alloc(old_name) };
        VARIANT nv = { .vt = VT_BSTR, .bstrVal = g_uia.alloc(name) };
        if (ov.bstrVal && nv.bstrVal) g_uia.prop(&p->iface, UIA_NamePropertyId, ov, nv);
        if (ov.bstrVal) g_uia.free(ov.bstrVal);
        if (nv.bstrVal) g_uia.free(nv.bstrVal);
    }
    if (g_uia.raise && p->hwnd && GetFocus() == p->hwnd)
        g_uia.raise(&p->iface, UIA_AutomationFocusChangedEventId);
    uia_release(&p->iface);
}
static void uia_destroy(void *ctx, void *hwnd) {
    slit__uia_prov *p = ctx;
    if (!p) return;
    HWND h = hwnd ? (HWND)hwnd : p->hwnd;
    p->win = NULL; p->hwnd = NULL;
    if (p->served && g_uia_state == 2) {
        if (h && g_uia.ret) g_uia.ret(h, 0, 0, NULL);
        if (g_uia.disconnect) g_uia.disconnect(&p->iface);
    }
    uia_release(&p->iface);
}
static const slit__uia_ops uia_ops = { uia_getobject, uia_notify, uia_destroy };

slit_gui_status slit_gui_uia_enable(slit_gui_win *w) {
    slit_gui_status st = (slit_gui_status)slit__win_check(w);
    if (st != SLIT_GUI_OK) return st;
    if (slit__win_uia_ctx(w)) return SLIT_GUI_OK;
    HWND h = (HWND)slit__win_hwnd(w);
    if (!h) return SLIT_GUI_E_STATE;
    slit__uia_prov *p = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *p);
    if (!p) return SLIT_GUI_E_SYSTEM;
    p->iface.lpVtbl = &uia_vtbl;
    p->refs = 1;
    p->win = w;
    p->hwnd = h;
    p->thread = GetCurrentThreadId();
    p->last_fid = -1;
    p->last_fidx = -1;
    slit__win_set_uia(w, &uia_ops, p);
    return SLIT_GUI_OK;
}
#endif
