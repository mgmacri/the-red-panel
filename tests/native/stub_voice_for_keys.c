/* SPDX-License-Identifier: GPL-3.0-or-later
 * Test stub of the voices (and of RP / ST) for the keyboard tests: logs every call with the frame it happened at. */
#include "stub_voice_for_keys.h"
rp_project RP; rp_status ST; float RP_SR = 48000.0f;
kev  kev_log[KEV_MAX]; int kev_n; uint32_t kev_clock;
static void add(int type, int track, int note, float vel, int slide)
{
  if (kev_n < KEV_MAX) { kev e = { type, track, note, slide, vel, kev_clock }; kev_log[kev_n++] = e; }
}
uint32_t rp_voice_frames(void) { return kev_clock; }
void rp_voice_note_on(int track, int note, float vel, const float *locks, int slide) { add(KEV_ON, track, note, vel, slide); }
void rp_voice_note_off(int track, int note) { add(KEV_OFF, track, note, 0, 0); }
void rp_voice_all_off(int track) { add(KEV_ALL_OFF, track, -1, 0, 0); }
