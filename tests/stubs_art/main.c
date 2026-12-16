/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tests/stubs_art/main.c: a private test firmware for the mascot (ART). Not part of the product.
 * Draws sheets of opossums so the art can be judged by eye (tests/scripts/art-sheet.json → art/preview/):
 *   pad 1 (default)  on RPC_PANEL: h = 130 × 3 moods, 96 × 4, 64 × 4, 40 × 4, 24 × 4
 *   pad 2            the same on RPC_BG (the display's dark ground)
 *   pad 3            in context: a header with a 24 px possum, a start-page sized one on a panel edge
 *   pad 4            a mood sweep in 12 steps at h = 96 (is the animation continuous?)
 *   pad 5            box check: every box outlined, to see nothing leaves it
 *   pad 6            benchmark: 200 possums at h = 130 per frame (wasmtest prints the draw time)
 */
#include "rp_ui.h"
#include "vibe_dsp.h"

VIBE_PARALLEL_AUDIO

static int mode;

void vibe_on_init(float sample_rate) { (void)sample_rate; }
void vibe_on_event(const vibe_event *e) { if (e->type == VIBE_EV_PAD && e->down) mode = e->id; }
void vibe_on_audio(const float *in, float *l, float *r, int n) { (void)in; for (int i = 0; i < n; i++) l[i] = r[i] = 0; }

static void one(int x, int y, int h, float mood, int box) {
  if (box) vg_frame(x, y, h * 11 / 10, h, 1, RPC_YELLOW);
  rpw_possum(x, y, h, mood);
}

static void sheet(uint32_t bg, int box) {
  static const float M4[4] = { 0.0f, 0.33f, 0.66f, 1.0f };
  vg_clear(bg);
  for (int i = 0; i < 3; i++) one(4 + i * 146, 2, 130, i * 0.5f, box);
  for (int i = 0; i < 4; i++) one(444, 4 + i * 32, 24, M4[i], box);
  for (int i = 0; i < 4; i++) one(4 + i * 110, 136, 96, M4[i], box);
  for (int i = 0; i < 4; i++) one(4 + i * 72, 238, 64, M4[i], box);
  for (int i = 0; i < 4; i++) one(296 + i * 46, 262, 40, M4[i], box);
}

void vibe_on_draw(uint16_t *fb) {
  vg_begin(fb);
  if (mode == 1) { sheet(RPC_BG, 0); return; }
  if (mode == 4) { sheet(RPC_PANEL, 1); return; }
  if (mode == 2) {
    vg_clear(RPC_BG);
    vg_rect(0, 0, 480, RPL_HEAD_H, RPC_PANEL);
    vg_rect(0, RPL_HEAD_H - 2, 480, 1, RPC_CREAM);
    rpw_possum(8, 7, 26, 0.7f);
    vg_text("THE RED PANEL", 44, 12, VG_MED, RPC_CREAM, VG_LEFT);
    vg_text("PLAY", 470, 12, VG_BOLD, RPC_CREAM, VG_RIGHT);
    vg_round(10, 150, 460, 120, 6, RPC_PANEL);
    vg_rect(18, 158, 444, 1, RPC_CREAM);
    rpw_possum(168, 20, 130, 1.0f);
    rpw_possum(30, 86, 64, 0.0f);
    rpw_possum(380, 86, 64, 0.5f);
    vg_text("WEST COAST VOICE", 240, 200, VG_BIG, RPC_CREAM, VG_CENTER);
    return;
  }
  if (mode == 3) {
    vg_clear(RPC_PANEL);
    for (int i = 0; i < 12; i++) rpw_possum(6 + (i % 4) * 118, 4 + (i / 4) * 104, 96, i / 11.0f);
    return;
  }
  if (mode == 5) {
    vg_clear(RPC_PANEL);
    for (int i = 0; i < 200; i++) rpw_possum(100 + (i % 20) * 8, 60 + (i / 20) * 6, 130, (i % 50) / 49.0f);
    return;
  }
  sheet(RPC_PANEL, 0);
}
