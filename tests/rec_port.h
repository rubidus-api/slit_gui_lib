/* The recording L1 for host tests: records every call as a line of text and answers measures
 * with fixed metrics: every UTF-16 unit is `unit` pixels wide (a surrogate pair counts once),
 * the line height is `line` pixels, bold adds 1 pixel a character. */
#ifndef SLIT_REC_PORT_H
#define SLIT_REC_PORT_H
#include "../src/core/port.h"
typedef struct { char log[16384]; int len; int unit, line; unsigned now; int timer_id; unsigned timer_ms;
                 int edit_open; wchar_t edit[256]; } rec_port;   /* edit: the native box's text */
slit__port rec_port_make(rec_port *r, int unit, int line);
void rec_port_clear(rec_port *r);
#endif
