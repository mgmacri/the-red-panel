/* SPDX-License-Identifier: GPL-3.0-or-later
 * PLATFORM's stub of rp_params.c + rp_fx_params.c: just enough of the tables for main / store / daw to link and be tested.
 * Not the real names, defaults or DAW choices – those are VOICE's and FX's. */
#include "rp.h"

static const char *const CH2[2] = { "LOW", "HIGH" }, *const CH3[3] = { "A", "B", "C" }, *const ONOFF[2] = { "OFF", "ON" };
#define C(id, name, ab, def, grp, daw)        { id, name, ab, def, 0, 0, grp, daw, 0 }
#define B(id, name, ab, grp, daw)             { id, name, ab, 0.5f, 0, 1, grp, daw, 0 }
#define S(id, name, ab, n, ch, grp, daw)      { id, name, ab, 0.0f, n, 0, grp, daw, ch }
const rp_param_desc RP_PARAM[RP_P_COUNT] = {
  [RP_TUNE] = B("tune", "Tune", "TUNE", RP_G_OSC, 1), [RP_FINE] = B("fine", "Fine", "FINE", RP_G_OSC, 0),
  [RP_H1] = C("h1", "Harmonic 1", "H1", 1.0f, RP_G_OSC, 1), [RP_H2] = C("h2", "Harmonic 2", "H2", 0.5f, RP_G_OSC, 1),
  [RP_H3] = C("h3", "Harmonic 3", "H3", 0.3f, RP_G_OSC, 0), [RP_H4] = C("h4", "Harmonic 4", "H4", 0.2f, RP_G_OSC, 0),
  [RP_H5] = C("h5", "Harmonic 5", "H5", 0.1f, RP_G_OSC, 0), [RP_H6] = C("h6", "Harmonic 6", "H6", 0.0f, RP_G_OSC, 0),
  [RP_H7] = C("h7", "Harmonic 7", "H7", 0.0f, RP_G_OSC, 0), [RP_H8] = C("h8", "Harmonic 8", "H8", 0.0f, RP_G_OSC, 0),
  [RP_SCAN_CENTER] = C("scan_center", "Scan Center", "CENTER", 0.0f, RP_G_OSC, 1),
  [RP_SCAN_WIDTH] = C("scan_width", "Scan Width", "WIDTH", 0.3f, RP_G_OSC, 1),
  [RP_SCAN_TILT] = B("scan_tilt", "Scan Tilt", "TILT", RP_G_OSC, 0), [RP_SCAN_MIX] = C("scan_mix", "Scan Mix", "MIX", 0.0f, RP_G_OSC, 0),
  [RP_FOLD] = C("fold", "Fold", "FOLD", 0.2f, RP_G_TIMBRE, 1), [RP_SYM] = B("sym", "Symmetry", "SYM", RP_G_TIMBRE, 0),
  [RP_WOOD] = C("wood", "Wood", "WOOD", 0.3f, RP_G_TIMBRE, 1), [RP_WOOD_TONE] = C("wood_tone", "Wood Tone", "TONE", 0.5f, RP_G_TIMBRE, 0),
  [RP_MOD_RANGE] = S("mod_range", "Mod Range", "RANGE", 2, CH2, RP_G_MOD, 1), [RP_MOD_RATE] = C("mod_rate", "Mod Rate", "RATE", 0.4f, RP_G_MOD, 1),
  [RP_MOD_SHAPE] = C("mod_shape", "Mod Shape", "SHAPE", 0.0f, RP_G_MOD, 0), [RP_FM] = C("fm", "FM", "FM", 0.0f, RP_G_MOD, 1),
  [RP_AM] = C("am", "AM", "AM", 0.0f, RP_G_MOD, 0),
  [RP_LPG_MODE] = S("lpg_mode", "LPG Mode", "MODE", 3, CH3, RP_G_LPG, 1), [RP_LPG_LEVEL] = C("lpg_level", "LPG Level", "LEVEL", 0.0f, RP_G_LPG, 1),
  [RP_LPG_DECAY] = C("lpg_decay", "LPG Decay", "DECAY", 0.5f, RP_G_LPG, 1), [RP_LPG_RESO] = C("lpg_reso", "LPG Resonance", "RESO", 0.1f, RP_G_LPG, 0),
  [RP_LPG_VEL] = C("lpg_vel", "LPG Velocity", "VEL", 0.5f, RP_G_LPG, 0),
  [RP_ENV_ATK] = C("env_atk", "Attack", "ATTACK", 0.0f, RP_G_ENV, 0), [RP_ENV_SUS] = C("env_sus", "Sustain", "SUSTAIN", 0.2f, RP_G_ENV, 0),
  [RP_ENV_DEC] = C("env_dec", "Decay", "DECAY", 0.4f, RP_G_ENV, 1), [RP_ENV_MODE] = S("env_mode", "Env Mode", "MODE", 3, CH3, RP_G_ENV, 0),
  [RP_ENV_TRIG] = S("env_trig", "Env Trigger", "TRIG", 3, CH3, RP_G_ENV, 0),
  [RP_PULSE_RATE] = C("pulse_rate", "Pulser Rate", "RATE", 0.5f, RP_G_SOURCES, 0), [RP_PULSE_MODE] = S("pulse_mode", "Pulser Mode", "MODE", 3, CH3, RP_G_SOURCES, 0),
  [RP_RND_RATE] = C("rnd_rate", "Random Rate", "RATE", 0.5f, RP_G_SOURCES, 0), [RP_RND_SMOOTH] = C("rnd_smooth", "Random Smooth", "SMOOTH", 0.0f, RP_G_SOURCES, 0),
  [RP_SVS_1] = C("svs_1", "SVS 1", "SVS1", 0.0f, RP_G_SOURCES, 0), [RP_SVS_2] = C("svs_2", "SVS 2", "SVS2", 0.25f, RP_G_SOURCES, 0),
  [RP_SVS_3] = C("svs_3", "SVS 3", "SVS3", 0.5f, RP_G_SOURCES, 0), [RP_SVS_4] = C("svs_4", "SVS 4", "SVS4", 0.75f, RP_G_SOURCES, 0),
  [RP_SVS_5] = C("svs_5", "SVS 5", "SVS5", 1.0f, RP_G_SOURCES, 0), [RP_SVS_STAGES] = S("svs_stages", "SVS Stages", "STAGES", 3, CH3, RP_G_SOURCES, 0),
  [RP_SVS_CLOCK] = S("svs_clock", "SVS Clock", "CLOCK", 2, CH2, RP_G_SOURCES, 0),
  [RP_PORTA] = C("porta", "Portamento", "PORTA", 0.0f, RP_G_KEYS, 0),
  [RP_LEVEL] = C("level", "Level", "LEVEL", 0.7f, RP_G_MIX, 1), [RP_PAN] = B("pan", "Pan", "PAN", RP_G_MIX, 1),
  [RP_SEND] = C("send", "Spring Send", "SEND", 0.2f, RP_G_MIX, 1),
};
const char *const RP_GROUP_NAME[RP_G_COUNT] = { "OSC", "TIMBRE", "MOD", "LPG", "ENV", "SOURCES", "KEYS", "MIX" };
const char *const RP_SRC_NAME[RP_SRC_COUNT] = { "ENV", "MOD", "RANDOM", "PULSER", "PRESS", "KEY", "SVS", "PRESET" };
const char *const RP_DST_NAME[RP_DST_COUNT] = { "PITCH", "SCAN", "WIDTH", "FOLD", "FM", "LPG", "M.RATE", "PAN" };
void rp_param_format(int param, float norm, char *buf) { (void)param; int v = (int)(norm * 100.0f + 0.5f); buf[0] = (char)('0' + v / 100 % 10); buf[1] = (char)('0' + v / 10 % 10); buf[2] = (char)('0' + v % 10); buf[3] = 0; }

const rp_param_desc RP_FX_PARAM[RP_FX_COUNT] = {
  [RP_FX_SPRING_MIX] = C("spring_mix", "Spring Mix", "MIX", 0.3f, 0, 1), [RP_FX_SPRING_DECAY] = C("spring_decay", "Spring Decay", "DECAY", 0.4f, 0, 1),
  [RP_FX_SPRING_TONE] = C("spring_tone", "Spring Tone", "TONE", 0.5f, 0, 1), [RP_FX_SPRING_DRIP] = C("spring_drip", "Spring Drip", "DRIP", 0.4f, 0, 1),
  [RP_FX_COMP_PEAK] = C("comp_peak", "Peak Reduction", "PEAK", 0.3f, 0, 1), [RP_FX_COMP_GAIN] = C("comp_gain", "Gain", "GAIN", 0.4f, 0, 1),
  [RP_FX_COMP_MODE] = S("comp_mode", "Mode", "MODE", 2, CH2, 0, 1), [RP_FX_COMP_ON] = { "comp_on", "Leveller", "ON", 1.0f, 2, 0, 0, 1, ONOFF },
  [RP_FX_MASTER] = C("master", "Master", "MASTER", 0.8f, 0, 1),
};
void rp_fx_format(int fx, float norm, char *buf) { rp_param_format(fx, norm, buf); }
