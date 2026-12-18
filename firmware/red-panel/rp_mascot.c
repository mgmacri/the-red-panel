/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_mascot.c: puts pictures that are DATA on the display (ADR 0027). Knows nothing of what they show.
 *
 *   void rpw_possum(int x, int y, int h, float mood)      the mascot (rp_ui.h): RP_ART_MASCOT in its box
 *   void rpa_draw(const rp_art *a, int x, int y, int h, float t)    any picture (rp_art.h)
 *
 * The pictures are drawn in data/art/, rasterised at build time by tools/art/art.py and built in as the generated table
 * build/gen/rp_art_data.c (rp_art.h has the packed format). This file copies their pixels: no shape, no colour, no
 * size of any picture lives here.
 *
 * BOX: (x, y) = top-left, height h, width h * 11 / 10 (the mascot's: the authored width over the authored height).
 *   Nothing is written outside it, nor outside the display.
 * t / MOOD: clamped to 0..1 (NaN = 0); frame round(t * (frames - 1)). No state is kept: the same arguments draw the
 *   same pixels. Feed it a smoothed level (rpui_lamp) and it animates by itself.
 * SIZES: the authored size nearest to h (by ratio) is copied 1:1 when h is that size, else nearest-neighbour scaled.
 * HOW IT DRAWS: straight into the framebuffer vibe_on_draw received (rpa_target, set by rp_ui_draw after vg_begin):
 *   the SDK has no blit call, and vibe_on_draw's contract is to paint that buffer. A run of opaque pixels is a store
 *   each; a palette entry with alpha < 255 is blended like the SDK's own antialiasing (vibe_sdk.c blend()).
 * COST: one pass over the box's rows (tests/scripts/art-bench.json; notes/art.md has the numbers).
 */
#include "rp_ui.h"
#include "rp_art.h"

static uint16_t *FB;
static int FBW, FBH;

void rpa_target(uint16_t *fb, int w, int h) { FB = fb; FBW = w; FBH = h; }

/* the authored size closest to h by ratio (a/b < c/d without division) */
const rp_art_size *rpa_size_for(const rp_art *a, int h)
{
  const rp_art_size *best = 0;
  long bn = 0, bd = 1;
  if (!a || !a->nsizes || h < 1) return 0;
  for (int i = 0; i < a->nsizes; i++) {
    const rp_art_size *s = &a->size[i];
    long n = h > s->h ? h : s->h, d = h > s->h ? s->h : h;
    if (!best || n * bd < bn * d) { best = s; bn = n; bd = d; }
  }
  return best;
}

int rpa_frame_for(const rp_art_size *s, float t)
{
  if (!(t > 0)) t = 0;                     /* also NaN */
  if (t > 1) t = 1;
  return ((int)(t * (float)(s->frames - 1) * 2) + 1) / 2;   /* rounded to the nearest frame */
}

static inline void put(uint16_t *p, uint16_t c, int alpha, uint32_t rgb)
{
  if (alpha >= 255) { *p = c; return; }
  int d = *p, ia = alpha + (alpha >> 7);   /* 0..256 */
  int dr = (d >> 11) << 3, dg = ((d >> 5) & 63) << 2, db = (d & 31) << 3;
  int r = (int)((rgb >> 16) & 255), g = (int)((rgb >> 8) & 255), b = (int)(rgb & 255);
  r = dr + (((r - dr) * ia) >> 8); g = dg + (((g - dg) * ia) >> 8); b = db + (((b - db) * ia) >> 8);
  *p = VIBE_RGB(r, g, b);
}

void rpa_draw(const rp_art *a, int x, int y, int h, float t)
{
  static uint8_t line[256];                /* one source row as indices (w <= 255, rp_art.h) */
  uint16_t c565[16]; uint8_t alpha[16]; uint32_t rgb[16];
  const rp_art_size *s = rpa_size_for(a, h);
  if (!FB || !s || s->ncolours > 16) return;
  int f = rpa_frame_for(s, t);
  int dw = (int)s->w * h / (int)s->h;      /* the box's width at this height */
  for (int i = 0; i < s->ncolours; i++) {
    rgb[i] = s->pal[i] & 0x00FFFFFFu; alpha[i] = (uint8_t)(s->pal[i] >> 24); c565[i] = VIBE_HEX(rgb[i]);
  }
  for (int j = 0; j < h; j++) {
    int Y = y + j;
    if (Y < 0 || Y >= FBH) continue;
    int sy = h == s->h ? j : j * s->h / h;
    const uint8_t *p = s->data + s->row[f * s->h + sy];
    uint16_t *dst = FB + Y * FBW;
    if (h == s->h) {                       /* 1:1: walk the runs straight onto the display */
      int X = x;
      for (;;) {
        int skip = p[0], n = p[1]; p += 2;
        if (!n) break;
        X += skip;
        for (int i = 0; i < n; i++, X++) {
          int v = (i & 1) ? (p[i >> 1] & 15) : (p[i >> 1] >> 4);
          if (v && X >= 0 && X < FBW && X < x + dw) put(dst + X, c565[v], alpha[v], rgb[v]);
        }
        p += (n + 1) >> 1;
      }
    } else {                               /* scaled: unpack the row, then sample it */
      int X = 0;
      memset(line, 0, s->w);
      for (;;) {
        int skip = p[0], n = p[1]; p += 2;
        if (!n) break;
        X += skip;
        for (int i = 0; i < n && X < s->w; i++, X++) line[X] = (i & 1) ? (p[i >> 1] & 15) : (p[i >> 1] >> 4);
        p += (n + 1) >> 1;
      }
      for (int i = 0; i < dw; i++) {
        int v = line[i * s->w / dw], DX = x + i;
        if (v && DX >= 0 && DX < FBW) put(dst + DX, c565[v], alpha[v], rgb[v]);
      }
    }
  }
}

/* the mascot (rp_ui.h): the picture data/art/possum/ describes. mood 0 = the low hiss, 1 = the full gape. */
void rpw_possum(int x, int y, int h, float mood) { rpa_draw(&RP_ART_MASCOT, x, y, h, mood); }
