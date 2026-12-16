/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – native tests of the sequencer engine (rp_seq.c):
 *   sh tests/native/run.sh tests/native/test_seq.c firmware/red-panel/rp_seq.c firmware/red-panel/rp_edit.c \
 *      firmware/red-panel/rp_core.c tests/native/stub_voice_for_seq.c
 * The voice is a stub that logs (frame, track, note, velocity, slide, locks); the host transport is a stub too. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <pthread.h>
#include "rp.h"
enum { SQ_OFF, SQ_ON, SQ_LOCKS };
typedef struct { long frame; int type, track, note, slide, has, nlocks; float vel, lsum; } sq_ev;
#define SQ_MAX (1 << 20)
extern sq_ev sq_log[SQ_MAX];
extern int   sq_n;            /* events logged */
extern long  sq_frame;        /* the test's clock: the frame the next voice call lands on */
extern int   sq_bad;          /* voice calls with arguments out of range */
extern float sq_last_locks[RP_TRACKS][RP_P_COUNT];
extern vibe_transport_info sq_tr;

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __func__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

enum { B_256, B_1, B_32, B_RANDOM, B_FIX };
static int fix_block = 64;                         /* B_FIX: blocks of this many frames */
static uint32_t brng = 12345;
static uint32_t brnd(void) { brng ^= brng << 13; brng ^= brng >> 17; brng ^= brng << 5; return brng; }
static double SRATE = 48000.0;
static int    host_on;
static double host_beat, host_loop_a, host_loop_b;   /* loop: at _b back to _a (0, 0 = none) */

static void reset_sr(float sr)
{
  rp_core_init();
  RP.bpm = 120.0f; RP_SR = sr; SRATE = sr;
  rp_seq_init(sr); rp_seq_seed(1);
  sq_n = 0; sq_frame = 0; sq_bad = 0;
  memset(&sq_tr, 0, sizeof sq_tr);
  host_on = 0; host_beat = 0; host_loop_a = host_loop_b = 0;
}
static void reset(void) { reset_sr(48000.0f); }
static void cmd(int type, int track, int a, int b, float f) { rp_cmd c = { (uint8_t)type, (uint8_t)track, (uint8_t)a, (uint8_t)b, f }; rp_seq_cmd(&c); }
static rp_step *stp(int pat, int t, int s) { return &RP.pat[pat].seq[t].step[s]; }
static rp_step *trig(int pat, int t, int s, int note)
{
  rp_step st = { RP_ST_TRIG, (uint8_t)note, 100, 2, 0, 0, 0, 0 };
  *stp(pat, t, s) = st;
  return stp(pat, t, s);
}

static void run(long frames, int mode)
{
  while (frames > 0) {
    int b = mode == B_1 ? 1 : mode == B_32 ? 32 : mode == B_256 ? 256 : mode == B_FIX ? fix_block : 1 + (int)(brnd() % 256);
    if (b > frames) b = (int)frames;
    if (host_on) sq_tr.beat = host_beat;
    rp_seq_block(b);
    int left = b;
    while (left) {
      int n = left > RP_MAX_CHUNK ? RP_MAX_CHUNK : left;
      int r = rp_seq_run(n);
      if (r < 1 || r > n) { CHECK(0, "rp_seq_run(%d) returned %d", n, r); r = n; }
      sq_frame += r; left -= r;
    }
    if (host_on && sq_tr.playing) {
      host_beat += (double)b * sq_tr.bpm / (60.0 * SRATE);
      if (host_loop_b > host_loop_a && host_beat >= host_loop_b - 1e-9) host_beat -= host_loop_b - host_loop_a;
    }
    frames -= b;
  }
}

/* the frames (and notes) of one track's events of one type */
static long fr[1 << 16]; static int nt[1 << 16]; static float vl[1 << 16];
static int pick(int type, int track)
{
  int n = 0;
  for (int i = 0; i < sq_n && n < (1 << 16); i++)
    if (sq_log[i].type == type && sq_log[i].track == track) { fr[n] = sq_log[i].frame; nt[n] = sq_log[i].note; vl[n] = sq_log[i].vel; n++; }
  return n;
}
static int near1(long a, double b) { return fabs((double)a - b) <= 1.0; }

/* ------------------------------------------------------------------------------------------------------------------ */
static void t_timing(void)
{
  reset();
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(4 * 96000 - 1, B_256);
  int n = pick(SQ_ON, 0);
  CHECK(n == 64, "64 trigs in 4 bars, got %d", n);
  for (int i = 0; i < n; i++) { CHECK(near1(fr[i], i * 6000.0), "trig %d at %ld", i, fr[i]); CHECK(nt[i] == 60 + i % 16, "note"); }
  CHECK(fr[0] == 0, "the first trig is on the PLAY frame");
  CHECK(ST.playing == 1 && ST.step[0] == 15, "ST.step %d", ST.step[0]);
  CHECK(fabsf(ST.bpm - 120.0f) < 1e-3f && fabsf(rp_seq_bpm() - 120.0f) < 1e-3f, "bpm");

  reset_sr(44100.0f);                                 /* an awkward tempo at another rate */
  RP.bpm = 133.7f;
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(44100 * 20, B_RANDOM);
  n = pick(SQ_ON, 0);
  double step = 44100.0 * 60.0 / ((double)133.7f * 4.0);
  CHECK(n == (int)(44100.0 * 20 / step) + 1, "count %d", n);
  for (int i = 0; i < n; i++) CHECK(near1(fr[i], i * step), "133.7 bpm trig %d at %ld, want %.2f", i, fr[i], i * step);
}

static void t_drift(void)
{
  reset();
  trig(0, 0, 0, 60);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(48000L * 600 + 10, B_256);                      /* 10 minutes = 300 bars */
  int n = pick(SQ_ON, 0);
  CHECK(n == 301, "301 downbeats in 10 minutes, got %d", n);
  for (int i = 0; i < n; i++) CHECK(fr[i] == (long)i * 96000, "bar %d at %ld", i, fr[i]);

  reset_sr(44100.0f);
  RP.bpm = 97.3f;
  trig(0, 0, 0, 60);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(44100L * 600, B_RANDOM);
  n = pick(SQ_ON, 0);
  double bar = 44100.0 * 60.0 * 4.0 / (double)97.3f;
  CHECK(n > 200, "count");
  CHECK(near1(fr[n - 1], (n - 1) * bar), "no drift at 97.3 bpm: bar %d at %ld, want %.2f", n - 1, fr[n - 1], (n - 1) * bar);
}

/* a pattern with a bit of everything, for the block-size test */
static void rich(void)
{
  rp_pattern *p = &RP.pat[0];
  p->swing = 57; p->per_track = 1; p->length = 16;
  for (int t = 0; t < RP_TRACKS; t++) {
    p->seq[t].length = (uint8_t)(16 - t * 2 + (t == 3)); p->seq[t].scale = (uint8_t)(t % 7);
    for (int s = 0; s < 16; s += 1 + t % 3) {
      rp_step *st = trig(0, t, s, 40 + t * 5 + s);
      st->len = (uint8_t)(1 + (s * 7 + t) % 9); if (s == 4) st->len = 255;
      st->micro = (int8_t)((s * 5 + t * 3) % 47 - 23);
      st->cond = (uint8_t)((s * 11 + t * 7) % RP_C_COUNT);
      st->retrig = (uint8_t)((s + t) % 9);
      if (s % 5 == 0) st->flags |= RP_ST_SLIDE;
      if (s % 3 == 0) st->flags |= RP_ST_ACCENT;
      if (s % 7 == 3) st->flags = RP_ST_LOCK;
    }
    p->seq[t].lock_param[0] = RP_FOLD; p->seq[t].lock_param[3] = RP_LPG_DECAY;
    for (int s = 0; s < 16; s += 3) { p->seq[t].lock_val[0][s] = (uint8_t)(1 + s * 9 + t); p->seq[t].lock_val[3][s] = (uint8_t)(255 - s); }
  }
}
static sq_ev *ref; static int refn;
static void t_blocks(void)
{
  static const char *const name[4] = { "256", "1", "32", "random" };
  ref = malloc(sizeof(sq_ev) * 200000);
  for (int m = 0; m < 4; m++) {
    reset(); rich();
    RP.bpm = 131.0f;
    cmd(RP_CMD_PLAY, 0, 0, 0, 0);
    run(300000, m);
    cmd(RP_CMD_FILL, 0, 1, 0, 0);
    run(300000, m);
    CHECK(sq_n > 400 && sq_n < 200000, "events %d", sq_n);   /* (a sanity bound: the dice decide the exact number) */
    if (m == 0) { memcpy(ref, sq_log, sizeof(sq_ev) * (size_t)sq_n); refn = sq_n; continue; }
    CHECK(sq_n == refn, "blocks of %s: %d events, blocks of 256: %d", name[m], sq_n, refn);
    int bad = 0;
    for (int i = 0; i < sq_n && i < refn && !bad; i++) {
      sq_ev *a = &ref[i], *b = &sq_log[i];
      if (a->frame != b->frame || a->type != b->type || a->track != b->track || a->note != b->note || a->slide != b->slide ||
          a->has != b->has || a->nlocks != b->nlocks || a->vel != b->vel || a->lsum != b->lsum) {
        bad = 1; CHECK(0, "blocks of %s: event %d differs (frame %ld vs %ld, track %d vs %d)", name[m], i, b->frame, a->frame, b->track, a->track);
      }
    }
  }
  free(ref);
  CHECK(sq_bad == 0, "voice arguments");
}

static void t_swing_micro(void)
{
  reset();
  RP.pat[0].swing = 66;
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(96000, B_256);
  int n = pick(SQ_ON, 0);
  CHECK(n == 16, "count %d", n);
  for (int i = 0; i < n; i++) {
    double want = i * 6000.0 + (i & 1 ? 0.16 * 12000.0 : 0.0);    /* 66 %: the off-beat sits at 66 % of the pair */
    CHECK(fabs((double)fr[i] - want) <= 25.0, "swing 66: step %d at %ld, want %.0f", i, fr[i], want);    /* 1 base tick = 42 frames */
    if (!(i & 1)) CHECK(fr[i] == i * 6000, "on-beats stay");
  }
  CHECK(fr[1] - 6000 > 1800 && fr[1] - 6000 < 2000, "swing delay %ld", fr[1] - 6000);

  reset();                                            /* swing 50 = straight; micro timing in 1/24 steps = 250 frames */
  trig(0, 0, 0, 60)->micro = -3;
  trig(0, 0, 4, 64)->micro = -5;
  trig(0, 0, 8, 68)->micro = 23;
  trig(0, 0, 12, 72)->micro = 7;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(2 * 96000, B_256);
  n = pick(SQ_ON, 0);
  /* step 1 (micro -3) plays at PLAY itself (clamped to the start, A3), then early at the end of each loop */
  long want[8] = { 0, 4 * 6000 - 1250, 8 * 6000 + 5750, 12 * 6000 + 1750, 96000 - 750, 96000 + 4 * 6000 - 1250, 96000 + 8 * 6000 + 5750,
                   96000 + 12 * 6000 + 1750 };
  CHECK(n == 9, "micro: count %d (step 1 at PLAY + early at the end of each loop)", n);
  for (int i = 0; i < 8 && i < n; i++) CHECK(near1(fr[i], (double)want[i]), "micro: trig %d at %ld, want %ld", i, fr[i], want[i]);
  if (n == 9) CHECK(near1(fr[8], 2 * 96000 - 750.0) && nt[8] == 60 && nt[0] == 60, "early step 1 of loop 3");
}

static void t_polymeter(void)
{
  reset();
  rp_pattern *p = &RP.pat[0];
  p->per_track = 1; p->length = 16;
  trig(0, 0, 0, 60);                                  /* 16 steps, 1x */
  p->seq[1].length = 3; trig(0, 1, 0, 61);            /* 3 steps: 3 against 16, starts over with the master */
  p->seq[2].scale = 6; trig(0, 2, 0, 62); trig(0, 2, 8, 63);    /* 2x: steps of 3000 frames */
  p->seq[3].scale = 3; trig(0, 3, 1, 64);             /* 3/4x: steps of 8000 */
  p->seq[4].scale = 0; p->seq[4].length = 2; trig(0, 4, 1, 65);   /* 1/8x: steps of 48000 */
  p->seq[5].scale = 5; p->seq[5].length = 5; trig(0, 5, 4, 66);   /* 3/2x: steps of 4000, 5 long = 20000 */
  p->seq[6].scale = 2; trig(0, 6, 1, 67);             /* 1/2x: steps of 12000 */
  p->seq[7].scale = 1; trig(0, 7, 1, 68);             /* 1/4x: steps of 24000 */
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(2 * 96000, B_256);
  int n = pick(SQ_ON, 0);
  CHECK(n == 2 && fr[0] == 0 && fr[1] == 96000, "master track");
  n = pick(SQ_ON, 1);
  long w1[12] = { 0, 18000, 36000, 54000, 72000, 90000, 96000, 114000, 132000, 150000, 168000, 186000 };
  CHECK(n == 12, "3-step track: %d trigs", n);
  for (int i = 0; i < 12 && i < n; i++) CHECK(fr[i] == w1[i], "3-step track: trig %d at %ld, want %ld", i, fr[i], w1[i]);
  n = pick(SQ_ON, 2);
  CHECK(n == 8, "2x track: %d", n);
  for (int i = 0; i < n; i++) CHECK(fr[i] == i * 24000L && nt[i] == 62 + (i & 1), "2x: trig %d at %ld", i, fr[i]);
  n = pick(SQ_ON, 3);
  CHECK(n == 2 && fr[0] == 8000 && fr[1] == 96000 + 8000, "3/4x: %d trigs, first at %ld", n, n ? fr[0] : -1);
  n = pick(SQ_ON, 4);
  CHECK(n == 2 && fr[0] == 48000 && fr[1] == 144000, "1/8x: %d trigs, first at %ld", n, n ? fr[0] : -1);
  n = pick(SQ_ON, 5);
  long w5[10] = { 16000, 36000, 56000, 76000, 96000 + 16000, 96000 + 36000, 96000 + 56000, 96000 + 76000, 0, 0 };
  CHECK(n == 8, "3/2x 5 steps: %d", n);
  for (int i = 0; i < 8 && i < n; i++) CHECK(fr[i] == w5[i], "3/2x: trig %d at %ld, want %ld", i, fr[i], w5[i]);
  n = pick(SQ_ON, 6); CHECK(n == 2 && fr[0] == 12000, "1/2x");
  n = pick(SQ_ON, 7); CHECK(n == 2 && fr[0] == 24000, "1/4x");

  reset();                                            /* the master scale moves every track when per_track is off */
  RP.pat[0].scale = 6; RP.pat[0].length = 8;
  RP.pat[0].seq[0].scale = 0; RP.pat[0].seq[0].length = 3;   /* ignored */
  trig(0, 0, 0, 60); trig(0, 0, 5, 61);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(48000, B_256);
  n = pick(SQ_ON, 0);
  CHECK(n == 4 && fr[0] == 0 && fr[1] == 15000 && fr[2] == 24000 && fr[3] == 39000, "master 2x, 8 steps: %d trigs", n);
}

static void t_lengths(void)
{
  reset();
  trig(0, 0, 0, 60)->len = 1;                         /* a quarter step */
  trig(0, 0, 2, 61)->len = 4;                         /* one step, the next trig follows at once: off, then on */
  trig(0, 0, 3, 62)->len = 10;                        /* 2.5 steps */
  trig(0, 0, 8, 63)->len = 255;                       /* INF: until the next trig */
  trig(0, 0, 12, 64)->len = 12;                       /* cut short by the next note */
  trig(0, 0, 13, 65)->len = 2;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(96000 - 10, B_256);
  int n = pick(SQ_OFF, 0);
  long w[6] = { 1500, 18000, 18000 + 15000, 72000, 78000, 78000 + 3000 }; int wn[6] = { 60, 61, 62, 63, 64, 65 };
  CHECK(n == 6, "note offs %d", n);
  for (int i = 0; i < 6 && i < n; i++) CHECK(fr[i] == w[i] && nt[i] == wn[i], "off %d at %ld note %d, want %ld note %d", i, fr[i], nt[i], w[i], wn[i]);
  /* order on a shared frame: the old note's off comes before the new note's on */
  int off61 = -1, on62 = -1, off63 = -1, on64 = -1;
  for (int i = 0; i < sq_n; i++) {
    if (sq_log[i].type == SQ_OFF && sq_log[i].note == 61) off61 = i;
    if (sq_log[i].type == SQ_ON && sq_log[i].note == 62) on62 = i;
    if (sq_log[i].type == SQ_OFF && sq_log[i].note == 63) off63 = i;
    if (sq_log[i].type == SQ_ON && sq_log[i].note == 64) on64 = i;
  }
  CHECK(off61 >= 0 && off61 < on62 && sq_log[off61].frame == sq_log[on62].frame, "off before on");
  CHECK(off63 >= 0 && off63 < on64 && sq_log[off63].frame == sq_log[on64].frame, "INF ends at the next trig");

  reset();                                            /* slide: no note off in between, velocity, accent */
  trig(0, 0, 0, 60)->len = 8;
  rp_step *s = trig(0, 0, 1, 67); s->flags |= RP_ST_SLIDE; s->len = 2;
  s = trig(0, 0, 4, 60); s->flags |= RP_ST_ACCENT; s->vel = 64;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(60000, B_256);
  CHECK(sq_n == 5, "slide: %d events", sq_n);
  if (sq_n == 5) {
    CHECK(sq_log[0].type == SQ_ON && sq_log[0].slide == 0 && fabsf(sq_log[0].vel - 100.0f / 127.0f) < 1e-5f, "first note");
    CHECK(sq_log[1].type == SQ_ON && sq_log[1].slide == 1 && sq_log[1].note == 67 && sq_log[1].frame == 6000, "slide note");
    CHECK(sq_log[2].type == SQ_OFF && sq_log[2].note == 67 && sq_log[2].frame == 9000, "the slide's own length");
    CHECK(sq_log[3].type == SQ_ON && sq_log[3].vel > 64.0f / 127.0f + 0.2f, "accent lifts the velocity: %f", sq_log[3].vel);
  }
}

static void t_retrig(void)
{
  for (int r = 1; r <= 8; r++) {
    reset();
    rp_step *s = trig(0, 0, 0, 60); s->len = 16; s->retrig = (uint8_t)r;       /* 4 steps = 96 ticks */
    cmd(RP_CMD_PLAY, 0, 0, 0, 0);
    run(90000, B_256);
    int n = pick(SQ_ON, 0), want = (96 + RETRIG_DIV[r - 1] - 1) / RETRIG_DIV[r - 1];
    CHECK(n == want, "retrig %s: %d strikes, want %d", rp_retrig_name(r), n, want);
    for (int i = 0; i < n; i++) CHECK(fr[i] == (long)i * RETRIG_DIV[r - 1] * 250, "retrig %d: strike %d at %ld", r, i, fr[i]);
    n = pick(SQ_OFF, 0);
    CHECK(n == 1 && fr[0] == 24000, "one note off at the end");
  }
  reset();                                            /* a retrig follows the track's speed */
  RP.pat[0].scale = 6;
  rp_step *s = trig(0, 0, 0, 60); s->len = 8; s->retrig = 5;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(20000, B_256);
  int n = pick(SQ_ON, 0);
  CHECK(n == 4 && fr[1] == 1500 && fr[3] == 4500, "retrig at 2x: %d", n);
}

static int count_on(int track) { return pick(SQ_ON, track); }

static void t_conditions(void)
{
  /* A:B over 16 loops, all 35 */
  int k = 0;
  for (int b = 2; b <= 8; b++) for (int a = 1; a <= b; a++, k++) {
    char want[8]; snprintf(want, sizeof want, "%d:%d", a, b);
    CHECK(strcmp(rp_cond_name(RP_C_AB + k), want) == 0, "name %s vs %s", rp_cond_name(RP_C_AB + k), want);
    reset();
    RP.pat[0].length = 1;
    trig(0, 0, 0, 60)->cond = (uint8_t)(RP_C_AB + k);
    cmd(RP_CMD_PLAY, 0, 0, 0, 0);
    run(16 * 6000 - 1, B_256);
    int n = count_on(0), wn = 0;
    for (int l = 0; l < 16; l++) if (l % b == a - 1) { CHECK(wn < n && fr[wn] == l * 6000L, "%s: loop %d", want, l); wn++; }
    CHECK(n == wn, "%s: %d trigs in 16 loops, want %d", want, n, wn);
  }
  CHECK(k == 35 && RP_C_AB + k == RP_C_COUNT, "35 A:B conditions");
  CHECK(!strcmp(rp_cond_name(RP_C_FILL), "FILL") && !strcmp(rp_cond_name(RP_C_NPRE), "!PRE") && !strcmp(rp_cond_name(RP_C_P50), "50%") &&
        !strcmp(rp_cond_name(RP_C_P1), "1%") && !strcmp(rp_cond_name(RP_C_P99), "99%") && !strcmp(rp_cond_name(RP_C_N1ST), "!1ST"), "names");
  CHECK(rp_cond_name(-1) && rp_cond_name(999), "names out of range");

  /* FILL, PRE, NEI */
  reset();
  RP.pat[0].length = 4;
  trig(0, 0, 0, 60)->cond = RP_C_FILL;  trig(0, 0, 1, 61)->cond = RP_C_PRE;  trig(0, 0, 2, 62)->cond = RP_C_NPRE;
  trig(0, 0, 3, 63)->cond = RP_C_NFILL;
  trig(0, 1, 0, 70)->cond = RP_C_NEI;   trig(0, 1, 1, 71)->cond = RP_C_NNEI;
  trig(0, 2, 0, 80)->cond = RP_C_NEI;                 /* its neighbour only has NEI trigs: those are not results */
  trig(0, 3, 3, 90)->cond = RP_C_NEI;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(24000, B_256);                                  /* loop 1 without FILL */
  cmd(RP_CMD_FILL, 0, 1, 0, 0);
  CHECK(ST.fill == 1, "ST.fill");
  run(24000 - 1, B_256);                              /* loop 2 with FILL */
  int n = count_on(0);
  /* loop 1: FILL no, PRE no, !PRE yes, !FILL yes.  loop 2: FILL yes, PRE yes, !PRE no, !FILL no */
  CHECK(n == 4 && nt[0] == 62 && nt[1] == 63 && nt[2] == 60 && nt[3] == 61, "FILL / PRE: %d trigs", n);
  n = count_on(1);
  /* track 2 follows track 1: loop 1: NEI no (FILL false), !NEI at step 2: track 1's last result is still FILL false -> yes;
     loop 2: NEI yes; !NEI at step 2: track 1's last result is FILL true (PRE does not count) -> no */
  CHECK(n == 2 && nt[0] == 71 && fr[0] == 6000 && nt[1] == 70 && fr[1] == 24000, "NEI: %d trigs", n);
  CHECK(count_on(2) == 0, "NEI of a track without results");
  n = count_on(3);
  /* track 4 step 4 looks at track 3, which never evaluated anything -> never */
  CHECK(n == 0, "NEI track 4: %d", n);

  /* 1ST */
  reset();
  RP.pat[0].length = 2;
  trig(0, 0, 0, 60)->cond = RP_C_1ST; trig(0, 0, 1, 61)->cond = RP_C_N1ST;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(5 * 12000 - 1, B_256);
  n = count_on(0);
  CHECK(n == 5 && nt[0] == 60 && fr[0] == 0, "1ST: %d", n);
  for (int i = 1; i < n; i++) CHECK(nt[i] == 61 && fr[i] == i * 12000L + 6000, "!1ST %d", i);
  cmd(RP_CMD_STOP, 0, 0, 0, 0); sq_n = 0;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(100, B_256);
  CHECK(count_on(0) == 1 && nt[0] == 60, "1ST again after PLAY from the top");

  /* probabilities: 10000 draws each, all 21, within 5 sigma */
  static const int pct[21] = { 1, 2, 4, 6, 9, 13, 19, 25, 33, 41, 50, 59, 67, 75, 81, 87, 91, 94, 96, 98, 99 };
  for (int g = 0; g < 3; g++) {
    reset(); rp_seq_seed(777u + (uint32_t)g);
    RP.bpm = 300.0f; RP.pat[0].length = 1; RP.pat[0].scale = 6;     /* a step = 1200 frames */
    for (int t = 0; t < 8 && g * 8 + t < 21; t++) { rp_step *s = trig(0, t, 0, 60); s->cond = (uint8_t)(RP_C_P1 + g * 8 + t); s->len = 1; }
    cmd(RP_CMD_PLAY, 0, 0, 0, 0);
    run(10000L * 1200 - 1, B_256);
    for (int t = 0; t < 8 && g * 8 + t < 21; t++) {
      double p = pct[g * 8 + t] / 100.0, sigma = sqrt(10000.0 * p * (1.0 - p));
      n = count_on(t);
      char want[8]; snprintf(want, sizeof want, "%d%%", pct[g * 8 + t]);
      CHECK(!strcmp(rp_cond_name(RP_C_P1 + g * 8 + t), want), "name %s", want);
      CHECK(fabs(n - 10000.0 * p) <= 5.0 * sigma + 2.0, "%s: %d of 10000 (sigma %.1f)", want, n, sigma);
    }
  }
  /* the same seed gives the same dice */
  int first = 0;
  for (int pass = 0; pass < 2; pass++) {
    reset(); rp_seq_seed(4242);
    RP.pat[0].length = 1; trig(0, 0, 0, 60)->cond = RP_C_P50;
    cmd(RP_CMD_PLAY, 0, 0, 0, 0);
    run(64 * 6000, B_256);
    uint32_t h = 0; n = count_on(0);
    for (int i = 0; i < n; i++) h = h * 31u + (uint32_t)fr[i];
    if (!pass) first = (int)h; else CHECK((int)h == first && n > 10 && n < 54, "seeded dice repeat");
  }
}

static void t_locks(void)
{
  reset();
  rp_track_seq *q = &RP.pat[0].seq[2];
  trig(0, 2, 0, 60);
  trig(0, 2, 4, 61);
  stp(0, 2, 6)->flags = RP_ST_LOCK;                   /* a trigless trig */
  trig(0, 2, 8, 62);                                  /* no locks: the voice gets none */
  q->lock_param[1] = RP_FOLD; q->lock_param[5] = RP_LPG_DECAY; q->lock_param[6] = 200;   /* lane 7: garbage, ignored */
  q->lock_val[1][0] = 128; q->lock_val[5][0] = 255; q->lock_val[6][0] = 99;
  q->lock_val[1][4] = 1;
  q->lock_val[5][6] = 64;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(1, B_256);
  CHECK(sq_n == 1 && sq_log[0].has && sq_log[0].nlocks == 2, "step 1: two locks (%d)", sq_n ? sq_log[0].nlocks : -1);
  CHECK(fabsf(sq_last_locks[2][RP_FOLD] - 0.5f) < 1e-6f && sq_last_locks[2][RP_LPG_DECAY] == 1.0f && sq_last_locks[2][RP_TUNE] < 0.0f, "values");
  run(4 * 6000, B_256);
  CHECK(sq_log[sq_n - 1].type == SQ_ON && sq_log[sq_n - 1].nlocks == 1 && sq_last_locks[2][RP_FOLD] == 0.0f && sq_last_locks[2][RP_LPG_DECAY] < 0.0f,
        "step 5: FOLD locked to 0");
  int before = sq_n;
  run(2 * 6000, B_256);
  before = sq_n - 1;                                   /* (step 5's note off came in between) */
  CHECK(sq_log[before].type == SQ_LOCKS && sq_log[before].frame == 36000 && sq_log[before].nlocks == 1, "lock trig: set_locks only");
  CHECK(fabsf(sq_last_locks[2][RP_LPG_DECAY] - 63.0f / 254.0f) < 1e-6f && sq_last_locks[2][RP_FOLD] < 0.0f, "lock trig value");
  run(2 * 6000, B_256);
  CHECK(sq_log[sq_n - 1].type == SQ_ON && sq_log[sq_n - 1].note == 62 && !sq_log[sq_n - 1].has, "a trig without locks passes none");
  CHECK(pick(SQ_ON, 2) == 3, "the lock trig did not retrigger");

  /* preview: the step's note with its locks, about a step long, also when stopped */
  reset();
  q = &RP.pat[0].seq[1];
  q->lock_param[0] = RP_WOOD; q->lock_val[0][9] = 255;
  cmd(RP_CMD_PREVIEW, 1, 72, 9, 0.5f);
  CHECK(sq_n == 1 && sq_log[0].type == SQ_ON && sq_log[0].note == 72 && sq_log[0].vel == 0.5f && sq_log[0].nlocks == 1, "preview on");
  run(20000, B_256);
  CHECK(sq_n == 2 && sq_log[1].type == SQ_OFF && sq_log[1].note == 72 && labs(sq_log[1].frame - 6000) <= 256, "preview off after a step (%ld)",
        sq_n > 1 ? sq_log[1].frame : -1);
  CHECK(ST.playing == 0, "a preview does not start the sequencer");
}

static void t_mutes(void)
{
  reset();
  for (int t = 0; t < 4; t++) for (int s = 0; s < 16; s++) trig(0, t, s, 60 + t);
  stp(0, 3, 0)->len = 255; for (int s = 1; s < 16; s++) stp(0, 3, s)->flags = 0;   /* track 4: one endless note */
  RP.mute = 1 << 1;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(24000, B_256);
  CHECK(count_on(0) == 4 && count_on(1) == 0 && count_on(2) == 4, "mute track 2");
  RP.mute |= 1 << 3;                                  /* muting a sounding track ends its note */
  run(100, B_256);
  CHECK(pick(SQ_OFF, 3) == 1 && fr[0] >= 24000 && fr[0] < 24100, "mute releases the held note");
  sq_n = 0;
  RP.solo = 1 << 1;                                   /* solo wins over mute */
  run(24000, B_256);
  CHECK(count_on(0) == 0 && count_on(1) == 4 && count_on(2) == 0 && count_on(3) == 0, "solo track 2: %d %d %d", count_on(0), count_on(1), count_on(2));
  RP.solo = 0; RP.mute = 0; sq_n = 0;
  run(24000, B_256);
  CHECK(count_on(0) == 4 && count_on(1) == 4, "unmuted");
}

static void t_pattern_change(void)
{
  reset();
  for (int p = 0; p < 3; p++) for (int s = 0; s < 16; s++) trig(p, 0, s, 60 + p * 12);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(5 * 6000 + 100, B_256);
  cmd(RP_CMD_PATTERN, 0, 1, 0, 0);                    /* cue */
  CHECK(ST.cued == 1 && ST.pattern == 0, "cued");
  run(96000 - (5 * 6000 + 100) - 1, B_256);
  CHECK(ST.pattern == 0 && ST.cued == 1, "still the old pattern on its last frame");
  run(2, B_256);
  CHECK(ST.pattern == 1 && ST.cued == -1, "the cued pattern took over at the wrap");
  int n = count_on(0);
  CHECK(n == 17 && nt[15] == 60 && nt[16] == 72 && fr[16] == 96000, "first trig of the cued pattern on the bar");
  run(3 * 6000 + 50, B_256);
  cmd(RP_CMD_PATTERN, 0, 2, 1, 0);                    /* at once, in place */
  CHECK(ST.pattern == 2, "immediate");
  run(6000, B_256);
  n = count_on(0);
  CHECK(nt[n - 1] == 84 && fr[n - 1] == 96000 + 4 * 6000 && nt[n - 2] == 72, "the next step already plays the new pattern");
  CHECK(ST.step[0] == 4, "position kept: step %d", ST.step[0]);
  cmd(RP_CMD_STOP, 0, 0, 0, 0);
  CHECK(ST.playing == 0 && ST.step[0] == -1, "stopped");
  cmd(RP_CMD_PATTERN, 0, 0, 0, 0);                    /* stopped: a cue is at once */
  CHECK(ST.pattern == 0 && ST.cued == -1, "cue when stopped");
  cmd(RP_CMD_PATTERN, 0, 200, 1, 0);
  CHECK(ST.pattern == 0, "a pattern out of range is ignored");

  /* tempo per pattern */
  reset();
  RP.tempo_per_pattern = 1; RP.pat[0].bpm = 60.0f;
  trig(0, 0, 0, 60); trig(0, 0, 1, 61);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(12001, B_256);
  n = count_on(0);
  CHECK(n == 2 && fr[1] == 12000 && fabsf(ST.bpm - 60.0f) < 1e-3f, "the pattern's tempo");
}

static void t_transport(void)
{
  reset();
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s)->len = 255;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(6000 * 5 + 3000, B_256);
  cmd(RP_CMD_STOP, 0, 0, 0, 0);
  CHECK(ST.playing == 0 && sq_log[sq_n - 1].type == SQ_OFF && sq_log[sq_n - 1].note == 65, "STOP releases the note");
  int n0 = sq_n;
  run(48000, B_256);
  CHECK(sq_n == n0, "silence while stopped");
  cmd(RP_CMD_PLAY, 0, 1, 0, 0);                       /* continue */
  run(6000, B_256);
  int n = count_on(0);
  CHECK(nt[n - 1] == 66 || nt[n - 2] == 66, "continue goes on from where it stopped (last note %d)", nt[n - 1]);
  cmd(RP_CMD_STOP, 0, 0, 0, 0);
  cmd(RP_CMD_STOP, 0, 0, 0, 0);                       /* the second STOP rewinds */
  CHECK(ST.tick == 0, "rewound");
  sq_n = 0;
  cmd(RP_CMD_PLAY, 0, 1, 0, 0);
  run(10, B_256);
  CHECK(count_on(0) == 1 && nt[0] == 60, "after the rewind even 'continue' starts at step 1");
  run(20000, B_256);
  sq_n = 0;
  long f0 = sq_frame;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);                       /* PLAY while playing: from the top, at once */
  run(10, B_256);
  n = count_on(0);
  CHECK(n == 1 && nt[0] == 60 && fr[0] == f0, "restart");
}

static void song_setup(void)
{
  reset();
  for (int p = 0; p < 3; p++) { RP.pat[p].length = 4; trig(p, 0, 0, 60 + p); trig(p, 1, 0, 72 + p); }
  rp_song_row r0 = { 0, 2, 0, 0 }, r1 = { 1, 1, 1 << 1, 0 }, r2 = { 2, 1, 0, 1 }, r3 = { 0, 5, 0, 0 };
  RP.song[0] = r0; RP.song[1] = r1; RP.song[2] = r2; RP.song[3] = r3;
  RP.song_len = 4; RP.song_mode = 1;
}

static void t_song(void)
{
  song_setup();
  ST.pattern = 2;
  rp_seq_block(1);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  CHECK(ST.song_row == 0 && ST.pattern == 0, "PLAY starts the song at its first row");
  run(24000 + 100, B_256);
  CHECK(ST.song_row == 0 && ST.song_rep == 1, "second repeat of row 1 (%d / %d)", ST.song_row, ST.song_rep);
  run(24000, B_256);
  CHECK(ST.song_row == 1 && ST.pattern == 1, "row 2");
  run(24000, B_256);
  CHECK(ST.song_row == 2 && ST.pattern == 2 && ST.playing == 1, "row 3");
  run(24000, B_256);
  CHECK(ST.playing == 0, "the END row stops the song");
  int n = count_on(0);
  CHECK(n == 4 && nt[0] == 60 && nt[1] == 60 && nt[2] == 61 && nt[3] == 62, "rows x repeats: %d trigs", n);
  for (int i = 0; i < n; i++) CHECK(fr[i] == i * 24000L, "row trig %d at %ld", i, fr[i]);
  n = count_on(1);
  CHECK(n == 3 && nt[0] == 72 && nt[1] == 72 && nt[2] == 74, "the row's mute: %d trigs", n);
  run(48000, B_256);
  CHECK(count_on(0) == 4, "stays stopped");
  CHECK(ST.song_row == 0, "ready at the top");

  song_setup(); RP.song_loop = 1;                     /* loop */
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(8 * 24000 - 1, B_256);
  n = count_on(0);
  int w[8] = { 60, 60, 61, 62, 60, 60, 61, 62 };
  CHECK(n == 8 && ST.playing == 1, "song loop: %d", n);
  for (int i = 0; i < 8 && i < n; i++) CHECK(nt[i] == w[i] && fr[i] == i * 24000L, "loop trig %d", i);

  song_setup(); RP.song[2].flags = 0; RP.song_len = 3;    /* the last row ends the song too */
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(5 * 24000, B_256);
  CHECK(ST.playing == 0 && count_on(0) == 4, "last row");

  song_setup();                                       /* jump */
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(1000, B_256);
  cmd(RP_CMD_SONG_ROW, 0, 2, 0, 0);
  CHECK(ST.song_row == 0, "the jump waits for the end of the pattern");
  run(24000, B_256);
  CHECK(ST.song_row == 2 && ST.pattern == 2, "jumped");
  n = count_on(0);
  CHECK(n == 2 && nt[1] == 62 && fr[1] == 24000, "jump at the wrap");
  cmd(RP_CMD_STOP, 0, 0, 0, 0);
  cmd(RP_CMD_SONG_ROW, 0, 1, 0, 0);                   /* stopped: at once */
  CHECK(ST.song_row == 1 && ST.pattern == 1, "jump when stopped");
  sq_n = 0;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(10, B_256);
  CHECK(count_on(0) == 1 && nt[0] == 61 && ST.song_row == 1, "PLAY starts at the chosen row");
  cmd(RP_CMD_STOP, 0, 0, 0, 0); cmd(RP_CMD_STOP, 0, 0, 0, 0);
  CHECK(ST.song_row == 0, "double STOP: back to the first row");

  song_setup(); RP.song_mode = 0;                     /* song mode off: the pattern loops, no row */
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(4 * 24000, B_256);
  CHECK(ST.song_row == -1 && ST.pattern == 0 && ST.playing == 1 && count_on(0) == 4, "pattern mode");

  song_setup();                                       /* choosing a pattern by hand leaves the song */
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(100, B_256);
  cmd(RP_CMD_PATTERN, 0, 2, 0, 0);
  run(3 * 24000, B_256);
  CHECK(ST.song_row == -1 && ST.pattern == 2 && ST.playing == 1, "left the song");
}

static void host(int playing, double beat, float bpm) { host_on = 1; sq_tr.has = 1; sq_tr.playing = playing; sq_tr.bpm = bpm; host_beat = beat; sq_tr.sig_num = sq_tr.sig_den = 4; }

static void t_host(void)
{
  reset();
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
  host(1, 0.0, 90.0f);                                /* the host plays: its tempo, its position */
  run(32000 * 4 - 1, B_256);
  int n = count_on(0);
  CHECK(ST.playing == 1 && fabsf(rp_seq_bpm() - 90.0f) < 1e-3f, "follows the host (bpm %.2f)", rp_seq_bpm());
  CHECK(n == 16, "host: %d trigs in a bar", n);
  for (int i = 0; i < n; i++) CHECK(near1(fr[i], i * 8000.0) && nt[i] == 60 + i, "host trig %d at %ld", i, fr[i]);

  for (int m = 0; m < 4; m++) {                       /* start in the middle, with any block size */
    reset();
    for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
    host(1, 6.5 + 0.01, 120.0f);                      /* a little after step 11 of bar 2 */
    run(96000, m);
    n = count_on(0);
    CHECK(n == 16 && nt[0] == 71, "host start at beat 6.51: first note %d", nt[0]);
    for (int i = 0; i < n; i++) CHECK(near1(fr[i], (i + 1) * 6000.0 - 240.0), "mid start (blocks %d): trig %d at %ld", m, i, fr[i]);
  }

  reset();                                            /* a loop: beats 1..3 */
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
  host(1, 0.0, 120.0f); host_loop_a = 1.0; host_loop_b = 3.0;
  run(24000 * 5 - 1, B_32);
  n = count_on(0);
  CHECK(n == 20, "loop: %d trigs", n);
  for (int i = 0; i < n; i++) {
    int want = i < 12 ? 60 + i : 64 + (i - 12);       /* steps 1-12, then back to step 5 */
    CHECK(nt[i] == want && near1(fr[i], i * 6000.0), "loop: trig %d note %d at %ld, want %d", i, nt[i], fr[i], want);
  }

  sq_tr.playing = 0;                                  /* the host stops ... */
  stp(0, 0, 4)->len = 255;
  run(1000, B_32);
  CHECK(ST.playing == 0, "stops with the host");
  int nn = sq_n;
  run(48000, B_32);
  CHECK(sq_n == nn, "silent");
  host(1, 8.0, 120.0f); host_loop_a = host_loop_b = 0;    /* ... and starts again, elsewhere */
  sq_n = 0; long f0 = sq_frame;
  run(6000, B_32);
  CHECK(ST.playing == 1 && count_on(0) == 1 && nt[0] == 60 && fr[0] == f0, "starts again with the host");
  sq_tr.playing = 0; run(64, B_32);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);                       /* the host is silent: our own PLAY, our own tempo */
  run(64, B_32);
  CHECK(ST.playing == 1 && fabsf(rp_seq_bpm() - 120.0f) < 1e-3f, "internal play while the host is stopped");

  reset();                                            /* a wobbling clock (tempo field a little off): stays on the beat */
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
  host(1, 0.0, 120.0f);
  for (int b = 0; b < 4000; b++) { run(128, B_256); host_beat *= 1.0; sq_tr.bpm = 120.0f; host_beat += 128.0 * 0.6 / (60.0 * 48000.0); }
  n = count_on(0);                                    /* the beat runs at 120.6 while the tempo says 120 */
  double step = 48000.0 * 60.0 / (120.6 * 4.0);
  CHECK(n > 80, "wobble: %d", n);
  for (int i = 0; i < n; i++) CHECK(fabs((double)fr[i] - i * step) <= 130.0, "wobble: trig %d at %ld, want %.0f", i, fr[i], i * step);

  song_setup(); RP.song_loop = 1;                     /* the song under a host: the row comes from the position */
  host(1, 3.0 + 0.5, 120.0f);                         /* rows are 1 beat long: 0 0 1 2 | 0 0 1 2 – beat 3.5 is in row 3 */
  run(12000 + 10, B_256);
  CHECK(ST.song_row == 0 && ST.pattern == 0 && count_on(0) == 1 && nt[0] == 60 && near1(fr[0], 12000.0), "song position from the host (row %d)", ST.song_row);
  CHECK(sq_bad == 0, "voice arguments");
}

static int count_note(int track, int note) { int n = pick(SQ_ON, track), k = 0; for (int i = 0; i < n; i++) k += nt[i] == note; return k; }

/* A7 (review-audio.md): a song row inserted / deleted before the playing row: the song goes on with the right rows */
static void pump(void) { rp_cmd c; while (rp_cmd_pop(&c)) rp_seq_cmd(&c); }   /* what main.c's dispatch does */
static void t_song_edit(void)
{
  for (int ins = 0; ins < 2; ins++) {
    reset();
    for (int p = 0; p < 6; p++) {                     /* rows 1-6 play patterns 1-6, one beat each, note 60 + pattern */
      RP.pat[p].length = 4; trig(p, 0, 0, 60 + p);
      rp_song_row r = { (uint8_t)p, 1, 0, 0 }; RP.song[p] = r;
    }
    RP.song_len = 6; RP.song_mode = 1; RP.song_loop = 0;
    rp_seq_block(1);
    cmd(RP_CMD_PLAY, 0, 0, 0, 0);
    run(3 * 24000 + 5000, B_32);                      /* row 4 plays */
    CHECK(ST.song_row == 3, "row 4 plays (%d)", ST.song_row);
    if (ins) rp_edit_song_insert(0); else rp_edit_song_delete(1);
    pump();
    sq_n = 0;
    run(3 * 24000, B_32);
    int n = count_on(0);
    CHECK(n == 2 && nt[0] == 64 && nt[1] == 65, "%s a row before the playing one: %d trigs, %d %d (want 64 65)",
          ins ? "inserting" : "deleting", n, n > 0 ? nt[0] : -1, n > 1 ? nt[1] : -1);
  }
}

/* A8 (review-audio.md): two trigs of one track nudged onto the same tick (step 1 late, step 2 early): only the later one
   strikes (no zero-length strike), with ITS locks; a lone trig keeps its own locks */
static void t_same_tick(void)
{
  reset();
  rp_track_seq *q = &RP.pat[0].seq[0];
  trig(0, 0, 0, 60)->micro = 12; trig(0, 0, 1, 62)->micro = -12;
  trig(0, 0, 4, 64);
  q->lock_param[0] = RP_FOLD; q->lock_val[0][0] = 11; q->lock_val[0][4] = 101;
  q->lock_param[1] = RP_LEVEL; q->lock_val[1][1] = 222;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(6 * 6000, B_32);
  int n = 0; sq_ev on[8];
  for (int i = 0; i < sq_n; i++) if (sq_log[i].type == SQ_ON && sq_log[i].track == 0 && n < 8) on[n++] = sq_log[i];
  const float lv = 221.0f / 254.0f * (RP_LEVEL + 1), lf = 100.0f / 254.0f * (RP_FOLD + 1);
  CHECK(n == 2, "same tick: %d strikes, want 2 (step 2, step 5)", n);
  if (n >= 1) CHECK(on[0].note == 62 && near1(on[0].frame, 3000.0) && on[0].nlocks == 1 && fabsf(on[0].lsum - lv) < 1e-3f,
                    "same tick: note %d at %ld with %d locks (sum %.3f), want 62 at 3000 with its LEVEL lock", on[0].note, on[0].frame, on[0].nlocks, on[0].lsum);
  if (n >= 2) CHECK(on[1].note == 64 && on[1].nlocks == 1 && fabsf(on[1].lsum - lf) < 1e-3f, "step 5 keeps its own lock");
}

/* A6 (review-audio.md): a track pasted while it plays. Another thread pastes two different tracks over track 1 again and
   again (as the control flow would); every trig the sequencer plays must be wholly one or wholly the other – note,
   velocity and lock together – never a half-written mix. */
static volatile int paste_run;
static void *paster(void *arg)
{
  long *n = (long *)arg;
  while (paste_run) {
    rp_edit_copy_track(1); rp_edit_paste_track(0);   /* a pause after each: mostly between the sequencer's reads */
    for (volatile int i = 0; i < 3000; i++) {}
    rp_edit_copy_track(2); rp_edit_paste_track(0);
    for (volatile int i = 0; i < 3000; i++) {}
    *n += 2;
  }
  return 0;
}
static void t_paste_atomic(void)
{
  reset();
  RP.bpm = 400.0f;
  for (int s = 0; s < 16; s++) {                     /* A on track 2: note 60, vel 100, FOLD; B on track 3: note 70, vel 50, LEVEL */
    trig(0, 1, s, 60)->vel = 100; RP.pat[0].seq[1].lock_param[0] = RP_FOLD;  RP.pat[0].seq[1].lock_val[0][s] = 11;
    trig(0, 2, s, 70)->vel = 50;  RP.pat[0].seq[2].lock_param[3] = RP_LEVEL; RP.pat[0].seq[2].lock_val[3][s] = 222;
    stp(0, 1, s)->micro = (int8_t)(s & 1 ? -5 : 3); stp(0, 2, s)->micro = (int8_t)(s & 1 ? 4 : -7);
    stp(0, 1, s)->len = 1; stp(0, 2, s)->len = 3;
  }
  RP.mute = 6;                                        /* the two sources do not play themselves */
  rp_edit_copy_track(1); rp_edit_paste_track(0);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  long pastes = 0, ons = 0, bad = 0;
  pthread_t th;
  paste_run = 1;
  pthread_create(&th, 0, paster, &pastes);
  const float la = 10.0f / 254.0f * (RP_FOLD + 1), lb = 221.0f / 254.0f * (RP_LEVEL + 1);
  for (int round = 0; round < 80; round++) {
    sq_n = 0;
    run(48000, B_32);
    for (int i = 0; i < sq_n; i++) {
      sq_ev *e = &sq_log[i];
      if (e->type != SQ_ON || e->track != 0) continue;
      ons++;
      int a = e->note == 60 && fabsf(e->vel - 100.0f / 127.0f) < 1e-4f && e->nlocks == 1 && fabsf(e->lsum - la) < 1e-3f;
      int b = e->note == 70 && fabsf(e->vel - 50.0f / 127.0f) < 1e-4f && e->nlocks == 1 && fabsf(e->lsum - lb) < 1e-3f;
      if (!a && !b && bad++ < 5) CHECK(0, "a torn trig: note %d vel %.3f, %d locks (sum %.3f)", e->note, e->vel, e->nlocks, e->lsum);
    }
  }
  paste_run = 0;
  pthread_join(th, 0);
  printf("  (paste: %ld pastes, %ld trigs, %ld torn)\n", pastes, ons, bad);
  CHECK(bad == 0, "%ld torn trigs of %ld", bad, ons);
  CHECK(ons > 300 && pastes > 1000, "the test did overlap: %ld trigs, %ld pastes", ons, pastes);
}

/* A3 (review-audio.md): a step 1 with a negative micro timing is never lost and never doubled – at PLAY (late, clamped to
   the start), at a cued pattern change and at a song row change (early, from the NEW pattern, in the old one's last ticks) */
static void t_early_step1(void)
{
  for (int m = 0; m < 2; m++) {                       /* PLAY from the top, then 4 loops of the same pattern */
    reset();
    trig(0, 0, 0, 60)->micro = -6;                    /* 6/24 of a step early = 1500 frames */
    trig(0, 0, 8, 68);
    cmd(RP_CMD_PLAY, 0, 0, 0, 0);
    run(4 * 96000 - 2000, m ? B_RANDOM : B_32);
    int n = count_note(0, 60);
    CHECK(n == 4, "PLAY: step 1 sounds %d times in 4 loops, want 4", n);
    pick(SQ_ON, 0);
    long w[4] = { 0, 96000 - 1500, 2 * 96000 - 1500, 3 * 96000 - 1500 };
    for (int i = 0, k = 0; i < count_on(0) && k < 4; i++) if (nt[i] == 60) { CHECK(near1(fr[i], (double)w[k]), "PLAY: step 1 #%d at %ld, want %ld", k, fr[i], w[k]); k++; }
  }

  reset();                                            /* a cued pattern whose step 1 is early */
  trig(0, 0, 0, 60); trig(0, 0, 8, 68);
  trig(1, 0, 0, 70)->micro = -6; trig(1, 0, 8, 78);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(30000, B_32);
  cmd(RP_CMD_PATTERN, 0, 1, 0, 0);
  run(3 * 96000 - 30000 - 2000, B_32);
  int n = count_on(0);
  CHECK(count_note(0, 70) == 2 && count_note(0, 60) == 1, "cue: new step 1 %d times (want 2), old step 1 %d (want 1)", count_note(0, 70), count_note(0, 60));
  pick(SQ_ON, 0);
  for (int i = 0, k = 0; i < n; i++) if (nt[i] == 70) { CHECK(near1(fr[i], (k + 1) * 96000.0 - 1500.0), "cue: step 1 #%d at %ld", k, fr[i]); k++; }

  reset();                                            /* a cue that comes after the early moment: late, on the bar, once */
  trig(0, 0, 0, 60); trig(1, 0, 0, 70)->micro = -6;
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(96000 - 500, B_32);
  cmd(RP_CMD_PATTERN, 0, 1, 0, 0);
  run(96000, B_32);
  n = count_on(0);
  CHECK(count_note(0, 70) == 2 && count_note(0, 60) == 1, "late cue: new step 1 %d times (want 2), old %d", count_note(0, 70), count_note(0, 60));
  pick(SQ_ON, 0);
  for (int i = 0, k = 0; i < n; i++) if (nt[i] == 70) { CHECK(near1(fr[i], k ? 2 * 96000.0 - 1500.0 : 96000.0), "late cue: #%d at %ld", k, fr[i]); k++; }

  reset();                                            /* the song: row 2's pattern starts early; its mutes count */
  RP.pat[0].length = 4; RP.pat[2].length = 4;
  trig(0, 0, 0, 60);
  trig(2, 0, 0, 80)->micro = -6;
  trig(2, 1, 0, 81)->micro = -6;                      /* track 2 is muted in row 2 */
  rp_song_row r0 = { 0, 1, 0, 0 }, r1 = { 2, 2, 1 << 1, 0 };
  RP.song[0] = r0; RP.song[1] = r1; RP.song_len = 2; RP.song_mode = 1; RP.song_loop = 0;
  rp_seq_block(1);
  cmd(RP_CMD_PLAY, 0, 0, 0, 0);
  run(3 * 24000 + 100, B_32);
  n = count_on(0);
  CHECK(count_note(0, 80) == 2 && count_on(1) == 0, "song: row 2's step 1 %d times (want 2), muted track %d", count_note(0, 80), count_on(1));
  pick(SQ_ON, 0);
  for (int i = 0, k = 0; i < n; i++) if (nt[i] == 80) { CHECK(near1(fr[i], (k + 1) * 24000.0 - 1500.0), "song: step 1 #%d at %ld", k, fr[i]); k++; }
  CHECK(sq_bad == 0, "voice arguments");
}

/* A1 (review-audio.md): a DAW loop. The host does not cut its block at the loop end: the block after it reports
   loop_start + the overshoot. The step AT the loop start must sound on its frame every pass, nothing past the loop end. */
static void host_loop(double a, double b) { host_loop_a = a; host_loop_b = b; sq_tr.loop = 1; sq_tr.loop_start = a; sq_tr.loop_end = b; }

static void t_host_loop(void)
{
  static const int blocks[5] = { 1, 32, 64, 256, 999 };
  static long ref_f[4096]; static int ref_n[4096], refc;
  for (int bi = 0; bi < 5; bi++) {                    /* a 1-beat loop over 8 passes */
    reset(); fix_block = blocks[bi];
    for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
    host(1, 0.0, 120.0f); host_loop(0.0, 1.0);
    run(8 * 24000 - 1, B_FIX);
    CHECK(count_note(0, 60) == 8, "1-beat loop, blocks of %d: step 1 sounds %d times, want 8", fix_block, count_note(0, 60));
    CHECK(count_note(0, 64) == 0, "1-beat loop, blocks of %d: step 5 (past the loop end) sounds %d times", fix_block, count_note(0, 64));
    int n = count_on(0);
    CHECK(n == 32, "1-beat loop, blocks of %d: %d trigs, want 32", fix_block, n);
    for (int i = 0; i < n && i < 32; i++)
      CHECK(nt[i] == 60 + i % 4 && near1(fr[i], i * 6000.0), "1-beat loop, blocks of %d: trig %d note %d at %ld", fix_block, i, nt[i], fr[i]);
  }

  for (int bi = 0; bi < 3; bi++) {                    /* a 4-bar loop over a 64-step pattern: identical for blocks of 1 / 64 / 256 */
    static const int bs[3] = { 1, 64, 256 };
    reset(); fix_block = bs[bi];
    RP.pat[0].length = 64;
    for (int s = 0; s < 64; s += 4) trig(0, 0, s, s);
    trig(0, 1, 3, 100)->micro = -9;                   /* track 2: an early trig inside the loop */
    host(1, 4.0, 120.0f); host_loop(4.0, 20.0);       /* bars 2-5: steps 17..64, then 1..16 */
    run(3 * 16 * 24000 - 1, B_FIX);
    int n = count_on(0);
    CHECK(n == 48, "4-bar loop, blocks of %d: %d trigs, want 48", fix_block, n);
    for (int i = 0; i < n && i < 48; i++) {
      int want = ((i % 16) * 4 + 16) % 64;
      CHECK(nt[i] == want && near1(fr[i], i * 24000.0), "4-bar loop, blocks of %d: trig %d note %d at %ld, want %d", fix_block, i, nt[i], fr[i], want);
    }
    int n1 = count_on(1);
    CHECK(n1 == 3, "4-bar loop: the early trig plays once a pass (%d)", n1);
    if (bi == 0) { refc = sq_n < 4096 ? sq_n : 4096; for (int i = 0; i < refc; i++) { ref_f[i] = sq_log[i].frame; ref_n[i] = sq_log[i].note * 16 + sq_log[i].type * 2 + sq_log[i].track; } }
    else {
      int same = sq_n == refc;
      for (int i = 0; i < refc && same; i++) same = ref_f[i] == sq_log[i].frame && ref_n[i] == sq_log[i].note * 16 + sq_log[i].type * 2 + sq_log[i].track;
      CHECK(same, "4-bar loop: blocks of %d give other events than blocks of 1 (%d vs %d)", fix_block, sq_n, refc);
    }
  }

  reset(); fix_block = 256;                           /* a loop on a non-step boundary: 0.1 .. 1.1 */
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
  host(1, 0.1, 120.0f); host_loop(0.1, 1.1);
  run(6 * 24000 - 1, B_FIX);
  int n = count_on(0);
  CHECK(n == 24 && count_note(0, 60) == 0 && count_note(0, 65) == 0, "loop 0.1-1.1: %d trigs, step 1 %d, step 6 %d", n, count_note(0, 60), count_note(0, 65));
  for (int i = 0; i < n && i < 24; i++)
    CHECK(nt[i] == 61 + i % 4 && near1(fr[i], (i / 4) * 24000.0 + (i % 4 + 1) * 6000.0 - 2400.0), "loop 0.1-1.1: trig %d note %d at %ld", i, nt[i], fr[i]);

  reset(); fix_block = 256;                           /* tempo change while a 1-beat loop plays */
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
  host(1, 0.0, 120.0f); host_loop(0.0, 1.0);
  run(256 * 150, B_FIX);                              /* 38400 frames: beat 1.6 -> 0.6 */
  double b0 = host_beat; long f0 = sq_frame;
  sq_n = 0; sq_tr.bpm = 140.0f;
  double fpb = 60.0 * 48000.0 / 140.0;
  run((long)(4 * fpb), B_FIX);
  n = count_on(0);
  int k1 = 0;
  for (int i = 0; i < n; i++) if (nt[i] == 60) {
    double want = f0 + (1.0 - b0) * fpb + k1 * fpb;
    CHECK(near1(fr[i], want), "tempo change: loop start %d at %ld, want %.1f", k1, fr[i], want); k1++;
  }
  CHECK(k1 == 4 && count_note(0, 64) == 0, "tempo change: step 1 %d times (want 4), step 5 %d", k1, count_note(0, 64));

  reset(); fix_block = 64;                            /* jumps: backwards and forwards, landing mid-step */
  for (int s = 0; s < 16; s++) trig(0, 0, s, 60 + s);
  host(1, 3.0, 120.0f);
  run(7680, B_FIX);                                   /* -> beat 3.32 */
  sq_n = 0; f0 = sq_frame; host_beat = 1.1;           /* backwards to the middle of step 5 */
  run(6000 * 2, B_FIX);
  n = count_on(0);
  CHECK(n == 2 && nt[0] == 65 && near1(fr[0], f0 + 0.15 * 24000.0) && nt[1] == 66, "backwards jump: %d trigs, first %d at %ld", n, nt[0], fr[0]);
  sq_n = 0; f0 = sq_frame; host_beat = 6.6;           /* forwards to the middle of step 11 of bar 2 */
  run(6000 * 2, B_FIX);
  n = count_on(0);
  CHECK(n == 2 && nt[0] == 71 && near1(fr[0], f0 + 0.15 * 24000.0), "forward jump: %d trigs, first %d at %ld", n, nt[0], fr[0]);
  CHECK(sq_bad == 0, "voice arguments");
}

static void t_garbage(void)
{
  reset();
  uint8_t *raw = (uint8_t *)&RP;
  int bad_ret = 0; long calls = 0;
  for (size_t i = 0; i < sizeof RP; i++) raw[i] = (uint8_t)brnd();      /* everything is garbage from the start */
  for (long f = 0; f < 480000; ) {
    uint32_t what = brnd() % 8;
    if (what < 3) { size_t at = brnd() % (sizeof RP - 4096); for (int i = 0; i < 4096; i++) raw[at + (size_t)i] = (uint8_t)brnd(); }
    else if (what == 3) { rp_pattern *p = &RP.pat[ST.pattern]; uint8_t *r = (uint8_t *)p->seq; for (size_t i = 0; i < sizeof p->seq; i++) r[i] = (uint8_t)brnd(); }
    else if (what == 4) { uint8_t *r = (uint8_t *)RP.song; for (size_t i = 0; i < sizeof RP.song + 12; i++) r[i] = (uint8_t)brnd(); }
    else if (what == 5) { for (int i = 0; i < 8; i++) { rp_pattern *p = &RP.pat[brnd() % 64]; p->length = (uint8_t)brnd(); p->scale = (uint8_t)brnd(); p->swing = (uint8_t)brnd(); p->per_track = (uint8_t)(brnd() & 1); } }
    else if (what == 6) { union { float f; uint32_t u; } u; u.u = brnd(); RP.bpm = u.f; u.u = brnd(); RP.pat[ST.pattern].bpm = u.f; if (brnd() & 1) RP.bpm = (float)(brnd() % 500); }
    else {
      union { double d; uint64_t u; } u; u.u = ((uint64_t)brnd() << 32) | brnd();
      sq_tr.has = (int32_t)(brnd() & 1); sq_tr.playing = (int32_t)(brnd() & 1);
      sq_tr.beat = (brnd() & 3) ? (double)(brnd() % 100000) / 16.0 - 50.0 : u.d;
      union { float f; uint32_t u; } v; v.u = brnd(); sq_tr.bpm = (brnd() & 1) ? v.f : (float)(brnd() % 400);
    }
    if (!(brnd() & 7)) RP.song_mode = (uint8_t)(brnd() & 1);
    if (brnd() & 3) { RP.bpm = 200.0f + (float)(brnd() % 300); RP.tempo_per_pattern = 0; }   /* mostly fast: more happens */
    for (int k = 0; k < 3 && !(brnd() & 3); k++) {
      union { float f; uint32_t u; } v; v.u = brnd();
      rp_cmd c = { (uint8_t)(brnd() % 16), (uint8_t)brnd(), (uint8_t)((brnd() & 1) ? brnd() % 70 : brnd()), (uint8_t)brnd(), v.f };
      if (brnd() & 3) c.type = (uint8_t)(RP_CMD_PLAY + brnd() % 6);
      if (c.type == RP_CMD_STOP && (brnd() & 3)) c.type = RP_CMD_PLAY;
      rp_seq_cmd(&c);
    }
    if (brnd() & 1) { rp_pattern *p = &RP.pat[ST.pattern]; uint8_t *r = (uint8_t *)p->seq; for (size_t i = 0; i < sizeof p->seq; i++) r[i] = (uint8_t)brnd(); }
    if (!(brnd() & 3)) RP.solo = 0;
    if (!(brnd() & 3)) RP.mute = 0;
    int b = 1 + (int)(brnd() % 256);
    for (int rep = 0; rep < 5; rep++) {
      rp_seq_block(b);
      int left = b;
      while (left) {
        int n = left > 32 ? 32 : left, r = rp_seq_run(n);
        if (r < 1 || r > n) { bad_ret++; r = n; }
        sq_frame += r; left -= r;
      }
      if (sq_tr.playing) sq_tr.beat += (double)b / 24000.0;
      f += b;
      if (ST.pattern < 0 || ST.pattern >= RP_PATTERNS) bad_ret++;
      for (int t = 0; t < RP_TRACKS; t++) if (ST.step[t] < -1 || ST.step[t] >= RP_STEPS) bad_ret++;
      if (!(ST.bpm >= 20.0f && ST.bpm <= 400.0f)) bad_ret++;
      if (ST.song_row < -1 || ST.song_row >= RP_SONG_ROWS || ST.cued < -1 || ST.cued >= RP_PATTERNS) bad_ret++;
      calls += sq_n; sq_n = 0;
    }
  }
  CHECK(bad_ret == 0, "bad returns / status: %d", bad_ret);
  CHECK(calls > 300, "the garbage did play: %ld voice calls", calls);
  printf("  (garbage: %ld voice calls)\n", calls);
  CHECK(sq_bad == 0, "bad voice arguments: %d", sq_bad);
}

/* rp_seq_beat_phase: quarters since PLAY, right at every master scale, running on across pattern wraps whatever the
   pattern's length (the metronome's clock; review A4: 3 or 5 steps must not restart the quarters) */
static void t_beat_phase(void)
{
  static const int PERQ[7] = { 48, 24, 12, 8, 6, 4, 3 };     /* base ticks per tick, as rp_seq.c */
  for (int sc = 0; sc < 7; sc++) {
    reset();
    CHECK(rp_seq_beat_phase() < 0.0f, "stopped: -1");
    int len = sc & 1 ? 5 : 3 + sc * 2;                       /* odd and even lengths */
    RP.pat[0].scale = (uint8_t)sc; RP.pat[0].length = (uint8_t)len;
    trig(0, 0, 0, 60);
    double lq = len * 24.0 * PERQ[sc] / 576.0;                /* the pattern's length in quarters */
    CHECK(lq > 0.0, "length");
    cmd(RP_CMD_PLAY, 0, 0, 0, 0);
    long at[5] = { 1000, 23999, 24000 * 3 + 17, 24000 * 9 + 5, 24000 * 37 + 12001 };
    for (int k = 0; k < 5; k++) {
      run(at[k] - sq_frame, k & 1 ? B_RANDOM : B_32);
      double want = (double)sq_frame / 24000.0, got = rp_seq_beat_phase();
      double d = fabs(got - want);
      CHECK(d < 2.5e-4, "scale %d at frame %ld: %.5f quarters, want %.5f", sc, sq_frame, got, want);
    }
    cmd(RP_CMD_STOP, 0, 0, 0, 0);
    CHECK(rp_seq_beat_phase() < 0.0f, "stopped again: -1");
  }
}

int main(void)
{
  t_beat_phase();      printf("beat phase done\n");
  t_timing();          printf("timing done\n");
  t_drift();           printf("drift done\n");
  t_blocks();          printf("blocks done\n");
  t_swing_micro();     printf("swing / micro done\n");
  t_polymeter();       printf("polymeter done\n");
  t_lengths();         printf("lengths done\n");
  t_retrig();          printf("retrig done\n");
  t_conditions();      printf("conditions done\n");
  t_locks();           printf("locks done\n");
  t_mutes();           printf("mutes done\n");
  t_pattern_change();  printf("pattern change done\n");
  t_transport();       printf("transport done\n");
  t_song();            printf("song done\n");
  t_host();            printf("host done\n");
  t_host_loop();       printf("host loop done\n");
  t_early_step1();     printf("early step 1 done\n");
  t_paste_atomic();    printf("paste atomic done\n");
  t_song_edit();       printf("song edit done\n");
  t_same_tick();       printf("same tick done\n");
  t_garbage();         printf("garbage done\n");
  if (fails) { printf("FAIL test_seq: %d checks failed\n", fails); return 1; }
  printf("PASS test_seq\n");
  return 0;
}
