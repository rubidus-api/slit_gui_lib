/* uia module (RFC-0001 D12): UI Automation for screen readers, every box an element of its own under the window.
 * First what a box is called and what it holds (platform-free, tested on the host), then the COM side. An element is
 * made when a client asks and holds only an identity; its box is looked up again at each call. UIAutomationCore.dll,
 * oleaut32.dll and ole32.dll are loaded when a client first asks. No CRT. */
#ifdef _WIN32
#include "../slit_gui.h"
#include <uiautomationcore.h>
#include <uiautomationcoreapi.h>
#include <uiautomationclient.h>
#endif
#include "text.h"
#include "../core/mod_api.h"

int slit__uia_told(const slit__box *b);
int slit__uia_name(const slit__panel *p, int i, wchar_t *o, int cap);
int slit__uia_value(const slit__panel *p, int i, wchar_t *o, int cap);
int slit__uia_place(const slit__panel *p, int i, int *count);
int slit__uia_rect(const slit__panel *p, int i, slit__rect *out);
int slit__uia_at(const slit__panel *p, int x, int y);

/* One line. amp: "&" marks an access key there and "&&" is one "&"; elsewhere "&" is a character like any other. */
static int clean(wchar_t *o, int cap, const wchar_t *s, int len, int amp) {
    int n = 0;
    for (int i = 0; s && i < len && s[i] && n < cap; i++) {
        if (amp && s[i] == L'&') { if (i + 1 < len && s[i + 1] == L'&') i++; else continue; }
        if (s[i] == L'\r' && i + 1 < len && s[i + 1] == L'\n') continue;
        o[n++] = s[i] == L'\r' || s[i] == L'\n' ? L' ' : s[i];
    }
    return n;
}
static int is_choice(const slit__box *b) { return b->behaviour == SLIT__B_PICK && b->form == SLIT__PICK_CHOICE; }
static int in_group(const slit__box *b) { return b->behaviour == SLIT__B_PICK && b->form != SLIT__PICK_CHOICE; }
int slit__uia_told(const slit__box *b) { return b->kind == SLIT__BOX && (b->behaviour || b->len > 0 || b->name_len > 0); }
/* These give the length, at most cap, without a 0 at the end. */
int slit__uia_name(const slit__panel *p, int i, wchar_t *o, int cap) {
    const slit__box *b = &p->box[i]; int n = b->name_len;
    const wchar_t *s = b->behaviour ? slit__panel_name(p, i, &n) : n > 0 ? b->name : (n = b->len, b->text);
    return clean(o, cap, s, n, !p->plain && s == b->text && (b->behaviour == SLIT__B_PRESS || b->behaviour == SLIT__B_TOGGLE || in_group(b)));
}
int slit__uia_value(const slit__panel *p, int i, wchar_t *o, int cap) {
    const slit__box *b = &p->box[i];
    if (b->flags & SLIT__BF_EDIT_MASKED) return 0;           /* never the text of a masked box */
    if (is_choice(b)) {
        const wchar_t *s = b->choices && b->value >= b->min && b->value <= b->max
                           ? b->choices[(unsigned)b->value - (unsigned)b->min] : 0;
        return clean(o, cap, s, cap, 0);
    }
    if (b->behaviour == SLIT__B_EDIT || b->behaviour == SLIT__B_KEYS) return clean(o, cap, b->buf, b->cap, 0);
    if (b->behaviour == SLIT__B_CAPTURE && p->cap_ops && p->cap_ops->label) {
        int n = p->cap_ops->label(b, i == p->capturing, o, cap); return n > 0 ? n : 0;
    }
    if (b->text && b->len > 0) return clean(o, cap, b->text, b->len, 0);     /* "60%" says more than 60 */
    wchar_t d[12]; return clean(o, cap, d, slit__int_text(b->value, d), 0);
}
/* The place of a radio button or a tab in its group, from 1, and how many there are; 0: it has none. */
int slit__uia_place(const slit__panel *p, int i, int *count) {
    const slit__box *b = &p->box[i]; int k = 0, n = 0;
    for (int j = 0; in_group(b) && j < p->n; j++) {
        const slit__box *x = &p->box[j];
        if (x->kind == SLIT__BOX && in_group(x) && x->form == b->form && x->group == b->group) { n++; if (j <= i) k++; }
    }
    *count = n;
    return k;
}
/* Around all of a box in sight: a long text has a frag on each of its lines. */
int slit__uia_rect(const slit__panel *p, int i, slit__rect *out) {
    slit__rect r; int any = 0;
    for (int k = 0; k < p->nfrag; k++) {
        if (p->frags[k].item != i || !slit__panel_frag_rect(p, k, &r)) continue;
        if (!any++) { *out = r; continue; }
        if (r.l < out->l) out->l = r.l;
        if (r.t < out->t) out->t = r.t;
        if (r.r > out->r) out->r = r.r;
        if (r.b > out->b) out->b = r.b;
    }
    return any > 0;
}
/* The box at a point, by its lines: the rectangle around a long text may hold other boxes. -1: none. */
int slit__uia_at(const slit__panel *p, int x, int y) {
    slit__rect r;
    for (int k = 0; k < p->nfrag; k++) {
        int i = p->frags[k].item;
        if (i >= 0 && i < p->n && slit__uia_told(&p->box[i]) && slit__panel_frag_rect(p, k, &r) && slit__rect_has(r, x, y)) return i;
    }
    return -1;
}

#ifdef _WIN32
#define GONE ((HRESULT)UIA_E_ELEMENTNOTAVAILABLE)
#define HEAP GetProcessHeap()
typedef IRawElementProviderSimple Simple;
typedef IRawElementProviderFragment Frag;
typedef IRawElementProviderFragmentRoot FRoot;

enum { F_SIMPLE, F_FRAG, F_ROOT, F_INVOKE, F_TOGGLE, F_RANGE, F_VALUE, F_ITEM, F_EXPAND, F_COUNT };
typedef struct el el;
typedef struct { const void *vt; el *me; } face;          /* one a COM interface: all find the element in the same way */
struct el { face f[F_COUNT]; volatile LONG refs; el *root; int id, index, ord; struct state *st; };   /* root: 0 for the root itself */
typedef struct state {                                    /* the root's */
    slit_gui_win *win; HWND hwnd, edit; DWORD thread; int served;   /* edit: the native box, 0 if none is open */
    int value; unsigned at, shape, text, note[2];         /* what was told last: the focus, its value, the list, messages */
} state;
#define ME(t) (((face *)(void *)(t))->me)
#define FACE(e, i) ((void *)&(e)->f[i])

/* The system's functions, in the order of their names; a "!" begins the names of the next DLL. */
static union {
    void *p[14];
    struct {
        LRESULT (WINAPI *ret)(HWND, WPARAM, LPARAM, Simple *);
        HRESULT (WINAPI *host)(HWND, Simple **);
        HRESULT (WINAPI *raise)(Simple *, EVENTID);
        HRESULT (WINAPI *prop)(Simple *, PROPERTYID, VARIANT, VARIANT);
        HRESULT (WINAPI *shape)(Simple *, enum StructureChangeType, int *, int);
        BOOL    (WINAPI *listening)(void);
        HRESULT (WINAPI *disconnect)(Simple *);
        HRESULT (WINAPI *note)(Simple *, enum NotificationKind, enum NotificationProcessing, BSTR, BSTR);   /* from Windows 10 1709 */
        BSTR    (WINAPI *str)(const OLECHAR *, UINT);
        void    (WINAPI *str_free)(BSTR);
        SAFEARRAY *(WINAPI *vec)(VARTYPE, LONG, ULONG);
        HRESULT (WINAPI *put)(SAFEARRAY *, LONG *, void *);
        HRESULT (WINAPI *init)(void *, DWORD);
        HRESULT (WINAPI *create)(const GUID *, void *, DWORD, const GUID *, void **);
    };
} g;
static const char names[] = "UiaReturnRawElementProvider\0" "UiaHostProviderFromHwnd\0" "UiaRaiseAutomationEvent\0"
    "UiaRaiseAutomationPropertyChangedEvent\0" "UiaRaiseStructureChangedEvent\0" "UiaClientsAreListening\0" "UiaDisconnectProvider\0"
    "UiaRaiseNotificationEvent\0" "!SysAllocStringLen\0" "SysFreeString\0" "SafeArrayCreateVector\0" "SafeArrayPutElement\0"
    "!CoInitializeEx\0" "CoCreateInstance";
static const wchar_t dlls[3][24] = { L"UIAutomationCore.dll", L"oleaut32.dll", L"ole32.dll" };
static volatile LONG g_state;                             /* 0 unloaded, 1 loading, 2 ready, -1 not to be had */
static LONG state_now(void) { return InterlockedCompareExchange(&g_state, 0, 0); }
static int load(void) {
    LONG st = state_now();
    if (!st && !(st = InterlockedCompareExchange(&g_state, 1, 0))) {
        const wchar_t *dll = dlls[0]; const char *n = names; st = 2;
        HMODULE m = LoadLibraryExW(dll, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        for (unsigned k = 0; k < sizeof g.p / sizeof *g.p; k++) {
            if (*n == '!') { n++; dll += 24; m = LoadLibraryExW(dll, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); }
            g.p[k] = m ? (void *)GetProcAddress(m, n) : NULL;
            if (!g.p[k] && k != 7) st = -1;
            while (*n++) { }
        }
        /* A client may hold elements longer than a program holds a DLL that has this code in it: it stays loaded. */
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (const wchar_t *)(const void *)names, &m);
        InterlockedExchange(&g_state, st);
    }
    while (st == 1) { Sleep(0); st = state_now(); }
    return st == 2;
}

/* ---- the box behind an element ---- */
static state *st_of(const el *e) { return e->root ? e->root->st : e->st; }
static slit__panel *panel_of(const el *e) {
    const state *s = st_of(e);
    return GetCurrentThreadId() == s->thread && s->win && s->hwnd ? slit__win_idle_panel(s->win) : NULL;
}
#define told slit__uia_told
/* A box is known by its id and index; one without, a text, or a second one of the same by its place (ord). */
static int find(const slit__panel *p, const el *e) {
    if (e->ord < 0) return slit__panel_find(p, e->id, e->index, 0);
    const slit__box *b = &p->box[e->ord];
    return e->ord < p->n && told(b) && b->id == e->id && b->index == e->index ? e->ord : -1;
}
typedef struct { el *e; slit__panel *p; slit__box *b; int i; } at;
static __attribute__((noinline)) HRESULT box_of(void *t, at *a) {
    a->e = ME(t); a->p = panel_of(a->e); a->i = a->p && a->e->root ? find(a->p, a->e) : -1;
    if (a->i < 0) return GONE;
    a->b = &a->p->box[a->i];
    return S_OK;
}
#define BOX(t) at a; if (box_of(t, &a)) return GONE

static const void *const vts[F_COUNT];
static el *make(el *root, int id, int index, int ord) {
    el *e = HeapAlloc(HEAP, HEAP_ZERO_MEMORY, sizeof *e + (root ? 0 : sizeof(state)));
    if (!e) return NULL;
    for (int i = 0; i < F_COUNT; i++) e->f[i] = (face){ vts[i], e };
    e->refs = 1; e->root = root; e->id = id; e->index = index; e->ord = ord;
    if (root) InterlockedIncrement(&root->refs); else e->st = (state *)(e + 1);
    return e;
}
static el *make_at(el *root, const slit__panel *p, int i) {
    const slit__box *b = &p->box[i];
    return make(root, b->id, b->index, (b->id || b->index) && slit__panel_find(p, b->id, b->index, 0) == i ? -1 : i);
}
static void drop(el *e) {
    if (InterlockedDecrement(&e->refs)) return;
    el *r = e->root;
    HeapFree(HEAP, 0, e);
    if (r) drop(r);
}

/* ---- IUnknown, for every face ---- */
static const GUID iids[F_COUNT] = {
    { 0xd6dd68d1, 0x86fd, 0x4332, { 0x86,0x66,0x9a,0xbe,0xde,0xa2,0xd2,0x4c } },
    { 0xf7063da8, 0x8359, 0x439c, { 0x92,0x97,0xbb,0xc5,0x29,0x9a,0x7d,0x87 } },
    { 0x620ce2a5, 0xab8f, 0x40a9, { 0x86,0xcb,0xde,0x3c,0x75,0x59,0x9b,0x58 } },
    { 0x54fcb24b, 0xe18e, 0x47a2, { 0xb4,0xd3,0xec,0xcb,0xe7,0x75,0x99,0xa2 } },
    { 0x56d00bd0, 0xc4f4, 0x433c, { 0xa8,0x36,0x1a,0x52,0xa5,0x7e,0x08,0x92 } },
    { 0x36dc7aef, 0x33e6, 0x4691, { 0xaf,0xe1,0x2b,0xe7,0x27,0x4b,0x3d,0x33 } },
    { 0xc7935180, 0x6fb3, 0x4201, { 0xb1,0x74,0x7d,0xf7,0x3a,0xdb,0xf6,0x4a } },
    { 0x2acad808, 0xb2d4, 0x452d, { 0xa4,0x07,0x91,0xff,0x1a,0xd1,0x67,0xb2 } },
    { 0xd847d3a5, 0xcab0, 0x4a98, { 0x8c,0x32,0xec,0xb4,0x5c,0x59,0xad,0x24 } },
};
static const GUID iid_unk = { 0, 0, 0, { 0xC0,0,0,0,0,0,0,0x46 } };
static int same(const GUID *a, const GUID *b) {
    const DWORD *x = (const DWORD *)(const void *)a, *y = (const DWORD *)(const void *)b;
    return x[0] == y[0] && x[1] == y[1] && x[2] == y[2] && x[3] == y[3];
}
static ULONG WINAPI addref(void *t) { return (ULONG)InterlockedIncrement(&ME(t)->refs); }
static ULONG WINAPI release(void *t) { el *e = ME(t); ULONG n = (ULONG)e->refs - 1; drop(e); return n; }
static HRESULT WINAPI qi(void *t, const GUID *iid, void **out) {
    if (!out) return E_POINTER;
    el *e = ME(t); int k = -1;
    *out = NULL;
    if (same(iid, &iid_unk)) k = F_SIMPLE;
    for (int i = 0; i < F_COUNT; i++) if (same(iid, &iids[i])) k = i;
    if (k < 0 || (k == F_ROOT ? e->root != 0 : k > F_ROOT && !e->root)) return E_NOINTERFACE;
    *out = FACE(e, k); InterlockedIncrement(&e->refs);
    return S_OK;
}
#define UNK (void *)qi, (void *)addref, (void *)release

/* ---- what a box is, in UI Automation's words ---- */
static const struct { unsigned short type, can; } kinds[] = {      /* by behaviour, then a PICK by its form */
#define CAN(f) (1u << F_##f)
    [SLIT__B_NONE] = { UIA_TextControlTypeId, 0 }, [SLIT__B_PRESS] = { UIA_ButtonControlTypeId, CAN(INVOKE) },
    [SLIT__B_TOGGLE] = { UIA_CheckBoxControlTypeId, CAN(TOGGLE) }, [SLIT__B_RANGE] = { UIA_SliderControlTypeId, CAN(RANGE) | CAN(VALUE) },
    [SLIT__B_EDIT] = { UIA_EditControlTypeId, CAN(VALUE) }, [SLIT__B_METER] = { UIA_ProgressBarControlTypeId, CAN(RANGE) },
    [SLIT__B_CAPTURE] = { UIA_ButtonControlTypeId, CAN(INVOKE) | CAN(VALUE) }, [SLIT__B_KEYS] = { UIA_EditControlTypeId, CAN(VALUE) },
    [SLIT__B_KEYS + 1 + SLIT__PICK_RADIO] = { UIA_RadioButtonControlTypeId, CAN(ITEM) },
    [SLIT__B_KEYS + 1 + SLIT__PICK_CHOICE] = { UIA_ComboBoxControlTypeId, CAN(VALUE) | CAN(EXPAND) },
    [SLIT__B_KEYS + 1 + SLIT__PICK_TAB] = { UIA_TabItemControlTypeId, CAN(ITEM) },
};
static int kind_of(const slit__box *b) { return b->behaviour == SLIT__B_PICK ? SLIT__B_KEYS + 1 + b->form : b->behaviour; }
static int does(const slit__box *b, int f) { return kinds[kind_of(b)].can >> f & 1; }
enum { TEXT_CAP = 512 };
static HRESULT give_text(BSTR *out, const wchar_t *s, int n) { return (*out = g.str(s, (UINT)n)) ? S_OK : E_OUTOFMEMORY; }
static HRESULT vtext(VARIANT *v, const wchar_t *s, int n) { HRESULT r = give_text(&v->bstrVal, s, n); if (r == S_OK) v->vt = VT_BSTR; return r; }
static void vbool(VARIANT *v, int on) { v->vt = VT_BOOL; v->boolVal = on ? VARIANT_TRUE : VARIANT_FALSE; }
static void vint(VARIANT *v, int n) { v->vt = VT_I4; v->lVal = n; }

/* ---- IRawElementProviderSimple ---- */
static HRESULT WINAPI s_options(Simple *t, enum ProviderOptions *o) {
    (void)t; *o = ProviderOptions_ServerSideProvider | ProviderOptions_UseComThreading; return S_OK;
}
static HRESULT WINAPI s_pattern(Simple *t, PATTERNID id, IUnknown **out) {
    static const struct { short id, f; } map[] = {
        { UIA_InvokePatternId - 10000, F_INVOKE }, { UIA_TogglePatternId - 10000, F_TOGGLE }, { UIA_RangeValuePatternId - 10000, F_RANGE },
        { UIA_ValuePatternId - 10000, F_VALUE }, { UIA_SelectionItemPatternId - 10000, F_ITEM }, { UIA_ExpandCollapsePatternId - 10000, F_EXPAND } };
    el *e = ME(t);
    *out = NULL;
    if (!e->root) return panel_of(e) ? S_OK : GONE;
    BOX(t);
    for (unsigned k = 0; k < sizeof map / sizeof *map; k++)
        if (id == map[k].id + 10000 && does(a.b, map[k].f)) { *out = FACE(e, map[k].f); InterlockedIncrement(&e->refs); break; }
    return S_OK;
}
static HRESULT WINAPI s_property(Simple *t, PROPERTYID id, VARIANT *v) {
    el *e = ME(t); state *s = st_of(e); wchar_t buf[TEXT_CAP];
    *v = (VARIANT){ 0 };
    if (!e->root) {                                          /* the window's own name and type come from its host */
        if (!panel_of(e)) return GONE;
        if (id == UIA_AutomationIdPropertyId) return vtext(v, L"slitgui-panel", 13);
        if (id == 30174 && GetWindow(s->hwnd, GW_OWNER) && (GetWindowLongW(s->hwnd, GWL_STYLE) & WS_SYSMENU)) vbool(v, 1);    /* IsDialog: its texts are read at once */
        return S_OK;
    }
    BOX(t);
    const slit__panel *p = a.p; const slit__box *b = a.b; int i = a.i, yes = 0, n = 0; slit__rect r;
    switch (id) {
    case UIA_NamePropertyId: return vtext(v, buf, slit__uia_name(p, i, buf, TEXT_CAP));
    case UIA_AutomationIdPropertyId: n = slit__int_text(b->id, buf); return b->id ? vtext(v, buf, n) : S_OK;
    case UIA_ControlTypePropertyId: n = slit__list_owner(s->win) ? UIA_ListItemControlTypeId : kinds[kind_of(b)].type; break;
    case UIA_HeadingLevelPropertyId: n = (b->style & 0x0F) == SLIT__S_HEADING ? 80051 : 0; break;             /* HeadingLevel1 */
    case UIA_PositionInSetPropertyId: case UIA_SizeOfSetPropertyId: {
        int all, k = slit__uia_place(p, i, &all);
        if (slit__list_owner(s->win)) { k = b->index + 1; all = (p->n + 1) / 2; }
        n = id == UIA_SizeOfSetPropertyId ? all : k; break;
    }
    case UIA_IsEnabledPropertyId: yes = !(b->flags & SLIT__BF_DISABLED) && IsWindowEnabled(s->hwnd); goto flag;
    case UIA_IsKeyboardFocusablePropertyId: yes = slit__box_focusable(b); goto flag;
    case UIA_HasKeyboardFocusPropertyId: yes = i == p->focus && GetFocus() == s->hwnd; goto flag;
    case UIA_IsPasswordPropertyId: yes = (b->flags & SLIT__BF_EDIT_MASKED) != 0; goto flag;
    case UIA_IsOffscreenPropertyId: yes = !slit__panel_box_rect(p, i, &r);
    flag: vbool(v, yes);
    }
    if (n) vint(v, n);
    return S_OK;
}
static HRESULT WINAPI s_hwnd(Simple *t, Simple **out) {
    el *e = ME(t); *out = NULL;
    if (e->root) return S_OK;
    return e->st->hwnd ? g.host(e->st->hwnd, out) : GONE;
}
static const IRawElementProviderSimpleVtbl vt_simple = { UNK, s_options, s_pattern, s_property, s_hwnd };

/* ---- IRawElementProviderFragment and ...Root ---- */
static HRESULT give(Frag **out, el *e) { *out = e ? FACE(e, F_FRAG) : NULL; return e ? S_OK : E_OUTOFMEMORY; }
/* While its native box is open that one is in the tree, under the same name. */
static int e_open(const el *root, const slit__panel *p, int i) { return root->st->edit && i == p->editing; }
static HRESULT WINAPI f_navigate(Frag *t, enum NavigateDirection d, Frag **out) {
    el *e = ME(t), *root = e->root ? e->root : e; int i = -1, step = d & 1 ? 1 : -1;      /* Next and First are odd */
    *out = NULL;
    slit__panel *p = panel_of(e);
    if (!p || (e->root && (i = find(p, e)) < 0)) return GONE;
    if (e->root && d == NavigateDirection_Parent) { InterlockedIncrement(&root->refs); return give(out, root); }
    if ((d >= NavigateDirection_FirstChild) != !e->root) return S_OK;
    if (step < 0 && !e->root) i = p->n;
    while ((i += step) >= 0 && i < p->n) if (told(&p->box[i]) && !e_open(root, p, i)) return give(out, make_at(root, p, i));
    return S_OK;
}
static HRESULT WINAPI f_runtime(Frag *t, SAFEARRAY **out) {
    el *e = ME(t); *out = NULL;
    if (!e->root) return S_OK;                               /* the host's */
    int id[4] = { UiaAppendRuntimeId, e->id, e->index, e->ord };
    SAFEARRAY *a = g.vec(VT_I4, 0, 4);
    if (!a) return E_OUTOFMEMORY;
    for (LONG k = 0; k < 4; k++) g.put(a, &k, &id[k]);
    *out = a;
    return S_OK;
}
static HRESULT WINAPI f_rect(Frag *t, struct UiaRect *o) {
    el *e = ME(t); *o = (struct UiaRect){ 0 };
    if (!e->root) return S_OK;
    BOX(t);
    slit__rect r;
    if (!slit__uia_rect(a.p, a.i, &r)) return S_OK;
    MapWindowPoints(st_of(e)->hwnd, NULL, (POINT *)(void *)&r, 2);
    *o = (struct UiaRect){ r.l, r.t, r.r - r.l, r.b - r.t };
    return S_OK;
}
static HRESULT WINAPI f_roots(Frag *t, SAFEARRAY **out) { (void)t; *out = NULL; return S_OK; }
static HRESULT able(const at *a) {      /* a dialog in front switches its owner off */
    return slit__box_focusable(a->b) && IsWindowEnabled(st_of(a->e)->hwnd) ? S_OK : (HRESULT)UIA_E_ELEMENTNOTENABLED;
}
static HRESULT WINAPI f_focus(Frag *t) {
    el *e = ME(t);
    if (!e->root) return S_OK;
    BOX(t);
    HRESULT r = able(&a);
    return r ? r : slit__win_go(st_of(e)->win, a.i) ? (HRESULT)UIA_E_INVALIDOPERATION : S_OK;
}
static HRESULT WINAPI f_root(Frag *t, FRoot **out) {
    el *e = ME(t), *r = e->root ? e->root : e;
    InterlockedIncrement(&r->refs); *out = FACE(r, F_ROOT);
    return S_OK;
}
static const IRawElementProviderFragmentVtbl vt_frag = { UNK, f_navigate, f_runtime, f_rect, f_roots, f_focus, f_root };

static HRESULT WINAPI r_point(FRoot *t, double x, double y, Frag **out) {
    el *e = ME(t); POINT c = { (LONG)x, (LONG)y }; *out = NULL;
    slit__panel *p = panel_of(e);
    if (!p) return GONE;
    ScreenToClient(e->st->hwnd, &c);
    int i = slit__uia_at(p, c.x, c.y);
    return i >= 0 ? give(out, make_at(e, p, i)) : S_OK;
}
static HRESULT WINAPI r_focus(FRoot *t, Frag **out) {
    el *e = ME(t); *out = NULL;
    slit__panel *p = panel_of(e);
    if (!p) return GONE;
    return (unsigned)p->focus < (unsigned)p->n && GetFocus() == e->st->hwnd ? give(out, make_at(e, p, p->focus)) : S_OK;
}
static const IRawElementProviderFragmentRootVtbl vt_root = { UNK, r_point, r_focus };

/* ---- what can be done: the focus goes there, then the key a person would press; posted, as an answer must not wait for a dialog ---- */
static HRESULT press(void *t, WPARAM key) {
    el *e = ME(t);
    HRESULT r = f_focus(FACE(e, F_FRAG));
    HWND h = st_of(e)->hwnd;
    if (r == S_OK && h) { PostMessageW(h, WM_KEYDOWN, key, 1); PostMessageW(h, WM_KEYUP, key, (LPARAM)0xC0000001u); }
    return r;
}
static HRESULT WINAPI i_invoke(IInvokeProvider *t) { return press(t, VK_SPACE); }
static const IInvokeProviderVtbl vt_invoke = { UNK, i_invoke };
static HRESULT WINAPI t_toggle(IToggleProvider *t) { return press(t, VK_SPACE); }
static HRESULT WINAPI t_state(IToggleProvider *t, enum ToggleState *o) {
    BOX(t); *o = a.b->value ? ToggleState_On : ToggleState_Off; return S_OK;
}
static const IToggleProviderVtbl vt_toggle = { UNK, t_toggle, t_state };
/* A new value from a client: as if the person had made it. */
static HRESULT put_value(const at *a, int v) {
    slit__box *b = a->b;
    b->value = v;
    slit__event ev = { b->behaviour, b->id, b->index, v, b->behaviour == SLIT__B_EDIT ? b->buf : 0 };
    slit__win_after(st_of(a->e)->win, &ev);
    return S_OK;
}
static HRESULT WINAPI n_set(IRangeValueProvider *t, double d) {
    BOX(t);
    slit__box *b = a.b; HRESULT r = able(&a);
    if (r) return r;
    if (!(d >= b->min && d <= b->max)) return E_INVALIDARG;
    int v = (int)d, w = (int)((unsigned)b->max - (unsigned)b->min);
    if (w > 0) v = slit__bar_value_at((int)((unsigned)v - (unsigned)b->min), w, b->min, b->max, b->step);      /* to a step, as with the mouse */
    return put_value(&a, v);
}
static HRESULT num(void *t, double *o, int k) {
    BOX(t);
    const slit__box *b = a.b; double x = b->value;
    if (k == 1) x = b->max;
    if (k == 2) x = b->min;
    if (k == 3) x = b->step > 0 ? b->step : 1;
    if (k == 4) x = ((double)b->max - b->min) / 10;
    *o = x;
    return S_OK;
}
static HRESULT WINAPI n_value(IRangeValueProvider *t, double *o) { return num(t, o, 0); }
static HRESULT WINAPI n_max(IRangeValueProvider *t, double *o) { return num(t, o, 1); }
static HRESULT WINAPI n_min(IRangeValueProvider *t, double *o) { return num(t, o, 2); }
static HRESULT WINAPI n_small(IRangeValueProvider *t, double *o) { return num(t, o, 3); }
static HRESULT WINAPI n_large(IRangeValueProvider *t, double *o) { return num(t, o, 4); }
static HRESULT fixed(void *t, WINBOOL *o, int value) {      /* value: by the Value pattern, which takes the words of a choice too */
    BOX(t);
    *o = (a.b->flags & SLIT__BF_DISABLED) || !(value ? a.b->behaviour == SLIT__B_EDIT || is_choice(a.b) : a.b->behaviour == SLIT__B_RANGE);
    return S_OK;
}
static HRESULT WINAPI n_fixed(IRangeValueProvider *t, WINBOOL *o) { return fixed(t, o, 0); }
static const IRangeValueProviderVtbl vt_range = { UNK, n_set, n_value, n_fixed, n_max, n_min, n_large, n_small };
static HWND open_edit(const at *a) { return a->i == a->p->editing ? st_of(a->e)->edit : NULL; }
static HRESULT WINAPI v_set(IValueProvider *t, LPCWSTR s) {
    BOX(t);
    slit__box *b = a.b; HRESULT r = able(&a); HWND h = open_edit(&a);
    if (r) return r;
    if (is_choice(b)) {
        for (unsigned k = 0; b->choices && b->max >= b->min && k <= (unsigned)b->max - (unsigned)b->min; k++)
            if (b->choices[k] && !lstrcmpW(b->choices[k], s)) return put_value(&a, (int)((unsigned)b->min + k));
        return E_INVALIDARG;
    }
    if (b->behaviour != SLIT__B_EDIT || !b->buf) return (HRESULT)UIA_E_INVALIDOPERATION;
    int n = 0;
    for (; s[n]; n++) if (n + 1 >= b->cap || (s[n] < L' ' && !(b->flags & SLIT__BF_MULTILINE))) return E_INVALIDARG;
    if (h) { SendMessageW(h, EM_SETSEL, 0, -1); SendMessageW(h, EM_REPLACESEL, TRUE, (LPARAM)s); return S_OK; }
    if (!b->cap) return E_INVALIDARG;
    for (int k = 0; k <= n; k++) b->buf[k] = s[k];
    return put_value(&a, b->value);
}
static HRESULT WINAPI v_value(IValueProvider *t, BSTR *o) {
    wchar_t buf[TEXT_CAP]; *o = NULL;
    BOX(t);
    const slit__box *b = a.b; HWND h = open_edit(&a);
    if (b->behaviour != SLIT__B_EDIT || (b->flags & SLIT__BF_EDIT_MASKED)) return give_text(o, buf, slit__uia_value(a.p, a.i, buf, TEXT_CAP));
    int n = 0;                                               /* the whole of it, its lines too */
    if (!h) { while (b->buf && n < b->cap && b->buf[n]) n++; return give_text(o, b->buf, n); }
    n = GetWindowTextLengthW(h);
    HRESULT r = give_text(o, NULL, n);
    if (r == S_OK) GetWindowTextW(h, *o, n + 1);
    return r;
}
static HRESULT WINAPI v_fixed(IValueProvider *t, WINBOOL *o) { return fixed(t, o, 1); }
static const IValueProviderVtbl vt_value = { UNK, v_set, v_value, v_fixed };
static HRESULT WINAPI c_select(ISelectionItemProvider *t) { return press(t, VK_SPACE); }
static HRESULT WINAPI c_remove(ISelectionItemProvider *t) { (void)t; return (HRESULT)UIA_E_INVALIDOPERATION; }
static HRESULT WINAPI c_is(ISelectionItemProvider *t, WINBOOL *o) { BOX(t); *o = a.b->value != 0; return S_OK; }
static HRESULT WINAPI c_in(ISelectionItemProvider *t, Simple **o) { (void)t; *o = NULL; return S_OK; }
static const ISelectionItemProviderVtbl vt_item = { UNK, c_select, c_select, c_remove, c_is, c_in };
static int x_shown(const el *e) { const state *s = st_of(e); return s->win && slit__list_shown(s->win, e->id, e->index); }
static HRESULT WINAPI x_open(IExpandCollapseProvider *t) { return x_shown(ME(t)) ? S_OK : press(t, VK_SPACE); }
static HRESULT WINAPI x_close(IExpandCollapseProvider *t) {
    el *e = ME(t);
    if (panel_of(e) && x_shown(e)) slit__list_hide(st_of(e)->win);
    return S_OK;
}
static HRESULT WINAPI x_state(IExpandCollapseProvider *t, enum ExpandCollapseState *o) {
    BOX(t); *o = x_shown(a.e) ? ExpandCollapseState_Expanded : ExpandCollapseState_Collapsed; return S_OK;
}
static const IExpandCollapseProviderVtbl vt_expand = { UNK, x_open, x_close, x_state };
static const void *const vts[F_COUNT] = { &vt_simple, &vt_frag, &vt_root, &vt_invoke, &vt_toggle, &vt_range, &vt_value, &vt_item, &vt_expand };

/* ---- the native edit box: a window of its own, read by Windows' own provider, which knows no name for it ---- */
typedef struct props props;
typedef struct {
    HRESULT (WINAPI *qi)(props *, const GUID *, void **); ULONG (WINAPI *addref)(props *), (WINAPI *release)(props *);
    void *set, *server, *clear, *hwnd_set;
    HRESULT (WINAPI *hwnd_str)(props *, HWND, DWORD, DWORD, GUID, LPCWSTR);
    void *hwnd_server; HRESULT (WINAPI *hwnd_clear)(props *, HWND, DWORD, DWORD, const GUID *, int);
} props_vtbl;
struct props { const props_vtbl *v; };
static void name_edit(HWND h, const slit__panel *p) {      /* p 0: takes the name off again, before h goes */
    static const GUID cls = { 0xb5f8350b, 0x0548, 0x48b1, { 0xa6,0xee,0x88,0xbd,0x00,0xb4,0xa5,0xe7 } },
                      iid = { 0x6e26e776, 0x04f0, 0x495d, { 0x80,0xe4,0x33,0x30,0x35,0x2e,0x31,0x69 } },
                      acc_name = { 0x608d3df8, 0x8128, 0x4aa7, { 0xa4,0x28,0xf5,0x5e,0x49,0x26,0x72,0x91 } };
    wchar_t buf[TEXT_CAP + 1]; props *x = NULL;
    if (!h || g.create(&cls, NULL, 1, &iid, (void **)&x) != S_OK || !x) return;
    if (p) { buf[slit__uia_name(p, p->editing, buf, TEXT_CAP)] = 0; x->v->hwnd_str(x, h, (DWORD)OBJID_CLIENT, 0, acc_name, buf); }
    else x->v->hwnd_clear(x, h, (DWORD)OBJID_CLIENT, 0, &acc_name, 1);
    x->v->release(x);
}

/* ---- what changed ---- */
static __attribute__((noinline)) unsigned hash(unsigned h, const void *of, int bytes) {   /* never 0 for a start of 1 and no bytes */
    for (const unsigned char *c = of; bytes-- > 0; c++) h = (h ^ *c) * 16777619u;
    return h;
}
static __attribute__((noinline)) void changed(el *e, PROPERTYID id, VARIANT *v) { VARIANT none = { 0 }; g.prop(FACE(e, F_SIMPLE), id, none, *v); }
static void say(el *root, const wchar_t *s, int n) {
    BSTR a = g.str(s, (UINT)n);                              /* it is its own activity id too */
    if (a && root->st->hwnd) g.note(FACE(root, F_SIMPLE), NotificationKind_Other, NotificationProcessing_MostRecent, a, a);
    g.str_free(a);
}
static void look(el *root, int tell) {
    state *s = root->st, was = *s; slit__panel *p = slit__win_idle_panel(s->win);
    int here = s->hwnd && GetFocus() == s->hwnd;
    if (!here) s->at = 0;                                    /* told again when the focus is back: a list or a dialog was closed */
    if (!p) return;
    wchar_t buf[TEXT_CAP], news[2][TEXT_CAP]; int nn[2], tn = 0;
    unsigned shape = (unsigned)p->editing;
    nn[0] = clean(news[0], TEXT_CAP, p->status, p->status_len, 0); nn[1] = 0;
    for (int i = 0; i < p->n; i++) {
        const slit__box *b = &p->box[i]; int style = b->style & 0x0F;
        if (!told(b)) continue;
        int is[3] = { b->id, b->index, b->behaviour };
        shape = hash(shape, is, sizeof is);
        if (!b->behaviour && (style == SLIT__S_ERROR || style == SLIT__S_SUCCESS || style == SLIT__S_WARN))
            nn[1] = slit__uia_name(p, i, news[1], TEXT_CAP);
    }
    s->shape = shape;
    for (int k = 0; k < 2; k++) s->note[k] = hash(1, news[k], nn[k] * (int)sizeof **news);
    int f = (unsigned)p->focus < (unsigned)p->n ? p->focus : -1, type = 0, has_value = 0, item = 0;
    s->at = s->text = 0; s->value = 0;
    if (f >= 0) {
        const slit__box *b = &p->box[f];
        type = b->behaviour; has_value = does(b, F_VALUE); item = in_group(b); s->value = b->value;
        int is[4] = { b->id, b->index, b->id || b->index ? 0 : f, s->edit != NULL };
        if (here) s->at = hash(1, is, sizeof is);
        tn = has_value ? slit__uia_value(p, f, buf, TEXT_CAP) : slit__uia_name(p, f, buf, TEXT_CAP);
        s->text = hash(1, buf, tn * (int)sizeof *buf);
    }
    if (!tell) return;
    state now = *s;                                          /* p is not read after this: raising may let anything in */
    el *e = f >= 0 && !now.edit ? make_at(root, p, f) : NULL;      /* the native box speaks for itself */
    if (now.shape != was.shape) g.shape(FACE(root, F_SIMPLE), StructureChangeType_ChildrenInvalidated, NULL, 0);
    if (e && now.at != was.at) { if (here) g.raise(FACE(e, F_SIMPLE), UIA_AutomationFocusChangedEventId); }
    else if (e && (now.value != was.value || now.text != was.text)) {
        VARIANT v = { 0 }; int turned = now.value != was.value;
        if (turned && item) { if (now.value) g.raise(FACE(e, F_SIMPLE), UIA_SelectionItem_ElementSelectedEventId); }
        else if (turned && type == SLIT__B_TOGGLE) { vint(&v, now.value != 0); changed(e, UIA_ToggleToggleStatePropertyId, &v); }
        else {
            if (type == SLIT__B_RANGE) { v.vt = VT_R8; v.dblVal = now.value; changed(e, UIA_RangeValueValuePropertyId, &v); }
            v.vt = VT_BSTR; v.bstrVal = g.str(buf, (UINT)tn);
            changed(e, has_value ? UIA_ValueValuePropertyId : UIA_NamePropertyId, &v); g.str_free(v.bstrVal);
        }
    }
    for (int k = 0; k < 2 && g.note; k++) if (nn[k] && now.note[k] != was.note[k]) say(root, news[k], nn[k]);
    if (e) drop(e);
}
static int on_getobject(void *ctx, void *hwnd, uintptr_t wp, intptr_t lp, intptr_t *out) {
    el *r = ctx;
    if (!r->st->win || (LONG)lp != UiaRootObjectId || !load()) return 0;
    if (!r->st->served) {
        slit__panel *p = slit__win_idle_panel(r->st->win);
        if (!p) return 0;
        g.init(NULL, 2);                                     /* this thread is one apartment: UI Automation calls the elements on it */
        look(r, 0); r->st->served = 1;
        if (r->st->edit) name_edit(r->st->edit, p);
    }
    *out = (intptr_t)g.ret(hwnd, wp, lp, FACE(r, F_SIMPLE));
    return 1;
}
static void on_notify(void *ctx) {
    el *r = ctx;
    if (!r->st->served || !r->st->win || state_now() != 2 || !g.listening()) return;
    InterlockedIncrement(&r->refs); look(r, 1); drop(r);
}
static void on_edit(void *ctx, void *hwnd, const slit__panel *p) {
    state *s = ((el *)ctx)->st;
    if (s->served) name_edit(p ? hwnd : s->edit, p);
    s->edit = hwnd;
}
static void on_list(slit_gui_win *list) { slit_gui_uia_enable(list); }
static void on_destroy(void *ctx, void *hwnd) {
    el *r = ctx; HWND h = hwnd ? hwnd : r->st->hwnd;
    on_edit(r, NULL, NULL);
    r->st->win = NULL; r->st->hwnd = NULL;
    if (r->st->served && state_now() == 2) { g.ret(h, 0, 0, NULL); g.disconnect(FACE(r, F_SIMPLE)); }
    drop(r);
}
static const slit__uia_ops ops = { on_getobject, on_notify, on_destroy, on_edit, on_list };

slit_gui_status slit_gui_uia_enable(slit_gui_win *w) {
    slit_gui_status st = (slit_gui_status)slit__win_check(w);
    if (st != SLIT_GUI_OK || slit__win_uia_ctx(w)) return st;
    el *r = make(NULL, 0, 0, 0);
    if (!r) return SLIT_GUI_E_SYSTEM;
    r->st->win = w; r->st->hwnd = (HWND)slit__win_hwnd(w); r->st->thread = GetCurrentThreadId();
    slit__win_set_uia(w, &ops, r);
    return SLIT_GUI_OK;
}
#endif
