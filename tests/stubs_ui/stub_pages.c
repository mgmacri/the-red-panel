/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-CORE private build only: placeholders for the MATRIX and SEQ pages (UI-SEQ own the real ones).
 * The placeholder lets a held pad (or F1) stand in for a held step so the LOCK display can be seen. */
#include "rp_ui.h"

static const char *const NOTABS[] = { "ONE", "TWO" };
static const char *const HELP[] = { "PLACEHOLDER", "this page belongs to UI-SEQ" };
static int sticky;
static void draw(void)
{
  static const char *const cap[6] = { "STEP 5", "", "", "", "", "" };
  rpw_panel(10, RPL_BODY_Y, 460, 126, UI.page == RPP_SEQ ? "SEQ (PLACEHOLDER)" : "MATRIX (PLACEHOLDER)");
  for (int i = 0; i < 8; i++) rpw_jack(40 + i * 54, RPL_BODY_Y + 60, i & 1 ? RPC_ORANGE : RPC_BLUE, (i % 3) == 0);
  rpw_param(0, RP_SCAN_CENTER); rpw_param(1, RP_FOLD); rpw_param(2, RP_LPG_DECAY); rpw_param(3, RP_PAN);
  rpw_softkeys(cap, UI.held_step >= 0 ? 1 : 0);
}
static int event(const vibe_event *e)
{
  if (e->type == VIBE_EV_PAD) { if (e->down) UI.held_step = e->id; else if (!sticky) UI.held_step = -1; return 1; }
  if (e->type == VIBE_EV_BUTTON && e->id == VB_F1) { if (e->down) { sticky = !sticky; UI.held_step = sticky ? 4 : -1; } return 1; }
  if (e->type == VIBE_EV_ENCODER && e->id <= VE_4) {
    static const int P[4] = { RP_SCAN_CENTER, RP_FOLD, RP_LPG_DECAY, RP_PAN };
    rpui_param_turn(P[e->id], e->value); return 1;
  }
  return 0;
}
const rp_page RP_PG_MATRIX = { "MATRIX", NOTABS, 2, 0, draw, event, 0, HELP, 1 };
const rp_page RP_PG_SEQ    = { "SEQ", NOTABS, 2, 0, draw, event, 0, HELP, 1 };
/* the pages' parts of RP.view (rp_ui.h) */
static int follow, window;
int rpui_seq_follow(int v) { if (v >= 0) follow = v ? 1 : 0; return follow; }
int rpui_matrix_window(int v) { if (v >= 0) window = v; return window; }
