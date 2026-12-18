/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-CORE private build only: a placeholder mascot for builds without rp_mascot.c (ART) – not the mascot, a stand-in
 * of the right size so the layout can be judged. */
#include "rp_ui.h"

void rpw_possum(int x, int y, int h, float mood)
{
  /* placeholder: a grey head, two ears, a mouth that opens with mood. Top-left = (x, y), about h wide. */
  float c = (float)x + (float)h * 0.5f, r = (float)h * 0.36f, cy = (float)y + (float)h * 0.56f;
  vg_circle(c - r * 0.8f, cy - r * 0.9f, r * 0.42f, RPC_BLACK); vg_circle(c + r * 0.8f, cy - r * 0.9f, r * 0.42f, RPC_BLACK);
  vg_circle(c, cy, r, RPC_SILVER);
  vg_circle(c - r * 0.4f, cy - r * 0.25f, r * 0.12f, RPC_BLACK); vg_circle(c + r * 0.4f, cy - r * 0.25f, r * 0.12f, RPC_BLACK);
  vg_circle(c, cy + r * 0.4f, r * (0.14f + 0.36f * mood), RPC_BLACK);
}

/* rp_ui_draw hands the frame to the picture blitter (rp_art.h); the placeholder draws with vg_* and needs no target */
void rpa_target(uint16_t *fb, int w, int h) { (void)fb; (void)w; (void)h; }
