/* SPDX-License-Identifier: GPL-3.0-or-later
 * PLATFORM's stub of rp_keys.c and rp_seq.c: keys go straight to the voices; the "sequencer" plays the trigs of the open
 * pattern as plain 16ths at the project's tempo (no conditions, locks, swing, song) – enough for PLAY and the metronome. */
#include "rp.h"

void rp_keys_init(float sr) { (void)sr; }
void rp_keys_cmd(const rp_cmd *c)
{
  if (c->type == RP_CMD_NOTE_ON) rp_voice_note_on(c->track, c->a, c->f, 0, 0);
  else if (c->type == RP_CMD_NOTE_OFF && !RP.keys.hold) rp_voice_note_off(c->track, c->a);
}
int  rp_keys_run(int frames, float bpm) { (void)bpm; return frames; }

static float to_tick;      /* frames until the next 1/24-step tick */
static int   cur;
const char *rp_cond_name(int cond) { (void)cond; return "-"; }
void  rp_seq_init(float sr) { (void)sr; to_tick = 0.0f; cur = 0; }
float rp_seq_bpm(void) { return RP.bpm >= 30.0f && RP.bpm <= 300.0f ? RP.bpm : 120.0f; }
static void stop(void) { ST.playing = 0; for (int t = 0; t < RP_TRACKS; t++) ST.step[t] = -1; }
void  rp_seq_cmd(const rp_cmd *c)
{
  switch (c->type) {
  case RP_CMD_PLAY: ST.playing = 1; if (!c->a) ST.tick = -1; to_tick = 0.0f; break;
  case RP_CMD_STOP: stop(); break;
  case RP_CMD_PATTERN: if (c->a < RP_PATTERNS) { cur = c->a; ST.pattern = cur; ST.cued = -1; } break;
  case RP_CMD_FILL: ST.fill = c->a ? 1 : 0; break;
  case RP_CMD_PREVIEW: rp_voice_note_on(c->track, c->a, c->f, 0, 0); rp_voice_note_off(c->track, c->a); break;
  default: break;
  }
}
float rp_seq_beat_phase(void) { return ST.playing && ST.tick >= 0 ? (float)ST.tick / 96.0f : -1.0f; }   /* 1x only */
void  rp_seq_block(int frames) { (void)frames; ST.bpm = rp_seq_bpm(); }
int   rp_seq_run(int frames)
{
  if (!ST.playing) return frames;
  if (to_tick < 1.0f) {
    const rp_pattern *p = &RP.pat[cur];
    ST.tick++;
    if (ST.tick >= p->length * 24) ST.tick = 0;
    for (int t = 0; t < RP_TRACKS; t++) {
      int s = ST.tick / 24; ST.step[t] = s;
      const rp_step *e = &p->seq[t].step[s % RP_STEPS];
      if (ST.tick % 24 == 0 && (e->flags & RP_ST_TRIG) && !rp_track_muted(t)) rp_voice_note_on(t, e->note, (float)e->vel / 127.0f, 0, 0);
      if (ST.tick % 24 == 12) rp_voice_note_off(t, -1);
    }
    to_tick += RP_SR * 60.0f / (rp_seq_bpm() * 96.0f);
  }
  int n = (int)to_tick; if (n < 1) n = 1; if (n > frames) n = frames;
  to_tick -= (float)n;
  return n;
}
