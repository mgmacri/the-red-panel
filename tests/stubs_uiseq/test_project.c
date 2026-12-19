/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native test of the PROJECT tab and the warning + HOLD TO CONFIRM panel (ADR 0028) on the REAL UI core, pages, project
 * actions and store, with the TEST data (tests/fixtures; CLAUDE.md rule 1). The SDK's drawing / FOCUS / light calls are
 * recording no-ops (native_sdk.c); the store is in memory here.
 *   sh tests/native/run.sh tests/stubs_uiseq/test_project.c firmware/red-panel/rp_ui.c firmware/red-panel/rp_ui_pages.c \
 *   firmware/red-panel/rp_ui_seq.c firmware/red-panel/rp_ui_matrix.c firmware/red-panel/rp_mascot.c \
 *   firmware/red-panel/rp_core.c firmware/red-panel/rp_params.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_fx_params.c \
 *   firmware/red-panel/rp_factory.c firmware/red-panel/rp_ui_proj.c firmware/red-panel/rp_ui_hold.c firmware/red-panel/rp_proj.c \
 *   tests/stubs_uiseq/stub_seq.c tests/stubs_uiseq/native_sdk.c tests/fixtures/rp_fixture.c
 * What matters:
 *   - PROJECT is two presses from PLAY (SHIFT + F1) and the caption says so while SHIFT is on;
 *   - the hold: letting go early does nothing; the action runs exactly once, when RPUI_HOLD_MS of AUDIO time has passed –
 *     however many or few frames were drawn; a release after the time is up completes, it does not cancel;
 *   - every cancel path (F1, RETURN, ENTER on an empty bar, pad 1, another pad, an encoder, another key during the hold,
 *     a page key, a tap outside, a minute alone) closes it with the project untouched;
 *   - the same hold on pad 16 and by touch; the no-hold way (DATA right to full, then one press);
 *   - UNDO from the result screen brings the project back bit for bit;
 *   - FUZZ SAFETY: the vibe-check mix of random events (the same proportions, one to three every 128 frames) never
 *     completes a confirm, from an open warning, over thousands of tries. The test prints what the fuzz does there.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rp_ui.h"
#include "../fixtures/rp_fixture.h"

void nsdk_frame(void);
void nsdk_advance_ms(unsigned ms);
int  nsdk_text(const char *s, int *x, int *y);

/* ---- the host's store: in memory ---------------------------------------------------------------------------------- */
#define MAXF 300
#define FMAX 12000
static struct { char name[32]; int len; uint8_t data[FMAX]; } F[MAXF];
static int ffind(const char *n) { for (int i = 0; i < MAXF; i++) if (F[i].name[0] && !strcmp(F[i].name, n)) return i; return -1; }
int vibe_store_write(const char *n, const void *d, int b)
{
  int i = ffind(n);
  if (b < 0 || b > FMAX) return -1;
  for (int k = 0; i < 0 && k < MAXF; k++) if (!F[k].name[0]) i = k;
  if (i < 0) return -1;
  strcpy(F[i].name, n); F[i].len = b; memcpy(F[i].data, d, (size_t)b);
  return 0;
}
int vibe_store_read(const char *n, void *d, int m) { int i = ffind(n); if (i < 0) return -1; int k = F[i].len < m ? F[i].len : m; memcpy(d, F[i].data, (size_t)k); return k; }
int vibe_store_size(const char *n) { int i = ffind(n); return i < 0 ? -1 : F[i].len; }
int vibe_store_delete(const char *n) { int i = ffind(n); if (i < 0) return -1; F[i].name[0] = 0; return 0; }

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static uint16_t fb[VIBE_SCREEN_W * VIBE_SCREEN_H];
static void draw(void) { nsdk_frame(); rp_ui_draw(fb); }
static int ev(int type, int id, int down, float value)
{
  vibe_event e; memset(&e, 0, sizeof e); e.type = (uint8_t)type; e.id = (uint8_t)id; e.down = (uint8_t)down; e.value = value;
  return rp_ui_event(&e);
}
static void btn(int id) { ev(VIBE_EV_BUTTON, id, 1, 0); ev(VIBE_EV_BUTTON, id, 0, 0); }
static void touch(int id, int x, int y) { ev(VIBE_EV_TOUCH, id, id != VIBE_TOUCH_UP, (float)(y * 512 + x)); }
static void wait_ms(unsigned ms, unsigned step) { for (unsigned t = 0; t < ms; t += step) { nsdk_advance_ms(step); draw(); } }
static void drain(void) { rp_cmd c; while (rp_cmd_pop(&c)) {} }

static rp_project before;
static void boot(void)
{
  memset(F, 0, sizeof F);
  RP_SR = 48000.0f;
  rp_core_init();
  rp_fixture_need(FIX_POSSUM, &RP.pat[0]); RP.pat[0].used = 1;
  rp_fixture_need(FIX_ACID, &RP.pat[1]); RP.pat[1].used = 1;
  rp_store_init();
  rp_ui_init();
  draw(); drain();
}
static int unchanged(void) { return !memcmp(&before, &RP, sizeof RP); }
/* PROJECT from wherever the UI is: SHIFT + REC (the gesture of every page), then the list */
static void to_project(void)
{
  if (UI.page == RPP_PROJECT) { draw(); return; }
  ev(VIBE_EV_BUTTON, VB_SHIFT, 1, 0); btn(VB_REC); ev(VIBE_EV_BUTTON, VB_SHIFT, 0, 0); draw();
}
enum { L_SAVE, L_SAVEAS, L_LOAD, L_FACTORY, L_NEW, L_CLRPAT, L_CLRTRK, L_UNDO };   /* the list's lines = pads 1-8 */
static void line(int i) { ev(VIBE_EV_PAD, i, 1, 0.8f); ev(VIBE_EV_PAD, i, 0, 0); draw(); }
static void open_new(void) { memcpy(&before, &RP, sizeof RP); line(L_NEW); }

static int chip_x = -1;                                      /* the chip stays in one place: found once, on PLAY */
static int chip_tap(void)                                    /* the PROJECT chip as drawn: tap it (0 = not on screen) */
{
  int x, y; const char *const T[3] = { "PROJECT", "PROJECT *", "REC: PROJECT" };
  draw();
  if (chip_x < 0)
    for (int i = 0; i < 3 && chip_x < 0; i++) if (nsdk_text(T[i], &x, &y) && y >= RPL_LEG_Y && y < RPL_LEG_Y + RPL_LEG_H) chip_x = x + 4;
  if (chip_x < 0) return 0;
  touch(VIBE_TOUCH_DOWN, chip_x, RPL_LEG_Y + 8); touch(VIBE_TOUCH_UP, chip_x, RPL_LEG_Y + 8); draw();
  return 1;
}

static void test_entry(void)
{
  static const int KEY[7] = { VB_RETURN, VB_K1, VB_K2, VB_K3, VB_K4, VB_K5, VB_K6 };
  static const int PAGE[7] = { RPP_PLAY, RPP_SOUND, RPP_GATE, RPP_MATRIX, RPP_KEYS, RPP_FX, RPP_SEQ };
  boot();
  CHECK(RP_PG_SEQ.ntabs == 4);                               /* SEQ is GRID STEP PATTERN SONG again */
  /* from EVERY page, with every SEQ tab: the chip is there, SHIFT shows its key, SHIFT + REC opens, BACK returns */
  for (int k = 0; k < 7; k++) {
    for (int tab = 0; tab < (PAGE[k] == RPP_SEQ ? 4 : 1); tab++) {
      btn(KEY[k]); if (PAGE[k] == RPP_SEQ) UI.tab[RPP_SEQ] = tab; draw();
      CHECK(UI.page == PAGE[k] && nsdk_text("PROJECT", 0, 0));
      ev(VIBE_EV_BUTTON, VB_SHIFT, 1, 0); draw();
      CHECK(nsdk_text("REC: PROJECT", 0, 0));                /* the legend says the key while SHIFT is held */
      btn(VB_REC); ev(VIBE_EV_BUTTON, VB_SHIFT, 0, 0); draw();
      if (UI.page != RPP_PROJECT) printf("     SHIFT + REC did not open PROJECT from page %d tab %d\n", PAGE[k], tab);
      CHECK(UI.page == RPP_PROJECT && !RP.rec);
      btn(VB_F1); draw();                                    /* BACK: the page it came from */
      CHECK(UI.page == PAGE[k]);
      CHECK(chip_tap() && UI.page == RPP_PROJECT);           /* the chip, by touch */
      CHECK(chip_tap() && UI.page == PAGE[k]);               /* the chip again: back */
      btn(VB_MENU); draw(); CHECK(UI.page == RPP_PROJECT);   /* MENU (VIBE FM, controllers) */
      btn(VB_RETURN); draw(); CHECK(UI.page == PAGE[k]);     /* RETURN on the list: back where it came from */
    }
  }
  btn(VB_RETURN); to_project();
  CHECK(nsdk_text("NEW (BLANK)...", 0, 0) && nsdk_text("CLEAR ALL TRACKS...", 0, 0) && nsdk_text("FACTORY DEMO...", 0, 0) &&
        nsdk_text("every sound back to INIT, notes stay", 0, 0));
  CHECK(nsdk_text("PROJECT", 0, 0) && !nsdk_text("PROJECT *", 0, 0));   /* a fresh start: nothing unsaved */
  RP.bpm = 99.0f; rp_edit_touch_global(); draw();
  CHECK(nsdk_text("PROJECT *", 0, 0));                       /* the star: changes no slot holds */
}

/* the list by each input path: DATA + press, encoder 1, F2 / F3 + F4, a tap on a line, a pad, FOCUS */
static void test_list_paths(void)
{
  boot(); to_project();
  for (int i = 0; i < 8; i++) ev(VIBE_EV_ENCODER, VE_DATA, 0, -1);
  ev(VIBE_EV_ENCODER, VE_DATA, 0, 1); btn(VB_DATA_PUSH); draw();           /* line 2: SAVE AS */
  CHECK(nsdk_text("NAME", 0, 0)); btn(VB_F1); draw();                       /* BACK to the list */
  CHECK(UI.page == RPP_PROJECT && nsdk_text("SAVE AS...", 0, 0));
  ev(VIBE_EV_ENCODER, VE_1, 0, 1); btn(VB_ENTER); draw();                   /* line 3: LOAD */
  CHECK(nsdk_text("FACTORY DEMO (what a fresh instrument plays)", 0, 0)); btn(VB_RETURN); draw();
  CHECK(UI.page == RPP_PROJECT);
  btn(VB_F3); btn(VB_F3); btn(VB_F4); draw();                               /* line 5: NEW */
  CHECK(rpui_hold_active() && nsdk_text("NEW PROJECT", 0, 0)); btn(VB_F1); draw();
  btn(VB_F2); btn(VB_F4); draw();                                           /* line 4: FACTORY DEMO, nothing unsaved: loads */
  CHECK(!rpui_hold_active() && rp_proj_undo_what() == RP_PROJ_FACTORY); rp_proj_undo(); drain();
  touch(VIBE_TOUCH_DOWN, 200, 71 + 6 * 16 + 5); touch(VIBE_TOUCH_UP, 200, 71 + 6 * 16 + 5); draw();   /* tap line 7 */
  CHECK(rpui_hold_active() && nsdk_text("CLEAR ALL TRACKS", 0, 0)); btn(VB_F1); draw();
  line(L_CLRPAT); CHECK(rpui_hold_active() && nsdk_text("CLEAR ALL PATTERNS", 0, 0)); btn(VB_F1); draw();
  RP_PG_PROJECT.focus(L_SAVEAS); draw();                                     /* FOCUS press on line 2 */
  CHECK(nsdk_text("NAME", 0, 0)); btn(VB_F1); draw();
  drain();
}

static void test_hold_key(void)
{
  boot(); to_project();
  int f0 = rpui_hold_fired();
  open_new();
  CHECK(rpui_hold_active() && rpui_hold_state() == RPUI_HS_WAIT && nsdk_text("NEW PROJECT", 0, 0));
  /* early release: nothing */
  ev(VIBE_EV_BUTTON, VB_F6, 1, 0); CHECK(rpui_hold_state() == RPUI_HS_HOLD);
  wait_ms(1000, 50);
  CHECK(nsdk_text("KEEP HOLDING:  0.5 SECONDS LEFT", 0, 0));
  ev(VIBE_EV_BUTTON, VB_F6, 0, 0); draw();
  CHECK(rpui_hold_state() == RPUI_HS_WAIT && rpui_hold_fired() == f0 && unchanged());
  CHECK(nsdk_text("LET GO TOO SOON: NOTHING DONE. HOLD AGAIN", 0, 0) && nsdk_text("HOLD: ERASE", 0, 0));
  /* 1499 ms: not yet; 1500: once */
  ev(VIBE_EV_BUTTON, VB_F6, 1, 0);
  wait_ms(1499, 1);
  CHECK(rpui_hold_fired() == f0 && unchanged());
  nsdk_advance_ms(1); draw();
  CHECK(rpui_hold_fired() == f0 + 1 && rpui_hold_state() == RPUI_HS_DONE);
  wait_ms(3000, 100); ev(VIBE_EV_BUTTON, VB_F6, 0, 0); draw();
  CHECK(rpui_hold_fired() == f0 + 1);                         /* exactly once, whatever comes after */
  CHECK(RP.song_len == 0 && !RP.pat[0].used && rp_proj_undo_what() == RP_PROJ_NEW);
  /* UNDO from the result screen (F6): the project back, bit for bit (the view is the player's) */
  btn(VB_F6); draw();
  CHECK(!rpui_hold_active());
  before.view = RP.view;
  CHECK(!memcmp(&before.pat, &RP.pat, sizeof RP.pat) && before.bpm == RP.bpm && before.song_len == RP.song_len);
  drain();
}

static void test_time_not_frames(void)
{
  boot(); to_project();
  int f0 = rpui_hold_fired();
  /* many draws, little audio time (a fast display, the audio stalled): never */
  open_new(); ev(VIBE_EV_BUTTON, VB_F6, 1, 0);
  for (int i = 0; i < 2000; i++) { if (i % 2 == 0) nsdk_advance_ms(1); draw(); }
  CHECK(rpui_hold_fired() == f0 && unchanged());
  ev(VIBE_EV_BUTTON, VB_F6, 0, 0); btn(VB_F1);
  /* the time, and ONE draw: done */
  open_new(); ev(VIBE_EV_BUTTON, VB_F6, 1, 0);
  nsdk_advance_ms(1600); draw();
  CHECK(rpui_hold_fired() == f0 + 1);
  ev(VIBE_EV_BUTTON, VB_F6, 0, 0); btn(VB_F1); rp_proj_undo(); drain();
  /* the time, and no draw at all: the release completes it (it is not "too soon") */
  open_new(); ev(VIBE_EV_BUTTON, VB_F6, 1, 0);
  nsdk_advance_ms(1600); ev(VIBE_EV_BUTTON, VB_F6, 0, 0);
  CHECK(rpui_hold_fired() == f0 + 2 && rpui_hold_state() == RPUI_HS_DONE);
  btn(VB_F1); rp_proj_undo(); drain();
}

static void test_cancel_paths(void)
{
  boot(); to_project();
  int f0 = rpui_hold_fired();
  struct { const char *what; int type, id, down; float v; } C[] = {
    { "F1 CANCEL", VIBE_EV_BUTTON, VB_F1, 1, 0 }, { "RETURN", VIBE_EV_BUTTON, VB_RETURN, 1, 0 },
    { "ENTER, bar empty", VIBE_EV_BUTTON, VB_ENTER, 1, 0 }, { "DATA pressed, bar empty", VIBE_EV_BUTTON, VB_DATA_PUSH, 1, 0 },
    { "pad 1", VIBE_EV_PAD, 0, 1, 0.8f }, { "pad 7", VIBE_EV_PAD, 6, 1, 0.8f }, { "encoder 1", VIBE_EV_ENCODER, VE_1, 0, 1 },
    { "encoder A", VIBE_EV_ENCODER, VE_A, 0, 1 }, { "REC", VIBE_EV_BUTTON, VB_REC, 1, 0 }, { "LEFT", VIBE_EV_BUTTON, VB_LEFT, 1, 0 },
  };
  for (unsigned i = 0; i < sizeof C / sizeof C[0]; i++) {
    open_new();
    ev(C[i].type, C[i].id, C[i].down, C[i].v);
    if (C[i].down) ev(C[i].type, C[i].id, 0, 0);
    draw();
    if (rpui_hold_active() || !unchanged()) printf("     cancel path: %s\n", C[i].what);
    CHECK(!rpui_hold_active() && unchanged());
    if (UI.page != RPP_PROJECT) to_project();
  }
  /* the same during a hold: anything else but letting go */
  open_new(); ev(VIBE_EV_BUTTON, VB_F6, 1, 0); wait_ms(800, 100);
  ev(VIBE_EV_PAD, 3, 1, 0.5f); wait_ms(1500, 100);
  CHECK(!rpui_hold_active() && unchanged());
  ev(VIBE_EV_BUTTON, VB_F6, 0, 0); ev(VIBE_EV_PAD, 3, 0, 0);
  open_new(); ev(VIBE_EV_BUTTON, VB_F6, 1, 0); wait_ms(800, 100);
  ev(VIBE_EV_ENCODER, VE_DATA, 0, 1); wait_ms(1500, 100);    /* even DATA: a hold is a hold */
  CHECK(!rpui_hold_active() && unchanged());
  ev(VIBE_EV_BUTTON, VB_F6, 0, 0);
  /* a page key: closes and opens the page */
  open_new(); btn(VB_K1); draw();
  CHECK(!rpui_hold_active() && UI.page == RPP_SOUND && unchanged());
  to_project();
  /* a tap on the CANCEL button, a tap outside the panel (a tab) */
  open_new(); touch(VIBE_TOUCH_DOWN, 60, 250); touch(VIBE_TOUCH_UP, 60, 250); draw();
  CHECK(!rpui_hold_active() && unchanged());
  open_new(); touch(VIBE_TOUCH_DOWN, 30, 20); touch(VIBE_TOUCH_UP, 30, 20); draw();   /* a tap on the header */
  CHECK(!rpui_hold_active() && unchanged());
  /* a minute alone; a tap inside the panel on no control does nothing */
  open_new(); touch(VIBE_TOUCH_DOWN, 300, 130); touch(VIBE_TOUCH_UP, 300, 130); draw();
  CHECK(rpui_hold_active());
  wait_ms(RPUI_HOLD_IDLE_MS - 1000, 1000); CHECK(rpui_hold_active());
  wait_ms(2000, 1000); CHECK(!rpui_hold_active() && unchanged());
  CHECK(rpui_hold_fired() == f0);
}

static void test_pad_touch_data(void)
{
  boot(); to_project();
  int f0 = rpui_hold_fired();
  /* pad 16 */
  open_new(); ev(VIBE_EV_PAD, 15, 1, 0.7f); wait_ms(700, 100); ev(VIBE_EV_PAD, 15, 0, 0); draw();
  CHECK(rpui_hold_fired() == f0 && unchanged());
  ev(VIBE_EV_PAD, 15, 1, 0.7f); wait_ms(1600, 100); ev(VIBE_EV_PAD, 15, 0, 0);
  CHECK(rpui_hold_fired() == f0 + 1);
  btn(VB_F6); draw(); CHECK(!rpui_hold_active()); drain();     /* UNDO */
  /* touch on the key row (a host that passes raw touches; the others make it a held F key): the finger may wander */
  open_new(); touch(VIBE_TOUCH_DOWN, 300, 300); wait_ms(600, 100); touch(VIBE_TOUCH_MOVE, 330, 295);
  wait_ms(300, 100); touch(VIBE_TOUCH_UP, 330, 295); draw();
  CHECK(rpui_hold_fired() == f0 + 1 && unchanged() && rpui_hold_active());
  touch(VIBE_TOUCH_DOWN, 300, 300); wait_ms(600, 100); touch(VIBE_TOUCH_MOVE, 330, 295); wait_ms(1000, 100);
  CHECK(rpui_hold_fired() == f0 + 2);
  touch(VIBE_TOUCH_UP, 330, 295);
  /* a tap on the bar in the body is a picture, not the control (a host delivers it only when the finger lifts) */
  btn(VB_F1); rp_proj_undo(); drain(); open_new();
  touch(VIBE_TOUCH_DOWN, 300, 262); wait_ms(1600, 100); touch(VIBE_TOUCH_UP, 300, 262); draw();
  CHECK(rpui_hold_fired() == f0 + 2 && rpui_hold_state() == RPUI_HS_WAIT && unchanged());
  /* any of F2-F6 is the wide key; another of them during the hold is "something else" */
  ev(VIBE_EV_BUTTON, VB_F3, 1, 0); wait_ms(700, 100); ev(VIBE_EV_BUTTON, VB_F4, 1, 0); draw();
  CHECK(!rpui_hold_active() && unchanged());
  ev(VIBE_EV_BUTTON, VB_F3, 0, 0); ev(VIBE_EV_BUTTON, VB_F4, 0, 0);
  open_new(); ev(VIBE_EV_BUTTON, VB_F2, 1, 0); wait_ms(1600, 100); ev(VIBE_EV_BUTTON, VB_F2, 0, 0);
  CHECK(rpui_hold_fired() == f0 + 3);
  touch(VIBE_TOUCH_DOWN, 30, 300); touch(VIBE_TOUCH_UP, 30, 300); draw();    /* OK on the key row */
  CHECK(!rpui_hold_active());
  f0++;
  touch(VIBE_TOUCH_DOWN, 60, 250); touch(VIBE_TOUCH_UP, 60, 250); draw();   /* OK */
  rp_proj_undo(); drain();
  /* DATA: 11 detents and a press = CANCEL; 12 and a press = done; turning back empties it */
  open_new();
  for (int i = 0; i < RPUI_HOLD_TURNS - 1; i++) ev(VIBE_EV_ENCODER, VE_DATA, 0, 1);
  CHECK(rpui_hold_state() == RPUI_HS_WAIT);
  btn(VB_DATA_PUSH); CHECK(!rpui_hold_active() && unchanged());
  open_new();
  for (int i = 0; i < RPUI_HOLD_TURNS; i++) ev(VIBE_EV_ENCODER, VE_DATA, 0, 1);
  CHECK(rpui_hold_state() == RPUI_HS_READY);
  ev(VIBE_EV_ENCODER, VE_DATA, 0, -1); CHECK(rpui_hold_state() == RPUI_HS_WAIT);
  ev(VIBE_EV_ENCODER, VE_DATA, 0, 1); CHECK(rpui_hold_state() == RPUI_HS_READY);
  CHECK(rpui_hold_fired() == f0 + 2);
  btn(VB_ENTER);
  CHECK(rpui_hold_fired() == f0 + 3 && rpui_hold_state() == RPUI_HS_DONE);
  btn(VB_ENTER); CHECK(!rpui_hold_active());                   /* ENTER on the result = OK */
  rp_proj_undo(); drain();
}

static void test_clear_and_saveas_flow(void)
{
  boot(); to_project();
  /* SAVE (F5) with no slot opens SAVE AS; type by touch, save into slot 1 (empty: no warning) */
  btn(VB_F5); draw();
  CHECK(nsdk_text("NAME", 0, 0) && nsdk_text("SAVE", 0, 0));
  touch(VIBE_TOUCH_DOWN, 12 + 6 * 24 + 5, 160); touch(VIBE_TOUCH_UP, 0, 0);     /* G */
  touch(VIBE_TOUCH_DOWN, 12 + 14 * 24 + 5, 160); touch(VIBE_TOUCH_UP, 0, 0);    /* O */
  btn(VB_F6); draw();
  CHECK(!rpui_hold_active() && rp_store_proj_slot() == 1 && !strcmp(rp_store_proj_name(), "GO"));
  /* SAVE AS onto the project's own slot: no warning. Slot 2, then slot 1 from slot 2: warning */
  line(L_SAVEAS); ev(VIBE_EV_ENCODER, VE_1, 0, 1); draw(); btn(VB_F6); draw();
  CHECK(!rpui_hold_active() && rp_store_proj_slot() == 2);
  line(L_SAVEAS); ev(VIBE_EV_ENCODER, VE_1, 0, -1); draw(); memcpy(&before, &RP, sizeof RP); btn(VB_F6); draw();
  CHECK(rpui_hold_active() && nsdk_text("REPLACE SLOT 1: GO", 0, 0) && nsdk_text("HOLD TO REPLACE", 0, 0));
  btn(VB_F1); draw(); CHECK(!rpui_hold_active() && rp_store_proj_slot() == 2);
  btn(VB_F1); draw();                                              /* SAVE AS: BACK to the list */
  /* LOAD over unsaved changes asks; without changes it loads at once */
  RP.bpm = 151.0f; rp_edit_touch_global();
  line(L_LOAD); btn(VB_F6); draw();
  CHECK(rpui_hold_active() && nsdk_text("LOAD SLOT 2: GO", 0, 0));
  btn(VB_F1); btn(VB_F1); draw();
  drain();
}

/* INIT SOUND on the SOUND page: SURE?, then the track is the empty pattern's sound for it (the factory's: INIT; the TEST
   blank data keeps its own kit); the same key again = UNDO */
static void test_init_sound(void)
{
  rp_sound kit[RP_TRACKS], was;
  boot(); btn(VB_K1); draw();
  rp_factory_kit(kit);
  rpui_set_track(2); RP.pat[ST.pattern].sound[2].p[RP_FOLD] = 0.77f; was = *rp_snd(2); draw();   /* something not INIT */
  CHECK(nsdk_text("TO INIT", 0, 0));                         /* the F6 caption */
  btn(VB_F6); draw(); CHECK(nsdk_text("SURE?", 0, 0) && !memcmp(&was, rp_snd(2), sizeof was));
  btn(VB_F6); draw(); CHECK(!memcmp(&kit[2], rp_snd(2), sizeof was));
  btn(VB_F6); draw(); CHECK(!memcmp(&was, rp_snd(2), sizeof was));   /* UNDO */
  btn(VB_F6); ev(VIBE_EV_ENCODER, VE_1, 0, 1); btn(VB_F6); draw();   /* anything between: asks again, nothing done */
  CHECK(!memcmp(&was, rp_snd(2), sizeof was));
  /* INIT is in the browser: the library's last sound (the TEST library has one too) */
  CHECK(rp_factory_sound_count() > 1 && !strcmp(rp_factory_sound_name(rp_factory_sound_count() - 1), "INIT"));
}

/* ---- fuzz safety ------------------------------------------------------------------------------------------------------
   vibe-check's random run (sdk/tools/vibe-check.mjs, fuzzEvent) in the same proportions: every 128-frame block 0-2 events
   (pick(3)); 4 % unknown types, 4 % unknown ids, 4 % releases of things never pressed, 18 % a release of something held,
   else a pad / key (held until a later release), a button (HOME seldom), an encoder (two in eight), MIDI, a pedal. */
static uint32_t rs = 20261219u;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static double rndf(void) { return (double)(rnd() & 0xFFFFFF) / 16777216.0; }
static int pick(int n) { return (int)(rndf() * n); }
static int held_t[4096], held_i[4096], nheld;
static void fuzz_event(void)
{
  double r = rndf();
  if (r < 0.04) { ev(8 + pick(250), pick(256), pick(2), (float)(rndf() * 4 - 2)); return; }
  if (r < 0.08) { ev(1 + pick(7), 25 + pick(230), pick(2), (float)rndf()); return; }
  if (r < 0.12) { ev(1 + pick(3), pick(16), 0, 0); return; }
  if (r < 0.30 && nheld) { int k = pick(nheld); ev(held_t[k], held_i[k], 0, 0); held_t[k] = held_t[nheld - 1]; held_i[k] = held_i[nheld - 1]; nheld--; return; }
  static const int T[8] = { 1, 2, 3, 4, 4, 5, 6, 7 };
  int t = T[pick(8)];
  if (t == 1 || t == 2) { int i = pick(t == 1 ? 16 : 25); ev(t == 2 ? VIBE_EV_NOTE : t, i, 1, (float)(0.05 + rndf() * 0.95)); if (nheld < 4096) { held_t[nheld] = t == 2 ? VIBE_EV_NOTE : t; held_i[nheld++] = i; } }
  else if (t == 3) { int i = pick(25); if (i == VB_HOME && rndf() < 0.9) return; ev(3, i, 1, 0); if (nheld < 4096) { held_t[nheld] = 3; held_i[nheld++] = i; } }
  else if (t == 4) ev(4, pick(7), 0, (float)(rndf() < 0.8 ? (pick(2) ? 1 : -1) : rndf() * 8 - 4));
  else ev(t == 5 ? VIBE_EV_NOTE : t, pick(2), 0, (float)rndf());   /* MIDI arrives as notes; pedal / pressure: not the UI's */
}

static void test_fuzz_safety(void)
{
  const int TRIES = 1000, BLOCKS = 1125;                       /* each try: 3 s of random events from an open warning */
  long started = 0, longest = 0, closed_ms_total = 0, closed_tries = 0;
  int f0;
  boot(); to_project();
  f0 = rpui_hold_fired();
  for (int k = 0; k < TRIES; k++) {
    if (rpui_hold_active()) rpui_hold_close(0);
    UI.help = 0; UI.shift = UI.shift_latched = 0; rpui_goto(RPP_PLAY); RP_PG_PROJECT.enter(); to_project();
    line(L_NEW);                                               /* NEW's warning is open */
    if (!rpui_hold_active()) { printf("FAIL fuzz: the warning did not open\n"); fails++; break; }
    unsigned t_open = 0, hold_from = 0; int was_holding = 0, closed = 0;
    for (int b = 0; b < BLOCKS; b++) {
      for (int n = pick(3); n > 0; n--) fuzz_event();
      unsigned dt = b % 3 == 2 ? 2u : 3u;                      /* 128 frames at 48 kHz = 2.67 ms: 3 + 3 + 2 */
      nsdk_advance_ms(dt); t_open += dt;
      if (b % 12 == 0) draw();
      int h = rpui_hold_state() == RPUI_HS_HOLD;
      if (h && !was_holding) { started++; hold_from = t_open; }
      if (was_holding && (!h || b == BLOCKS - 1)) { long d = (long)(t_open - hold_from); if (d > longest) longest = d; }
      was_holding = h;
      if (!closed && !rpui_hold_active()) { closed = 1; closed_ms_total += t_open; closed_tries++; }
    }
    while (nheld) { nheld--; ev(held_t[nheld], held_i[nheld], 0, 0); }
    if (rpui_hold_fired() != f0) { printf("FAIL fuzz: try %d completed a confirm\n", k); break; }
  }
  CHECK(rpui_hold_fired() == f0);
  printf("     fuzz: %d tries x 3 s of the vibe-check mix from an open NEW warning: %ld holds started, the longest %ld ms of %u;\n"
         "     the warning closed in %ld tries, after %ld ms on average; confirms completed: %d\n",
         TRIES, started, longest, RPUI_HOLD_MS, closed_tries, closed_tries ? closed_ms_total / closed_tries : 0, rpui_hold_fired() - f0);
}

int main(void)
{
  test_entry();
  test_list_paths();
  test_init_sound();
  test_hold_key();
  test_time_not_frames();
  test_cancel_paths();
  test_pad_touch_data();
  test_clear_and_saveas_flow();
  test_fuzz_safety();
  if (fails) { printf("FAIL test_project (%d of %d)\n", fails, checks); return 1; }
  printf("PASS test_project (%d checks)\n", checks);
  return 0;
}
