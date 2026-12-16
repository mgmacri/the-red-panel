/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_mascot.c: the mascot. An opossum doing what opossums do when you plug a cable in wrong: the
 * defensive gape – jaws wide, a row of little pointed teeth, a lot of pink. An original character, drawn flat and
 * bold like a silk-screened panel graphic (a handful of circles, triangles and round-capped strokes, six colours).
 *
 *   void rpw_possum(int x, int y, int h, float mood)
 *
 * BOX: (x, y) = top-left, height h, width RPM_W(h) = h * 11 / 10. Nothing is drawn outside it (antialiasing may touch
 *   the one pixel around it). The character SITS ON THE BOTTOM EDGE of the box (paws at y + h): put that edge on a
 *   rule / a panel edge and it peeks over it. The head is centred at x + 0.50 h; the bare tail curls up in the strip
 *   x + 0.87 h .. x + 1.09 h.
 * MOOD 0..1 (clamped): 0 = idle, a small round "o"; 1 = the full shriek. The chin stays on the ledge and the whole
 *   upper head rises by 0.18 h as the jaw opens (at mood 0 the top 0.18 h of the box is empty), the eyes widen, the
 *   ears fold back a little, the teeth grow in from mood 0.15 to 0.5. Everything is a linear function of mood, no
 *   state is kept: feed it a smoothed level and it animates by itself.
 * SMALL SIZES: details drop out by their size in pixels, not by a mode – below ~1.9 px per tooth the teeth become one
 *   cream bar, the toes one dot per paw (h < 36), no whiskers / eye glints / tongue groove (h < 56). Tuned at
 *   h = 24, 40, 64, 96, 130 (art/preview/).
 * COST: at most 60 vg_* calls (39 at h = 24), no state, no tables, no fat diagonal strokes. The rasterisers walk
 *   ≈ 68 000 pixel-samples at h = 130, mood 1 (tests/stubs_art/test_art.c counts them; it scales with h²):
 *   0.2 ms a possum in the wasm host on the build machine (tests/scripts/art-bench.json), see notes/art.md.
 *
 * The drawing between POSSUM-BEGIN and POSSUM-END is written in a tiny dialect (float / int locals, CI / TR / LN / CP / PL calls,
 * no arrays) because art/render.js reads this very block and replays it as SVG: the icon's opossum IS this one.
 * Keep it that way when editing: only plain expressions, `float` / `int` declarations, if / for.
 */
#include "rp_ui.h"
#include "vibe_dsp.h"

#define POS_GREY    0x9C9792   /* the fur */
#define POS_GREY_D  0x5E5957   /* the dark wedge on the forehead */
#define POS_EAR     0x3D3634   /* ears, whiskers: not quite black, so they still show on RPC_BG */
#define POS_PINK    0xF7A9B4   /* bare skin: inner ears, toes, tail */
#define POS_ROSE    0xEE6F86   /* nose, tongue */
#define POS_MAW     0x3A070B   /* down the hatch */

static float ox, oy, s;   /* the box in force (drawing flow only): origin and scale, the drawing is in units of h */

static void CI(float x, float y, float r, uint32_t c) { vg_circle(ox + x * s, oy + y * s, r * s, c); }
static void TR(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) {
  vg_tri(ox + x0 * s, oy + y0 * s, ox + x1 * s, oy + y1 * s, ox + x2 * s, oy + y2 * s, c);
}
/* a round-capped stroke (vg_line measures the distance to the segment: a fat one is a capsule); never thinner than 1.2 px */
static void LN(float x0, float y0, float x1, float y1, float w, uint32_t c) {
  float px = w * s; if (px < 1.2f) px = 1.2f;
  vg_line(ox + x0 * s, oy + y0 * s, ox + x1 * s, oy + y1 * s, px, c);
}

/* an upright capsule (centre line x, y0..y1, radius r). NOT a fat vg_line: that visits a box three stroke widths wide
   with a square root per pixel – two discs and a sliver between them cost a third of it. */
static void CP(float x, float y0, float y1, float r, uint32_t c) {
  CI(x, y0, r, c); CI(x, y1, r, c);
  TR(x - r, y0, x + r, y0, x + r, y1, c); TR(x - r, y0, x + r, y1, x - r, y1, c);
}
/* a pill lying down, on whole pixels (vg_round: plain fills + four antialiased corners – the cheapest big shape there is) */
static void PL(float x, float y, float w, float hh, uint32_t c) {
  int ph = (int)(hh * s + 0.5f);
  vg_round((int)(ox + x * s + 0.5f), (int)(oy + y * s + 0.5f), (int)(w * s + 0.5f), ph, ph / 2, c);
}

void rpw_possum(int x, int y, int h, float mood) {
  if (h < 8) return;
  ox = (float)x; oy = (float)y; s = (float)h;
  /* POSSUM-BEGIN */
  float m = vd_clamp(mood, 0.0f, 1.0f);
  float cx = 0.50f;
  float hy = 0.54f - 0.18f * m;                 /* head centre: the chin stays put, the head goes up */
  float rw = 0.045f + 0.090f * m;               /* half the mouth's width */
  float yt = hy + 0.26f;                        /* the mouth's top (under the nose) … */
  float yb = yt + 2.0f * rw + 0.04f * m;        /* … and its bottom */
  float tm = vd_clamp((m - 0.15f) / 0.35f, 0.0f, 1.0f);   /* how far the teeth / tongue are out */
  float er = 0.040f + 0.012f * m;               /* eye radius */

  /* the bare tail: a curl standing up behind the right side */
  LN(0.780f, 0.915f, 0.900f, 0.955f, 0.056f, POS_PINK);
  LN(0.900f, 0.955f, 0.990f, 0.945f, 0.053f, POS_PINK);
  LN(0.990f, 0.945f, 1.045f, 0.890f, 0.051f, POS_PINK);
  LN(1.045f, 0.890f, 1.055f, 0.810f, 0.048f, POS_PINK);
  LN(1.055f, 0.810f, 1.020f, 0.740f, 0.045f, POS_PINK);
  LN(1.020f, 0.740f, 0.955f, 0.715f, 0.042f, POS_PINK);
  LN(0.955f, 0.715f, 0.900f, 0.750f, 0.040f, POS_PINK);
  LN(0.900f, 0.750f, 0.895f, 0.815f, 0.037f, POS_PINK);
  LN(0.895f, 0.815f, 0.940f, 0.850f, 0.034f, POS_PINK);
  LN(0.940f, 0.850f, 0.985f, 0.825f, 0.032f, POS_PINK);

  /* the body: one grey loaf on the ledge */
  PL(cx - 0.325f, 0.735f, 0.65f, 0.25f, POS_GREY);

  for (int k = -1; k <= 1; k += 2) {
    /* ears: fold back and down as it shrieks */
    CI(cx + k * (0.27f + 0.03f * m), hy - 0.24f + 0.03f * m, 0.12f, POS_EAR);
    CI(cx + k * (0.262f + 0.03f * m), hy - 0.228f + 0.03f * m, 0.068f, POS_PINK);
    /* cheek fur: two spikes a side give the head its silhouette */
    TR(cx + k * 0.29f, hy - 0.12f, cx + k * 0.29f, hy + 0.08f, cx + k * 0.44f, hy + 0.02f, POS_GREY);
    TR(cx + k * 0.27f, hy + 0.02f, cx + k * 0.20f, hy + 0.24f, cx + k * 0.40f, hy + 0.17f, POS_GREY);
    /* toes on the ledge */
    if (s >= 36.0f) {
      CI(cx + k * 0.225f, 0.957f, 0.028f, POS_PINK);
      CI(cx + k * 0.272f, 0.962f, 0.028f, POS_PINK);
      CI(cx + k * 0.319f, 0.957f, 0.028f, POS_PINK);
    } else {
      CI(cx + k * 0.27f, 0.95f, 0.05f, POS_PINK);
    }
  }
  CI(cx, hy, 0.34f, POS_GREY);

  /* the white heart of a face: two lobes and a pointed snout, a dark wedge of fur coming down between the eyes */
  CI(cx - 0.14f, hy - 0.04f, 0.17f, RPC_CREAM);
  CI(cx + 0.14f, hy - 0.04f, 0.17f, RPC_CREAM);
  TR(cx - 0.275f, hy + 0.045f, cx + 0.275f, hy + 0.045f, cx, hy + 0.36f, RPC_CREAM);
  TR(cx - 0.085f, hy - 0.31f, cx + 0.085f, hy - 0.31f, cx, hy - 0.07f, POS_GREY_D);

  /* the jaw: a cream rim around the maw */
  CP(cx, yt + rw, yb - rw, rw + 0.0425f, RPC_CREAM);
  CP(cx, yt + rw, yb - rw, rw, POS_MAW);
  if (tm > 0.0f) {
    CI(cx, yb - 0.80f * rw, 0.70f * rw * tm, POS_ROSE);                      /* tongue */
    if (s >= 56.0f) LN(cx, yb - 1.15f * rw, cx, yb - 0.55f * rw, 0.012f, POS_MAW);
    if (0.34f * rw * s >= 1.9f) {
      /* teeth, as triangles hanging from / standing on the lip's arc (the arc's height at each tooth is a constant) */
      float tw = 0.17f * rw;
      float tl = rw * tm;
      TR(cx - tw, yt - 0.02f * rw, cx + tw, yt - 0.02f * rw, cx, yt + 0.50f * tl, RPC_CREAM);
      for (int k = -1; k <= 1; k += 2) {
        float x1 = cx + k * 0.36f * rw;
        float x2 = cx + k * 0.70f * rw;
        float x3 = cx + k * 0.27f * rw;
        float x4 = cx + k * 0.62f * rw;
        TR(x1 - tw, yt + 0.05f * rw, x1 + tw, yt + 0.05f * rw, x1, yt + 0.07f * rw + 0.50f * tl, RPC_CREAM);
        TR(x2 - tw, yt + 0.22f * rw, x2 + tw, yt + 0.22f * rw, x2, yt + 0.29f * rw + 0.95f * tl, RPC_CREAM);   /* canine */
        TR(x3 - tw, yb - 0.02f * rw, x3 + tw, yb - 0.02f * rw, x3, yb - 0.04f * rw - 0.40f * tl, RPC_CREAM);
        TR(x4 - tw, yb - 0.18f * rw, x4 + tw, yb - 0.18f * rw, x4, yb - 0.22f * rw - 0.70f * tl, RPC_CREAM);   /* canine */
      }
    } else {
      LN(cx - 0.50f * rw, yt + 0.42f * rw, cx + 0.50f * rw, yt + 0.42f * rw, 0.30f * rw * tm, RPC_CREAM);   /* too small: a bar of teeth */
    }
  }

  /* nose, eyes, whiskers */
  CI(cx, yt - 0.05f, 0.05f, POS_ROSE);
  CI(cx - 0.14f, hy - 0.03f, er, RPC_BLACK);
  CI(cx + 0.14f, hy - 0.03f, er, RPC_BLACK);
  if (s >= 56.0f) {
    CI(cx - 0.153f, hy - 0.045f, 0.013f, RPC_WHITE);
    CI(cx + 0.127f, hy - 0.045f, 0.013f, RPC_WHITE);
    for (int k = -1; k <= 1; k += 2) {
      LN(cx + k * 0.075f, yt - 0.055f, cx + k * 0.31f, yt - 0.125f, 0.008f, POS_EAR);
      LN(cx + k * 0.075f, yt - 0.045f, cx + k * 0.33f, yt - 0.060f, 0.008f, POS_EAR);
      LN(cx + k * 0.075f, yt - 0.035f, cx + k * 0.31f, yt + 0.005f, 0.008f, POS_EAR);
    }
  }
  /* POSSUM-END */
}
