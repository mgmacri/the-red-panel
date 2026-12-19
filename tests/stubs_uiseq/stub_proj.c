/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ native test only: the PROJECT tab (rp_ui_proj.c, ADR 0028) as a silent stand-in, so test_uiseq exercises the
 * SEQ page's own tabs against the recording UI core. The PROJECT tab itself: tests/stubs_uiseq/test_project.c. */
#include "rp_ui.h"
void rpui_proj_enter(void) {}
void rpui_proj_draw(void) { const char *cap[6] = { "SAVE", "SAVE AS", "LOAD", "NEW", "CLR PAT", "-" }; rpw_softkeys(cap, 0); }
int  rpui_proj_event(const vibe_event *e) { (void)e; return 0; }
void rpui_proj_pads(void) {}
int  rpui_proj_help(const char *const **rows) { static const char *const R[] = { "F1", "SAVE" }; *rows = R; return 1; }
void rpui_proj_focus(int item) { (void)item; }
