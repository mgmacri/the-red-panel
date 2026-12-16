/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-CORE private build only: a stand-in for rp_fx_params.c (FX) for builds without the real one. */
#include "rp.h"
#include "vibe_gfx.h"

static const char *const C_CM[] = { "COMP", "LIMIT" };
static const char *const C_ON[] = { "OFF", "ON" };
#define F(id, name, abbr, def, steps, ch) { id, name, abbr, def, steps, 0, 0, 0, ch }
const rp_param_desc RP_FX_PARAM[RP_FX_COUNT] = {
  F("spring_mix", "Spring Mix", "MIX", .3f, 0, 0), F("spring_decay", "Spring Decay", "DECAY", .4f, 0, 0),
  F("spring_tone", "Spring Tone", "TONE", .5f, 0, 0), F("spring_drip", "Spring Drip", "DRIP", .3f, 0, 0),
  F("comp_peak", "Peak Reduction", "PEAK RED", .5f, 0, 0), F("comp_gain", "Gain", "GAIN", .4f, 0, 0),
  F("comp_mode", "Mode", "MODE", 0, 2, C_CM), F("comp_on", "Leveler", "LEVELER", 1, 2, C_ON), F("master", "Master", "MASTER", .8f, 0, 0),
};
void rp_fx_format(int fx, float v, char *buf)
{
  const rp_param_desc *d = &RP_FX_PARAM[fx];
  if (d->steps) { strcpy(buf, d->choices[v > 0.5f ? 1 : 0]); return; }
  vg_itoa((int)(v * 100.0f + 0.5f), buf); strcpy(buf + strlen(buf), " %");
}
