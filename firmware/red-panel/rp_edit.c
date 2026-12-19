/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_edit.c: editing the project (control flow).
 *
 * What it models: the editing gestures of a step sequencer in the Elektron tradition – trigs on and off, parameter
 * locks, clear, rotate, copy / paste of a step, a track, a pattern, live recording, the song list.
 *
 * How: everything works on RP.pat[ST.pattern] (the one current pattern). The audio flow reads RP while we write, byte
 * by byte, so the ORDER of writes matters in a few places: a lock lane's values are in place before its parameter is
 * announced, and a lane is announced free before its values go. Nothing here is ever a multi-byte invariant the
 * sequencer depends on – it clamps whatever it reads.
 *
 * Parameter locks live in 8 lanes per track: a lane is claimed for a parameter when its first lock is set and freed
 * when its last lock goes. A lock value is one byte: 0 = none, 1..255 = (v - 1) / 254.
 */
#include "rp_factory.h"

#define LANE_FREE 0xFF

static uint8_t last_note[RP_TRACKS] = { 60, 60, 60, 60, 60, 60, 60, 60 };   /* a new trig takes the note entered last */
static uint32_t edits;                /* edits since the last rp_edit_clean (a count: the autosave sees one that arrives while it writes) */

static struct { rp_step st; uint8_t prm[RP_LOCK_LANES], val[RP_LOCK_LANES]; uint8_t n, valid; } clip_step;
static struct { rp_track_seq seq; rp_sound snd; uint8_t valid; } clip_track;
static struct { rp_pattern pat; uint8_t valid; } clip_pat;

static int ok(int track, int step) { return track >= 0 && track < RP_TRACKS && step >= 0 && step < RP_STEPS; }
static rp_track_seq *seq_of(int track) { return &rp_pat()->seq[track]; }

/* Bulk edits (paste, rotate, clear) are many multi-byte writes the sequencer must never see half done (review A6):
   a per-track generation, a seqlock – odd while the track is written; rp_seq.c copies what it reads and drops the copy
   when the generation was odd or moved. The data is copied in whole 32-bit words, so the voice (which reads the sound
   directly) sees each float either old or new, never mixed bytes (the SDK's memcpy is byte-wise). */
static volatile uint32_t gen[RP_TRACKS];
uint32_t rp_edit_gen(int track) { return track >= 0 && track < RP_TRACKS ? gen[track] : 0u; }
static void bulk_begin(int t) { gen[t]++; VIBE_RELEASE(); }      /* odd before the first data store */
static void bulk_end(int t) { VIBE_RELEASE(); gen[t]++; }        /* the data before the even value */
typedef uint32_t __attribute__((may_alias)) word_t;                 /* reads floats / bytes as words: no aliasing UB */
static void copy_words(void *dst, const void *src, size_t n)
{
  volatile word_t *d = (volatile word_t *)dst;
  const word_t *s = (const word_t *)src;
  for (size_t i = 0; i < n / 4; i++) d[i] = s[i];
}
_Static_assert(sizeof(rp_sound) % 4 == 0 && sizeof(rp_track_seq) % 4 == 0 && sizeof(rp_pattern) % 4 == 0, "word copies");

static uint32_t changes;              /* content changes, never reset (rp_edit_changes: the UNSAVED mark, ADR 0028) */
void rp_edit_touch_view(void) { if (++edits > 0x3FFFFFFFu) edits = 1; }
void rp_edit_touch_global(void) { rp_edit_touch_view(); changes++; }
uint32_t rp_edit_changes(void) { return changes; }
void rp_edit_touch(void) { rp_pat()->used = 1; rp_edit_touch_global(); }
int  rp_edit_dirty(void) { return (int)edits; }
void rp_edit_clean(void) { edits = 0; }

void rp_pattern_init(rp_pattern *p)
{
  memset(p, 0, sizeof *p);
  rp_factory_blank(p);                 /* lengths, speed, swing, tempo and the kit: data/factory/blank.txt (ADR 0026) */
  for (int t = 0; t < RP_TRACKS; t++) memset(p->seq[t].lock_param, LANE_FREE, RP_LOCK_LANES);
}

/* ---- lock lanes --------------------------------------------------------------------------------------------------- */
static int lane_find(const rp_track_seq *q, int param)
{
  for (int k = 0; k < RP_LOCK_LANES; k++) if (q->lock_param[k] == param) return k;
  return -1;
}
static void lane_gc(rp_track_seq *q, int k)          /* the lane's last lock went: free it */
{
  for (int s = 0; s < RP_STEPS; s++) if (q->lock_val[k][s]) return;
  q->lock_param[k] = LANE_FREE;
}
static int step_locks(const rp_track_seq *q, int step)
{
  for (int k = 0; k < RP_LOCK_LANES; k++) if (q->lock_param[k] < RP_P_COUNT && q->lock_val[k][step]) return 1;
  return 0;
}
static void locks_drop(rp_track_seq *q, int step)    /* all of a step's locks */
{
  for (int k = 0; k < RP_LOCK_LANES; k++) {
    if (q->lock_param[k] == LANE_FREE) continue;
    q->lock_val[k][step] = 0;
    lane_gc(q, k);
  }
}

int rp_edit_lock_set(int track, int step, int param, float v)
{
  if (!ok(track, step) || param < 0 || param >= RP_P_COUNT) return 0;
  rp_track_seq *q = seq_of(track);
  int k = lane_find(q, param);
  if (!(v >= 0.0f)) v = 0.0f;
  if (v > 1.0f) v = 1.0f;
  if (k < 0) {
    k = lane_find(q, LANE_FREE);
    if (k < 0) return 0;
    memset(q->lock_val[k], 0, RP_STEPS);             /* the values first, then the parameter (the audio flow reads) */
    q->lock_val[k][step] = (uint8_t)(1 + (int)(v * 254.0f + 0.5f));
    VIBE_RELEASE();
    q->lock_param[k] = (uint8_t)param;
  } else q->lock_val[k][step] = (uint8_t)(1 + (int)(v * 254.0f + 0.5f));
  if (!(q->step[step].flags & (RP_ST_TRIG | RP_ST_LOCK))) q->step[step].flags |= RP_ST_LOCK;
  rp_edit_touch();
  return 1;
}

void rp_edit_lock_clear(int track, int step, int param)
{
  if (!ok(track, step) || param >= RP_P_COUNT) return;
  rp_track_seq *q = seq_of(track);
  if (param < 0) locks_drop(q, step);
  else {
    int k = lane_find(q, param);
    if (k < 0) return;
    q->lock_val[k][step] = 0;
    lane_gc(q, k);
  }
  /* a lock trig that locks nothing any more is no trig */
  if (!(q->step[step].flags & RP_ST_TRIG) && !step_locks(q, step)) q->step[step].flags &= (uint8_t)~RP_ST_LOCK;
  rp_edit_touch();
}

float rp_edit_lock_get(int track, int step, int param)
{
  if (!ok(track, step) || param < 0 || param >= RP_P_COUNT) return -1.0f;
  const rp_track_seq *q = seq_of(track);
  int k = lane_find(q, param);
  if (k < 0 || !q->lock_val[k][step]) return -1.0f;
  return (float)(q->lock_val[k][step] - 1) * (1.0f / 254.0f);
}

int rp_edit_step_has_locks(int track, int step) { return ok(track, step) ? step_locks(seq_of(track), step) : 0; }

/* ---- steps ---------------------------------------------------------------------------------------------------------- */
static void step_wipe(rp_track_seq *q, int step)
{
  q->step[step].flags = 0;                           /* silent first, then the rest */
  VIBE_RELEASE();
  memset(&q->step[step], 0, sizeof(rp_step));
  locks_drop(q, step);
}

void rp_edit_step_clear(int track, int step)
{
  if (!ok(track, step)) return;
  step_wipe(seq_of(track), step);
  rp_edit_touch();
}

int rp_edit_step_toggle(int track, int step)
{
  if (!ok(track, step)) return 0;
  rp_track_seq *q = seq_of(track);
  if (q->step[step].flags & (RP_ST_TRIG | RP_ST_LOCK)) step_wipe(q, step);    /* a trig's locks go with it */
  else {
    rp_step st = { 0, last_note[track], 100, 4, 0, RP_C_NONE, 0, 0 };
    q->step[step] = st;                              /* the note is in place before the trig is switched on */
    VIBE_RELEASE();
    q->step[step].flags = RP_ST_TRIG;
  }
  rp_edit_touch();
  return q->step[step].flags;
}

static void track_wipe(rp_track_seq *q)
{
  for (int s = 0; s < RP_STEPS; s++) q->step[s].flags = 0;
  memset(q->step, 0, sizeof q->step);
  memset(q->lock_param, LANE_FREE, RP_LOCK_LANES);
  memset(q->lock_val, 0, sizeof q->lock_val);
}

void rp_edit_track_clear(int track)
{
  if (track < 0 || track >= RP_TRACKS) return;
  bulk_begin(track); track_wipe(seq_of(track)); bulk_end(track);
  rp_edit_touch();
}

void rp_edit_pattern_clear(void)
{
  for (int t = 0; t < RP_TRACKS; t++) { bulk_begin(t); track_wipe(seq_of(t)); bulk_end(t); }
  rp_edit_touch();
}

void rp_edit_track_shift(int track, int dir)
{
  if (track < 0 || track >= RP_TRACKS || !dir) return;
  rp_pattern *p = rp_pat();
  rp_track_seq *q = &p->seq[track];
  int n = p->per_track ? q->length : p->length;
  if (n > RP_STEPS) n = RP_STEPS;
  if (n < 2) return;
  bulk_begin(track);
  if (dir > 0) {                                     /* right: the last step comes round to the front */
    rp_step last = q->step[n - 1];
    memmove(&q->step[1], &q->step[0], (size_t)(n - 1) * sizeof(rp_step));
    q->step[0] = last;
    for (int k = 0; k < RP_LOCK_LANES; k++) {
      uint8_t lv = q->lock_val[k][n - 1];
      memmove(&q->lock_val[k][1], &q->lock_val[k][0], (size_t)(n - 1));
      q->lock_val[k][0] = lv;
    }
  } else {
    rp_step first = q->step[0];
    memmove(&q->step[0], &q->step[1], (size_t)(n - 1) * sizeof(rp_step));
    q->step[n - 1] = first;
    for (int k = 0; k < RP_LOCK_LANES; k++) {
      uint8_t fv = q->lock_val[k][0];
      memmove(&q->lock_val[k][0], &q->lock_val[k][1], (size_t)(n - 1));
      q->lock_val[k][n - 1] = fv;
    }
  }
  bulk_end(track);
  rp_edit_touch();
}

/* ---- copy / paste --------------------------------------------------------------------------------------------------- */
void rp_edit_copy_step(int track, int step)
{
  if (!ok(track, step)) return;
  const rp_track_seq *q = seq_of(track);
  clip_step.st = q->step[step];
  clip_step.n = 0;
  for (int k = 0; k < RP_LOCK_LANES; k++)
    if (q->lock_param[k] < RP_P_COUNT && q->lock_val[k][step]) {
      clip_step.prm[clip_step.n] = q->lock_param[k];
      clip_step.val[clip_step.n++] = q->lock_val[k][step];
    }
  clip_step.valid = 1;
}

void rp_edit_paste_step(int track, int step)
{
  if (!ok(track, step) || !clip_step.valid) return;
  rp_track_seq *q = seq_of(track);
  step_wipe(q, step);
  for (int i = 0; i < clip_step.n; i++) {            /* a lock that finds no free lane is left out */
    int k = lane_find(q, clip_step.prm[i]);
    if (k < 0) {
      k = lane_find(q, LANE_FREE);
      if (k < 0) continue;
      memset(q->lock_val[k], 0, RP_STEPS);
      q->lock_val[k][step] = clip_step.val[i];
      VIBE_RELEASE();
      q->lock_param[k] = clip_step.prm[i];
    } else q->lock_val[k][step] = clip_step.val[i];
  }
  rp_step st = clip_step.st;
  uint8_t flags = st.flags;
  if (!(flags & RP_ST_TRIG) && !step_locks(q, step)) flags &= (uint8_t)~RP_ST_LOCK;
  st.flags = 0; q->step[step] = st;
  VIBE_RELEASE();
  q->step[step].flags = flags;
  rp_edit_touch();
}

void rp_edit_copy_track(int track)
{
  if (track < 0 || track >= RP_TRACKS) return;
  clip_track.seq = *seq_of(track);
  clip_track.snd = *rp_snd(track);
  clip_track.valid = 1;
}

void rp_edit_paste_track(int track)
{
  if (track < 0 || track >= RP_TRACKS || !clip_track.valid) return;
  bulk_begin(track);
  copy_words(seq_of(track), &clip_track.seq, sizeof clip_track.seq);
  copy_words(rp_snd(track), &clip_track.snd, sizeof clip_track.snd);
  bulk_end(track);
  rp_edit_touch();
}

void rp_edit_copy_pattern(void) { clip_pat.pat = *rp_pat(); clip_pat.valid = 1; }

void rp_edit_paste_pattern(void)
{
  if (!clip_pat.valid) return;
  for (int t = 0; t < RP_TRACKS; t++) bulk_begin(t);
  copy_words(rp_pat(), &clip_pat.pat, sizeof clip_pat.pat);
  for (int t = 0; t < RP_TRACKS; t++) bulk_end(t);
  rp_edit_touch();
}

/* ---- live recording --------------------------------------------------------------------------------------------------- */
/* base ticks per tick for each speed – the same table as rp_seq.c (the clock's unit is 1/6 of a 1x tick) */
static const uint8_t PER[7] = { 48, 24, 12, 8, 6, 4, 3 };

void rp_edit_rec_note(int track, int note, float vel)
{
  if (track < 0 || track >= RP_TRACKS || !ST.playing) return;
  rp_pattern *p = rp_pat();
  rp_track_seq *q = &p->seq[track];
  int tick = ST.tick, ms = p->scale > 6 ? 4 : p->scale;
  int len = p->length, pos;
  if (tick < 0) tick = 0;
  if (p->per_track) {                                /* the track's own ticks: it started over with the master */
    int ts = q->scale > 6 ? 4 : q->scale;
    len = q->length;
    pos = (int)((uint32_t)tick * PER[ms] / PER[ts]);
  } else pos = tick;
  if (len < 1) len = 1;
  if (len > RP_STEPS) len = RP_STEPS;
  pos %= len * 24;
  int step = pos / 24, micro = pos % 24;
  if (micro >= 12) { micro -= 24; step = (step + 1) % len; }   /* nearer to the next step: early on that one */
  if (note < 0) note = 0;
  if (note > 127) note = 127;
  int v = (int)(vel * 127.0f + 0.5f);
  if (!(v >= 1)) v = 1;
  if (v > 127) v = 127;
  rp_step st = q->step[step];
  uint8_t of = st.flags;
  int was = of & RP_ST_TRIG;
  st.flags = 0; st.note = (uint8_t)note; st.vel = (uint8_t)v; st.micro = (int8_t)micro;
  if (!was) { st.len = 4; st.cond = RP_C_NONE; st.retrig = 0; }
  q->step[step] = st;
  VIBE_RELEASE();
  q->step[step].flags = (uint8_t)((was ? of : 0) | RP_ST_TRIG);   /* an old trig keeps its slide / accent */
  last_note[track] = (uint8_t)note;
  rp_edit_touch();
}

/* ---- patterns and the song ---------------------------------------------------------------------------------------------- */
void rp_edit_select_pattern(int pattern, int now)
{
  if (pattern < 0 || pattern >= RP_PATTERNS) return;
  rp_pattern *from = rp_pat(), *to = &RP.pat[pattern];
  if (to != from && !to->used) memcpy(to->sound, from->sound, sizeof to->sound);   /* an empty pattern takes the kit along */
  rp_send(RP_CMD_PATTERN, 0, pattern, now ? 1 : 0, 0.0f);
}

void rp_edit_song_insert(int row)
{
  int n = RP.song_len;
  if (n >= RP_SONG_ROWS) return;
  if (row < 0) row = 0;
  if (row > n) row = n;
  memmove(&RP.song[row + 1], &RP.song[row], (size_t)(n - row) * sizeof(rp_song_row));
  rp_song_row r = { (uint8_t)(ST.pattern < 0 || ST.pattern >= RP_PATTERNS ? 0 : ST.pattern), 1, 0, 0 };
  RP.song[row] = r;
  RP.song_len = (uint8_t)(n + 1);
  rp_send(RP_CMD_SONG_SHIFT, 0, row, 1, 0.0f);       /* the engine's row index moves with the rows */
  rp_edit_touch_global();
}

void rp_edit_song_delete(int row)
{
  int n = RP.song_len;
  if (n > RP_SONG_ROWS) n = RP_SONG_ROWS;
  if (row < 0 || row >= n) return;
  RP.song_len = (uint8_t)(n - 1);                    /* shorter first: the audio flow never sees a row twice */
  memmove(&RP.song[row], &RP.song[row + 1], (size_t)(n - 1 - row) * sizeof(rp_song_row));
  memset(&RP.song[n - 1], 0, sizeof(rp_song_row));
  rp_send(RP_CMD_SONG_SHIFT, 0, row, 0, 0.0f);
  rp_edit_touch_global();
}

/* ---- the whole project (ADR 0028) -----------------------------------------------------------------------------------
   The project-wide edits work on a copy (rp_proj.c's stage); only rp_edit_project_apply writes RP. */
static void notes_wipe(rp_track_seq *q)              /* a copy nobody plays: no ordering needed */
{
  memset(q->step, 0, sizeof q->step);
  memset(q->lock_param, LANE_FREE, RP_LOCK_LANES);
  memset(q->lock_val, 0, sizeof q->lock_val);
}

void rp_edit_project_blank(rp_project *d)
{
  rp_pattern blank;
  rp_pattern_init(&blank);                           /* the empty pattern: data/factory/blank.txt (ADR 0026) */
  for (int i = 0; i < RP_PATTERNS; i++) d->pat[i] = blank;
  memset(d->song, 0, sizeof d->song);
  for (int i = 0; i < RP_SONG_ROWS; i++) d->song[i].repeats = 1;
  d->song_len = 0; d->song_loop = 0; d->song_mode = 0; d->tempo_per_pattern = 0;   /* an empty song: PLAY loops the pattern */
  d->mute = 0; d->solo = 0; d->rec = 0;
  d->bpm = blank.bpm;                                /* the empty pattern's tempo is the blank project's */
}

void rp_edit_project_clear_notes(rp_project *d)
{
  for (int i = 0; i < RP_PATTERNS; i++)
    for (int t = 0; t < RP_TRACKS; t++) notes_wipe(&d->pat[i].seq[t]);
  memset(d->song, 0, sizeof d->song);                /* a song of empty patterns would play silence: it goes too */
  for (int i = 0; i < RP_SONG_ROWS; i++) d->song[i].repeats = 1;
  d->song_len = 0; d->song_mode = 0;
}

void rp_edit_project_clear_kits(rp_project *d)
{
  rp_sound kit[RP_TRACKS];
  rp_factory_kit(kit);                               /* the empty pattern's kit (blank.txt), by name from the library */
  for (int i = 0; i < RP_PATTERNS; i++) memcpy(d->pat[i].sound, kit, sizeof kit);
}

void rp_edit_project_apply(const rp_project *src)
{
  uint8_t motion = RP.keys.motion, midi = RP.keys.midi_mode;
  for (int t = 0; t < RP_TRACKS; t++) bulk_begin(t);  /* the sequencer drops what it reads until the copy is whole */
  RP.song_len = 0;                                   /* the song shrinks first: no row is read half written */
  VIBE_RELEASE();
  for (int i = 0; i < RP_PATTERNS; i++) copy_words(&RP.pat[i], &src->pat[i], sizeof(rp_pattern));
  copy_words(RP.song, src->song, sizeof RP.song);
  RP.song_loop = src->song_loop; RP.song_mode = src->song_mode; RP.tempo_per_pattern = src->tempo_per_pattern;
  RP.mute = src->mute; RP.solo = src->solo; RP.rec = 0; RP.metronome = src->metronome;
  RP.bpm = src->bpm;
  for (int f = 0; f < RP_FX_COUNT; f++) RP.fx[f] = src->fx[f];
  RP.keys = src->keys;
  RP.keys.motion = motion; RP.keys.midi_mode = midi;  /* the player's own setup, not the project's (ADR 0028) */
  VIBE_RELEASE();
  RP.song_len = src->song_len > RP_SONG_ROWS ? RP_SONG_ROWS : src->song_len;
  for (int t = 0; t < RP_TRACKS; t++) bulk_end(t);
  rp_edit_touch_global();
}
