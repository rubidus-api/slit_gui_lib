/* Internal L3-to-module bridge. Never include src/mod/ from src/core/. */
#ifndef SLIT_GUI_MOD_API_H
#define SLIT_GUI_MOD_API_H
#include <stdint.h>
#include "panel.h"

typedef struct slit_gui_win slit_gui_win;
typedef struct {
    int  (*getobject)(void *ctx, void *hwnd, uintptr_t wp, intptr_t lp, intptr_t *out);
    void (*notify)(void *ctx);
    void (*destroy)(void *ctx, void *hwnd);
    void (*edit)(void *ctx, void *hwnd, const slit__panel *p);   /* the native edit box of p->editing is made; 0: it goes */
    void (*list)(slit_gui_win *list);                     /* the open list of a CHOICE: a window the core makes */
} slit__uia_ops;

typedef struct {
    int  (*msg)(void *ctx, unsigned m, uintptr_t wp, intptr_t lp);
    void (*show)(void *ctx, int visible);
    void (*destroy)(void *ctx);
} slit__hook_ops;

typedef struct {   /* as slit__port.content, on the window's device context */
    int  (*paint)(void *ctx, void *hdc, const void *content, slit__rect *r, const wchar_t *s, int n, unsigned rgb, unsigned flags);
    void (*destroy)(void *ctx);
} slit__content_ops;

slit__panel *slit__win_panel(slit_gui_win *w);
slit__panel *slit__win_idle_panel(slit_gui_win *w);           /* as above, but 0 inside describe */
void slit__win_after(slit_gui_win *w, const slit__event *e);  /* deliver e (if any), then repaint */
int   slit__win_go(slit_gui_win *w, int i);                    /* the focus to box i, as by a click: slit_gui_status */
int   slit__win_check(const slit_gui_win *w);                 /* slit_gui_status (0 = OK) */
void *slit__win_hwnd(const slit_gui_win *w);                  /* HWND as void *, NULL if dead */
void *slit__win_uia_ctx(const slit_gui_win *w);               /* existing uia ctx or NULL */
void  slit__win_set_uia(slit_gui_win *w, const slit__uia_ops *ops, void *ctx);
void *slit__win_hook_ctx(const slit_gui_win *w);
void  slit__win_set_hook(slit_gui_win *w, const slit__hook_ops *ops, void *ctx);
void *slit__win_content_ctx(const slit_gui_win *w);
void  slit__win_set_content(slit_gui_win *w, const slit__content_ops *ops, void *ctx);   /* one module a window */
/* The drop-down list (win_list.c): the window w is the list of, or 0; is the list of this CHOICE open; close it. */
slit_gui_win *slit__list_owner(const slit_gui_win *w);
int   slit__list_shown(const slit_gui_win *w, int id, int index);
void  slit__list_hide(slit_gui_win *w);
void  slit__win_route_key(slit_gui_win *w, unsigned vk, unsigned mods);

/* The look now in force (high contrast: the system's colours); returns 1 if dark. */
int   slit__system_look(slit__look *out, int theme, int palette);
void  slit__dwm_dark(void *hwnd, int dark);                   /* the title bar; not for WS_CHILD */

#endif
