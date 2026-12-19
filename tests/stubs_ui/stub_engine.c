/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-CORE private build only: toy stand-ins for the engine modules the UI talks to (factory, edit, sequencer status).
 * The "engine" pops the command ring and animates ST so lamps, harmonics, the meter and the mascot move. No sound. */
#include "rp.h"

/* ---- factory ---- */
static const char *const NAMES[] = { "Bongo Log", "Marimba", "Glass Bell", "Hollow Reed", "Fold Bass", "Wood Block",
                                     "Sky Whistle", "Metal Pan", "Possum Cry", "Kalimba", "Rubber Lead", "Tin Drum" };
#define NSND ((int)(sizeof NAMES / sizeof NAMES[0]))
int rp_factory_sound_count(void) { return NSND; }
const char *rp_factory_sound_name(int i) { return NAMES[i < 0 ? 0 : i >= NSND ? NSND - 1 : i]; }
void rp_factory_sound(int i, rp_sound *s)
{
  memset(s, 0, sizeof *s);
  for (int p = 0; p < RP_P_COUNT; p++) s->p[p] = RP_PARAM[p].def;
  for (int h = 0; h < RP_HARM; h++) { float v = 1.0f / (float)(1 + ((h * (i + 2)) % 5)); s->p[RP_H1 + h] = v; }
  s->p[RP_SCAN_CENTER] = (float)(i % 8) / 7.0f;
  s->p[RP_FOLD] = (float)((i * 3) % 10) / 10.0f;
  s->p[RP_LPG_DECAY] = 0.3f + (float)(i % 5) * 0.12f;
  s->p[RP_WOOD] = (float)((i * 7) % 10) / 10.0f;
  s->p[RP_PAN] = 0.5f + ((float)(i % 5) - 2.0f) * 0.12f;
  s->p[RP_SEND] = 0.15f + (float)(i % 4) * 0.1f;
  for (int k = 0; k < 4; k++) s->preset_v[k] = (uint8_t)(40 + k * 60 + i * 3);
  strncpy(s->name, rp_factory_sound_name(i), sizeof s->name - 1);
}
void rp_factory_kit(rp_sound kit[RP_TRACKS]) { for (int t = 0; t < RP_TRACKS; t++) rp_factory_sound(t, &kit[t]); }
void rp_pattern_init(rp_pattern *p)
{
  memset(p, 0, sizeof *p);
  rp_factory_kit(p->sound);
  for (int t = 0; t < RP_TRACKS; t++) { memset(p->seq[t].lock_param, 0xFF, RP_LOCK_LANES); p->seq[t].length = 16; p->seq[t].scale = 4; }
  p->length = 16; p->swing = 50; p->scale = 4; p->bpm = 112.0f;
}
void rp_factory_load(void)
{
  rp_pattern_init(&RP.pat[0]); RP.pat[0].used = 1;
  for (int f = 0; f < RP_FX_COUNT; f++) RP.fx[f] = RP_FX_PARAM[f].def;
}

/* ---- edit ---- */
static int dirty;
void rp_edit_touch_global(void) { dirty = 1; }
void rp_edit_touch_view(void) { dirty = 1; }
uint32_t rp_edit_changes(void) { return 0; }
void rp_edit_touch(void) { rp_pat()->used = 1; dirty = 1; }
int  rp_edit_dirty(void) { return dirty; }
void rp_edit_clean(void) { dirty = 0; }
void rp_edit_select_pattern(int pattern, int now)
{
  if (pattern < 0 || pattern >= RP_PATTERNS) return;
  if (!RP.pat[pattern].used) { rp_pattern_init(&RP.pat[pattern]); memcpy(RP.pat[pattern].sound, rp_pat()->sound, sizeof RP.pat[0].sound); }
  rp_send(RP_CMD_PATTERN, 0, pattern, now, 0);
}
static int lane_of(rp_track_seq *q, int param, int make)
{
  for (int l = 0; l < RP_LOCK_LANES; l++) if (q->lock_param[l] == param) return l;
  if (make) for (int l = 0; l < RP_LOCK_LANES; l++) if (q->lock_param[l] == 0xFF) { q->lock_param[l] = (uint8_t)param; return l; }
  return -1;
}
int rp_edit_lock_set(int track, int step, int param, float v)
{
  rp_track_seq *q = &rp_pat()->seq[track]; int l = lane_of(q, param, 1);
  if (l < 0) return 0;
  q->lock_val[l][step] = (uint8_t)(1 + (int)(vd_clamp(v, 0, 1) * 254.0f + 0.5f));
  return 1;
}
float rp_edit_lock_get(int track, int step, int param)
{
  rp_track_seq *q = &rp_pat()->seq[track]; int l = lane_of(q, param, 0);
  if (l < 0 || !q->lock_val[l][step]) return -1.0f;
  return (float)(q->lock_val[l][step] - 1) / 254.0f;
}
void rp_edit_lock_clear(int track, int step, int param) { (void)track; (void)step; (void)param; }
const char *rp_cond_name(int c) { (void)c; return "-"; }

/* ---- the toy engine (audio flow) ---- */
static float ph, pk;
void stub_engine_run(int frames)
{
  rp_cmd c;
  while (rp_cmd_pop(&c)) {
    int t = c.track < RP_TRACKS ? c.track : 0;
    switch (c.type) {
      case RP_CMD_NOTE_ON:  ST.gate[t] = 1; ST.note[t] = c.a; ST.glow[t] = 1.0f; break;
      case RP_CMD_NOTE_OFF: ST.gate[t] = 0; break;
      case RP_CMD_PLAY:     ST.playing = 1; if (!c.a) { ST.tick = 0; ph = 0; } break;
      case RP_CMD_STOP:     ST.playing = 0; for (int i = 0; i < RP_TRACKS; i++) { ST.step[i] = -1; ST.gate[i] = 0; } break;
      case RP_CMD_PATTERN:  if (ST.playing && !c.b) ST.cued = c.a; else { ST.pattern = c.a; ST.cued = -1; } break;
      case RP_CMD_FILL:     ST.fill = c.a; break;
      default: break;
    }
  }
  float dt = (float)frames / RP_SR;
  ST.bpm = RP.bpm;
  if (ST.playing) {
    ph += dt * RP.bpm / 60.0f * 4.0f;                      /* steps */
    while (ph >= 1.0f) {
      ph -= 1.0f;
      int s = (ST.step[0] + 1) & 15;
      if (s == 0 && ST.cued >= 0) { ST.pattern = ST.cued; ST.cued = -1; }
      for (int t = 0; t < RP_TRACKS; t++) {
        ST.step[t] = s;
        if (!rp_track_muted(t) && (s % (t + 2) == 0 || (ST.fill && (s & 1)))) { ST.glow[t] = 1.0f; ST.note[t] = 48 + t * 3 + (s % 5); }
      }
    }
    ST.tick += frames;
  }
  float sum = 0;
  for (int t = 0; t < RP_TRACKS; t++) {
    const rp_sound *s = rp_snd(t);
    if (!ST.gate[t]) { ST.glow[t] *= vd_exp2(-dt / (0.03f + s->p[RP_LPG_DECAY] * 0.6f)); if (ST.glow[t] < 0.004f) ST.glow[t] = 0; }
    float lvl = s->p[RP_LPG_LEVEL]; if (ST.glow[t] < lvl * 0.5f) ST.glow[t] = lvl * 0.5f;
    sum += ST.glow[t] * s->p[RP_LEVEL];
    float c0 = s->p[RP_SCAN_CENTER] * 7.0f, w = 0.6f + s->p[RP_SCAN_WIDTH] * 7.0f, mix = s->p[RP_SCAN_MIX];
    for (int h = 0; h < RP_HARM; h++) {
      float d = ((float)h - c0) / w; if (d < 0) d = -d;
      float win = d >= 1.0f ? 0.0f : 1.0f - d;
      ST.harm[t][h] = s->p[RP_H1 + h] * (1.0f - mix) + win * mix * (0.4f + 0.6f * s->p[RP_H1 + h]);
    }
    ST.src[t][RP_SRC_ENV] = ST.glow[t];
  }
  if (sum > 1.0f) sum = 1.0f;
  if (sum > pk) pk = sum; else { pk *= vd_exp2(-dt * 6.0f); if (pk < 0.004f) pk = 0; }
  ST.peak_l = pk; ST.peak_r = pk * 0.9f;
  ST.gr_db = RP.fx[RP_FX_COMP_ON] > 0.5f ? pk * RP.fx[RP_FX_COMP_PEAK] * 14.0f : 0.0f;
}
