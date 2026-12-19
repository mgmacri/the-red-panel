/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_ui_hold.c: the warning + HOLD TO CONFIRM panel (ADR 0028). The one way a project-wide destructive
 * action (NEW, LOAD over unsaved changes, SAVE AS over a slot, CLEAR ALL PATTERNS / TRACKS) is confirmed.
 *
 * What it models: the "hold to erase" of a careful hardware menu, made for players who need calm and time. Nothing
 * runs on one press; nothing needs speed or precision; nothing blinks.
 *   WAIT   the warning is up. CANCEL is the first control (F1, pad 1, its button, RETURN; ENTER / DATA pressed while
 *          the bar is empty). The confirm control is HELD: the wide key under the warning (any of F2-F6, so a hand
 *          or a finger does not have to aim), or pad 16.
 *   HOLD   the bar fills steadily for RPUI_HOLD_MS of AUDIO time (rpui_ms, never frames). Let go early: back to WAIT,
 *          nothing done, the state line says so. Reaching the end fires the action – exactly once (the state moves to
 *          DONE before fire() is called; a release that arrives after the time is up completes it, it does not cancel).
 *   READY  the same without a hold (NFR-A11Y-011, and FOCUS, which cannot deliver a held ENTER – the SDK keeps a long
 *          ENTER / DATA press for FOCUS on / off): DATA turned right fills the bar one detent at a time
 *          (RPUI_HOLD_TURNS, any speed; left empties it); full, one press of DATA, ENTER or F2-F6 fires.
 *   DONE / FAILED   the result stays on the screen until the player moves on: OK (F1, pad 1, its button, ENTER),
 *          UNDO where the action has one (F2-F6, pad 16, its button). No timer takes it away.
 * WHY THE HOLD IS ON THE SOFT-KEY ROW: the SDK's hosts (plugin, browser, the VIBE's touch screen, the phone player) turn
 * a touch in the display's body (y 40-282) into a drag or a tap that arrives only when the finger is lifted (vibe.h,
 * VIBE_EV_TOUCH) – a held finger there never reaches a firmware. A touch on the soft-key row is a held F key. So the
 * confirm control lives on the soft-key row, F2-F6 as one wide key, and a raw touch there (wasmtest) counts the same.
 * Anything else – another key, pad, encoder, a tap outside the panel – closes the warning with nothing done (a page
 * key or PLAY / STOP then does what it always does). So does RPUI_HOLD_IDLE_MS without a touch. The vibe-check fuzz
 * sends one to three random events every 2.7 ms: it cannot hold one control 1.5 s with nothing else arriving
 * (tests/stubs_uiseq/test_project.c measures that on the same random mix).
 * While it is open FOCUS is switched off (vf_enable(0)): DATA, ENTER and taps come here directly, and FOCUS's own
 * frame cannot press the confirm control by a press-and-release.
 * MOTION CALM: the bar moves in three still steps instead of a smooth fill; the countdown is in half seconds.
 */
#include "rp_ui.h"

static const rpui_hold_spec *sp;
static int      st, src, src_id, early, turns, result, fired;
static unsigned t0, last;

/* geometry, shared by draw and touch */
#define PX 6
#define PY RPL_BODY_Y
#define PW 468
#define PH (RPL_VAL_Y + RPL_VAL_H - RPL_BODY_Y + 1)
#define CX 14            /* CANCEL / OK (a tap) */
#define BY 224
#define BH 50
#define CW 140
#define HX 164           /* the bar (a picture) / UNDO on the result (a tap) */
#define HW 302
#define KX 83            /* the confirm key on the soft-key row: F2-F6 as one */
#define KW 394
#define CALM_STEPS 3     /* MOTION CALM: the bar in thirds, a still picture every half second */

enum { SRC_NONE, SRC_KEY, SRC_PAD, SRC_TOUCH };
#define PAD_CANCEL 0
#define PAD_HOLD   15

int  rpui_hold_active(void) { return st != RPUI_HS_CLOSED; }
int  rpui_hold_state(void) { return st; }
int  rpui_hold_fired(void) { return fired; }

static unsigned held_ms(void) { unsigned d = rpui_ms() - t0; return d > RPUI_HOLD_MS ? RPUI_HOLD_MS : d; }
float rpui_hold_progress(void)
{
  if (st == RPUI_HS_HOLD) return (float)held_ms() / (float)RPUI_HOLD_MS;
  if (st == RPUI_HS_WAIT || st == RPUI_HS_READY) return (float)turns / (float)RPUI_HOLD_TURNS;
  return st == RPUI_HS_DONE ? 1.0f : 0.0f;
}

void rpui_hold_open(const rpui_hold_spec *spec)
{
  if (!spec) return;
  sp = spec; st = RPUI_HS_WAIT; src = SRC_NONE; src_id = -1; early = 0; turns = 0; result = 0;
  last = rpui_ms();
  vf_enable(0);
}

void rpui_hold_close(int cancelled)
{
  if (st == RPUI_HS_CLOSED) return;
  if (cancelled && st != RPUI_HS_DONE && st != RPUI_HS_FAILED) rpui_toast("CANCELLED: NOTHING CHANGED");
  st = RPUI_HS_CLOSED; src = SRC_NONE; turns = 0;
  vf_enable(1);
}

/* the action runs here and only here, once: DONE first, then fire() */
static void complete(void)
{
  st = RPUI_HS_DONE; src = SRC_NONE; fired++;
  result = sp->fire ? sp->fire() : 0;
  if (result) st = RPUI_HS_FAILED;
  last = rpui_ms();
}

static void tick(void)
{
  unsigned now = rpui_ms();
  if (st == RPUI_HS_HOLD && now - t0 >= RPUI_HOLD_MS) complete();
  else if (st != RPUI_HS_CLOSED && st != RPUI_HS_HOLD && now - last >= RPUI_HOLD_IDLE_MS) rpui_hold_close(1);
}

static void press(int s, int id) { if (st == RPUI_HS_WAIT) { st = RPUI_HS_HOLD; src = s; src_id = id; t0 = rpui_ms(); early = 0; turns = 0; } }
static void release(int s, int id)
{
  if (st != RPUI_HS_HOLD || s != src || id != src_id) return;
  if (rpui_ms() - t0 >= RPUI_HOLD_MS) { complete(); return; }   /* the time was up: the hold is complete */
  st = RPUI_HS_WAIT; src = SRC_NONE; early = 1;                   /* too soon: nothing done, try again */
}
static void undo_now(void)
{
  if (!sp->undo || rp_proj_undo() != 0) return;
  rpui_hold_close(0);
  rpui_toast(rp_proj_undo_redo() ? "UNDONE: AS BEFORE" : "REDONE");
}
static void dismiss_or_cancel(void) { rpui_hold_close(st == RPUI_HS_WAIT || st == RPUI_HS_READY || st == RPUI_HS_HOLD); }

/* the confirm control went down (key, pad or the key row touched) */
static void confirm_down(int s, int id)
{
  if (st == RPUI_HS_WAIT) press(s, id);
  else if (st == RPUI_HS_READY) complete();
  else if (st == RPUI_HS_DONE) undo_now();
  else if (st == RPUI_HS_FAILED) rpui_hold_close(0);
}

static int in(int x, int y, int rx, int ry, int rw, int rh) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; }
static int passes(int id) { return (id >= VB_K1 && id <= VB_K6) || id == VB_HOME || id == VB_PLAY || id == VB_STOP; }

static int button(const vibe_event *e)
{
  if (!e->down) { if (e->id >= VB_F2 && e->id <= VB_F6) release(SRC_KEY, e->id); return 1; }   /* releases: only the held one */
  if (e->id >= VB_F2 && e->id <= VB_F6) { confirm_down(SRC_KEY, e->id); return 1; }
  switch (e->id) {
  case VB_F1: case VB_RETURN: dismiss_or_cancel(); return 1;
  case VB_ENTER: case VB_DATA_PUSH:                                   /* one button: empty bar = CANCEL, full = do it */
    if (st == RPUI_HS_READY) complete();
    else dismiss_or_cancel();
    return 1;
  default:                                                            /* anything else closes it, nothing done */
    dismiss_or_cancel();
    return passes(e->id) ? 0 : 1;
  }
}

static int pad(const vibe_event *e)
{
  if (!e->down) { if (e->id == PAD_HOLD) release(SRC_PAD, PAD_HOLD); return 1; }
  if (e->id == PAD_HOLD) { confirm_down(SRC_PAD, PAD_HOLD); return 1; }
  dismiss_or_cancel();                                                /* pad 1 = CANCEL / OK; any other pad: closes too */
  return 1;
}

static int touch(const vibe_event *e)
{
  int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
  if (e->id == VIBE_TOUCH_UP) { release(SRC_TOUCH, 0); return 1; }
  if (e->id != VIBE_TOUCH_DOWN) return 1;                             /* a finger that wanders while holding is fine */
  if (y >= RPL_SOFT_Y) {                                              /* the key row (a raw touch: a host that passes it) */
    if (x < KX - 3) dismiss_or_cancel(); else confirm_down(SRC_TOUCH, 0);
    return 1;
  }
  if (in(x, y, CX - 4, BY - 4, CW + 8, BH + 8)) { dismiss_or_cancel(); return 1; }
  if (in(x, y, HX - 4, BY - 4, HW + 8, BH + 8) && st == RPUI_HS_DONE) { undo_now(); return 1; }
  if (in(x, y, PX, PY, PW, PH)) return 1;                             /* inside the panel, on no control: nothing */
  dismiss_or_cancel();                                                /* outside (a tab, the header): closes, then acts */
  return y < RPL_BODY_Y ? 0 : 1;
}

/* while holding, only letting go (and a finger that wanders, SHIFT, other releases) is not "something else" */
static int holding_ok(const vibe_event *e)
{
  if (e->type == VIBE_EV_BUTTON) return !e->down;
  if (e->type == VIBE_EV_PAD) return !e->down;
  if (e->type == VIBE_EV_TOUCH) return e->id != VIBE_TOUCH_DOWN;
  return 0;
}

int rpui_hold_event(const vibe_event *e)
{
  if (st == RPUI_HS_CLOSED) return 0;
  tick();
  if (st == RPUI_HS_CLOSED) return 0;
  if (e->type == VIBE_EV_NOTE) return 0;                              /* the keys still play */
  if (e->type == VIBE_EV_BUTTON && e->id == VB_SHIFT) return 0;       /* SHIFT is only tracked (the core): it changes nothing here */
  last = rpui_ms();
  if (st == RPUI_HS_HOLD && !holding_ok(e)) {                         /* holding: anything else cancels, nothing done */
    dismiss_or_cancel();
    return e->type == VIBE_EV_BUTTON && passes(e->id) ? 0 : (e->type == VIBE_EV_TOUCH && VIBE_TOUCH_Y(e) < RPL_BODY_Y ? 0 : 1);
  }
  if (e->type == VIBE_EV_BUTTON) return button(e);
  if (e->type == VIBE_EV_PAD) return e->id < 16 ? pad(e) : 1;
  if (e->type == VIBE_EV_TOUCH) return touch(e);
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA && (st == RPUI_HS_WAIT || st == RPUI_HS_READY)) {
      int d = rpui_steps(7, e->value);
      turns += d;
      if (turns < 0) turns = 0;
      if (turns > RPUI_HOLD_TURNS) turns = RPUI_HOLD_TURNS;
      st = turns >= RPUI_HOLD_TURNS ? RPUI_HS_READY : RPUI_HS_WAIT;
      if (d) early = 0;
      return 1;
    }
    if (e->id == VE_DATA) return 1;                                   /* (on the result screen: nothing) */
    dismiss_or_cancel();
    return 1;
  }
  return 1;
}

/* ---- drawing -------------------------------------------------------------------------------------------------------- */
static void state_line(char *b)
{
  char n[8];
  switch (st) {
  case RPUI_HS_HOLD: {
    unsigned left = RPUI_HOLD_MS - held_ms();
    if (rpui_motion_calm()) left = (left + 499u) / 500u * 500u;     /* half seconds: a still number */
    char *d = rpui_app(b, "KEEP HOLDING:  ");
    d = rpui_app(d, vg_itoa((int)(left / 1000u), n)); d = rpui_app(d, ".");
    rpui_app(rpui_app(d, vg_itoa((int)(left % 1000u / 100u), n)), " SECONDS LEFT");
    return; }
  case RPUI_HS_READY: rpui_app(rpui_app(b, "FULL. ONE PRESS OF DATA, ENTER OR THE KEY BELOW TO "), sp->verb); return;
  case RPUI_HS_DONE: rpui_app(b, sp->done); return;
  case RPUI_HS_FAILED: rpui_app(b, "NOTHING CHANGED"); return;
  default:
    if (early) { rpui_app(b, "LET GO TOO SOON: NOTHING DONE. HOLD AGAIN"); return; }
    rpui_app(rpui_app(rpui_app(b, "HOLD THE "), sp->verb), " KEY BELOW (F2-F6) OR PAD 16 FOR 1.5 SECONDS");
    return;
  }
}

static void draw_bar(int x, int y, int w, int h, float v)
{
  if (rpui_motion_calm() && st == RPUI_HS_HOLD) v = (float)((int)(v * CALM_STEPS + 0.0001f)) / (float)CALM_STEPS;
  int f = (int)((float)(w - 4) * v + 0.5f);
  vg_rect(x, y, w, h, RPC_BLACK);
  vg_frame(x, y, w, h, 1, RPC_CREAM);
  for (int i = 1; i < CALM_STEPS; i++) vg_rect(x + i * w / CALM_STEPS, y + h - 4, 1, 4, RPC_CREAM);   /* thirds: a scale */
  if (f > 0) vg_rect(x + 2, y + 2, f, h - 4, RPC_CREAM);
}

static void draw_button(int x, int w, const char *word, const char *keys, int primary)
{
  vg_round(x, BY, w, BH, 6, primary ? RPC_CREAM : RPC_PANEL_DK);
  vg_frame(x, BY, w, BH, 2, RPC_CREAM);
  vg_text(word, x + w / 2, BY + 5, VG_BIG, primary ? RPC_BLACK : RPC_CREAM, VG_CENTER);
  vg_text(keys, x + w / 2, BY + 31, VG_SMALL, primary ? RPC_BLACK : RPC_CREAM, VG_CENTER);
}

/* the soft-key row: F1 its own key, F2-F6 one wide key (the hardware's captions follow) */
static void draw_keys(const char *left, const char *wide, int lit)
{
  int y = RPL_SOFT_Y + 3, h = 32;
  vibe_label(VB_F1, left);
  for (int i = VB_F2; i <= VB_F6; i++) vibe_label(i, wide && wide[0] ? wide : "-");
  vg_round(3, y, 74, h, 5, RPC_CREAM);
  vg_text(left, 40, y + 7, VG_MED, RPC_BLACK, VG_CENTER);
  if (!wide || !wide[0]) { vg_round(KX, y, KW, h, 5, RPC_CELL); vg_rect(KX + KW / 2 - 8, y + h / 2 - 1, 16, 2, RPC_DIM); return; }
  vg_round(KX, y, KW, h, 5, lit ? RPC_CREAM : RPC_PANEL_DK);
  vg_frame(KX, y, KW, h, 2, RPC_CREAM);
  vg_text(wide, KX + KW / 2, y + 7, VG_MED, lit ? RPC_BLACK : RPC_CREAM, VG_CENTER);
}

void rpui_hold_draw(void)
{
  char b[72];
  tick();
  if (st == RPUI_HS_CLOSED || !sp) return;
  vg_round(PX, PY, PW, PH, 6, RPC_BLACK);
  vg_frame(PX, PY, PW, PH, 3, RPC_CREAM);
  /* a warning sign (shape), the action's name, the three lines */
  vg_tri(16, 101, 46, 101, 31, 75, RPC_CREAM);
  vg_rect(29, 83, 4, 10, RPC_BLACK); vg_rect(29, 95, 4, 4, RPC_BLACK);
  vg_text(sp->title, 56, 76, VG_BIG, RPC_CREAM, VG_LEFT);
  vg_rect(14, 106, PW - 16, 1, RPC_CREAM);
  for (int i = 0; i < 3; i++) if (sp->line[i]) vg_text(sp->line[i], 16, 111 + i * 20, VG_MED, RPC_CREAM, VG_LEFT);
  /* the state line: black on cream, never only a colour */
  state_line(b);
  vg_round(14, 174, PW - 16, 22, 4, RPC_CREAM);
  vg_text(b, PX + PW / 2, 176, st == RPUI_HS_DONE || st == RPUI_HS_FAILED ? VG_MED : VG_BOLD, RPC_BLACK, VG_CENTER);
  if (st == RPUI_HS_DONE || st == RPUI_HS_FAILED) {
    const char *after = st == RPUI_HS_FAILED ? (sp->fail ? sp->fail(result) : "") : sp->after;
    int undo = st == RPUI_HS_DONE && sp->undo;
    const char *uw = rp_proj_undo_redo() ? "REDO" : "UNDO";
    vg_text(after ? after : "", PX + PW / 2, 200, VG_SMALL, RPC_CREAM, VG_CENTER);
    draw_button(CX, CW, "OK", "F1  \xC2\xB7  PAD 1", 1);
    if (undo) {
      vg_round(HX, BY, HW, BH, 6, RPC_PANEL_DK); vg_frame(HX, BY, HW, BH, 2, RPC_CREAM);
      vg_tri((float)HX + 16, (float)BY + 17, (float)HX + 30, (float)BY + 7, (float)HX + 30, (float)BY + 27, RPC_CREAM);   /* a back arrow */
      vg_text(uw, HX + HW / 2, BY + 5, VG_BIG, RPC_CREAM, VG_CENTER);
      vg_text("THE KEY BELOW  \xC2\xB7  PAD 16  \xC2\xB7  BRINGS IT BACK", HX + HW / 2, BY + 31, VG_SMALL, RPC_CREAM, VG_CENTER);
    }
    draw_keys("OK", undo ? uw : 0, 0);
    return;
  }
  vg_text("NO HOLD NEEDED: TURN DATA RIGHT UNTIL THE BAR IS FULL, THEN PRESS", PX + PW / 2, 200, VG_SMALL, RPC_CREAM, VG_CENTER);
  draw_button(CX, CW, "CANCEL", "F1  \xC2\xB7  PAD 1  \xC2\xB7  RETURN", 1);
  /* the bar: a picture of the hold (the key row below is what is held) */
  rpui_app(rpui_app(b, st == RPUI_HS_READY ? "PRESS TO " : "HOLD TO "), sp->verb);
  int tw = vg_text(b, HX + 2, BY + 2, VG_BIG, RPC_CREAM, VG_LEFT);
  if (tw + vg_text_width("KEY BELOW  \xC2\xB7  PAD 16", VG_SMALL) + 24 <= HW) { int w = vg_text("KEY BELOW  \xC2\xB7  PAD 16", HX + HW, BY + 7, VG_SMALL, RPC_CREAM, VG_RIGHT);   /* an arrow down to the key */
    vg_tri((float)(HX + HW - w - 16), (float)BY + 10, (float)(HX + HW - w - 6), (float)BY + 10, (float)(HX + HW - w - 11), (float)BY + 18, RPC_CREAM); }
  draw_bar(HX, BY + 30, HW, 18, rpui_hold_progress());
  rpui_app(rpui_app(b, st == RPUI_HS_READY ? "PRESS: " : "HOLD: "), sp->verb);
  draw_keys("CANCEL", b, st == RPUI_HS_HOLD || st == RPUI_HS_READY);
}

void rpui_hold_pads(void)
{
  for (int i = 0; i < 16; i++) vibe_led_pad(i, 0, 0.0f);
  vibe_led_pad(PAD_CANCEL, RPC_WHITE, 0.6f);
  if (st == RPUI_HS_FAILED) return;
  if (st != RPUI_HS_DONE || sp->undo) vibe_led_pad(PAD_HOLD, RPC_PANEL_HI, 0.3f + 0.7f * rpui_hold_progress());   /* steady, rises with the hold */
}
