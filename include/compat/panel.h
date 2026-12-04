#ifndef SLERMES_PANEL_COMPAT_H
#define SLERMES_PANEL_COMPAT_H

/* Panels are implemented in lib/libcurses/curses_compat.c: a stack whose z order decides the order
 * doupdate() blits windows in. */

#include "curses.h"

#ifdef __cplusplus
extern "C" {
#endif

PANEL *new_panel(WINDOW *win);
int del_panel(PANEL *pan);
int top_panel(PANEL *pan);
int bottom_panel(PANEL *pan);
void update_panels(void);
WINDOW *panel_window(const PANEL *pan);

#ifdef __cplusplus
}
#endif

#endif
