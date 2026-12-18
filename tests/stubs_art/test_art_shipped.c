/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tests/stubs_art/test_art_shipped.c: the SHIPPED mascot (data/art/possum/, ADR 0027) builds and keeps
 * the contract of rpw_possum. The one native test that links the shipped pictures (the blitter's own test uses
 * tests/fixtures/art):
 *   sh tests/native/run.sh tests/stubs_art/test_art_shipped.c firmware/red-panel/rp_mascot.c build/gen/rp_art_data.c
 * Checks: the sizes the UI uses (32: the header, 88: the PLAY panel) are authored 1:1 at the box's width; every frame
 * at every size from 8 to 200 stays in its box; it draws something at both sizes; neighbouring frames differ (it moves)
 * but only by a part of the box (no flash: a frame step changes at most a third of the box's pixels).
 * (That the mouth opens monotonically is checked on the data by `python3 tools/art/art.py check`.)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rp_ui.h"
#include "rp_art.h"

#define W VIBE_SCREEN_W
#define H VIBE_SCREEN_H
#define GROUND 0x0841u
static uint16_t fb[W * H], prev[W * H];
static int fail;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL " __VA_ARGS__); printf("\n"); fail++; } } while (0)

int main(void)
{
  rpa_target(fb, W, H);
  int used[] = { 32, 88 };
  for (int u = 0; u < 2; u++) {
    const rp_art_size *s = rpa_size_for(&RP_ART_MASCOT, used[u]);
    CHECK(s && s->h == used[u], "no authored size %d", used[u]);
    if (!s) continue;
    CHECK(s->w == used[u] * 11 / 10, "size %d is %d wide, the box is %d", used[u], s->w, used[u] * 11 / 10);
    CHECK(s->frames >= 6, "size %d has %d frames (a flicker, not a motion)", used[u], s->frames);
    int maxdiff = 0;
    for (int f = 0; f < s->frames; f++) {
      for (int i = 0; i < W * H; i++) fb[i] = GROUND;
      rpw_possum(200, 100, used[u], f / (float)(s->frames - 1));
      int n = 0, d = 0;
      for (int i = 0; i < W * H; i++) { n += fb[i] != GROUND; if (f) d += fb[i] != prev[i]; }
      CHECK(n > used[u] * used[u] / 4, "size %d frame %d draws only %d pixels", used[u], f, n);
      if (f) CHECK(d > 0, "size %d: frames %d and %d are the same", used[u], f - 1, f);
      if (d > maxdiff) maxdiff = d;
      memcpy(prev, fb, sizeof fb);
    }
    CHECK(maxdiff <= used[u] * used[u] * 11 / 10 / 3, "size %d: a frame step changes %d pixels", used[u], maxdiff);
    printf("size %d: %d frames, at most %d pixels change from one frame to the next\n", used[u], s->frames, maxdiff);
  }
  int outside = 0;
  for (int h = 8; h <= 200; h += 3)
    for (int i = 0; i <= 10; i++) {
      for (int k = 0; k < W * H; k++) fb[k] = GROUND;
      rpw_possum(150, 60, h, i / 10.0f);
      for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
        if (fb[y * W + x] != GROUND && (x < 150 || x >= 150 + h * 11 / 10 || y < 60 || y >= 60 + h)) outside++;
    }
  CHECK(outside == 0, "%d pixels outside the box", outside);
  printf(fail ? "FAIL test_art_shipped (%d)\n" : "PASS test_art_shipped\n", fail);
  return fail ? 1 : 0;
}
