/* SPDX-License-Identifier: GPL-3.0-or-later
 * Test stub of rp_osc.c for the VOICE tests: a sine at in->freq (or a constant 1.0 when stub_osc_dc is set, to
 * measure gains), a sine mod oscillator, and a record of what the voice asked for. */
#include <math.h>
#include "rp.h"
rp_osc_in stub_osc_in[RP_TRACKS];
int stub_osc_calls[RP_TRACKS];
int stub_osc_resets[RP_TRACKS];
int stub_osc_dc;
float stub_osc_bad;            /* != 0: written into the output (to test the voice's guard) */
static float sr = 48000.0f, ph[RP_TRACKS], mph[RP_TRACKS], modv[RP_TRACKS], harm[RP_TRACKS][RP_HARM];
void rp_osc_init(float s) { sr = s; memset(ph, 0, sizeof ph); memset(mph, 0, sizeof mph); memset(modv, 0, sizeof modv); }
void rp_osc_reset(int t) { ph[t] = mph[t] = modv[t] = 0; stub_osc_resets[t]++; }
void rp_osc_render(int t, const rp_osc_in *in, float *out, int frames)
{
  stub_osc_in[t] = *in; stub_osc_calls[t]++;
  for (int i = 0; i < frames; i++) {
    ph[t] += in->freq / sr; ph[t] -= floorf(ph[t]);
    mph[t] += in->mod_freq / sr; mph[t] -= floorf(mph[t]);
    out[i] = stub_osc_bad != 0.0f ? stub_osc_bad : (stub_osc_dc ? 1.0f : sinf(6.2831853f * ph[t]));
  }
  modv[t] = sinf(6.2831853f * mph[t]);
  for (int i = 0; i < RP_HARM; i++) harm[t][i] = in->slider[i];
}
float rp_osc_mod_value(int t) { return modv[t]; }
const float *rp_osc_harm(int t) { return harm[t]; }
