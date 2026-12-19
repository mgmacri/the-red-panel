/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ private build only: a plain stand-in for rp_edit.c (SEQ's), implementing the rp.h editing API as the pages
 * expect it to behave. Drop this file from the build once the real rp_edit.c exists. */
#include "rp.h"

static int dirty;
static int last_note[RP_TRACKS];
static rp_step      clip_step;  static uint8_t clip_lock[RP_LOCK_LANES], clip_lock_param[RP_LOCK_LANES];
static rp_track_seq clip_seq;   static rp_sound clip_snd; static int have_track;
static rp_pattern   clip_pat;   static int have_pat;

void rp_pattern_init(rp_pattern *p)
{
  memset(p, 0, sizeof *p);
  rp_factory_kit(p->sound);
  for (int t = 0; t < RP_TRACKS; t++) { memset(p->seq[t].lock_param, 0xFF, RP_LOCK_LANES); p->seq[t].length = 16; p->seq[t].scale = 4; }
  p->length = 16; p->swing = 50; p->scale = 4; p->bpm = 112.0f;
}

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

int rp_edit_step_toggle(int track, int step)
{
  rp_step *s = &rp_pat()->seq[track].step[step];
  if (s->flags & RP_ST_TRIG) s->flags &= (uint8_t)~RP_ST_TRIG;
  else {
    s->flags = (uint8_t)((s->flags | RP_ST_TRIG) & ~RP_ST_LOCK);
    if (!s->vel) { s->note = (uint8_t)(last_note[track] ? last_note[track] : 60); s->vel = 100; s->len = 4; }
  }
  last_note[track] = s->note;
  return s->flags;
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
  if (!(q->step[step].flags & RP_ST_TRIG)) q->step[step].flags |= RP_ST_LOCK;
  return 1;
}
float rp_edit_lock_get(int track, int step, int param)
{
  rp_track_seq *q = &rp_pat()->seq[track]; int l = lane_of(q, param, 0);
  if (l < 0 || !q->lock_val[l][step]) return -1.0f;
  return (float)(q->lock_val[l][step] - 1) / 254.0f;
}
void rp_edit_lock_clear(int track, int step, int param)
{
  rp_track_seq *q = &rp_pat()->seq[track];
  for (int l = 0; l < RP_LOCK_LANES; l++) {
    if (param >= 0 && q->lock_param[l] != param) continue;
    q->lock_val[l][step] = 0;
    int any = 0; for (int s = 0; s < RP_STEPS; s++) any |= q->lock_val[l][s];
    if (!any) q->lock_param[l] = 0xFF;
  }
}
int rp_edit_step_has_locks(int track, int step)
{
  const rp_track_seq *q = &rp_pat()->seq[track];
  for (int l = 0; l < RP_LOCK_LANES; l++) if (q->lock_param[l] != 0xFF && q->lock_val[l][step]) return 1;
  return 0;
}
void rp_edit_step_clear(int track, int step) { rp_edit_lock_clear(track, step, -1); memset(&rp_pat()->seq[track].step[step], 0, sizeof(rp_step)); }
void rp_edit_track_clear(int track)
{
  rp_track_seq *q = &rp_pat()->seq[track]; int len = q->length, sc = q->scale;
  memset(q, 0, sizeof *q); memset(q->lock_param, 0xFF, RP_LOCK_LANES); q->length = (uint8_t)len; q->scale = (uint8_t)sc;
}
void rp_edit_pattern_clear(void) { for (int t = 0; t < RP_TRACKS; t++) rp_edit_track_clear(t); }
void rp_edit_track_shift(int track, int dir) { (void)track; (void)dir; }
void rp_edit_copy_step(int track, int step)
{
  rp_track_seq *q = &rp_pat()->seq[track];
  clip_step = q->step[step];
  for (int l = 0; l < RP_LOCK_LANES; l++) { clip_lock[l] = q->lock_val[l][step]; clip_lock_param[l] = q->lock_param[l]; }
}
void rp_edit_paste_step(int track, int step)
{
  rp_track_seq *q = &rp_pat()->seq[track];
  q->step[step] = clip_step;
  rp_edit_lock_clear(track, step, -1);
  for (int l = 0; l < RP_LOCK_LANES; l++) if (clip_lock[l] && clip_lock_param[l] != 0xFF) rp_edit_lock_set(track, step, clip_lock_param[l], (float)(clip_lock[l] - 1) / 254.0f);
}
void rp_edit_copy_track(int track) { clip_seq = rp_pat()->seq[track]; clip_snd = rp_pat()->sound[track]; have_track = 1; }
void rp_edit_paste_track(int track) { if (have_track) { rp_pat()->seq[track] = clip_seq; rp_pat()->sound[track] = clip_snd; } }
void rp_edit_copy_pattern(void) { clip_pat = *rp_pat(); have_pat = 1; }
void rp_edit_paste_pattern(void) { if (have_pat) *rp_pat() = clip_pat; }
void rp_edit_rec_note(int track, int note, float vel) { (void)track; (void)note; (void)vel; }
void rp_edit_song_insert(int row)
{
  if (RP.song_len >= RP_SONG_ROWS || row < 0 || row > RP.song_len) return;
  memmove(&RP.song[row + 1], &RP.song[row], (size_t)(RP.song_len - row) * sizeof(rp_song_row));
  RP.song[row].pattern = (uint8_t)ST.pattern; RP.song[row].repeats = 1; RP.song[row].mutes = 0; RP.song[row].flags = 0;
  RP.song_len++;
}
void rp_edit_song_delete(int row)
{
  if (row < 0 || row >= RP.song_len) return;
  memmove(&RP.song[row], &RP.song[row + 1], (size_t)(RP.song_len - row - 1) * sizeof(rp_song_row));
  RP.song_len--;
}
