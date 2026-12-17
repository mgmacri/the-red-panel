/* SPDX-License-Identifier: GPL-3.0-or-later
 * Test stub for the sequencer tests: the voice (logs every call with the frame it came on), the host transport,
 * the factory kit. Checks every argument the sequencer hands to the voice. */
#include "rp.h"
/* (the tests declare these too) */
enum { SQ_OFF, SQ_ON, SQ_LOCKS };
typedef struct { long frame; int type, track, note, slide, has, nlocks; float vel, lsum; } sq_ev;
#define SQ_MAX (1 << 20)

sq_ev  sq_log[SQ_MAX];
int    sq_n;
long   sq_frame;
int    sq_bad;
float  sq_last_locks[RP_TRACKS][RP_P_COUNT];
vibe_transport_info sq_tr;

static void put(int type, int track, int note, float vel, int slide, const float *locks)
{
  if (track < 0 || track >= RP_TRACKS || note < 0 || note > 127 || !(vel >= 0.0f && vel <= 1.0f)) sq_bad++;
  int nl = 0; float sum = 0;
  if (locks) for (int i = 0; i < RP_P_COUNT; i++) {
    if (!(locks[i] <= 1.0f)) sq_bad++;
    if (locks[i] >= 0.0f) { nl++; sum += locks[i] * (float)(i + 1); }
    if (track >= 0 && track < RP_TRACKS) sq_last_locks[track][i] = locks[i];
  }
  if (sq_n < SQ_MAX) { sq_ev e = { sq_frame, type, track, note, slide, locks != 0, nl, vel, sum }; sq_log[sq_n++] = e; }
}
void rp_voice_note_on(int track, int note, float vel, const float *locks, int slide) { put(SQ_ON, track, note, vel, slide, locks); }
void rp_voice_note_off(int track, int note) { put(SQ_OFF, track, note, 0, 0, 0); }
void rp_voice_set_locks(int track, const float *locks) { put(SQ_LOCKS, track, 0, 0, 0, locks); }
const vibe_transport_info *vibe_transport(void) { return &sq_tr; }
void rp_factory_kit(rp_sound kit[RP_TRACKS])
{
  for (int t = 0; t < RP_TRACKS; t++) { memset(&kit[t], 0, sizeof kit[t]); kit[t].p[RP_LEVEL] = 0.1f * (float)(t + 1); kit[t].name[0] = (char)('A' + t); }
}
void rp_factory_blank(rp_pattern *p)                 /* the empty pattern rp_edit.c's rp_pattern_init asks for (ADR 0026) */
{
  rp_factory_kit(p->sound);
  p->length = 16; p->swing = 50; p->scale = 4; p->bpm = 108.0f;
  for (int t = 0; t < RP_TRACKS; t++) { p->seq[t].length = 16; p->seq[t].scale = 4; }
}
void rp_factory_load(void)                           /* the test project: every pattern empty, 112 bpm (as before ADR 0026) */
{
  for (int i = 0; i < RP_PATTERNS; i++) rp_pattern_init(&RP.pat[i]);
  RP.bpm = 112.0f; RP.keys.arp_octaves = 1; RP.keys.arp_gate = 50; RP.keys.arp_rate = 3;
}
