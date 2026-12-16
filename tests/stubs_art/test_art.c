/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tests/stubs_art/test_art.c: native test of the mascot's contract (ART).
 *   sh tests/native/run.sh tests/stubs_art/test_art.c firmware/red-panel/rp_mascot.c
 * vg_* are recorded instead of drawn. Checks, for h = 24..130 and moods -1..2:
 *   1. nothing is drawn outside the documented box (x, y, 11 h / 10, h), give or take the antialiasing pixel
 *   2. the number of primitives and of pixel visits (the bounding boxes the SDK's rasterisers walk) stays in budget
 *   3. mood is continuous: a small step in mood moves no coordinate by more than a small step (no pops in animation)
 *   4. mood is clamped, no NaN reaches a primitive, and a silly size draws nothing
 */
#include <stdio.h>
#include <math.h>
#include "rp_ui.h"

#define MAXP 128
static struct { int kind; float v[7]; } P[MAXP], Q[MAXP];
static int np; static float bx0, by0, bx1, by1; static double visits; static int bad;

static void ext(float x0, float y0, float x1, float y1) {
  if (!(x0 == x0 && y0 == y0 && x1 == x1 && y1 == y1)) bad++;
  if (x0 < bx0) bx0 = x0; if (y0 < by0) by0 = y0; if (x1 > bx1) bx1 = x1; if (y1 > by1) by1 = y1;
}
static void rec(int kind, const float *v, int n) {
  if (np < MAXP) { P[np].kind = kind; for (int i = 0; i < 7; i++) P[np].v[i] = i < n ? v[i] : 0; }
  np++;
}

void vg_circle(float cx, float cy, float r, uint32_t c) {
  float v[3] = { cx, cy, r }; rec(1, v, 3); ext(cx - r, cy - r, cx + r, cy + r); visits += (2 * r + 3) * (2 * r + 3);
}
void vg_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) {
  float v[6] = { x0, y0, x1, y1, x2, y2 }; rec(2, v, 6);
  float ax = fminf(x0, fminf(x1, x2)), bx = fmaxf(x0, fmaxf(x1, x2)), ay = fminf(y0, fminf(y1, y2)), by = fmaxf(y0, fmaxf(y1, y2));
  ext(ax, ay, bx, by); visits += 4.0 * (bx - ax + 2) * (by - ay + 2);   /* 4 samples a pixel */
}
void vg_line(float x0, float y0, float x1, float y1, float w, uint32_t c) {
  float v[5] = { x0, y0, x1, y1, w }; rec(3, v, 5);
  ext(fminf(x0, x1) - w / 2, fminf(y0, y1) - w / 2, fmaxf(x0, x1) + w / 2, fmaxf(y0, y1) + w / 2);
  visits += (fabsf(x1 - x0) + 2 * w + 1) * (fabsf(y1 - y0) + 2 * w + 1);
}
void vg_round(int x, int y, int w, int h, int r, uint32_t c) {
  float v[5] = { (float)x, (float)y, (float)w, (float)h, (float)r }; rec(4, v, 5);
  ext(x, y, x + w, y + h); visits += 4.0 * r * r + 0.1 * w * h;
}

static void draw(int h, float mood) { np = 0; visits = 0; bx0 = by0 = 1e9f; bx1 = by1 = -1e9f; rpw_possum(100, 50, h, mood); }

int main(void) {
  int fail = 0, maxn = 0; double maxv = 0;
  for (int h = 24; h <= 130; h++) {
    for (int i = -10; i <= 20; i++) {
      float mood = i / 10.0f;
      draw(h, mood);
      float w = h * 11 / 10;
      if (bx0 < 100 - 1.0f || by0 < 50 - 1.0f || bx1 > 100 + w + 1.0f || by1 > 50 + h + 1.0f) {
        printf("FAIL box h=%d mood=%.1f: %.1f %.1f .. %.1f %.1f (box 100 50 .. %.0f %d)\n",
               h, mood, bx0, by0, bx1, by1, 100 + w, 50 + h);
        fail++;
      }
      if (np > maxn) maxn = np;
      if (h == 130 && visits > maxv) maxv = visits;
      if (np > 64) { printf("FAIL %d primitives at h=%d mood=%.1f\n", np, h, mood); fail++; }
      if (bad) { printf("FAIL NaN at h=%d mood=%.1f\n", h, mood); fail++; bad = 0; }
    }
    /* clamping: beyond the range it is the same drawing as at the end of the range */
    draw(h, 1.0f); int n1 = np; float t1 = by0; draw(h, 7.0f);
    if (np != n1 || by0 != t1) { printf("FAIL mood not clamped at h=%d\n", h); fail++; }
  }
  if (maxv > 70000) { printf("FAIL cost: %.0f pixel visits at h=130\n", maxv); fail++; }
  /* continuity: between two moods 1/200 apart, where the same primitives are drawn, nothing jumps by more than 0.6 px
     at h = 130 (the two thresholds where detail appears – tongue / teeth at mood 0.15 – start at size zero) */
  float worst = 0;
  for (int i = 0; i < 200; i++) {
    draw(130, i / 200.0f); int n0 = np; for (int k = 0; k < np && k < MAXP; k++) Q[k] = P[k];
    draw(130, (i + 1) / 200.0f);
    if (np != n0) continue;
    for (int k = 0; k < np; k++) for (int j = 0; j < 7; j++) { float d = fabsf(P[k].v[j] - Q[k].v[j]); if (d > worst) worst = d; }
  }
  if (worst > 0.6f) { printf("FAIL continuity: a coordinate jumps %.2f px for 1/200 of mood\n", worst); fail++; }
  draw(4, 0.5f); if (np) { printf("FAIL h=4 draws\n"); fail++; }
  printf("max primitives %d, pixel visits at h=130 up to %.0f, largest step %.2f px per 1/200 mood\n", maxn, maxv, worst);
  printf(fail ? "FAIL test_art (%d)\n" : "PASS test_art\n", fail);
  return fail ? 1 : 0;
}
