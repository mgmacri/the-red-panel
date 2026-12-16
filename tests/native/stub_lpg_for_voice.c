/* SPDX-License-Identifier: GPL-3.0-or-later
 * Test stub of rp_lpg.c for the VOICE tests: the gain follows the control (up at once, down with a 10 ms tail),
 * a strike lights it fully; records what the voice asked for. */
#include <math.h>
#include "rp.h"
rp_lpg_in stub_lpg_in[RP_TRACKS];
int stub_lpg_calls[RP_TRACKS];
int stub_lpg_strikes[RP_TRACKS];
float stub_lpg_last_strike[RP_TRACKS];
float stub_lpg_cv_max[RP_TRACKS];
static float sr = 48000.0f, glow[RP_TRACKS];
void rp_lpg_init(float s) { sr = s; memset(glow, 0, sizeof glow); }
void rp_lpg_reset(int t) { glow[t] = 0; }
void rp_lpg_render(int t, const rp_lpg_in *in, float *io, int frames)
{
  stub_lpg_in[t] = *in; stub_lpg_calls[t]++;
  if (in->strike > 0) { stub_lpg_strikes[t]++; stub_lpg_last_strike[t] = in->strike; }
  if (in->cv > stub_lpg_cv_max[t]) stub_lpg_cv_max[t] = in->cv;
  float tgt = in->cv > 1 ? 1 : in->cv, k = expf(-1.0f / (0.010f * sr));
  if (in->strike > glow[t]) glow[t] = in->strike > 1 ? 1 : in->strike;
  for (int i = 0; i < frames; i++) {
    glow[t] = tgt > glow[t] ? tgt : tgt + (glow[t] - tgt) * k;
    io[i] *= glow[t];
  }
  if (glow[t] < 1e-6f) glow[t] = 0;
}
float rp_lpg_glow(int t) { return glow[t]; }
