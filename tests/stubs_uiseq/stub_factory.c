/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ private build only: a stand-in for rp_factory.c that fills the project with a believable pattern (trigs,
 * lock trigs, conditions, accents, slides, locks), a few used patterns, a song and a patched matrix, so that every
 * state the SEQ and MATRIX pages can draw is on the screen. Drop this file once the real rp_factory.c exists. */
#include "rp.h"

static const char *const NAMES[] = { "Bongo Log", "Marimba", "Glass Bell", "Hollow Reed", "Fold Bass", "Wood Block", "Sky Whistle", "Metal Pan" };
#define NSND ((int)(sizeof NAMES / sizeof NAMES[0]))
int rp_factory_sound_count(void) { return NSND; }
const char *rp_factory_sound_name(int i) { return NAMES[i < 0 ? 0 : i >= NSND ? NSND - 1 : i]; }
void rp_factory_sound(int i, rp_sound *s)
{
  memset(s, 0, sizeof *s);
  for (int p = 0; p < RP_P_COUNT; p++) s->p[p] = RP_PARAM[p].def;
  s->p[RP_FOLD] = (float)((i * 3) % 10) / 10.0f;
  s->p[RP_LPG_DECAY] = 0.3f + (float)(i % 5) * 0.12f;
  s->p[RP_SVS_1] = 0.2f; s->p[RP_SVS_2] = 0.75f; s->p[RP_SVS_3] = 0.45f; s->p[RP_SVS_4] = 0.9f; s->p[RP_SVS_5] = 0.3f;
  s->p[RP_SVS_STAGES] = 0.5f; s->p[RP_PULSE_MODE] = 0.5f; s->p[RP_PULSE_RATE] = 0.45f; s->p[RP_RND_RATE] = 0.5f;
  for (int k = 0; k < 4; k++) s->preset_v[k] = (uint8_t)(40 + k * 60 + i * 3);
  strncpy(s->name, rp_factory_sound_name(i), sizeof s->name - 1);
}
void rp_factory_kit(rp_sound kit[RP_TRACKS]) { for (int t = 0; t < RP_TRACKS; t++) rp_factory_sound(t, &kit[t]); }
void rp_factory_blank(rp_pattern *p)                 /* the empty pattern rp_edit.c's rp_pattern_init asks for (ADR 0026) */
{
  rp_factory_kit(p->sound);
  p->length = 16; p->swing = 50; p->scale = 4; p->bpm = 108.0f;
  for (int t = 0; t < RP_TRACKS; t++) { p->seq[t].length = 16; p->seq[t].scale = 4; }
}
static void trig(int t, int s, int note, int flags, int cond)
{
  rp_step *st = &RP.pat[0].seq[t].step[s];
  st->flags = (uint8_t)(RP_ST_TRIG | flags); st->note = (uint8_t)note; st->vel = (uint8_t)(flags & RP_ST_ACCENT ? 120 : 96); st->len = 4; st->cond = (uint8_t)cond;
}
static void route(int t, int s, int d, int amt) { RP.pat[0].sound[t].mtx_on[s] |= (uint8_t)(1u << d); RP.pat[0].sound[t].mtx_amt[s][d] = (int8_t)amt; }

void rp_factory_load(void)
{
  static const char *const PN[] = { "POSSUM WALK", "LOG DRUMS", "GLASS RAIN" };
  static const uint8_t USED[] = { 0, 1, 2, 4, 8, 16, 17, 35 };
  static const uint8_t MEL[] = { 48, 55, 51, 58, 60, 55, 63, 58 };
  for (unsigned i = 0; i < sizeof USED; i++) { rp_pattern_init(&RP.pat[USED[i]]); RP.pat[USED[i]].used = 1; if (i < 3) strcpy(RP.pat[USED[i]].name, PN[i]); }
  rp_pattern *p = &RP.pat[0];
  p->length = 32; p->swing = 56;
  for (int t = 0; t < RP_TRACKS; t++) p->seq[t].length = 32;
  for (int s = 0; s < 32; s += 4) trig(0, s, 36, s % 8 == 0 ? RP_ST_ACCENT : 0, 0);            /* T1: the log */
  trig(0, 14, 36, 0, RP_C_FILL); trig(0, 27, 38, 0, RP_C_P50); trig(0, 30, 36, 0, RP_C_AB + 1);
  for (int s = 4; s < 32; s += 8) trig(1, s, 43, RP_ST_ACCENT, 0);                              /* T2 */
  trig(1, 15, 43, 0, RP_C_P25); trig(1, 29, 45, 0, RP_C_1ST);
  for (int s = 0; s < 32; s += 2) trig(2, s, MEL[(s / 2) % 8], (s % 6) == 4 ? RP_ST_SLIDE : 0, 0);   /* T3: the line */
  for (int s = 2; s < 32; s += 3) trig(3, s, 67 + (s % 5), 0, s % 9 == 2 ? RP_C_P75 : 0);
  for (int s = 0; s < 32; s += 6) trig(4, s, 29 + (s % 4), RP_ST_ACCENT, 0);
  for (int s = 1; s < 32; s += 4) trig(5, s, 72, 0, 0);
  for (int s = 3; s < 32; s += 8) trig(6, s, 84, RP_ST_SLIDE, RP_C_NFILL);
  trig(7, 0, 60, 0, 0); trig(7, 10, 62, 0, RP_C_PRE); trig(7, 16, 60, 0, 0); trig(7, 22, 65, 0, 0);
  rp_edit_lock_set(0, 8, RP_FOLD, 0.8f); rp_edit_lock_set(0, 8, RP_LPG_DECAY, 0.9f); rp_edit_lock_set(0, 24, RP_FOLD, 0.6f);
  rp_edit_lock_set(0, 6, RP_SCAN_CENTER, 0.7f);                                                 /* a trigless lock trig */
  rp_edit_lock_set(0, 18, RP_FM, 0.5f);
  rp_edit_lock_set(2, 4, RP_FOLD, 0.7f); rp_edit_lock_set(2, 12, RP_SCAN_CENTER, 0.9f); rp_edit_lock_set(2, 13, RP_WOOD, 0.9f);
  rp_edit_lock_set(4, 6, RP_LPG_RESO, 0.8f);
  route(0, RP_SRC_ENV, RP_DST_LPG, 80); route(0, RP_SRC_ENV, RP_DST_FOLD, 40); route(0, RP_SRC_RANDOM, RP_DST_SCAN, 30);
  route(0, RP_SRC_PULSER, RP_DST_PITCH, -20); route(0, RP_SRC_KEY, RP_DST_FOLD, 25); route(0, RP_SRC_SVS, RP_DST_PITCH, 50);
  route(0, RP_SRC_MOD, RP_DST_FM, 15); route(0, RP_SRC_PRESSURE, RP_DST_WIDTH, -60); route(0, RP_SRC_PRESET, RP_DST_PAN, 100);
  route(0, RP_SRC_RANDOM, RP_DST_PAN, -100);
  static const rp_song_row SONG[] = { { 0, 4, 0x00, 0 }, { 1, 2, 0x04, 0 }, { 0, 2, 0xC0, 0 }, { 2, 8, 0x00, 0 }, { 16, 4, 0x11, 0 }, { 0, 1, 0xFE, 1 }, { 4, 2, 0, 0 } };
  memcpy(RP.song, SONG, sizeof SONG); RP.song_len = 7;
  RP.mute = 0x20;
  for (int f = 0; f < RP_FX_COUNT; f++) RP.fx[f] = RP_FX_PARAM[f].def;
  RP.bpm = 112.0f; RP.keys.arp_octaves = 1; RP.keys.arp_gate = 50; RP.keys.arp_rate = 3;   /* rp_core_init set these before ADR 0026 */
}
