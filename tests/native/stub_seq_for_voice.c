/* SPDX-License-Identifier: GPL-3.0-or-later
 * Test stub for the VOICE tests of what other agents own and rp_factory.c links against: rp_pattern_init (SEQ) and
 * RP_FX_PARAM (FX). */
#include "rp.h"
const rp_param_desc RP_FX_PARAM[RP_FX_COUNT] = {
  { "spring_mix", "Spring Mix", "MIX", 0.3f, 0, 0, 0, 1, 0 },   { "spring_decay", "Spring Decay", "DECAY", 0.4f, 0, 0, 0, 1, 0 },
  { "spring_tone", "Spring Tone", "TONE", 0.5f, 0, 0, 0, 0, 0 }, { "spring_drip", "Spring Drip", "DRIP", 0.4f, 0, 0, 0, 0, 0 },
  { "comp_peak", "Peak Reduction", "PEAK", 0.3f, 0, 0, 0, 1, 0 }, { "comp_gain", "Gain", "GAIN", 0.5f, 0, 0, 0, 0, 0 },
  { "comp_mode", "Mode", "MODE", 0.0f, 2, 0, 0, 0, 0 },          { "comp_on", "On", "ON", 1.0f, 2, 0, 0, 0, 0 },
  { "master", "Master", "MASTER", 0.8f, 0, 0, 0, 1, 0 },
};
void rp_pattern_init(rp_pattern *p)
{
  memset(p, 0, sizeof *p);
  rp_factory_kit(p->sound);
  p->length = 16; p->swing = 50; p->scale = 4; p->bpm = 120.0f;
  for (int t = 0; t < RP_TRACKS; t++) {
    p->seq[t].length = 16; p->seq[t].scale = 4;
    memset(p->seq[t].lock_param, 0xFF, RP_LOCK_LANES);
    for (int i = 0; i < RP_STEPS; i++) { p->seq[t].step[i].note = 60; p->seq[t].step[i].vel = 100; p->seq[t].step[i].len = 4; }
  }
}
