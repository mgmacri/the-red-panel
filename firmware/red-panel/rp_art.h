/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_art.h: pictures as DATA (ADR 0027, docs/CONTENT.md "The mascot").
 *
 * A picture is drawn in data/art/ (a manifest and drawings in a small text language), rasterised at build time by
 * tools/art/art.py (Python standard library) into frames of palette pixels, and built into the firmware as a generated
 * table (build/gen/rp_art_data.c – generated, never edited, never committed). rp_mascot.c only copies those pixels to
 * the display; it knows nothing of what they show.
 *
 * THE PACKED FORMAT (version RP_ART_FORMAT; tools/art/art.py pack_frame writes it):
 *   one picture = 1..n authored sizes (smallest first); one size = `frames` frames of h rows, w <= 255 pixels wide;
 *   row[f * h + y] = the offset in data of row y of frame f; a row is runs  [skip][len][len pixels, 4 bits each, two a
 *   byte, high nibble first]  ending with a run of length 0. skip = transparent pixels before the run. Pixel values are
 *   indices into pal (0xAARRGGBB; index 0 is never stored in a run). Frame f is the picture at t = f / (frames - 1).
 */
#ifndef RP_ART_H
#define RP_ART_H
#include "rp.h"

#define RP_ART_FORMAT 1

typedef struct {
  uint16_t h, w;              /* the authored size in pixels (w = h * 11 / 10 for the mascot's box) */
  uint16_t frames, ncolours;
  const uint32_t *pal;        /* ncolours entries, 0xAARRGGBB, [0] = transparent */
  const uint32_t *row;        /* frames * h row offsets into data */
  const uint8_t  *data;
} rp_art_size;

typedef struct { uint16_t nsizes; const rp_art_size *size; } rp_art;

/* the generated table (build/gen/rp_art_data.c, from data/art/possum/ by tools/art/art.py; tests link their own from
   tests/fixtures/art/) */
extern const rp_art RP_ART_MASCOT;

/* where rpa_draw writes: the framebuffer vibe_on_draw received (480 x 320 RGB565, the SDK's contract: vibe_on_draw
   paints it). Call once a frame after vg_begin(fb); NULL = draw nothing. */
void rpa_target(uint16_t *fb, int w, int h);
/* picture `a` in the box (x, y, w(h), h): the authored size nearest to h, nearest-neighbour scaled to h when it is not
   that size; frame round(t * (frames - 1)), t clamped to 0..1. Clipped to the box and the display. Keeps no state. */
void rpa_draw(const rp_art *a, int x, int y, int h, float t);
/* the size rpa_draw uses for h, and the frame it shows for t (for the tests) */
const rp_art_size *rpa_size_for(const rp_art *a, int h);
int rpa_frame_for(const rp_art_size *s, float t);

#endif
