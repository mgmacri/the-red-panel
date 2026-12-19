/* SPDX-License-Identifier: GPL-3.0-or-later
 * PLATFORM's stub of rp_factory.c + the storage-facing part of rp_edit.c (pattern init, dirty flag, selection). */
#include "rp.h"

static int dirty;
int   rp_factory_sound_count(void) { return 1; }
const char *rp_factory_sound_name(int i) { (void)i; return "STUB"; }
void  rp_factory_sound(int i, rp_sound *s)
{
  memset(s, 0, sizeof *s);
  for (int p = 0; p < RP_P_COUNT; p++) s->p[p] = RP_PARAM[p].def;
  s->p[RP_PAN] = 0.2f + 0.6f * (float)(i & 7) / 7.0f;
  strcpy(s->name, "STUB");
}
void  rp_factory_kit(rp_sound kit[RP_TRACKS]) { for (int t = 0; t < RP_TRACKS; t++) rp_factory_sound(t, &kit[t]); }
void  rp_pattern_init(rp_pattern *p)
{
  memset(p, 0, sizeof *p);
  rp_factory_kit(p->sound);
  for (int t = 0; t < RP_TRACKS; t++) {
    memset(p->seq[t].lock_param, 0xFF, RP_LOCK_LANES);
    p->seq[t].length = 16; p->seq[t].scale = 4;
    for (int i = 0; i < RP_STEPS; i++) { p->seq[t].step[i].note = 60; p->seq[t].step[i].vel = 100; p->seq[t].step[i].len = 4; }
  }
  p->length = 16; p->swing = 50; p->scale = 4; p->bpm = 112.0f;
}
void  rp_factory_load(void)
{
  static const uint8_t NOTE[8] = { 36, 48, 55, 60, 63, 67, 70, 72 };
  for (int i = 0; i < RP_PATTERNS; i++) rp_pattern_init(&RP.pat[i]);
  rp_pattern *p = &RP.pat[0];
  p->used = 1; strcpy(p->name, "DEMO");
  for (int t = 0; t < RP_TRACKS; t++)                      /* a little polymetric figure so PLAY makes a sound */
    for (int i = t; i < 16; i += 3 + t) { p->seq[t].step[i].flags = RP_ST_TRIG; p->seq[t].step[i].note = NOTE[t]; }
  for (int f = 0; f < RP_FX_COUNT; f++) RP.fx[f] = RP_FX_PARAM[f].def;
  RP.bpm = 112.0f; RP.keys.arp_octaves = 1; RP.keys.arp_gate = 50; RP.keys.arp_rate = 3;   /* rp_core_init set these before ADR 0026 */
  RP.song_len = 0;
  for (int i = 0; i < RP_SONG_ROWS; i++) RP.song[i].repeats = 1;
  dirty = 0;
}
static uint32_t changes;
void  rp_edit_touch_view(void) { dirty++; }
void  rp_edit_touch_global(void) { dirty++; changes++; }  /* a count, as rp_edit.c's */
uint32_t rp_edit_changes(void) { return changes; }
void  rp_edit_touch(void) { rp_pat()->used = 1; rp_edit_touch_global(); }
int   rp_edit_dirty(void) { return dirty; }
void  rp_edit_clean(void) { dirty = 0; }
void  rp_edit_rec_note(int track, int note, float vel)
{
  int s = ST.step[track]; if (s < 0 || s >= RP_STEPS) return;
  rp_step *e = &rp_pat()->seq[track].step[s];
  e->flags |= RP_ST_TRIG; e->note = (uint8_t)note; e->vel = (uint8_t)(1.0f + vel * 126.0f);
  rp_edit_touch();
}
void  rp_edit_select_pattern(int pattern, int now)
{
  if (pattern < 0 || pattern >= RP_PATTERNS) return;
  if (!RP.pat[pattern].used) memcpy(RP.pat[pattern].sound, rp_pat()->sound, sizeof RP.pat[pattern].sound);
  rp_send(RP_CMD_PATTERN, 0, pattern, now, 0.0f);
}
