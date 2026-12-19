/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native test of the REAL UI core (rp_ui.c) with the real pages and the real sound pool code (polish 2026-12-16), loading the
 * TEST library tests/fixtures/factory/sounds.txt (tests/native/run.sh; CLAUDE.md rule 1), never data/factory:
 *   - B BROWSES: each detent loads a factory sound into the track (heard at once), the sound from before the first
 *     detent is kept per track, and the UNDO SOUND chip in the legend strip brings it back BIT FOR BIT – after
 *     auditioning (STRIKE, pads, notes, another track's browse); an edit of the browsed sound ends the offer;
 *   - the header says EDITED while the sound is not the factory sound of its name;
 *   - PLAY's four knobs are TILT FOLD DECAY WOOD (each acts on every sound) and go through the lock path;
 *   - the legend strip says B BROWSE.
 * The SDK's drawing / FOCUS / light calls are recording no-ops (native_sdk.c).
 *   sh tests/native/run.sh tests/stubs_uiseq/test_browse.c firmware/red-panel/rp_ui.c firmware/red-panel/rp_ui_pages.c \
 *   firmware/red-panel/rp_ui_seq.c firmware/red-panel/rp_ui_matrix.c firmware/red-panel/rp_mascot.c \
 *   firmware/red-panel/rp_core.c firmware/red-panel/rp_params.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_fx_params.c \
 *   firmware/red-panel/rp_factory.c firmware/red-panel/rp_ui_proj.c firmware/red-panel/rp_ui_hold.c firmware/red-panel/rp_proj.c \
 *   tests/stubs_uiseq/stub_seq.c tests/stubs_uiseq/native_sdk.c tests/fixtures/rp_fixture.c
 */
#include <stdio.h>
#include <string.h>
#include "rp_ui.h"
#include "../fixtures/rp_fixture.h"

void nsdk_frame(void);
void nsdk_advance_ms(unsigned ms);
int  nsdk_text(const char *s, int *x, int *y);
int  nsdk_text_prefix(const char *s);

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static uint16_t fb[VIBE_SCREEN_W * VIBE_SCREEN_H];   /* a whole display: the mascot's pixels are written into it (rp_art.h) */
static void draw(void) { nsdk_frame(); rp_ui_draw(fb); }
static int ev(int type, int id, int down, float value)
{
  vibe_event e; memset(&e, 0, sizeof e); e.type = (uint8_t)type; e.id = (uint8_t)id; e.down = (uint8_t)down; e.value = value;
  return rp_ui_event(&e);
}
static void enc(int id, float v) { ev(VIBE_EV_ENCODER, id, 0, v); }
static void btn(int id) { ev(VIBE_EV_BUTTON, id, 1, 0); ev(VIBE_EV_BUTTON, id, 0, 0); }
static void tap(int x, int y) { ev(VIBE_EV_TOUCH, VIBE_TOUCH_DOWN, 1, (float)(y * 512 + x)); ev(VIBE_EV_TOUCH, VIBE_TOUCH_UP, 0, (float)(y * 512 + x)); }
static int same(const rp_sound *a, const rp_sound *b) { return !memcmp(a, b, sizeof *a); }
/* the UNDO SOUND chip as drawn: tap it (0 = not on the screen) */
static int tap_undo_chip(void)
{
  int x, y;
  draw();
  if (!nsdk_text("UNDO SOUND", &x, &y)) return 0;
  tap(x + 10, RPL_LEG_Y + 8);
  return 1;
}

static void boot(void)
{
  RP_SR = 48000.0f;
  rp_core_init();
  rp_fixture_need(FIX_POSSUM, &RP.pat[0]);           /* the open pattern from a fixture: T1 BONGO LO, as the pool has it */
  rp_ui_init();
  draw();
}

static void test_header_and_legend(void)
{
  boot();
  CHECK(UI.page == RPP_PLAY && UI.track == 0);
  CHECK(nsdk_text("BONGO LO", 0, 0));
  CHECK(!nsdk_text("EDITED", 0, 0));                 /* the factory kit: nothing to lose */
  for (int t = 0; t < RP_TRACKS; t++) CHECK(!rpui_sound_edited(t));
  CHECK(nsdk_text("BROWSE", 0, 0));                  /* legend: B BROWSE */
  CHECK(!nsdk_text("UNDO SOUND", 0, 0));
  /* PLAY's knobs: TILT FOLD DECAY WOOD */
  CHECK(nsdk_text("TILT", 0, 0) && nsdk_text("FOLD", 0, 0) && nsdk_text("DECAY", 0, 0) && nsdk_text("WOOD", 0, 0));
  CHECK(!nsdk_text("CENTER", 0, 0));
}

static void test_play_tilt(void)
{
  boot();
  rp_sound *s = rp_snd(0);
  float tilt = s->p[RP_SCAN_TILT], center = s->p[RP_SCAN_CENTER];
  CHECK(s->p[RP_SCAN_MIX] == 0.0f);                  /* BONGO LO does not use the scan window … */
  enc(VE_1, 5);
  CHECK(s->p[RP_SCAN_TILT] > tilt + 0.04f);          /* … but encoder 1 (TILT) acts on it */
  CHECK(s->p[RP_SCAN_CENTER] == center);
  draw(); CHECK(nsdk_text("EDITED", 0, 0)); CHECK(rpui_sound_edited(0));
  enc(VE_1, -5); CHECK(s->p[RP_SCAN_TILT] == tilt);  /* back where it was: bit for bit the factory sound again */
  draw(); CHECK(!nsdk_text("EDITED", 0, 0));
  /* a latched step: encoder 1 locks TILT on it, the sound stays */
  UI.held_step = 3;
  enc(VE_1, 10);
  CHECK(rp_edit_lock_get(0, 3, RP_SCAN_TILT) > tilt + 0.05f);
  CHECK(s->p[RP_SCAN_TILT] == tilt);
  UI.held_step = -1;
}

static void test_browse_undo(void)
{
  rp_sound edited, other;
  boot();
  /* edit a parameter (encoder 2 = FOLD on PLAY) */
  enc(VE_2, 7);
  edited = *rp_snd(0);
  CHECK(rpui_sound_edited(0));
  draw(); CHECK(nsdk_text("EDITED", 0, 0));
  /* turn B twice: two factory sounds further, heard at once (the track holds them) */
  enc(VE_B, 1); enc(VE_B, 1);
  CHECK(!strcmp(rp_snd(0)->name, rp_factory_sound_name(2)));
  CHECK(rpui_sound_browsing(0));
  draw();
  CHECK(!nsdk_text("EDITED", 0, 0));                 /* WOODBLOCK as it comes from the pool */
  CHECK(nsdk_text("UNDO SOUND", 0, 0));              /* the way back is on the screen … */
  { char want[48]; snprintf(want, sizeof want, "%s  \xC2\xB7  UNDO", rp_factory_sound_name(2)); CHECK(nsdk_text_prefix(want)); }   /* … and said (the
       PROJECT chip, ADR 0028, leaves the toast less room: its end may be cut with a ".") */
  /* audition: STRIKE, a pad, a note, another page – the offer stays */
  btn(VB_F4); ev(VIBE_EV_PAD, 0, 1, 0.8f); ev(VIBE_EV_PAD, 0, 0, 0); ev(VIBE_EV_NOTE, 60, 1, 0.8f); ev(VIBE_EV_NOTE, 60, 0, 0);
  btn(VB_K1); btn(VB_RETURN);
  nsdk_advance_ms(5000);                             /* (no time limit, unlike SURE?) */
  CHECK(rpui_sound_browsing(0));
  /* UNDO: the edited sound is back, bit for bit */
  CHECK(tap_undo_chip());
  CHECK(same(rp_snd(0), &edited));
  CHECK(!rpui_sound_browsing(0));
  draw(); CHECK(!nsdk_text("UNDO SOUND", 0, 0)); CHECK(nsdk_text("EDITED", 0, 0));
  CHECK(rpui_sound_undo() == 0);                     /* one UNDO: nothing more to take */
  CHECK(same(rp_snd(0), &edited));

  /* an edit of the browsed sound ends the offer: it is the player's sound now, the next browse snapshots it */
  enc(VE_B, 1);
  CHECK(rpui_sound_browsing(0));
  enc(VE_3, 4);                                      /* DECAY */
  CHECK(!rpui_sound_browsing(0));
  draw(); CHECK(!nsdk_text("UNDO SOUND", 0, 0));
  other = *rp_snd(0);
  CHECK(rpui_sound_undo() == 0 && same(rp_snd(0), &other));
  enc(VE_B, -1); enc(VE_B, -1); CHECK(tap_undo_chip()); CHECK(same(rp_snd(0), &other));

  /* per track: browse T1, then T2, back on T1 its own UNDO is still there and touches only T1 */
  {
    rp_sound t1 = *rp_snd(0), t2;
    enc(VE_B, 3);
    enc(VE_A, 1); CHECK(UI.track == 1);
    t2 = *rp_snd(1);
    draw(); CHECK(!nsdk_text("UNDO SOUND", 0, 0));   /* T2 has nothing to undo */
    enc(VE_B, 2); CHECK(rpui_sound_browsing(1));
    rp_sound t2b = *rp_snd(1);
    enc(VE_A, -1); CHECK(UI.track == 0);
    CHECK(tap_undo_chip()); CHECK(same(rp_snd(0), &t1)); CHECK(same(rp_snd(1), &t2b));
    enc(VE_A, 1); CHECK(rpui_sound_undo()); CHECK(same(rp_snd(1), &t2));
    enc(VE_A, -1);
  }
  /* FOCUS's way to the sound (the header) browses too: covered by browse_to; a pattern change ends the offer */
  enc(VE_B, 1); CHECK(rpui_sound_browsing(0));
  ST.pattern = 1; CHECK(!rpui_sound_browsing(0)); ST.pattern = 0; CHECK(rpui_sound_browsing(0));
}

int main(void)
{
  test_header_and_legend();
  test_play_tilt();
  test_browse_undo();
  if (fails) { printf("FAIL %d of %d checks\n", fails, checks); return 1; }
  printf("PASS (%d checks)\n", checks);
  return 0;
}
