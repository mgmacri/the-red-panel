/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_seq.c: the sequencer engine (audio flow).
 *
 * What it models: a step sequencer in the tradition of the Swedish drum computers (Elektron Digitakt is the
 * inspiration, nothing is copied): 8 tracks x 64 steps, trigs with note / velocity / length, trigless "lock" trigs,
 * parameter locks, slide, accent, micro timing, retrigs, trig conditions, swing, per-track length + speed (polymeter),
 * cued / direct pattern changes and a song mode (rows of pattern x repeats x mutes).
 *
 * How:
 *  - ONE clock. Its unit is the BASE TICK = 1/6 of a tick of a 1x step (24 ticks per step, so 144 base ticks per 1/16
 *    note, 576 per quarter). Every speed of the scale table is a whole number of base ticks per tick (PER[]), so all
 *    tracks, whatever their speed, land on the same grid and nothing ever rounds. Swing, micro timing, note lengths and
 *    retrigs are all counted in base ticks.
 *  - The clock is a fractional countdown in frames (double): `rem` = frames until the next base tick. A tick fires at
 *    the frame nearest to its exact time, the remainder is carried, so the tempo is exact over hours.
 *  - rp_seq_run(frames) LOOKS AHEAD: it runs the logic of every base tick that falls inside the `frames` it was
 *    offered, and only returns early (splitting the caller's chunk) when a tick really produced voice calls. Those
 *    calls wait in a small queue and are made at the top of the next call – exactly on their frame. So the chunks
 *    stay 32 frames long except where a note starts or ends (CPU), and the result does not depend on block sizes.
 *    CONTRACT: the clock advances by the value rp_seq_run returns – the caller renders exactly that many frames.
 *  - With the host playing (vibe_transport()->has && ->playing) the position is DERIVED from its beat: rp_seq_block
 *    compares once per block, slaves the phase for small errors (a MIDI clock's wobble) and relocates on a jump or loop.
 *  - RP is read field by field, every time, and everything read is clamped: the control flow edits while this plays.
 *
 * CPU: per base tick (2304 per second at 240 bpm) 8 tracks x 2 candidate steps x a few compares; no maths beyond one
 * double division per tick. Voice calls only where trigs are.
 */
#include "rp.h"

#define TPS         24                 /* ticks per step */
#define BASE_PER_QN 576.0              /* base ticks per quarter note: 4 steps x 24 ticks x 6 */
#define PREVIEW_LEN 144                /* a preview lasts one 1x step */
#define QN          64

/* base ticks per tick for the scale table of rp.h: 1/8x 1/4x 1/2x 3/4x 1x 3/2x 2x */
static const uint8_t PER[7] = { 48, 24, 12, 8, 6, 4, 3 };

/* RETRIG: rp_step.retrig 1..8 picks the spacing of the repeats, in ticks of the track (24 = one step).
   1/8  1/8T  1/16  1/16T  1/32  1/32T  1/64  1/64T  – the repeats run for the length of the note. */
const uint8_t RETRIG_DIV[8] = { 48, 32, 24, 16, 12, 8, 6, 4 };
static const char *const RETRIG_NAME[9] = { "OFF", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64", "1/64T" };
const char *rp_retrig_name(int r) { return RETRIG_NAME[r < 0 || r > 8 ? 0 : r]; }

static const uint8_t PCT[21] = { 1, 2, 4, 6, 9, 13, 19, 25, 33, 41, 50, 59, 67, 75, 81, 87, 91, 94, 96, 98, 99 };
static const char *const COND_NAME[RP_C_COUNT] = {
  "-", "FILL", "!FILL", "PRE", "!PRE", "NEI", "!NEI", "1ST", "!1ST",
  "1%", "2%", "4%", "6%", "9%", "13%", "19%", "25%", "33%", "41%", "50%", "59%",
  "67%", "75%", "81%", "87%", "91%", "94%", "96%", "98%", "99%",
  "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "1:5", "2:5", "3:5", "4:5", "5:5",
  "1:6", "2:6", "3:6", "4:6", "5:6", "6:6", "1:7", "2:7", "3:7", "4:7", "5:7", "6:7", "7:7",
  "1:8", "2:8", "3:8", "4:8", "5:8", "6:8", "7:8", "8:8"
};
const char *rp_cond_name(int cond) { return COND_NAME[cond < 0 || cond >= RP_C_COUNT ? 0 : cond]; }

enum { EV_OFF, EV_ON, EV_LOCKS };
typedef struct { uint8_t type, track, note, slide, has; float vel; } seq_ev;

static struct {
  double   sr;
  double   rem;                    /* frames until the next base tick (relative to the caller's current frame) */
  int      clock;                  /* the countdown is valid (playing, or a note still waits for its note off) */
  int      playing;
  int      direct;                 /* 1 = voice calls are made at once (commands), 0 = queued for the tick's frame */
  int64_t  abs_next;               /* host follow: the song position (base ticks) of the next tick to run */
  uint32_t mpos;                   /* master position in the pattern, base ticks */
  uint32_t tpos[RP_TRACKS];        /* each track's position in its own loop, base ticks */
  uint32_t loops[RP_TRACKS];       /* how often the track has started over since the pattern began (A:B, 1ST) */
  uint8_t  lastc[RP_TRACKS];       /* the track's most recently evaluated condition (PRE, NEI) */
  int      in_song, s_row, s_rep, jump, cued, fill;
  /* the note each track's sequencer holds */
  int16_t  on_note[RP_TRACKS];     /* -1 = none */
  int32_t  off_in[RP_TRACKS];      /* base ticks until its note off, 0 = INF */
  int32_t  rt_in[RP_TRACKS], rt_iv[RP_TRACKS];   /* retrig: countdown + interval (0 = off), base ticks */
  float    vel[RP_TRACKS];
  uint8_t  has[RP_TRACKS];         /* locks[t] holds at least one lock */
  uint8_t  pv[RP_TRACKS];          /* the held note is a preview (mutes do not cut it) */
  float    locks[RP_TRACKS][RP_P_COUNT];   /* the locks in force per track, as handed to the voice */
  /* the host */
  int      h_play, h_was;
  float    h_bpm;
  double   h_beat;
  int      h_loop;                 /* the host loops: h_ls .. h_le (base ticks); h_lec = the first tick at / past h_le */
  double   h_ls, h_le;
  int64_t  h_lec;
  int64_t  qticks;                 /* base ticks since PLAY from the top (host: its song position) – the metronome */
  /* step 1 with a negative micro timing: ep[t] = pattern + 1 whose step 1 already fired early for the track's next
     round (0 = none). At a round's first tick a step 1 that did not fire early fires late, clamped to that tick. */
  uint8_t  ep[RP_TRACKS];
  float    bpm;
  uint32_t rng;
  seq_ev   q[QN];
  float    ql[QN][RP_P_COUNT];     /* each queued event's own locks (a later step on the same tick must not change them) */
  int      qn;
  int      blk_total, blk_adv;     /* frames of this block / frames handed out in it (resync if a caller rendered less) */
} S;

/* a PRNG of our own, so the probabilities do not depend on who else draws from vd_rand – and tests can seed it */
void rp_seq_seed(uint32_t seed) { S.rng = seed ? seed : 0x9E3779B9u; }
static uint32_t rnd(void) { uint32_t x = S.rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return S.rng = x; }

/* ---- reading the project, always clamped ---------------------------------------------------------------------- */
static const rp_pattern *cur(void) { int p = ST.pattern; return &RP.pat[p < 0 || p >= RP_PATTERNS ? 0 : p]; }
static uint32_t per_of(int scale) { return PER[scale < 0 || scale > 6 ? 4 : scale]; }
static uint32_t len_of(int len) { return (uint32_t)(len < 1 ? 1 : (len > RP_STEPS ? RP_STEPS : len)); }
static uint32_t mlen_of(const rp_pattern *p) { return len_of(p->length) * TPS * per_of(p->scale); }
static int song_len(void) { int n = RP.song_len; return n > RP_SONG_ROWS ? RP_SONG_ROWS : n; }
static int row_pat(int row) { int p = RP.song[row].pattern; return p >= RP_PATTERNS ? RP_PATTERNS - 1 : p; }
static int row_reps(int row) { int r = RP.song[row].repeats; return r < 1 ? 1 : (r > 64 ? 64 : r); }

static int muted(int t)
{
  if (rp_track_muted(t)) return 1;
  return S.in_song && S.s_row >= 0 && S.s_row < RP_SONG_ROWS && ((RP.song[S.s_row].mutes >> t) & 1);
}

static float tempo(void)
{
  float b;
  if (S.h_play && S.h_bpm > 0.0f) b = S.h_bpm;
  else if (RP.tempo_per_pattern) b = cur()->bpm;
  else b = RP.bpm;
  if (!(b >= 20.0f)) b = 20.0f;    /* also catches NaN */
  if (b > 400.0f) b = 400.0f;
  return b;
}
static double ticklen(void) { S.bpm = tempo(); return S.sr * 60.0 / ((double)S.bpm * BASE_PER_QN); }

/* ---- voice calls: at once or queued for the tick's frame ------------------------------------------------------- */
static void call(const seq_ev *e, const float *lk)
{
  int t = e->track;
  if (e->type == EV_OFF) rp_voice_note_off(t, e->note);
  else if (e->type == EV_ON) rp_voice_note_on(t, e->note, e->vel, e->has ? lk : 0, e->slide);
  else rp_voice_set_locks(t, e->has ? lk : 0);
}
static void ev(int type, int t, int note, float vel, int slide, int has)
{
  seq_ev e = { (uint8_t)type, (uint8_t)t, (uint8_t)note, (uint8_t)slide, (uint8_t)has, vel };
  if (S.direct) call(&e, S.locks[t]);
  else if (S.qn < QN) {
    if (has && type != EV_OFF) memcpy(S.ql[S.qn], S.locks[t], sizeof S.ql[0]);
    S.q[S.qn++] = e;
  }
}
static void flush(void) { for (int i = 0; i < S.qn; i++) call(&S.q[i], S.ql[i]); S.qn = 0; }
/* a trig of track t on a tick that already struck t (step c nudged late, step c + 1 early, or a retrig): the earlier
   strike would last zero frames (on, off, on on one frame) – only the later one plays (review A8) */
static void unstrike(int t)
{
  int j = 0;
  for (int i = 0; i < S.qn; i++) {
    if (S.q[i].track == t && S.q[i].type == EV_ON) continue;
    if (j != i) { S.q[j] = S.q[i]; memcpy(S.ql[j], S.ql[i], sizeof S.ql[0]); }
    j++;
  }
  S.qn = j;
}

static void note_end(int t)
{
  if (S.on_note[t] >= 0) ev(EV_OFF, t, S.on_note[t], 0.0f, 0, 0);
  S.on_note[t] = -1; S.off_in[t] = 0; S.rt_iv[t] = 0; S.pv[t] = 0;
}
static void release_all(void) { for (int t = 0; t < RP_TRACKS; t++) note_end(t); }

static int build_locks(const rp_track_seq *q, int s, float *l)
{
  int has = 0;
  for (int i = 0; i < RP_P_COUNT; i++) l[i] = -1.0f;
  if (s < 0 || s >= RP_STEPS) return 0;
  for (int k = 0; k < RP_LOCK_LANES; k++) {
    int prm = q->lock_param[k], v = q->lock_val[k][s];
    if (prm < RP_P_COUNT && v) { l[prm] = (float)(v - 1) * (1.0f / 254.0f); has = 1; }
  }
  return has;
}

static void publish(void)
{
  ST.playing = S.playing;
  ST.cued = S.cued;
  ST.song_row = S.in_song ? S.s_row : -1;
  ST.song_rep = S.in_song ? S.s_rep : 0;
  ST.fill = S.fill;
  ST.bpm = S.bpm;
  ST.tick = (int32_t)(S.mpos / per_of(cur()->scale));
  if (!S.playing) for (int t = 0; t < RP_TRACKS; t++) ST.step[t] = -1;
}

static void counts_reset(void)
{
  for (int t = 0; t < RP_TRACKS; t++) { S.loops[t] = 0; S.lastc[t] = 0; }
}
static void rewind_pos(void)
{
  S.mpos = 0;
  for (int t = 0; t < RP_TRACKS; t++) { S.tpos[t] = 0; S.ep[t] = 0; }
  counts_reset();
}

/* another pattern takes over: notes without an end (INF) would hang if the new pattern never trigs their track */
static void switch_pattern(int np)
{
  for (int t = 0; t < RP_TRACKS; t++)
    if (S.on_note[t] >= 0 && S.off_in[t] == 0 && !S.pv[t]) note_end(t);
  ST.pattern = np < 0 ? 0 : (np >= RP_PATTERNS ? RP_PATTERNS - 1 : np);
  counts_reset();
}

/* ---- trig conditions ------------------------------------------------------------------------------------------- */
static int cond_eval(int t, int c, uint32_t loopno)
{
  int r;
  if (c <= RP_C_NONE || c >= RP_C_COUNT) return 1;
  switch (c) {
    case RP_C_FILL:  r = S.fill; break;
    case RP_C_NFILL: r = !S.fill; break;
    /* PRE / NEI look at a result, they are not results themselves (they do not change what the next PRE sees) */
    case RP_C_PRE:   return S.lastc[t];
    case RP_C_NPRE:  return !S.lastc[t];
    case RP_C_NEI:   return t > 0 ? S.lastc[t - 1] : 0;
    case RP_C_NNEI:  return t > 0 ? !S.lastc[t - 1] : 1;
    case RP_C_1ST:   r = loopno == 0; break;
    case RP_C_N1ST:  r = loopno != 0; break;
    default:
      if (c < RP_C_AB) r = (rnd() >> 8) < (uint32_t)PCT[c - RP_C_P1] * 167772u;      /* 2^24 / 100 */
      else {
        uint32_t k = (uint32_t)(c - RP_C_AB), b = 2;
        while (k >= b) { k -= b; b++; }             /* k = A - 1, b = B */
        r = (loopno % b) == k;
      }
  }
  S.lastc[t] = (uint8_t)r;
  return r;
}

/* step s of track t is due now */
static void fire(const rp_track_seq *q, int t, int s, int flags, uint32_t per, uint32_t loopno)
{
  const rp_step *sp = &q->step[s];
  if (!cond_eval(t, sp->cond, loopno)) return;
  if (muted(t)) return;                              /* after the condition: PRE / NEI and the dice do not depend on mutes */
  int has = build_locks(q, s, S.locks[t]);
  S.has[t] = (uint8_t)has;
  if (!(flags & RP_ST_TRIG)) { ev(EV_LOCKS, t, 0, 0.0f, 0, has); return; }
  int note = sp->note, v = sp->vel, len = sp->len, rt = sp->retrig, slide = (flags & RP_ST_SLIDE) != 0;
  if (note > 127) note = 127;
  if (v < 1) v = 1;
  if (v > 127) v = 127;
  float vel = (float)v * (1.0f / 127.0f);
  if (flags & RP_ST_ACCENT) { vel += 0.25f; if (vel > 1.0f) vel = 1.0f; }
  if (!S.direct) unstrike(t);
  if (S.on_note[t] >= 0 && !slide) ev(EV_OFF, t, S.on_note[t], 0.0f, 0, 0);   /* a slide ties: no note off in between */
  ev(EV_ON, t, note, vel, slide, has);
  S.on_note[t] = (int16_t)note; S.vel[t] = vel; S.pv[t] = 0;
  S.off_in[t] = len == 255 ? 0 : (int32_t)((uint32_t)(len < 1 ? 1 : len) * (TPS / 4) * per);
  if (rt >= 1 && rt <= 8) { S.rt_iv[t] = (int32_t)(RETRIG_DIV[rt - 1] * per); S.rt_in[t] = S.rt_iv[t]; }
  else S.rt_iv[t] = 0;
}

/* where step s sounds, in base ticks from its place on the grid (micro timing + swing) */
static int step_off(const rp_step *sp, uint32_t s, uint32_t per, uint32_t swing)
{
  int micro = sp->micro, stepw = (int)(TPS * per);
  if (micro < -23) micro = -23;
  if (micro > 23) micro = 23;
  int off = micro * (int)per;
  if (s & 1) off += (int)((swing * 48u * per + 50u) / 100u);      /* swing: the off-beat 1/16 comes late */
  if (off > stepw - 1) off = stepw - 1;                          /* never past the next step's place */
  return off;
}
static uint32_t swing_of(const rp_pattern *p) { return p->swing < 50 ? 0u : (p->swing > 80 ? 30u : (uint32_t)p->swing - 50u); }

/* does step s fire at `rel` base ticks from its place on the grid? (rel < 0: early, by a negative micro timing)
   Returns 1 when it was due (whether its condition let it sound or not). */
static int step_try(const rp_track_seq *q, int t, uint32_t s, int rel, uint32_t per, uint32_t swing, uint32_t loopno)
{
  const rp_step *sp = &q->step[s];
  int flags = sp->flags;
  if (!(flags & (RP_ST_TRIG | RP_ST_LOCK))) return 0;
  if (step_off(sp, s, per, swing) != rel) return 0;
  fire(q, t, (int)s, flags, per, loopno);
  return 1;
}

/* ---- the end of the pattern: what comes next ------------------------------------------------------------------- */
/* No side effects. Returns the pattern that plays after the master wrap (-1: the song ends and stops);
   *row = the song row that begins (-1: none begins), *restart = 1 when the counts start over. */
static int wrap_plan(int *row, int *restart)
{
  int n = song_len();
  *row = -1; *restart = 0;
  if (S.jump >= 0 && RP.song_mode && S.jump < n) { *row = S.jump; *restart = 1; return row_pat(S.jump); }
  if (S.in_song && RP.song_mode && n > 0) {
    int ended = S.s_row >= n;                        /* the rows were deleted under us */
    if (!ended) {
      if (S.s_rep + 1 < row_reps(S.s_row)) return ST.pattern;
      ended = (RP.song[S.s_row].flags & 1) || S.s_row + 1 >= n;
      if (!ended) { *row = S.s_row + 1; *restart = 1; return row_pat(*row); }
    }
    if (!RP.song_loop) return -1;
    *row = 0; *restart = 1; return row_pat(0);
  }
  if (!S.in_song && S.cued >= 0) { *restart = 1; return S.cued; }
  return ST.pattern;
}

static void stop_now(void)
{
  S.playing = 0;
  release_all();
}

/* the master length is over. 0 = the song ended (stopped) */
static int do_wrap(void)
{
  int row, restart, np = wrap_plan(&row, &restart);
  S.jump = -1;
  if (np < 0) {                                      /* the end of the song: stop, ready to start from the top */
    stop_now();
    S.s_row = 0; S.s_rep = 0; rewind_pos();
    publish();
    return 0;
  }
  if (row >= 0) { S.in_song = 1; S.s_row = row; S.s_rep = 0; }
  else if (S.in_song) {
    if (RP.song_mode && song_len() > 0) S.s_rep++;
    else S.in_song = 0;                              /* song mode was switched off: go on looping this pattern */
  } else if (S.cued >= 0) S.cued = -1;
  if (restart) { S.cued = -1; switch_pattern(np); }
  else for (int t = 0; t < RP_TRACKS; t++) S.loops[t]++;
  S.mpos = 0;
  for (int t = 0; t < RP_TRACKS; t++) S.tpos[t] = 0;
  return 1;
}

/* r base ticks before the master wrap: the early trig of step 1 of track t in pattern np (what wrap_plan says plays
   next: the same pattern, a cued one or the next song row's) – with that pattern's speed, swing and the row's mutes */
static void early_next(int t, int np, int row, int restart, uint32_t r, const rp_track_seq *self)
{
  const rp_pattern *q = &RP.pat[np < 0 ? 0 : (np >= RP_PATTERNS ? RP_PATTERNS - 1 : np)];
  const rp_track_seq *qs = np == ST.pattern ? self : &q->seq[t];   /* the pattern being edited: its snapshot */
  uint32_t per = per_of(q->per_track ? q->seq[t].scale : q->scale);
  if (r > 23u * per) return;
  int si = S.in_song, sr = S.s_row;
  if (row >= 0) { S.in_song = 1; S.s_row = row; }
  if (step_try(qs, t, 0, -(int)r, per, swing_of(q), restart ? 0 : S.loops[t] + 1)) S.ep[t] = (uint8_t)(np + 1);
  S.in_song = si; S.s_row = sr;
}

/* The parts of a track one tick reads (steps c, c + 1 and 1 with their locks), copied under the editor's generation
   (rp_edit_gen, a seqlock: odd while a paste / rotate / clear is written). 0 = an edit was in progress or came in between:
   the track sits this tick out rather than play a half-written step or a lock lane's new parameter with old values. */
static rp_track_seq sn;
static const rp_track_seq *snap(const rp_track_seq *src, int t, uint32_t c)
{
  uint32_t g = rp_edit_gen(t);
  VIBE_ACQUIRE();
  if (g & 1u) return 0;
  uint32_t at[3] = { c, c + 1 < RP_STEPS ? c + 1 : 0, 0 };
  for (int k = 0; k < RP_LOCK_LANES; k++) sn.lock_param[k] = src->lock_param[k];
  for (int i = 0; i < 3; i++) {
    uint32_t s = at[i] < RP_STEPS ? at[i] : 0;
    sn.step[s] = src->step[s];
    for (int k = 0; k < RP_LOCK_LANES; k++) sn.lock_val[k][s] = src->lock_val[k][s];
  }
  VIBE_ACQUIRE();
  return rp_edit_gen(t) == g ? &sn : 0;
}

/* ---- one base tick ---------------------------------------------------------------------------------------------- */
static void tick(void)
{
  for (int t = 0; t < RP_TRACKS; t++) {              /* note offs first, so back-to-back notes go off, then on */
    if (S.on_note[t] < 0) continue;
    if (S.off_in[t] > 0 && --S.off_in[t] == 0) note_end(t);
    else if (S.playing && !S.pv[t] && muted(t)) note_end(t);
    else if (S.rt_iv[t] > 0 && --S.rt_in[t] <= 0) {
      S.rt_in[t] = S.rt_iv[t];
      ev(EV_ON, t, S.on_note[t], S.vel[t], 0, S.has[t]);
    }
  }
  if (!S.playing) return;

  const rp_pattern *p = cur();
  uint32_t mlen = mlen_of(p);
  if (S.mpos >= mlen) {
    if (!do_wrap()) return;
    p = cur(); mlen = mlen_of(p);
  }
  int pt = p->per_track != 0;
  uint32_t mper = per_of(p->scale);
  uint32_t swing = swing_of(p);
  uint32_t rm = mlen - S.mpos;                       /* base ticks until the master starts over */
  uint32_t lim = 0xFFFFFFFFu;                        /* base ticks until the host's loop end: no place there is reached */
  if (S.h_play && S.h_loop && S.abs_next < S.h_lec) {
    int64_t l = S.h_lec - S.abs_next;
    lim = l > 0x7FFFFFFF ? 0xFFFFFFFFu : (uint32_t)l;
  }
  int plan_known = 0, np = -1, nrow = -1, nrestart = 0;

  for (int t = 0; t < RP_TRACKS; t++) {
    uint32_t per = mper, tlen = mlen;
    if (pt) {
      per = per_of(p->seq[t].scale); tlen = len_of(p->seq[t].length) * TPS * per;
      if (S.tpos[t] >= tlen) { S.tpos[t] = 0; S.loops[t]++; }
    } else S.tpos[t] = S.mpos;
    uint32_t stepw = TPS * per, pos = S.tpos[t], c = pos / stepw, d = pos - c * stepw;
    uint32_t r = tlen - pos;                         /* base ticks until this track starts over */
    int by_master = rm <= r;
    if (by_master) r = rm;
    const rp_track_seq *q = snap(&p->seq[t], t, c);   /* 0: a paste / rotate / clear is being written: sit it out */
    if (pos == 0) {                                  /* the track's round begins: its early step 1, if that did not fire */
      const rp_step *s0 = q ? &q->step[0] : 0;
      if (s0 && S.ep[t] != (uint8_t)(ST.pattern + 1) && (s0->flags & (RP_ST_TRIG | RP_ST_LOCK)) && step_off(s0, 0, per, swing) < 0)
        fire(q, t, 0, s0->flags, per, S.loops[t]);  /* (PLAY, a cue taken late, a relocation): late, never lost */
      S.ep[t] = 0;
    }
    uint32_t g = stepw - d;                          /* base ticks to the next step's place */
    if (q) {
      step_try(q, t, c, (int)d, per, swing, S.loops[t]);
      if (r <= g) {                                  /* the next place is step 1 of the track's next round */
        if (r >= lim) {}                             /* the host loops back before it */
        else if (!by_master) {
          if (r <= 23u * per && step_try(q, t, 0, -(int)r, per, swing, S.loops[t] + 1)) S.ep[t] = (uint8_t)(ST.pattern + 1);
        } else {                                     /* the master wraps: step 1 of whatever plays then (cue, next row) */
          if (!plan_known) { np = wrap_plan(&nrow, &nrestart); plan_known = 1; }
          if (np >= 0) early_next(t, np, nrow, nrestart, r, q);
        }
      } else if (g <= 23u * per && g < lim)          /* close enough for an early (negative micro) trig */
        step_try(q, t, c + 1, -(int)g, per, swing, S.loops[t]);
    }
    ST.step[t] = (int32_t)c;
    S.tpos[t] = pos + 1;
  }
  ST.tick = (int32_t)(S.mpos / mper);
  ST.cued = S.cued;
  ST.song_row = S.in_song ? S.s_row : -1;
  ST.song_rep = S.in_song ? S.s_rep : 0;
  S.mpos++;
  S.abs_next++;
  S.qticks++;
}

/* ---- the host's position ---------------------------------------------------------------------------------------- */
static int64_t ceil_tick(double x) { int64_t a = (int64_t)(x - 1e-6); if ((double)a < x - 1e-6) a++; return a; }

/* put the engine at song position a (base ticks), its tick due in `rem` frames, as if it had played from there */
static void locate_at(int64_t a, double rem)
{
  S.abs_next = a;
  S.qticks = a;                                      /* the host's quarters are the metronome's */
  S.rem = rem;
  S.clock = 1;
  for (int t = 0; t < RP_TRACKS; t++) S.ep[t] = 0;
  uint64_t pos = (uint64_t)a;
  uint32_t mloops;
  int n = song_len();
  S.in_song = RP.song_mode && n > 0;
  S.jump = -1;
  if (S.in_song) {
    uint64_t total = 0;
    int last = n - 1;
    for (int r = 0; r < n; r++) {
      total += (uint64_t)mlen_of(&RP.pat[row_pat(r)]) * (uint32_t)row_reps(r);
      if (RP.song[r].flags & 1) { last = r; break; }
    }
    if (pos >= total) {
      if (!RP.song_loop) { S.playing = 0; S.s_row = 0; S.s_rep = 0; rewind_pos(); return; }   /* past the end */
      pos %= total;
    }
    int r = 0;
    for (; r < last; r++) {
      uint64_t dur = (uint64_t)mlen_of(&RP.pat[row_pat(r)]) * (uint32_t)row_reps(r);
      if (pos < dur) break;
      pos -= dur;
    }
    S.s_row = r;
    ST.pattern = row_pat(r);
    S.cued = -1;
  }
  const rp_pattern *p = cur();
  uint32_t mlen = mlen_of(p);
  mloops = (uint32_t)(pos / mlen);
  S.mpos = (uint32_t)(pos % mlen);
  if (S.in_song) S.s_rep = (int)mloops;
  for (int t = 0; t < RP_TRACKS; t++) {
    S.lastc[t] = 0;
    if (p->per_track) {
      uint32_t tlen = len_of(p->seq[t].length) * TPS * per_of(p->seq[t].scale);
      S.tpos[t] = S.mpos % tlen;
      S.loops[t] = mloops * ((mlen + tlen - 1) / tlen) + S.mpos / tlen;
    } else { S.tpos[t] = S.mpos; S.loops[t] = mloops; }
  }
}

/* put the engine where the song is at `hb` base ticks since the song's start (now) */
static void locate(double hb)
{
  double len = ticklen();
  int64_t a = hb < 0.0 ? 0 : ceil_tick(hb);          /* hb < 0: a count-in, wait for beat 0 */
  locate_at(a, ((double)a - hb) * len);
}

/* The host loops and the next tick to run is the first one at / past its loop end: the host is back at the loop start
   by then. Go there on the exact frame where the host passes the loop end – no tick beyond it runs, the step on the
   loop start fires on its frame. Notes ring on (their offs keep counting), as on any pass through the pattern. */
static void loop_wrap(void)
{
  double len = ticklen();
  double at = S.rem - ((double)S.abs_next - S.h_le) * len;   /* frames from now to the loop end */
  int64_t a = ceil_tick(S.h_ls);
  locate_at(a, at + ((double)a - S.h_ls) * len);
}

static double host_ticks(void)
{
  double b = S.h_beat;
  if (!(b == b)) b = 0.0;                            /* NaN */
  if (b < -1.0e6) b = -1.0e6;
  if (b > 1.0e12) b = 1.0e12;
  return b * BASE_PER_QN;
}

static void host_start(void)
{
  S.qn = 0;
  S.direct = 1; release_all(); S.direct = 0;
  S.playing = 1;
  locate(host_ticks());
}

void rp_seq_block(int frames)
{
  /* a caller that rendered fewer frames than rp_seq_run handed out: give them back, so the tempo stays exact */
  if (S.blk_total > 0 && S.blk_adv > S.blk_total) S.rem += (double)(S.blk_adv - S.blk_total);
  S.blk_total = frames; S.blk_adv = 0;

  const vibe_transport_info *ti = vibe_transport();
  int play = ti && ti->has && ti->playing;
  S.h_play = play;
  if (play) { S.h_bpm = ti->bpm; S.h_beat = ti->beat; }
  /* the host's loop, in base ticks (ignored unless sane: finite, start >= 0, at least a few base ticks long) */
  S.h_loop = 0;
  if (play && ti->loop) {
    double a = ti->loop_start * BASE_PER_QN, b = ti->loop_end * BASE_PER_QN;
    if (a >= 0.0 && b - a >= 6.0 && b < 1.0e15) { S.h_loop = 1; S.h_ls = a; S.h_le = b; S.h_lec = ceil_tick(b); }
  }
  if (play && !S.h_was) host_start();                /* the host starts: start in its place */
  else if (!play && S.h_was) {                       /* the host stops */
    if (S.playing) { flush(); S.direct = 1; stop_now(); S.direct = 0; }
  } else if (play && S.playing) {
    double len = ticklen(), hb = host_ticks();
    /* a host that cuts its block at the loop end is back at the start before our loop-end tick ran: wrap now */
    if (S.h_loop && S.abs_next == S.h_lec && hb < ((double)S.abs_next - S.rem / len) - 0.5 * (S.h_le - S.h_ls)) loop_wrap();
    double err = ((double)S.abs_next - S.rem / len) - hb;
    if (err < 0.0) err = -err;
    if (err >= 4.0) host_start();                    /* a jump or a loop: relocate */
    else if (err > 1.0e-4) S.rem = ((double)S.abs_next - hb) * len;   /* a wobbling clock: stay on its beat */
  }
  S.h_was = play;
  if (!S.playing) {                                  /* stopped: PLAY will run the song if song mode is on */
    S.in_song = RP.song_mode && song_len() > 0;
    if (S.s_row >= song_len()) { S.s_row = 0; S.s_rep = 0; }
  }
  S.bpm = tempo();
  publish();
}

/* ---- the clock --------------------------------------------------------------------------------------------------- */
static int clock_needed(void)
{
  if (S.playing) return 1;
  for (int t = 0; t < RP_TRACKS; t++) if (S.on_note[t] >= 0) return 1;
  return 0;
}

int rp_seq_run(int frames)
{
  if (frames < 1) return 1;
  if (S.qn) flush();                                 /* what the last call found: it is due on this very frame */
  if (!clock_needed()) { S.clock = 0; return frames; }
  if (!S.clock) { S.clock = 1; S.rem = 0.0; }
  for (int guard = 0; guard < 64; guard++) {
    if (S.h_play && S.h_loop && S.playing && S.abs_next == S.h_lec) loop_wrap();   /* never runs a tick past the loop end */
    double x = S.rem - 0.5;
    int off = 0;
    if (x > 0.0) { off = x > 1.0e6 ? frames : (int)x; if ((double)off < x) off++; }
    if (off >= frames) { S.rem -= (double)frames; S.blk_adv += frames; return frames; }
    tick();
    S.rem += ticklen();
    if (S.qn) {
      if (off == 0) flush();
      else { S.rem -= (double)off; S.blk_adv += off; return off; }
    }
    if (!clock_needed()) { S.clock = 0; return frames; }
  }
  S.rem -= 1.0; S.blk_adv += 1;                      /* far behind (cannot happen with a sane tempo): catch up next call */
  return 1;
}

float rp_seq_bpm(void) { return S.bpm; }

/* The musical position for the metronome: base ticks are real time whatever the scale (576 per quarter), so the
   quarters come from a count of base ticks, not from ST.tick (which counts the master's own, scaled ticks). It runs
   on from PLAY across pattern wraps (a pattern of 3 or 5 steps must not restart the clicks – review A4) and is the
   host's song position under a host. S.qticks is the next base tick to run and S.rem the frames until it, both seen
   from the end of the span last handed out. Wraps every 4096 quarters (a multiple of 4: the accents stay; float). */
float rp_seq_beat_phase(void)
{
  if (!S.playing) return -1.0f;
  const int64_t P = (int64_t)BASE_PER_QN * 4096;
  double len = S.sr * 60.0 / ((double)(S.bpm > 0.0f ? S.bpm : 120.0f) * BASE_PER_QN);
  int64_t q = S.qticks < 0 ? 0 : S.qticks;
  double pos = (double)(q % P) - S.rem / len;
  if (pos < 0.0) pos = q < P ? 0.0 : pos + (double)P;
  return (float)(pos / BASE_PER_QN);
}

/* ---- commands ----------------------------------------------------------------------------------------------------- */
static void song_begin(void)                         /* PLAY from the top: the song starts at its cursor row */
{
  int n = song_len();
  S.in_song = RP.song_mode && n > 0;
  if (S.in_song) {
    if (S.s_row < 0 || S.s_row >= n) S.s_row = 0;
    S.s_rep = 0;
    ST.pattern = row_pat(S.s_row);
    S.cued = -1;
  }
}

void rp_seq_cmd(const rp_cmd *c)
{
  int a = c->a;
  S.direct = 1;
  switch (c->type) {
    case RP_CMD_PLAY:
      if (S.h_play) {                                /* the host leads: join it where it is */
        if (!S.playing) { flush(); release_all(); S.playing = 1; locate(host_ticks()); }
        break;
      }
      if (S.playing && a) break;                     /* continue while playing: nothing to do */
      flush(); release_all();
      if (!a || S.playing) { rewind_pos(); song_begin(); S.qticks = 0; }
      S.jump = -1;
      S.playing = 1; S.clock = 1; S.rem = 0.0;
      break;
    case RP_CMD_STOP:
      flush();
      if (S.playing) stop_now();                     /* the first STOP pauses (PLAY a = 1 continues from here) */
      else { release_all(); rewind_pos(); S.s_row = 0; S.s_rep = 0; S.jump = -1; S.cued = -1; }   /* the second rewinds */
      break;
    case RP_CMD_PATTERN:
      if (a >= RP_PATTERNS) break;
      if (!S.playing) { ST.pattern = a; S.cued = -1; rewind_pos(); }
      else {
        S.in_song = 0; S.jump = -1;                  /* choosing a pattern by hand leaves the song (until the next PLAY) */
        if (c->b) { flush(); S.cued = -1; if (a != ST.pattern) switch_pattern(a); }
        else S.cued = a == ST.pattern ? -1 : a;
      }
      break;
    case RP_CMD_SONG_ROW:
      if (a >= song_len()) break;
      if (!S.playing) { S.s_row = a; S.s_rep = 0; ST.pattern = row_pat(a); S.cued = -1; rewind_pos(); }
      else if (RP.song_mode) { S.jump = a; S.cued = -1; }
      break;
    case RP_CMD_FILL:
      S.fill = a != 0;
      break;
    case RP_CMD_SONG_SHIFT:                          /* rows moved under the engine (review A7): follow the playing row */
      if (c->b) { if (S.s_row >= a) S.s_row++; if (S.jump >= a) S.jump++; }
      else {
        if (S.s_row > a) S.s_row--;
        if (S.jump > a) S.jump--; else if (S.jump == a) S.jump = -1;
      }
      if (S.s_row >= RP_SONG_ROWS) S.s_row = RP_SONG_ROWS - 1;
      break;
    case RP_CMD_PREVIEW: {
      int t = c->track;
      float vel = c->f;
      if (t >= RP_TRACKS) break;
      flush();
      if (!(vel > 0.0f)) vel = 0.8f;
      if (vel > 1.0f) vel = 1.0f;
      if (a > 127) a = 127;
      if (S.on_note[t] >= 0) ev(EV_OFF, t, S.on_note[t], 0.0f, 0, 0);
      S.has[t] = (uint8_t)build_locks(&cur()->seq[t], c->b, S.locks[t]);
      ev(EV_ON, t, a, vel, 0, S.has[t]);
      S.on_note[t] = (int16_t)a; S.vel[t] = vel; S.off_in[t] = PREVIEW_LEN; S.rt_iv[t] = 0; S.pv[t] = 1;
      break;
    }
    default: break;
  }
  S.direct = 0;
  if (!S.playing) S.in_song = RP.song_mode && song_len() > 0;
  S.bpm = tempo();
  publish();
}

void rp_seq_init(float sr)
{
  memset(&S, 0, sizeof S);
  S.sr = sr > 1000.0f ? (double)sr : 48000.0;
  S.jump = -1; S.cued = -1;
  S.rng = 0x2545F491u;
  for (int t = 0; t < RP_TRACKS; t++) S.on_note[t] = -1;
  if (ST.pattern < 0 || ST.pattern >= RP_PATTERNS) ST.pattern = 0;
  S.bpm = tempo();
  publish();
}
