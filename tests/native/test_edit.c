/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – native tests of the editing API (rp_edit.c):
 *   sh tests/native/run.sh tests/native/test_edit.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_core.c \
 *      tests/native/stub_voice_for_seq.c */
#include <stdio.h>
#include <math.h>
#include "rp.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __func__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static rp_track_seq *sq(int t) { return &rp_pat()->seq[t]; }
static int lanes_used(int t) { int n = 0; for (int k = 0; k < RP_LOCK_LANES; k++) n += sq(t)->lock_param[k] != 0xFF; return n; }
static void drain(void) { rp_cmd c; while (rp_cmd_pop(&c)) { } }

static void t_init(void)
{
  rp_pattern *p = &RP.pat[5];
  memset(p, 0xAA, sizeof *p);
  rp_pattern_init(p);
  CHECK(p->length == 16 && p->swing == 50 && p->scale == 4 && p->bpm == 108.0f && p->used == 0 && p->per_track == 0, "pattern defaults");
  for (int t = 0; t < RP_TRACKS; t++) {
    CHECK(p->seq[t].length == 16 && p->seq[t].scale == 4, "track defaults");
    for (int k = 0; k < RP_LOCK_LANES; k++) CHECK(p->seq[t].lock_param[k] == 0xFF, "lanes free");
    for (int s = 0; s < RP_STEPS; s++) CHECK(p->seq[t].step[s].flags == 0, "no trigs");
    CHECK(p->sound[t].name[0] == 'A' + t, "the factory kit");
  }
}

static void t_toggle(void)
{
  rp_core_init(); rp_edit_clean();
  CHECK(!rp_edit_dirty() && rp_pat()->used == 0, "clean");
  int f = rp_edit_step_toggle(0, 3);
  rp_step *s = &sq(0)->step[3];
  CHECK(f == RP_ST_TRIG && s->flags == RP_ST_TRIG && s->note == 60 && s->vel == 100 && s->len == 4 && s->micro == 0 && s->cond == 0 && s->retrig == 0,
        "a new trig: note 60, velocity 100, one step");
  CHECK(rp_edit_dirty() && rp_pat()->used == 1, "touched");
  rp_edit_lock_set(0, 3, RP_FOLD, 0.7f);
  f = rp_edit_step_toggle(0, 3);
  CHECK(f == 0 && s->flags == 0 && !rp_edit_step_has_locks(0, 3) && lanes_used(0) == 0, "a trig's locks go with it");
  CHECK(rp_edit_step_toggle(9, 0) == 0 && rp_edit_step_toggle(0, 64) == 0 && rp_edit_step_toggle(-1, 0) == 0, "out of range");
  /* the last note entered (live recording) becomes the note of new trigs on that track */
  ST.playing = 1; ST.tick = 0;
  rp_edit_rec_note(2, 67, 0.5f);
  ST.playing = 0;
  rp_edit_step_toggle(2, 8);
  CHECK(sq(2)->step[8].note == 67 && sq(1)->step[8].note == 0, "last note");
  rp_edit_step_toggle(1, 8);
  CHECK(sq(1)->step[8].note == 60, "other tracks keep their own");
  rp_edit_clean();
  CHECK(!rp_edit_dirty(), "clean again");
}

static void t_locks(void)
{
  rp_core_init();
  CHECK(rp_edit_lock_get(0, 0, RP_FOLD) < 0.0f && !rp_edit_step_has_locks(0, 0), "none yet");
  CHECK(rp_edit_lock_set(0, 0, RP_FOLD, 0.25f) == 1, "set");
  CHECK(sq(0)->step[0].flags == RP_ST_LOCK, "a lock on an empty step makes it a lock trig");
  CHECK(lanes_used(0) == 1 && rp_edit_step_has_locks(0, 0), "one lane");
  rp_edit_step_toggle(0, 1);
  rp_edit_lock_set(0, 1, RP_FOLD, 1.0f);
  CHECK(sq(0)->step[1].flags == RP_ST_TRIG && lanes_used(0) == 1, "same parameter, same lane; a trig stays a trig");
  /* round trip of every byte value */
  for (int v = 0; v <= 254; v++) {
    float x = (float)v / 254.0f;
    rp_edit_lock_set(0, 2, RP_PAN, x);
    CHECK(fabsf(rp_edit_lock_get(0, 2, RP_PAN) - x) < 1e-6f, "round trip %d", v);
  }
  rp_edit_lock_set(0, 2, RP_PAN, 0.0f);
  CHECK(rp_edit_lock_get(0, 2, RP_PAN) == 0.0f, "a lock to 0 is a lock (not 'none')");
  rp_edit_lock_set(0, 2, RP_PAN, 7.0f);  CHECK(rp_edit_lock_get(0, 2, RP_PAN) == 1.0f, "clamped high");
  rp_edit_lock_set(0, 2, RP_PAN, -3.0f); CHECK(rp_edit_lock_get(0, 2, RP_PAN) == 0.0f, "clamped low");
  CHECK(fabsf(rp_edit_lock_get(0, 0, RP_FOLD) - 0.25f) < 0.003f && rp_edit_lock_get(0, 1, RP_FOLD) == 1.0f, "values kept");
  CHECK(rp_edit_lock_get(0, 5, RP_FOLD) < 0.0f && rp_edit_lock_get(1, 0, RP_FOLD) < 0.0f, "other steps / tracks unlocked");
  /* eight lanes, the ninth parameter finds none */
  for (int i = 0; i < 6; i++) CHECK(rp_edit_lock_set(0, 10, RP_H1 + i, 0.5f) == 1, "lane %d", i + 2);
  CHECK(lanes_used(0) == 8, "all lanes in use: %d", lanes_used(0));
  CHECK(rp_edit_lock_set(0, 10, RP_WOOD, 0.5f) == 0 && rp_edit_lock_get(0, 10, RP_WOOD) < 0.0f, "no free lane");
  CHECK(rp_edit_lock_set(0, 11, RP_H1, 0.9f) == 1, "but a parameter that has a lane can lock more steps");
  CHECK(rp_edit_lock_set(1, 10, RP_WOOD, 0.5f) == 1, "lanes are per track");
  /* freeing */
  rp_edit_lock_clear(0, 2, RP_PAN);
  CHECK(lanes_used(0) == 7 && rp_edit_lock_get(0, 2, RP_PAN) < 0.0f && sq(0)->step[2].flags == 0, "the last lock frees the lane (and the lock trig)");
  rp_edit_lock_clear(0, 10, RP_H1);
  CHECK(lanes_used(0) == 7, "H1 still locked on step 12");
  rp_edit_lock_clear(0, 11, RP_H1);
  CHECK(lanes_used(0) == 6, "now free");
  CHECK(rp_edit_lock_set(0, 20, RP_WOOD, 0.5f) == 1 && lanes_used(0) == 7, "a freed lane is reused");
  rp_edit_lock_clear(0, 10, -1);
  CHECK(!rp_edit_step_has_locks(0, 10) && lanes_used(0) == 2 && sq(0)->step[10].flags == 0, "all of a step's locks: %d lanes left", lanes_used(0));
  rp_edit_lock_clear(0, 1, RP_FOLD);
  CHECK(sq(0)->step[1].flags == RP_ST_TRIG, "a note trig survives losing its locks");
  CHECK(rp_edit_lock_set(0, 0, RP_P_COUNT, 0.5f) == 0 && rp_edit_lock_set(0, 0, -1, 0.5f) == 0 && rp_edit_lock_set(8, 0, 0, 0.5f) == 0, "out of range");
  /* clears */
  rp_edit_step_toggle(0, 30); rp_edit_lock_set(0, 30, RP_SEND, 0.3f);
  rp_edit_step_clear(0, 30);
  CHECK(sq(0)->step[30].flags == 0 && rp_edit_lock_get(0, 30, RP_SEND) < 0.0f, "step clear");
  float lvl = rp_snd(0)->p[RP_LEVEL];
  sq(0)->length = 12;
  rp_edit_track_clear(0);
  int any = 0; for (int s = 0; s < RP_STEPS; s++) any |= sq(0)->step[s].flags;
  CHECK(!any && lanes_used(0) == 0 && rp_snd(0)->p[RP_LEVEL] == lvl && sq(0)->length == 12, "track clear keeps the sound and the length");
  CHECK(lanes_used(1) == 1, "other tracks untouched");
  rp_edit_step_toggle(3, 3);
  rp_edit_pattern_clear();
  CHECK(lanes_used(1) == 0 && sq(3)->step[3].flags == 0 && rp_pat()->length == 16 && rp_snd(3)->name[0] == 'D', "pattern clear");
}

static void t_shift(void)
{
  rp_core_init();
  rp_pat()->length = 8;
  rp_edit_step_toggle(0, 0); sq(0)->step[0].note = 50;
  rp_edit_step_toggle(0, 7); sq(0)->step[7].note = 57;
  rp_edit_lock_set(0, 7, RP_FOLD, 1.0f);
  rp_edit_step_toggle(0, 12); sq(0)->step[12].note = 99;     /* outside the length: stays */
  rp_edit_track_shift(0, 1);
  CHECK(sq(0)->step[1].note == 50 && sq(0)->step[1].flags && sq(0)->step[0].note == 57 && !sq(0)->step[7].flags, "right: the last step comes round");
  CHECK(rp_edit_lock_get(0, 0, RP_FOLD) == 1.0f && rp_edit_lock_get(0, 7, RP_FOLD) < 0.0f, "locks move with their steps");
  CHECK(sq(0)->step[12].note == 99 && !sq(0)->step[8].flags, "steps past the length stay");
  rp_edit_track_shift(0, -1); rp_edit_track_shift(0, -1);
  CHECK(sq(0)->step[7].note == 50 && sq(0)->step[6].note == 57 && rp_edit_lock_get(0, 6, RP_FOLD) == 1.0f && !sq(0)->step[0].flags, "left twice");
  for (int i = 0; i < 8; i++) rp_edit_track_shift(0, 1);
  CHECK(sq(0)->step[7].note == 50 && sq(0)->step[6].note == 57, "a full turn changes nothing");
  rp_pat()->per_track = 1; sq(0)->length = 64;
  rp_edit_track_shift(0, 1);
  CHECK(sq(0)->step[13].note == 99 && sq(0)->step[8].note == 50, "per-track length");
  sq(0)->length = 1; rp_edit_track_shift(0, 1); sq(0)->length = 200; rp_edit_track_shift(0, -1); rp_edit_track_shift(0, 1);
  CHECK(sq(0)->step[13].note == 99, "odd lengths are safe");
}

static void t_copy(void)
{
  rp_core_init();
  rp_edit_paste_step(0, 0); rp_edit_paste_track(0); rp_edit_paste_pattern();
  CHECK(sq(0)->step[0].flags == 0 && rp_pat()->used == 0, "pasting from an empty clipboard does nothing");
  rp_edit_step_toggle(0, 2);
  rp_step *s = &sq(0)->step[2]; s->note = 72; s->vel = 33; s->len = 9; s->micro = -7; s->cond = RP_C_P50; s->retrig = 3; s->flags |= RP_ST_SLIDE;
  rp_edit_lock_set(0, 2, RP_FOLD, 0.5f); rp_edit_lock_set(0, 2, RP_SEND, 1.0f);
  rp_edit_copy_step(0, 2);
  rp_edit_lock_set(3, 9, RP_WOOD, 0.1f);              /* the target has another lock: it goes */
  rp_edit_paste_step(3, 9);
  CHECK(memcmp(&sq(3)->step[9], s, sizeof *s) == 0, "the step");
  CHECK(fabsf(rp_edit_lock_get(3, 9, RP_FOLD) - 0.5f) < 0.003f && rp_edit_lock_get(3, 9, RP_SEND) == 1.0f && rp_edit_lock_get(3, 9, RP_WOOD) < 0.0f, "its locks");
  CHECK(lanes_used(3) == 2, "lanes on the target: %d", lanes_used(3));
  rp_edit_step_clear(0, 2);
  rp_edit_paste_step(0, 40);
  CHECK(sq(0)->step[40].note == 72 && rp_edit_lock_get(0, 40, RP_SEND) == 1.0f, "the clipboard outlives its source");

  rp_snd(3)->p[RP_FOLD] = 0.77f; sq(3)->length = 7; sq(3)->scale = 6;
  rp_edit_copy_track(3);
  rp_edit_paste_track(5);
  CHECK(memcmp(sq(5), sq(3), sizeof(rp_track_seq)) == 0 && rp_snd(5)->p[RP_FOLD] == 0.77f && rp_snd(5)->name[0] == 'D', "track: steps + locks + sound");

  rp_pat()->swing = 61; rp_pat()->length = 48;
  rp_edit_copy_pattern();
  ST.pattern = 9;
  CHECK(RP.pat[9].used == 0, "target unused");
  rp_edit_paste_pattern();
  CHECK(RP.pat[9].swing == 61 && RP.pat[9].length == 48 && RP.pat[9].seq[3].step[9].note == 72 && RP.pat[9].used == 1, "pattern");
  CHECK(memcmp(&RP.pat[9].seq, &RP.pat[0].seq, sizeof RP.pat[0].seq) == 0, "all of it");
  ST.pattern = 0;
}

static void t_rec(void)
{
  rp_core_init();
  ST.playing = 0; ST.tick = 30;
  rp_edit_rec_note(0, 64, 1.0f);
  int any = 0; for (int s = 0; s < RP_STEPS; s++) any |= sq(0)->step[s].flags;
  CHECK(!any, "nothing is recorded while stopped");
  ST.playing = 1;
  ST.tick = 2 * 24 + 5;  rp_edit_rec_note(0, 64, 0.5f);          /* a little late on step 3 */
  CHECK(sq(0)->step[2].flags == RP_ST_TRIG && sq(0)->step[2].note == 64 && sq(0)->step[2].micro == 5 && sq(0)->step[2].vel == 64 && sq(0)->step[2].len == 4,
        "late: step 3, micro +5");
  ST.tick = 4 * 24 - 4;  rp_edit_rec_note(0, 65, 1.0f);          /* a little early for step 5 */
  CHECK(sq(0)->step[4].flags == RP_ST_TRIG && sq(0)->step[4].note == 65 && sq(0)->step[4].micro == -4 && sq(0)->step[4].vel == 127, "early: step 5, micro -4");
  ST.tick = 6 * 24 + 11; rp_edit_rec_note(0, 66, 1.0f);  CHECK(sq(0)->step[6].micro == 11, "+11 stays");
  ST.tick = 8 * 24 + 12; rp_edit_rec_note(0, 67, 1.0f);  CHECK(sq(0)->step[9].micro == -12 && !sq(0)->step[8].flags, "the middle goes to the next step");
  ST.tick = 16 * 24 - 2; rp_edit_rec_note(0, 68, 0.0f);          /* just before the bar: step 1, early */
  CHECK(sq(0)->step[0].note == 68 && sq(0)->step[0].micro == -2 && sq(0)->step[0].vel == 1, "wraps to step 1");
  sq(0)->step[2].flags |= RP_ST_ACCENT; sq(0)->step[2].len = 9;
  ST.tick = 2 * 24;      rp_edit_rec_note(0, 70, 1.0f);
  CHECK(sq(0)->step[2].note == 70 && sq(0)->step[2].micro == 0 && sq(0)->step[2].len == 9 && sq(0)->step[2].flags == (RP_ST_TRIG | RP_ST_ACCENT), "overdub keeps the step's length");
  /* a track with its own speed and length */
  rp_pat()->per_track = 1; sq(1)->scale = 6; sq(1)->length = 8;   /* 2x: two of its steps per master step */
  ST.tick = 3 * 24 + 1;  rp_edit_rec_note(1, 71, 1.0f);           /* = its tick 146 = step 7, +2 */
  CHECK(sq(1)->step[6].note == 71 && sq(1)->step[6].micro == 2, "2x track");
  ST.tick = 5 * 24;      rp_edit_rec_note(1, 72, 1.0f);           /* its tick 240, 8 steps long: 240 % 192 = 48 -> step 3 */
  CHECK(sq(1)->step[2].note == 72 && sq(1)->step[2].micro == 0, "its own length");
  rp_pat()->length = 0; sq(1)->length = 0; ST.tick = 123456; rp_edit_rec_note(1, 300, 9.0f); rp_edit_rec_note(9, 1, 1.0f);
  CHECK(sq(1)->step[0].note == 127 && sq(1)->step[0].vel == 127, "garbage is clamped");
  ST.playing = 0; ST.tick = 0;
}

static void t_select(void)
{
  rp_core_init(); drain();
  rp_snd(2)->p[RP_FOLD] = 0.9f; rp_snd(2)->name[0] = 'Z';
  RP.pat[7].sound[2].p[RP_FOLD] = 0.1f; RP.pat[7].used = 1;
  rp_edit_select_pattern(3, 0);
  rp_cmd c;
  CHECK(rp_cmd_pop(&c) && c.type == RP_CMD_PATTERN && c.a == 3 && c.b == 0, "the cue command");
  CHECK(RP.pat[3].sound[2].p[RP_FOLD] == 0.9f && RP.pat[3].sound[2].name[0] == 'Z', "an unused pattern inherits the kit");
  CHECK(RP.pat[3].used == 0, "inheriting is not editing");
  rp_edit_select_pattern(7, 1);
  CHECK(rp_cmd_pop(&c) && c.type == RP_CMD_PATTERN && c.a == 7 && c.b == 1, "the immediate command");
  CHECK(RP.pat[7].sound[2].p[RP_FOLD] == 0.1f, "a used pattern keeps its own kit");
  rp_edit_select_pattern(0, 1); rp_cmd_pop(&c);
  CHECK(rp_snd(2)->p[RP_FOLD] == 0.9f, "selecting the current pattern changes nothing");
  rp_edit_select_pattern(64, 1); rp_edit_select_pattern(-1, 0);
  CHECK(!rp_cmd_pop(&c), "out of range: nothing sent");
}

static void t_song(void)
{
  rp_core_init(); rp_edit_clean();
  ST.pattern = 4; rp_edit_song_insert(0);
  ST.pattern = 5; rp_edit_song_insert(1);
  ST.pattern = 6; rp_edit_song_insert(1);                 /* in between */
  ST.pattern = 7; rp_edit_song_insert(99);                /* past the end: appended */
  CHECK(RP.song_len == 4 && RP.song[0].pattern == 4 && RP.song[1].pattern == 6 && RP.song[2].pattern == 5 && RP.song[3].pattern == 7, "insert");
  CHECK(RP.song[1].repeats == 1 && RP.song[1].mutes == 0 && RP.song[1].flags == 0 && rp_edit_dirty(), "a new row: once, nothing muted");
  rp_edit_song_delete(1);
  CHECK(RP.song_len == 3 && RP.song[0].pattern == 4 && RP.song[1].pattern == 5 && RP.song[2].pattern == 7 && RP.song[3].repeats == 0, "delete");
  rp_edit_song_delete(7); rp_edit_song_delete(-1);
  CHECK(RP.song_len == 3, "out of range");
  for (int i = 0; i < 80; i++) rp_edit_song_insert(0);
  CHECK(RP.song_len == RP_SONG_ROWS && RP.song[63].pattern == 7, "full at 64 rows");
  for (int i = 0; i < 80; i++) rp_edit_song_delete(0);
  CHECK(RP.song_len == 0, "empty again");
  ST.pattern = 0;
}

int main(void)
{
  t_init(); t_toggle(); t_locks(); t_shift(); t_copy(); t_rec(); t_select(); t_song();
  if (fails) { printf("FAIL test_edit: %d checks failed\n", fails); return 1; }
  printf("PASS test_edit\n");
  return 0;
}
