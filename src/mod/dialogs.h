/* The modal window of the dialogs module, for the choosers built on it (color.c, font.c). Internal. */
#ifndef SLIT_GUI_DIALOGS_H
#define SLIT_GUI_DIALOGS_H
#include "../slit_gui.h"

enum { SLIT__DIALOG_ID = 100 };             /* the rows' ids start here; below are the buttons */
/* Rows between the text and the buttons. Embed it first in a struct of your own. */
typedef struct slit__dialog_rows {
    void (*put)(slit_gui_win *w, struct slit__dialog_rows *x);                              /* in describe */
    bool (*event)(slit_gui_win *w, const slit_gui_event *e, struct slit__dialog_rows *x);   /* true: describe again */
    int boxes, units;                       /* how many boxes and units of text put needs */
    bool (*msg)(slit_gui_win *w, const MSG *m, struct slit__dialog_rows *x);   /* 0, or sees the window's messages first; true: eaten */
    int focus, focus_index;                 /* the box that has the focus at first; 0: the default button */
    unsigned flags;                         /* SLIT_GUI_TIGHT, or 0 */
    int refused;                            /* set by event: Enter in the box must not answer the dialog */
} slit__dialog_rows;
int slit__dialog_width(const slit_gui_dialog *d, int rows);   /* DIPs; with rows never too narrow for one */
static inline int slit__dialog_def(const slit_gui_dialog *d) { return d->def > 0 && d->def < d->count ? d->def : 0; }   /* the default button */
/* As slit_gui_ask. */
int slit__dialog_run(HWND owner, const slit_gui_dialog *d, slit__dialog_rows *x);

#endif
