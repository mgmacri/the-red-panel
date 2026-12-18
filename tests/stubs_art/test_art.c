/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tests/stubs_art/test_art.c: native test of the picture blitter (rp_mascot.c, ADR 0027) on the TEST
 * pictures tests/fixtures/art/ (CLAUDE.md rule 1: not the mascot; tests/native/run.sh builds them in):
 *   sh tests/native/run.sh tests/stubs_art/test_art.c firmware/red-panel/rp_mascot.c
 * The fixture: every frame fills its whole box in one colour, a bar that grows with t (y 20 .. 20 + 60 t of 100), a
 * half-transparent square. Checks, into a real 480 x 320 framebuffer:
 *   1. nothing is written outside the box (x, y, h * 11 / 10, h), for h = 8..200 and t = -1..2, nor outside the display
 *      when the box is partly off it (the buffer is exactly the display: ASan sees any stray write)
 *   2. at the authored sizes (32, 88) the box is covered exactly; other sizes pick the nearest size by ratio
 *   3. t is clamped (below 0 and NaN = 0, above 1 = 1)
 *   4. the bar (the "mouth") never shrinks as t grows, and a step of 1/200 in t moves it by at most one frame's step
 *   5. stateless and deterministic: the same call draws the same pixels, whatever was drawn before
 *   6. a palette entry with alpha blends with the ground; no target = nothing drawn
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "rp_ui.h"
#include "rp_art.h"

#define W VIBE_SCREEN_W
#define H VIBE_SCREEN_H
#define GROUND 0x0841u               /* a sentinel no fixture colour maps to */
static uint16_t *fb;
static int fail;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL " __VA_ARGS__); printf("\n"); fail++; } } while (0)

static void clear(void) { for (int i = 0; i < W * H; i++) fb[i] = GROUND; }

/* the bar's height in pixels in column cx of the box (the fixture's "mouthbar" colour) */
static int bar(int x, int y, int h)
{
  uint16_t red = VIBE_HEX(0xF01020); int n = 0;
  int cx = x + h * 30 / 100;
  for (int j = y; j < y + h; j++) if (fb[j * W + cx] == red) n++;
  return n;
}

int main(void)
{
  fb = malloc(sizeof(uint16_t) * W * H);
  rpa_target(fb, W, H);

  /* 1. the box, at every size and mood */
  int outside = 0, uncovered = 0;
  for (int h = 8; h <= 200; h++) {
    for (int i = -10; i <= 20; i += 3) {
      int x = 100, y = 40;
      clear();
      rpw_possum(x, y, h, i / 10.0f);
      int bw = h * 11 / 10;
      for (int j = 0; j < H; j++) for (int k = 0; k < W; k++) {
        int in = k >= x && k < x + bw && j >= y && j < y + h;
        if (!in && fb[j * W + k] != GROUND) outside++;
        if (in && (h == 32 || h == 88) && fb[j * W + k] == GROUND) uncovered++;
      }
    }
  }
  CHECK(outside == 0, "%d pixels written outside their box", outside);
  CHECK(uncovered == 0, "%d pixels of the box not covered at an authored size", uncovered);
  /* … and off the display: no stray write (ASan), the visible part only */
  clear(); rpw_possum(-30, -20, 88, 1.0f); rpw_possum(W - 40, H - 30, 88, 1.0f); rpw_possum(-500, 900, 200, 0.5f);
  rpw_possum(W - 10, 5, 150, 0.3f);
  CHECK(fb[0] != GROUND && fb[(H - 1) * W + W - 1] != GROUND, "a box partly off the display is not drawn where it is on");

  /* 2. size selection */
  CHECK(rpa_size_for(&RP_ART_MASCOT, 32)->h == 32 && rpa_size_for(&RP_ART_MASCOT, 88)->h == 88, "authored sizes not used 1:1");
  CHECK(rpa_size_for(&RP_ART_MASCOT, 50)->h == 32 && rpa_size_for(&RP_ART_MASCOT, 60)->h == 88 &&
        rpa_size_for(&RP_ART_MASCOT, 8)->h == 32 && rpa_size_for(&RP_ART_MASCOT, 200)->h == 88, "nearest size by ratio");
  CHECK(rpa_size_for(&RP_ART_MASCOT, 0) == 0, "h = 0 has a size");

  /* 3. clamping */
  for (int s = 0; s < 2; s++) {
    int h = s ? 88 : 32;
    const rp_art_size *z = rpa_size_for(&RP_ART_MASCOT, h);
    CHECK(rpa_frame_for(z, -1.0f) == 0 && rpa_frame_for(z, NAN) == 0 && rpa_frame_for(z, 0.0f) == 0, "t below 0 / NaN not 0 (h=%d)", h);
    CHECK(rpa_frame_for(z, 7.0f) == z->frames - 1 && rpa_frame_for(z, 1.0f) == z->frames - 1, "t above 1 not 1 (h=%d)", h);
    CHECK(rpa_frame_for(z, INFINITY) == z->frames - 1 && rpa_frame_for(z, -INFINITY) == 0, "infinite t (h=%d)", h);
  }

  /* 4. the mouth: monotone, and no jumps; 5. deterministic and stateless */
  int hs[] = { 24, 32, 47, 60, 88, 130 };
  for (int s = 0; s < 6; s++) {
    int h = hs[s], prev = -1, worst = 0, back = 0, fprev = 0;
    const rp_art_size *z = rpa_size_for(&RP_ART_MASCOT, h);
    int step = (60 * h / 100) / (z->frames - 1) + 2;      /* one frame's growth of the bar, in pixels, + rounding */
    for (int i = 0; i <= 200; i++) {
      float t = i / 200.0f;
      int f = rpa_frame_for(z, t);
      CHECK(f >= fprev && f - fprev <= 1, "frame jumps %d -> %d at t=%.3f (h=%d)", fprev, f, t, h);
      fprev = f;
      clear(); rpw_possum(100, 40, h, t);
      int b = bar(100, 40, h);
      if (prev >= 0) { if (b < prev) back++; if (b - prev > worst) worst = b - prev; }
      prev = b;
    }
    CHECK(back == 0, "the mouth closes as t grows (h=%d, %d times)", h, back);
    CHECK(worst <= step, "the mouth jumps %d px for 1/200 of t (h=%d, max %d)", worst, h, step);
    /* determinism: draw t = 0.4, something else, then t = 0.4 again */
    static uint16_t a[W * H];
    clear(); rpw_possum(60, 30, h, 0.4f); memcpy(a, fb, sizeof a);
    clear(); rpw_possum(60, 30, h, 0.9f); rpw_possum(10, 10, 64, 0.1f);
    clear(); rpw_possum(60, 30, h, 0.4f);
    CHECK(!memcmp(a, fb, sizeof a), "not deterministic / keeps state (h=%d)", h);
  }

  /* 6. blending: the half-transparent square over the sentinel, at h = 88 (x 70..100, y 20..50 of the box) */
  clear(); rpw_possum(0, 0, 88, 0.0f);
  { uint16_t g = fb[(int)(0.35f * 88) * W + (int)(0.85f * 88)], solid = VIBE_HEX(0x20F040);
    CHECK(g != GROUND && g != solid, "alpha does not blend (got %04X)", g); }
  rpa_target(0, W, H); clear(); rpw_possum(0, 0, 88, 1.0f);
  { int n = 0; for (int i = 0; i < W * H; i++) n += fb[i] != GROUND; CHECK(n == 0, "drew %d pixels with no target", n); }

  free(fb);
  printf(fail ? "FAIL test_art (%d)\n" : "PASS test_art\n", fail);
  return fail ? 1 : 0;
}
