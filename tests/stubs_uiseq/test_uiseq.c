/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ native test: the SEQ and MATRIX pages' control logic, driven with events exactly as the core hands them over,
 * against the real rp_edit.c / rp_params.c and the fixed project of stub_factory.c. Every tab is also drawn through
 * recording stand-ins (native_ui.c) that fail on a caption over 7 characters, a missing value column, a pad light
 * left unset, or anything drawn outside the body (which now ends at the legend strip, y 200).
 * Also (review R03-R06): destructive soft keys ask first (SURE?) and offer one UNDO, timed and cancelled like rp_ui.c;
 * the legend strip says what A / B / DATA / PUSH do on each tab; latched SHIFT works like held SHIFT; FOCUS items stay
 * inside the body.
 *   sh tests/stubs_uiseq/test.sh
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "rp_ui.h"
#include "native_ui.h"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static const rp_page *PG;
/* the event as rp_ui.c's wrapper hands it on: an action that neither confirmed nor undid disarms SURE? / UNDO */
static int ev(int type, int id, int down, float value)
{
  vibe_event e; memset(&e, 0, sizeof e); e.type = (uint8_t)type; e.id = (uint8_t)id; e.down = (uint8_t)down; e.value = value;
  int act = type == VIBE_EV_ENCODER || ((type == VIBE_EV_BUTTON || type == VIBE_EV_PAD) && down) || (type == VIBE_EV_TOUCH && id == VIBE_TOUCH_DOWN);
  int r = PG->event(&e);
  if (act) nat_action();
  return r;
}
static void btn(int id) { ev(VIBE_EV_BUTTON, id, 1, 0); ev(VIBE_EV_BUTTON, id, 0, 0); }
static void btn2(int id) { btn(id); btn(id); }   /* a destructive key: press, SURE?, press */
static void pad(int id) { ev(VIBE_EV_PAD, id, 1, 0.8f); ev(VIBE_EV_PAD, id, 0, 0); }
static int  enc(int id, float v) { return ev(VIBE_EV_ENCODER, id, 0, v); }
static int  touch(int x, int y) { return ev(VIBE_EV_TOUCH, VIBE_TOUCH_DOWN, 1, (float)(y * 512 + x)); }
static void frame(void)
{
  NAT.values = 0; NAT.pads_set = 0; int sk = NAT.softkeys; nat_frame();
  UI.frame++;
  PG->draw(); PG->pads();
  CHECK(NAT.values == 0xF);            /* all four value columns, every frame */
  CHECK(NAT.softkeys == sk + 1);       /* the soft keys, once */
  CHECK(NAT.pads_set == 0xFFFF);       /* all 16 pad lights */
}
static int last_cmd(rp_cmd *out) { rp_cmd c; int n = 0; while (rp_cmd_pop(&c)) { *out = c; n++; } return n; }
static rp_step *S(int t, int s) { return &rp_pat()->seq[t].step[s]; }
static rp_sound *K(void) { return rp_snd(UI.track); }
static int on(int s, int d) { return (K()->mtx_on[s] >> d) & 1; }

static void test_seq(void)
{
  rp_cmd c;
  PG = &RP_PG_SEQ; UI.page = RPP_SEQ; UI.tab[RPP_SEQ] = 0; UI.track = 0; PG->enter();
  frame();
  /* GRID: a tap toggles */
  CHECK(!(S(0, 1)->flags & RP_ST_TRIG)); pad(1); CHECK(S(0, 1)->flags & RP_ST_TRIG); CHECK(UI.held_step == -1);
  pad(1); CHECK(!(S(0, 1)->flags & (RP_ST_TRIG | RP_ST_LOCK)));
  /* hold + a value = a lock; the release must not toggle. On an empty step it leaves a lock trig */
  ev(VIBE_EV_PAD, 1, 1, 1); CHECK(UI.held_step == 1); frame();
  enc(VE_1, 10); CHECK(rp_edit_lock_get(0, 1, RP_FOLD) >= 0.0f);
  ev(VIBE_EV_PAD, 1, 0, 0); CHECK(UI.held_step == -1); CHECK((S(0, 1)->flags & (RP_ST_TRIG | RP_ST_LOCK)) == RP_ST_LOCK);
  CHECK(rp_edit_lock_get(0, 1, RP_FOLD) >= 0.0f);
  /* … on a note trig the trig stays */
  ev(VIBE_EV_PAD, 0, 1, 1); enc(VE_4, -5); ev(VIBE_EV_PAD, 0, 0, 0);
  CHECK(S(0, 0)->flags & RP_ST_TRIG); CHECK(rp_edit_lock_get(0, 0, RP_LPG_DECAY) >= 0.0f);
  /* a key while holding = the step's note; without a hold the note is not the page's */
  CHECK(ev(VIBE_EV_NOTE, 67, 1, 0.9f) == 0);
  ev(VIBE_EV_PAD, 0, 1, 1); CHECK(ev(VIBE_EV_NOTE, 67, 1, 0.9f) == 1); ev(VIBE_EV_PAD, 0, 0, 0);
  CHECK(S(0, 0)->note == 67); CHECK(S(0, 0)->flags & RP_ST_TRIG);
  CHECK(last_cmd(&c) && c.type == RP_CMD_PREVIEW && c.a == 67);
  /* two pads held: each release is judged on its own */
  ev(VIBE_EV_PAD, 2, 1, 1); ev(VIBE_EV_PAD, 3, 1, 1); CHECK(UI.held_step == 3); enc(VE_1, 5);
  ev(VIBE_EV_PAD, 3, 0, 0); CHECK(UI.held_step == 2); ev(VIBE_EV_PAD, 2, 0, 0); CHECK(UI.held_step == -1);
  CHECK((S(0, 3)->flags & (RP_ST_TRIG | RP_ST_LOCK)) == RP_ST_LOCK); CHECK(S(0, 2)->flags & RP_ST_TRIG);
  pad(2); pad(3);                                   /* tidy: both off again */
  CHECK(!S(0, 2)->flags && !S(0, 3)->flags && !rp_edit_step_has_locks(0, 3));
  /* without pads: A the step, DATA push on / off, B the note, ENTER holds it for locks */
  btn2(VB_F5); CHECK(strstr(NAT.toast, "CLEARED") != 0); CHECK(!S(0, 0)->flags);     /* CLEAR: the track (twice) */
  CHECK(enc(VE_A, -100) == 1); enc(VE_A, 3); btn(VB_DATA_PUSH); CHECK(S(0, 3)->flags & RP_ST_TRIG);
  int n0 = S(0, 3)->note; CHECK(enc(VE_B, 2) == 1); CHECK(S(0, 3)->note == n0 + 2);
  btn(VB_ENTER); CHECK(UI.held_step == 3); frame();
  enc(VE_2, 8); CHECK(rp_edit_lock_get(0, 3, RP_SCAN_CENTER) >= 0.0f);
  enc(VE_A, 1); CHECK(UI.held_step == 4);           /* the latch walks with the cursor */
  enc(VE_A, -1);
  btn2(VB_F5); CHECK(!rp_edit_step_has_locks(0, 3)); /* held: F5 = NO LOCK (twice) */
  btn(VB_ENTER); CHECK(UI.held_step == -1);
  CHECK(enc(VE_DATA, 1) == 0);                      /* DATA stays global (the pattern) */
  /* B on an empty step places a note first */
  enc(VE_A, 2); CHECK(!S(0, 5)->flags); enc(VE_B, 1); CHECK(S(0, 5)->flags & RP_ST_TRIG); CHECK(S(0, 5)->vel > 0);
  /* touch: a tap on a step */
  CHECK(touch(30 + 9 * 18 + 6 + 8, 77 + 10) == 1); CHECK(S(0, 9)->flags & RP_ST_TRIG);
  CHECK(touch(400, 77 + 3 * 13 + 4) == 1); CHECK(UI.track == 3); UI.track = 0;
  /* SHIFT + A rotates the track (within its length) and back */
  UI.shift = 1; enc(VE_A, 1); CHECK((S(0, 10)->flags & RP_ST_TRIG) && !(S(0, 9)->flags & RP_ST_TRIG));
  enc(VE_A, -1); UI.shift = 0; CHECK(S(0, 9)->flags & RP_ST_TRIG);
  /* soft keys */
  ev(VIBE_EV_BUTTON, VB_F2, 1, 0); CHECK(NAT.fill == 1); ev(VIBE_EV_BUTTON, VB_F2, 0, 0); CHECK(NAT.fill == 0);
  enc(VE_A, -100); enc(VE_A, 16); CHECK(UI.seq_page == 1); pad(0); CHECK(S(0, 16)->flags & RP_ST_TRIG);   /* A walks the pages */
  enc(VE_A, -16); CHECK(UI.seq_page == 0);
  btn(VB_F3); btn(VB_F6); CHECK(UI.track == 1); btn2(VB_F4); CHECK(S(1, 9)->flags & RP_ST_TRIG); CHECK(S(1, 16)->flags & RP_ST_TRIG);
  btn2(VB_F5); CHECK(!S(1, 9)->flags);
  UI.shift = 1; btn(VB_F6); UI.shift = 0; CHECK(UI.track == 0);
  frame();

  /* STEP */
  UI.tab[RPP_SEQ] = 1; frame();
  enc(VE_A, -100); enc(VE_A, 3);                    /* the cursor on step 4 (index 3) */
  int v0 = S(0, 3)->vel; enc(VE_2, -10); CHECK(S(0, 3)->vel == v0 - 10);
  enc(VE_3, 6); CHECK(S(0, 3)->len == 10); enc(VE_4, -30); CHECK(S(0, 3)->micro == -23);
  btn(VB_F5); frame(); CHECK(NAT.lit & 16);         /* F5 = ROW 2 */
  enc(VE_1, 7); CHECK(S(0, 3)->cond == RP_C_1ST); enc(VE_1, 500); CHECK(S(0, 3)->cond == RP_C_COUNT - 1); enc(VE_1, -500); CHECK(S(0, 3)->cond == 0);
  enc(VE_2, 20); CHECK(S(0, 3)->retrig == 8); enc(VE_3, 1); CHECK(S(0, 3)->flags & RP_ST_SLIDE); enc(VE_4, 1); CHECK(S(0, 3)->flags & RP_ST_ACCENT);
  enc(VE_3, -1); CHECK(!(S(0, 3)->flags & RP_ST_SLIDE));
  frame(); btn(VB_F5);
  btn(VB_F4); CHECK((S(0, 3)->flags & (RP_ST_TRIG | RP_ST_LOCK)) == RP_ST_LOCK); frame();
  enc(VE_2, 5); CHECK(S(0, 3)->vel == v0 - 10);     /* no note: velocity is not there to turn */
  btn(VB_F4); CHECK(!(S(0, 3)->flags & (RP_ST_TRIG | RP_ST_LOCK))); frame();
  btn(VB_F4); CHECK(S(0, 3)->flags & RP_ST_TRIG);
  last_cmd(&c); btn(VB_F2); CHECK(last_cmd(&c) == 1 && c.type == RP_CMD_PREVIEW && c.track == 0 && c.b == 3);
  btn(VB_F6); btn(VB_F6); enc(VE_A, -1); btn(VB_DATA_PUSH); CHECK(S(0, 4)->flags & RP_ST_TRIG);   /* STEP+ STEP+ A-1 = step 5 */

  /* PATTERN */
  UI.tab[RPP_SEQ] = 2; frame();
  last_cmd(&c); pad(2); CHECK(last_cmd(&c) == 1 && c.type == RP_CMD_PATTERN && c.a == 2 && c.b == 0);
  btn(VB_F2); pad(4); CHECK(last_cmd(&c) == 1 && c.a == 4 && c.b == 1); btn(VB_F2);
  btn(VB_F1); frame(); pad(0); CHECK(last_cmd(&c) == 1 && c.a == 16); UI.shift = 1; btn(VB_F1); UI.shift = 0;
  CHECK(touch(10 + 3 * 52 + 5, 73 + 32 + 5) == 1); CHECK(last_cmd(&c) == 1 && c.a == 7);
  ST.cued = 5; frame(); ST.cued = -1;               /* the cued look draws */
  int m0 = RP.mute;
  btn(VB_F3); frame(); pad(1); CHECK(RP.mute == (m0 ^ 2)); pad(1); CHECK(RP.mute == m0);
  UI.shift = 1; pad(4); CHECK(RP.solo == 16); frame(); pad(4); UI.shift = 0; CHECK(RP.solo == 0);
  pad(8 + 3); CHECK(UI.track == 3); UI.track = 0;
  btn(VB_DATA_PUSH); CHECK(RP.mute == (m0 ^ 1)); btn(VB_DATA_PUSH);     /* no pads: A = track (global), DATA push = mute */
  CHECK(last_cmd(&c) == 0);                         /* mutes never change the pattern */
  btn(VB_F3);
  CHECK(touch(243 + 6 * 28, 187) == 1); CHECK(RP.mute == (m0 ^ 64)); touch(243 + 6 * 28, 187);
  int L = rp_pat()->length; enc(VE_1, -8); CHECK(rp_pat()->length == L - 8); enc(VE_1, 500); CHECK(rp_pat()->length == 64); enc(VE_1, -500); CHECK(rp_pat()->length == 1);
  enc(VE_1, (float)(L - 1));
  enc(VE_2, 9); CHECK(rp_pat()->scale == 6); enc(VE_2, -2); enc(VE_3, 100); CHECK(rp_pat()->swing == 80); enc(VE_3, -100); CHECK(rp_pat()->swing == 50);
  float b0 = RP.bpm; enc(VE_4, 5); CHECK(fabsf(RP.bpm - b0 - 5) < 0.01f); enc(VE_4, 1000); CHECK(RP.bpm == 300.0f); enc(VE_4, -1000); CHECK(RP.bpm == 30.0f); RP.bpm = b0;
  btn(VB_F5); CHECK(RP.tempo_per_pattern == 1); enc(VE_4, 2); CHECK(RP.bpm == b0 && rp_pat()->bpm > 31.0f); frame(); btn(VB_F5);
  btn(VB_F6); CHECK(rp_pat()->per_track == 1); frame();
  int tl = rp_pat()->seq[0].length; enc(VE_1, -3); CHECK(rp_pat()->seq[0].length == tl - 3); CHECK(rp_pat()->length == L);
  UI.shift = 1; frame(); enc(VE_1, -1); UI.shift = 0; CHECK(rp_pat()->length == L - 1); rp_pat()->length = (uint8_t)L;
  btn(VB_F6); CHECK(rp_pat()->per_track == 0);
  btn(VB_F4); CHECK(RP.metronome == 1); btn(VB_F4);
  CHECK(enc(VE_A, 1) == 0 && enc(VE_DATA, 1) == 0); /* track and pattern stay global here */

  /* SONG */
  UI.tab[RPP_SEQ] = 3; frame();
  int n = RP.song_len; CHECK(n == 7);
  btn(VB_F3); CHECK(RP.song_len == n + 1); CHECK(RP.song[1].repeats == 1 && RP.song[1].pattern == ST.pattern && RP.song[2].pattern == 1);
  enc(VE_2, 3); CHECK(RP.song[1].repeats == 4); enc(VE_1, 18); CHECK(RP.song[1].pattern == 18); enc(VE_1, 100); CHECK(RP.song[1].pattern == 63);
  pad(2); CHECK(RP.song[1].mutes == 4); UI.track = 5; enc(VE_3, -1); CHECK(RP.song[1].mutes == 36); enc(VE_3, 1); CHECK(RP.song[1].mutes == 4); UI.track = 0;
  frame();
  btn(VB_F5); CHECK(RP.song[1].flags & 1); { int ends = 0; for (int i = 0; i < RP.song_len; i++) ends += RP.song[i].flags & 1; CHECK(ends == 1); }
  btn(VB_F5); CHECK(!(RP.song[1].flags & 1));
  CHECK(enc(VE_DATA, 2) == 1); last_cmd(&c); btn(VB_F6); CHECK(last_cmd(&c) == 1 && c.type == RP_CMD_SONG_ROW && c.a == 3); CHECK(RP.song_mode == 1);
  ST.song_row = 3; ST.song_rep = 1; frame(); ST.song_row = -1;
  btn(VB_F1); CHECK(RP.song_mode == 0); btn(VB_F2); CHECK(RP.song_loop == 1); btn(VB_F2);
  enc(VE_DATA, -2); btn2(VB_F4); CHECK(RP.song_len == n && RP.song[1].pattern == 1);
  pad(8 + 4); btn2(VB_F4); CHECK(RP.song_len == n - 1);              /* pads 9-13 pick a visible row */
  enc(VE_DATA, 100); frame(); btn2(VB_F4); CHECK(RP.song_len == n - 1);  /* on the "end of song" line DELETE does nothing */
  btn(VB_F3); CHECK(RP.song_len == n); frame();                      /* … and INSERT appends */
  /* pads 9-13 = the five rows on the screen; 14-16 are dark and pick nothing (polish 2026-12-16: they used to pick rows
     below the list) */
  enc(VE_DATA, -100); frame(); CHECK(NAT.pad_lv[13] == 0.0f && NAT.pad_lv[14] == 0.0f && NAT.pad_lv[15] == 0.0f);
  pad(8 + 6); btn(VB_F5); CHECK(RP.song[0].flags & 1); CHECK(!(RP.song[6].flags & 1)); btn(VB_F5); CHECK(!(RP.song[0].flags & 1));
  pad(8 + 2); btn(VB_F5); CHECK(RP.song[2].flags & 1); btn(VB_F5); CHECK(!(RP.song[2].flags & 1));
  for (int guard = 0; RP.song_len && guard < 200; guard++) { enc(VE_DATA, -100); btn2(VB_F4); }
  CHECK(RP.song_len == 0);
  frame(); last_cmd(&c);                                             /* (the deletes' RP_CMD_SONG_SHIFTs) */
  btn(VB_F6); btn(VB_F5); CHECK(last_cmd(&c) == 0);                  /* an empty song: nothing to go to */
  btn(VB_F3); CHECK(RP.song_len == 1);
  for (int i = 0; i < 80; i++) btn(VB_F3);
  CHECK(RP.song_len == RP_SONG_ROWS); frame(); enc(VE_DATA, 100); frame();
}

/* R01: parameter locks on a VIBE Box – no pads, no ENTER. The same sequence as tests/scripts/box-locks.json:
   K6 (SEQ, GRID), A to step 5, F1 LOCK, encoder 1. Then walk, DATA push, release, and the STEP tab. */
static void test_box_locks(void)
{
  PG = &RP_PG_SEQ; UI.page = RPP_SEQ; UI.tab[RPP_SEQ] = 0; UI.track = 0; UI.shift = 0; UI.held_step = -1; PG->enter();
  rp_edit_track_clear(0); frame();
  CHECK(!strcmp(NAT.cap[0], "LOCK") && !(NAT.lit & 1));                   /* F1 says LOCK, unlit */
  enc(VE_A, -100); enc(VE_A, 4);                                            /* A to step 5 (index 4) */
  btn(VB_F1); CHECK(UI.held_step == 4); CHECK(strstr(NAT.toast, "LOCK S5") != 0);
  frame(); CHECK(NAT.lit & 1); CHECK(!strcmp(NAT.cap[5], "RELEASE") && !strcmp(NAT.cap[4], "NO LOCK"));
  CHECK(rp_edit_lock_get(0, 4, RP_FOLD) < 0.0f);
  enc(VE_1, 12);                                                            /* encoder 1 = FOLD: a LOCK on step 5 */
  CHECK(rp_edit_lock_get(0, 4, RP_FOLD) >= 0.0f);
  CHECK((S(0, 4)->flags & (RP_ST_TRIG | RP_ST_LOCK)) == RP_ST_LOCK);       /* an empty step became a lock trig */
  frame(); CHECK(!strcmp(NAT.vlabel[0], RP_PARAM[RP_FOLD].abbr));
  float lk = rp_edit_lock_get(0, 4, RP_FOLD), snd = K()->p[RP_FOLD];
  CHECK(fabsf(lk - snd) > 0.05f);                                          /* the lock, not the sound, moved */
  /* A walks the latch: lock step 7's DECAY, then DATA push still switches the trig of the latched step */
  enc(VE_A, 2); CHECK(UI.held_step == 6); enc(VE_4, -8); CHECK(rp_edit_lock_get(0, 6, RP_LPG_DECAY) >= 0.0f);
  enc(VE_A, 1); CHECK(UI.held_step == 7); btn(VB_DATA_PUSH); CHECK(S(0, 7)->flags & RP_ST_TRIG); CHECK(UI.held_step == 7);
  /* the same key lets it go – the locks stay */
  btn(VB_F1); CHECK(UI.held_step == -1); CHECK(strstr(NAT.toast, "RELEASED") != 0); frame(); CHECK(!(NAT.lit & 1));
  CHECK(fabsf(rp_edit_lock_get(0, 4, RP_FOLD) - lk) < 1e-6f); CHECK(rp_edit_lock_get(0, 6, RP_LPG_DECAY) >= 0.0f);
  CHECK(K()->p[RP_FOLD] == snd);
  enc(VE_1, 5); CHECK(fabsf(rp_edit_lock_get(0, 4, RP_FOLD) - lk) < 1e-6f);   /* released: encoder 1 is the sound again */
  /* F6 RELEASE and ENTER (a VIBE FM) do the same */
  btn(VB_F1); CHECK(UI.held_step == 7); btn(VB_F6); CHECK(UI.held_step == -1); CHECK(UI.track == 0);
  btn(VB_ENTER); CHECK(UI.held_step == 7); btn(VB_ENTER); CHECK(UI.held_step == -1);
  /* the core let go of it (RETURN): the page notices, the next F1 latches again */
  btn(VB_F1); UI.held_step = -1; frame(); btn(VB_F1); CHECK(UI.held_step == 7); btn(VB_F1);
  /* STEP: the same F1 LOCK; the encoders keep editing the step itself (no lock), F5 flips the rows */
  UI.tab[RPP_SEQ] = 1; frame(); CHECK(!strcmp(NAT.cap[0], "LOCK") && !strcmp(NAT.cap[4], "ROW 1>2"));
  btn(VB_F1); CHECK(UI.held_step == 7); CHECK(strstr(NAT.toast, "HELD") != 0); frame(); CHECK(NAT.lit & 1);
  int v = S(0, 7)->vel; enc(VE_2, -3); CHECK(S(0, 7)->vel == v - 3); CHECK(rp_edit_lock_get(0, 7, RP_SCAN_CENTER) < 0.0f);
  enc(VE_A, -3); CHECK(UI.held_step == 4);                                  /* the latch walks here too */
  btn(VB_F1); CHECK(UI.held_step == -1); CHECK(rp_edit_lock_get(0, 4, RP_FOLD) >= 0.0f);
  /* a pad held down wins over LOCK (its release decides) */
  UI.tab[RPP_SEQ] = 0; ev(VIBE_EV_PAD, 2, 1, 1); btn(VB_F1); CHECK(UI.held_step == 2); ev(VIBE_EV_PAD, 2, 0, 0); CHECK(UI.held_step == -1);
  pad(2);                                                                   /* (the tap toggled it on: off again) */
  /* R02: the MUTES pads follow the sound only through rpui_glow (smoothed / still) */
  UI.tab[RPP_SEQ] = 2; btn(VB_F3); NAT.glow_calls = 0; frame(); CHECK(NAT.glow_calls > 0); btn(VB_F3);
  UI.tab[RPP_SEQ] = 0; frame();
}

static void test_matrix(void)
{
  PG = &RP_PG_MATRIX; UI.page = RPP_MATRIX; UI.tab[RPP_MATRIX] = 0; UI.track = 2; UI.shift = 0; UI.held_step = -1; PG->enter();
  frame();
  for (int s = 0; s < RP_SRC_COUNT; s++) CHECK(K()->mtx_on[s] == 0);
  /* pad p = row p / 4, column p % 4 of the window; a new route is +50 */
  pad(5); CHECK(on(1, 1)); CHECK(K()->mtx_amt[1][1] == 50); frame();
  CHECK(NAT.pad_lv[5] >= 0.99f);                    /* the cursor route: full */
  pad(6); CHECK(on(1, 2)); frame();
  CHECK(NAT.pad_rgb[5] == RPC_BLUE && fabsf(NAT.pad_lv[5] - (0.35f + 0.65f * 0.5f)) < 0.01f);   /* MOD's colour, brightness by |amount| */
  CHECK(NAT.pad_lv[0] == 0.0f);
  pad(5); CHECK(!on(1, 1));
  btn(VB_F2); frame(); pad(0); CHECK(on(0, 4)); pad(15); CHECK(on(3, 7));
  btn(VB_F3); pad(0); CHECK(on(4, 0)); btn(VB_F4); pad(15); CHECK(on(7, 7)); btn(VB_F1);
  /* hold + encoder 3 = the amount; the release does not toggle */
  ev(VIBE_EV_PAD, 10, 1, 1); frame(); enc(VE_3, -10); ev(VIBE_EV_PAD, 10, 0, 0);
  CHECK(on(2, 2)); CHECK(K()->mtx_amt[2][2] == -20);
  ev(VIBE_EV_PAD, 10, 1, 1); enc(VE_3, 5); ev(VIBE_EV_PAD, 10, 0, 0); CHECK(on(2, 2) && K()->mtx_amt[2][2] == -10);
  /* the amount: 0 unplugs, moving off 0 plugs, clamped, SHIFT fine */
  enc(VE_3, 5); CHECK(!on(2, 2)); enc(VE_3, 1); CHECK(on(2, 2) && K()->mtx_amt[2][2] == 2);
  UI.shift = 1; enc(VE_3, 1); UI.shift = 0; CHECK(K()->mtx_amt[2][2] == 3);
  enc(VE_3, 300); CHECK(K()->mtx_amt[2][2] == 100); frame();
  btn(VB_F6); CHECK(K()->mtx_amt[2][2] == -100); frame(); enc(VE_3, -300); CHECK(K()->mtx_amt[2][2] == -100);
  btn(VB_F5); CHECK(on(2, 2)); btn(VB_F5); CHECK(!on(2, 2) && K()->mtx_amt[2][2] == 0);   /* CLEAR asks first */
  /* cursor and window travel together; no pads: A / B / DATA push */
  enc(VE_1, 7); enc(VE_2, 7); btn(VB_DATA_PUSH); CHECK(on(7, 7) == 0);     /* it was ON from the pad above */
  btn(VB_ENTER); CHECK(on(7, 7));
  pad(0); CHECK(on(4, 4) == 1);                     /* the window followed the cursor to the bottom right */
  CHECK(enc(VE_A, -7) == 1 && enc(VE_B, -7) == 1); btn(VB_DATA_PUSH); CHECK(on(0, 0));
  enc(VE_4, 2); pad(0); CHECK(on(2, 0)); UI.shift = 1; enc(VE_4, 3); UI.shift = 0; pad(0); CHECK(on(2, 3));
  enc(VE_4, -9); UI.shift = 1; enc(VE_4, -9); UI.shift = 0;
  CHECK(touch(124 + 3 * 44, 93 + 5 * 13) == 1); CHECK(!on(5, 3) && NAT.vtext[0][0]);   /* R15: the first tap only moves the cursor */
  frame(); CHECK(!strcmp(NAT.vtext[0], RP_SRC_NAME[5]) && !strcmp(NAT.vtext[1], RP_DST_NAME[3]));
  CHECK(touch(124 + 3 * 44, 93 + 5 * 13) == 1); CHECK(on(5, 3)); frame();             /* … the second plugs it */
  CHECK(enc(VE_DATA, 1) == 0);
  UI.shift = 1; frame(); btn2(VB_F5); UI.shift = 0;
  for (int s = 0; s < RP_SRC_COUNT; s++) CHECK(K()->mtx_on[s] == 0);

  /* SOURCES */
  UI.tab[RPP_MATRIX] = 1; frame(); frame();
  btn(VB_F2); CHECK(rp_param_choice(RP_ENV_TRIG, K()->p[RP_ENV_TRIG]) == 1); btn(VB_F3); CHECK(rp_param_choice(RP_ENV_TRIG, K()->p[RP_ENV_TRIG]) == 2);
  CHECK(touch(380, 100) == 1); CHECK(rp_param_choice(RP_ENV_TRIG, K()->p[RP_ENV_TRIG]) == 0);
  float r0 = K()->p[RP_RND_RATE]; enc(VE_3, 10); CHECK(K()->p[RP_RND_RATE] > r0);
  pad(4); CHECK(UI.track == 4); btn(VB_F6); CHECK(UI.track == 5); UI.track = 2; frame();

  /* SVS */
  UI.tab[RPP_MATRIX] = 2; frame();
  float s0 = K()->p[RP_SVS_2]; enc(VE_2, 10); CHECK(fabsf(K()->p[RP_SVS_2] - s0 - 0.1f) < 0.001f);
  btn(VB_F1); frame(); float s5 = K()->p[RP_SVS_5]; enc(VE_1, -10); CHECK(K()->p[RP_SVS_5] < s5); CHECK(enc(VE_4, 3) == 1);
  int st = rp_param_choice(RP_SVS_STAGES, K()->p[RP_SVS_STAGES]); btn(VB_F2); CHECK(rp_param_choice(RP_SVS_STAGES, K()->p[RP_SVS_STAGES]) == (st + 1) % 3);
  btn(VB_F2); btn(VB_F2); frame();
  int ck = rp_param_choice(RP_SVS_CLOCK, K()->p[RP_SVS_CLOCK]); btn(VB_F3); CHECK(rp_param_choice(RP_SVS_CLOCK, K()->p[RP_SVS_CLOCK]) == !ck);
  for (int i = 0; i < 5; i++) { ST.src[2][RP_SRC_SVS] = K()->p[RP_SVS_1 + i]; ST.svs_stage[2] = i; frame(); }
  ST.svs_stage[2] = 7; frame(); ST.svs_stage[2] = -3; frame(); ST.svs_stage[2] = 0;                 /* out of range: clamped */
  UI.held_step = 3; enc(VE_1, 5); CHECK(rp_edit_lock_get(2, 3, RP_SVS_5) >= 0.0f); frame(); UI.held_step = -1;   /* a held step: the sliders lock */
}

/* R05: confirm before destroy, one UNDO; R06: the legend; R04: latched SHIFT = held SHIFT for the pages */
static void test_a11y_flows(void)
{
  PG = &RP_PG_SEQ; UI.page = RPP_SEQ; UI.tab[RPP_SEQ] = 0; UI.track = 0; UI.shift = 0; UI.shift_latched = 0; UI.held_step = -1; PG->enter();
  rp_edit_track_clear(0); rp_edit_track_clear(1);
  enc(VE_A, -100); btn(VB_DATA_PUSH); enc(VE_A, 5); btn(VB_DATA_PUSH);    /* steps 1 and 6 on */
  CHECK((S(0, 0)->flags & RP_ST_TRIG) && (S(0, 5)->flags & RP_ST_TRIG));
  /* the legend: GRID's own meanings */
  frame(); CHECK(NAT.legend_calls == 1); CHECK(!strcmp(NAT.legend[0], "STEP") && !strcmp(NAT.legend[1], "NOTE") && !strcmp(NAT.legend[3], "TRIG"));
  CHECK(NAT.focus_items == 0 || NAT.focus_items > 0);                     /* (FOCUS items: checked for place by the stub) */
  /* first press arms: nothing gone, the caption asks, the toast asks, the key is lit */
  btn(VB_F5); CHECK(S(0, 0)->flags & RP_ST_TRIG); CHECK(strstr(NAT.toast, "CLEAR TRACK 1?") != 0);
  frame(); CHECK(!strcmp(NAT.cap[4], "SURE?")); CHECK(NAT.lit & 16);
  /* anything else cancels: A moves, the next F5 only arms again */
  enc(VE_A, 1); frame(); CHECK(!strcmp(NAT.cap[4], "CLEAR"));
  btn(VB_F5); CHECK(S(0, 0)->flags & RP_ST_TRIG);
  /* time cancels: 3 s later the second press arms again */
  NAT.ms += 3100; frame(); CHECK(!strcmp(NAT.cap[4], "CLEAR"));
  btn(VB_F5); CHECK(S(0, 0)->flags & RP_ST_TRIG); NAT.ms += 2000;
  btn(VB_F5); CHECK(!S(0, 0)->flags && !S(0, 5)->flags); CHECK(strstr(NAT.toast, "UNDO") != 0);
  /* UNDO: the same key once more brings the track back; after that it is CLEAR again */
  frame(); CHECK(!strcmp(NAT.cap[4], "UNDO"));
  btn(VB_F5); CHECK((S(0, 0)->flags & RP_ST_TRIG) && (S(0, 5)->flags & RP_ST_TRIG)); CHECK(strstr(NAT.toast, "UNDONE") != 0);
  frame(); CHECK(!strcmp(NAT.cap[4], "CLEAR"));
  /* UNDO lapses with the next action */
  btn2(VB_F5); CHECK(!S(0, 0)->flags); enc(VE_A, 1); frame(); CHECK(!strcmp(NAT.cap[4], "CLEAR"));
  btn(VB_F5); CHECK(!S(0, 0)->flags);                                      /* armed, not undone */
  enc(VE_A, -100); btn(VB_DATA_PUSH); enc(VE_A, 5); btn(VB_DATA_PUSH);
  /* latched SHIFT (the pages see UI.shift either way): CLEAR P with its own SURE?, then UNDO restores every track */
  UI.track = 1; enc(VE_A, -100); btn(VB_DATA_PUSH); UI.track = 0; CHECK(S(1, 0)->flags & RP_ST_TRIG);
  rpui_shift_latch(1); CHECK(UI.shift && UI.shift_latched);
  btn(VB_F6); CHECK(UI.track == RP_TRACKS - 1); UI.track = 0;              /* latched SHIFT + F6 = TRACK- */
  frame(); CHECK(!strcmp(NAT.cap[4], "CLEAR P") && !strcmp(NAT.legend[0], "ROTATE"));
  btn(VB_F5); CHECK(S(1, 0)->flags & RP_ST_TRIG); CHECK(strstr(NAT.toast, "WHOLE PATTERN") != 0);
  btn(VB_F5); CHECK(!S(0, 0)->flags && !S(1, 0)->flags);
  rpui_shift_latch(0); CHECK(!UI.shift);                                   /* UNDO belongs to the key, SHIFT or not */
  frame(); CHECK(!strcmp(NAT.cap[4], "UNDO"));
  btn(VB_F5); CHECK((S(0, 0)->flags & RP_ST_TRIG) && (S(1, 0)->flags & RP_ST_TRIG));
  /* PASTE over a track asks too, and undoes */
  CHECK(S(0, 5)->flags & RP_ST_TRIG);
  btn(VB_F3); btn(VB_F6); CHECK(UI.track == 1); int f1 = S(1, 5)->flags; CHECK(!(f1 & RP_ST_TRIG));
  btn(VB_F4); CHECK(S(1, 5)->flags == f1); btn(VB_F4); CHECK(S(1, 5)->flags & RP_ST_TRIG);
  btn(VB_F4); CHECK(S(1, 5)->flags == f1);
  UI.shift = 1; btn(VB_F6); UI.shift = 0; CHECK(UI.track == 0);
  /* STEP: NO LOCK asks; legend */
  UI.tab[RPP_SEQ] = 1; frame(); CHECK(!strcmp(NAT.legend[0], "STEP") && !strcmp(NAT.cap[2], "NO LOCK"));
  /* PATTERN / SONG legends */
  UI.tab[RPP_SEQ] = 2; frame(); CHECK(NAT.legend_calls == 1);
  UI.tab[RPP_SEQ] = 3; frame(); CHECK(!strcmp(NAT.legend[2], "ROW") && !strcmp(NAT.legend[3], "GO"));
  if (RP.song_len == 0) btn(VB_F3);
  btn(VB_F3); int sl = RP.song_len; enc(VE_DATA, -100);
  btn(VB_F4); CHECK(RP.song_len == sl); frame(); CHECK(!strcmp(NAT.cap[3], "SURE?"));
  btn(VB_F4); CHECK(RP.song_len == sl - 1); btn(VB_F4); CHECK(RP.song_len == sl);
  UI.tab[RPP_SEQ] = 0; frame();

  /* MATRIX ROUTER: the legend changes with SHIFT; CLR ALL asks, UNDO brings every route back */
  PG = &RP_PG_MATRIX; UI.page = RPP_MATRIX; UI.tab[RPP_MATRIX] = 0; UI.track = 2; PG->enter();
  frame(); CHECK(!strcmp(NAT.legend[0], "SOURCE") && !strcmp(NAT.legend[1], "DEST") && !strcmp(NAT.legend[3], "PLUG"));
  CHECK(NAT.focus_items >= 16);                                            /* the 16 window jacks offer themselves to FOCUS */
  btn(VB_F1); if (on(0, 0)) pad(0); if (on(1, 1)) pad(5);
  pad(0); pad(5); CHECK(on(0, 0) && on(1, 1)); int a11 = K()->mtx_amt[1][1];
  UI.shift = 1; frame(); CHECK(!strcmp(NAT.legend[0], "TRACK") && !strcmp(NAT.cap[4], "CLR ALL") && !strcmp(NAT.cap[5], "STRIKE"));
  CHECK(enc(VE_A, 1) == 0);                                                /* SHIFT + A: the global track */
  btn(VB_F5); CHECK(on(0, 0)); frame(); CHECK(!strcmp(NAT.cap[4], "SURE?"));
  btn(VB_F5); CHECK(!on(0, 0) && !on(1, 1));
  frame(); CHECK(!strcmp(NAT.cap[4], "UNDO"));
  btn(VB_F5); CHECK(on(0, 0) && on(1, 1) && K()->mtx_amt[1][1] == a11);
  /* STRIKE: SHIFT + F6 plays while held, F6 up ends it even with SHIFT gone */
  ev(VIBE_EV_BUTTON, VB_F6, 1, 0); CHECK(NAT.trig == 1); UI.shift = 0; ev(VIBE_EV_BUTTON, VB_F6, 0, 0); CHECK(NAT.trig == 0);
  CHECK(K()->mtx_amt[1][1] == a11);                                        /* (not inverted) */
  /* SOURCES: F4 STRIKE, F5 MUTE */
  UI.tab[RPP_MATRIX] = 1; frame(); CHECK(!strcmp(NAT.cap[3], "STRIKE") && !strcmp(NAT.cap[4], "MUTE"));
  ev(VIBE_EV_BUTTON, VB_F4, 1, 0); CHECK(NAT.trig == 1); ev(VIBE_EV_BUTTON, VB_F4, 0, 0); CHECK(NAT.trig == 0);
  int m = RP.mute; btn(VB_F5); CHECK(RP.mute == (m ^ 4)); frame(); CHECK(NAT.lit & 16); btn(VB_F5); CHECK(RP.mute == m);
  UI.tab[RPP_MATRIX] = 2; frame(); CHECK(!strcmp(NAT.cap[0], "ROW 1>2") || !strcmp(NAT.cap[0], "ROW 2>1"));
  UI.tab[RPP_MATRIX] = 0; frame();
}

int main(void)
{
  RP_SR = 48000.0f;
  rp_core_init();
  memset(&UI, 0, sizeof UI); UI.held_step = -1;
  test_seq();
  test_box_locks();
  test_matrix();
  test_a11y_flows();
  CHECK(NAT.violations == 0);
  printf("%s  ui-seq: %d checks, %d failed, %d widget / layout violations\n", fails ? "FAIL" : "PASS", checks, fails, NAT.violations);
  return fails ? 1 : 0;
}
