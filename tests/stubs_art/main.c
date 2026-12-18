/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tests/stubs_art/main.c: a private test firmware for the mascot (ART). Not part of the product.
 * Draws sheets of the shipped mascot so it can be judged by eye (art/build-preview.sh, tests/scripts/art-sheet.json):
 *   (start)          the sizes the UI uses, 88 and 32, at moods 0, 0.25, 0.5, 0.75, 1, on RPC_PANEL (top) and RPC_BG
 *   pad id 1         the boxes outlined over the same, to see nothing leaves them
 *   pad id 2         other sizes (scaled from the nearest authored one): 130, 64, 47, 24
 *   pad id 5         benchmark: 200 mascots of h = 88 per frame (tests/scripts/art-bench.json: wasmtest's draw time)
 *   pad id 6         benchmark: 200 mascots of h = 32 per frame (tests/scripts/art-bench-32.json)
 */
#include "rp_ui.h"
#include "rp_art.h"

VIBE_PARALLEL_AUDIO

static int mode;

void vibe_on_init(float sample_rate) { (void)sample_rate; }
void vibe_on_event(const vibe_event *e) { if (e->type == VIBE_EV_PAD && e->down) mode = e->id; }
void vibe_on_audio(const float *in, float *l, float *r, int n) { (void)in; for (int i = 0; i < n; i++) l[i] = r[i] = 0; }

static void one(int x, int y, int h, float mood, int box) {
  rpw_possum(x, y, h, mood);
  if (box) vg_frame(x - 1, y - 1, h * 11 / 10 + 2, h + 2, 1, RPC_YELLOW);
}

static void sheet(int box) {
  for (int g = 0; g < 2; g++) {
    int y0 = g * 160;
    vg_rect(0, y0, 480, 160, g ? RPC_BG : RPC_PANEL);
    for (int i = 0; i < 5; i++) {
      one(4 + i * 95, y0 + 6, 88, i * 0.25f, box);
      one(14 + i * 95, y0 + 112, 32, i * 0.25f, box);
    }
  }
}

void vibe_on_draw(uint16_t *fb) {
  vg_begin(fb);
  rpa_target(fb, VIBE_SCREEN_W, VIBE_SCREEN_H);
  if (mode == 1) { sheet(1); return; }
  if (mode == 2) {
    vg_rect(0, 0, 480, 160, RPC_PANEL); vg_rect(0, 160, 480, 160, RPC_BG);
    for (int g = 0; g < 2; g++) {
      one(4, g * 160 + 4, 130, 1.0f, 0); one(150, g * 160 + 4, 64, 0.5f, 0);
      one(230, g * 160 + 4, 47, 1.0f, 0); one(290, g * 160 + 4, 24, 1.0f, 0);
    }
    return;
  }
  if (mode == 5 || mode == 6) {
    int h = mode == 5 ? 88 : 32;
    vg_clear(RPC_PANEL);
    for (int i = 0; i < 200; i++) rpw_possum(10 + (i % 20) * 16, 10 + (i / 20) * 20, h, (i % 50) / 49.0f);
    return;
  }
  sheet(0);
}
