/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ private build only: placeholders for UI-CORE's pages (rp_ui_pages.c), enough to show that a step latched
 * on SEQ keeps taking parameter locks on another page. Drop this file from the build once rp_ui_pages.c exists. */
#include "rp_ui.h"

static const char *const HELP[] = { "PLACEHOLDER", "this page belongs to UI-CORE" };
static const int P[4] = { RP_H1, RP_H2, RP_WOOD, RP_LPG_LEVEL };
static void draw(void)
{
  static const char *const cap[6] = { "", "", "", "", "", "" };
  rpw_panel(10, RPL_BODY_Y, 460, 126, "PLACEHOLDER (UI-CORE'S PAGE)");
  for (int i = 0; i < 4; i++) rpw_param(i, P[i]);
  rpw_softkeys(cap, 0);
}
static int event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER && e->id <= VE_4) { rpui_param_turn(P[e->id], e->value); return 1; }
  return 0;
}
const rp_page RP_PG_PLAY  = { "PLAY", 0, 0, 0, draw, event, 0, HELP, 1 };
const rp_page RP_PG_SOUND = { "SOUND", 0, 0, 0, draw, event, 0, HELP, 1 };
const rp_page RP_PG_GATE  = { "GATE", 0, 0, 0, draw, event, 0, HELP, 1 };
const rp_page RP_PG_KEYS  = { "KEYS", 0, 0, 0, draw, event, 0, HELP, 1 };
const rp_page RP_PG_FX    = { "FX", 0, 0, 0, draw, event, 0, HELP, 1 };
