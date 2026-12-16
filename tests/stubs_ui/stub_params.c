/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-CORE private build only: a stand-in for rp_params.c (VOICE) for builds without the real one.
 * Leave this file out of the private build once they do. Names and formats here are guesses for the look only. */
#include "rp.h"
#include "vibe_gfx.h"

static const char *const C_RANGE[] = { "LOW", "HIGH" };
static const char *const C_LPG[]   = { "LOWPASS", "COMBO", "GATE" };
static const char *const C_ENVM[]  = { "TRANS", "SUST", "CYCLE" };
static const char *const C_TRIG[]  = { "KEY", "PULSER", "BOTH" };
static const char *const C_PM[]    = { "OFF", "FREE", "SYNC" };
static const char *const C_STG[]   = { "3", "4", "5" };
static const char *const C_CLK[]   = { "KEY", "PULSER" };
#define P(id, name, abbr, def, steps, bip, grp, ch) { id, name, abbr, def, steps, bip, grp, 0, ch }
const rp_param_desc RP_PARAM[RP_P_COUNT] = {
  P("tune", "Tune", "TUNE", .5f, 49, 1, RP_G_OSC, 0), P("fine", "Fine", "FINE", .5f, 0, 1, RP_G_OSC, 0),
  P("h1", "Harmonic 1", "H1", 1, 0, 0, RP_G_OSC, 0), P("h2", "Harmonic 2", "H2", .5f, 0, 0, RP_G_OSC, 0),
  P("h3", "Harmonic 3", "H3", .3f, 0, 0, RP_G_OSC, 0), P("h4", "Harmonic 4", "H4", .2f, 0, 0, RP_G_OSC, 0),
  P("h5", "Harmonic 5", "H5", .1f, 0, 0, RP_G_OSC, 0), P("h6", "Harmonic 6", "H6", .1f, 0, 0, RP_G_OSC, 0),
  P("h7", "Harmonic 7", "H7", 0, 0, 0, RP_G_OSC, 0), P("h8", "Harmonic 8", "H8", 0, 0, 0, RP_G_OSC, 0),
  P("scan_center", "Scan Center", "CENTER", .2f, 0, 0, RP_G_OSC, 0), P("scan_width", "Scan Width", "WIDTH", .3f, 0, 0, RP_G_OSC, 0),
  P("scan_tilt", "Scan Tilt", "TILT", .5f, 0, 1, RP_G_OSC, 0), P("scan_mix", "Scan Mix", "MIX", .3f, 0, 0, RP_G_OSC, 0),
  P("fold", "Fold", "FOLD", .2f, 0, 0, RP_G_TIMBRE, 0), P("sym", "Symmetry", "SYM", .5f, 0, 1, RP_G_TIMBRE, 0),
  P("wood", "Wood", "WOOD", .4f, 0, 0, RP_G_TIMBRE, 0), P("wood_tone", "Wood Tone", "TONE", .5f, 0, 0, RP_G_TIMBRE, 0),
  P("mod_range", "Mod Range", "RANGE", 0, 2, 0, RP_G_MOD, C_RANGE), P("mod_rate", "Mod Rate", "RATE", .4f, 0, 0, RP_G_MOD, 0),
  P("mod_shape", "Mod Shape", "SHAPE", 0, 0, 0, RP_G_MOD, 0), P("fm", "FM", "FM", 0, 0, 0, RP_G_MOD, 0), P("am", "AM", "AM", 0, 0, 0, RP_G_MOD, 0),
  P("lpg_mode", "LPG Mode", "MODE", .5f, 3, 0, RP_G_LPG, C_LPG), P("lpg_level", "LPG Level", "LEVEL", 0, 0, 0, RP_G_LPG, 0),
  P("lpg_decay", "LPG Decay", "DECAY", .5f, 0, 0, RP_G_LPG, 0), P("lpg_reso", "LPG Reso", "RESO", .1f, 0, 0, RP_G_LPG, 0),
  P("lpg_vel", "LPG Velocity", "VEL", .5f, 0, 0, RP_G_LPG, 0),
  P("env_atk", "Attack", "ATTACK", .1f, 0, 0, RP_G_ENV, 0), P("env_sus", "Sustain", "SUSTAIN", .2f, 0, 0, RP_G_ENV, 0),
  P("env_dec", "Decay", "DECAY", .4f, 0, 0, RP_G_ENV, 0), P("env_mode", "Env Mode", "MODE", 0, 3, 0, RP_G_ENV, C_ENVM),
  P("env_trig", "Env Trig", "TRIG", 0, 3, 0, RP_G_ENV, C_TRIG),
  P("pulse_rate", "Pulser Rate", "RATE", .5f, 0, 0, RP_G_SOURCES, 0), P("pulse_mode", "Pulser Mode", "PULSER", 0, 3, 0, RP_G_SOURCES, C_PM),
  P("rnd_rate", "Random Rate", "RATE", .5f, 0, 0, RP_G_SOURCES, 0), P("rnd_smooth", "Random Smooth", "SMOOTH", 0, 0, 0, RP_G_SOURCES, 0),
  P("svs_1", "Stage 1", "STG 1", .2f, 0, 0, RP_G_SOURCES, 0), P("svs_2", "Stage 2", "STG 2", .4f, 0, 0, RP_G_SOURCES, 0),
  P("svs_3", "Stage 3", "STG 3", .6f, 0, 0, RP_G_SOURCES, 0), P("svs_4", "Stage 4", "STG 4", .8f, 0, 0, RP_G_SOURCES, 0),
  P("svs_5", "Stage 5", "STG 5", 1, 0, 0, RP_G_SOURCES, 0), P("svs_stages", "Stages", "STAGES", 1, 3, 0, RP_G_SOURCES, C_STG),
  P("svs_clock", "SVS Clock", "CLOCK", 0, 2, 0, RP_G_SOURCES, C_CLK),
  P("porta", "Portamento", "PORTA", 0, 0, 0, RP_G_KEYS, 0),
  P("level", "Level", "LEVEL", .8f, 0, 0, RP_G_MIX, 0), P("pan", "Pan", "PAN", .5f, 0, 1, RP_G_MIX, 0), P("send", "Send", "SEND", .2f, 0, 0, RP_G_MIX, 0),
};
const char *const RP_GROUP_NAME[RP_G_COUNT] = { "OSC", "TIMBRE", "MOD OSC", "LPG", "ENV", "SOURCES", "KEYS", "MIX" };
const char *const RP_SRC_NAME[RP_SRC_COUNT] = { "ENV", "MOD", "RANDOM", "PULSER", "PRESS", "KEY", "SVS", "PRESET" };
const char *const RP_DST_NAME[RP_DST_COUNT] = { "PITCH", "SCAN", "WIDTH", "FOLD", "FM", "LPG", "M.RATE", "PAN" };

static void fmt(const rp_param_desc *d, float v, char *buf)
{
  if (d->steps && d->choices) { int n = d->steps, i = (int)(v * (float)(n - 1) + 0.5f); strcpy(buf, d->choices[i < 0 ? 0 : i >= n ? n - 1 : i]); return; }
  if (d->steps) { int half = (d->steps - 1) / 2, i = (int)(v * (float)(d->steps - 1) + 0.5f) - half; char *p = buf; if (i > 0) *p++ = '+'; vg_itoa(i, p); strcpy(buf + strlen(buf), " st"); return; }
  int pc = d->bipolar ? (int)((v - 0.5f) * 200.0f + (v >= 0.5f ? 0.5f : -0.5f)) : (int)(v * 100.0f + 0.5f);
  char *p = buf; if (d->bipolar && pc > 0) *p++ = '+';
  vg_itoa(pc, p); strcpy(buf + strlen(buf), " %");
}
void rp_param_format(int param, float v, char *buf) { fmt(&RP_PARAM[param], v, buf); }
void rp_param_format_snd(int param, const float *p, char *buf) { fmt(&RP_PARAM[param], p[param], buf); }

