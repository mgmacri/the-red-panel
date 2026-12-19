/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_ui_matrix.c: the MATRIX page (K3). Tabs ROUTER · SOURCES · SVS.
 *
 * What it models: the patch field of a West Coast instrument (inspiration only: the Music Easel's coloured banana
 * jacks and its row of modulation sources) as an 8 x 8 pin matrix: eight sources down the side, eight destinations
 * across, per track. A route is a jack that is plugged (ON) or not, with a bipolar amount.
 *
 * How:
 *  - ROUTER: the 16 pads are a 4 x 4 WINDOW onto the 8 x 8 field, drawn as a cream frame. Pad 0 is the top left pad,
 *    pads run row by row (vibe.h), so pad row / column = field row / column inside the frame. The cursor (encoders
 *    1 / 2 or A / B) always stays inside the window: moving either drags the other along, so "the pads" and "the
 *    cursor route" can never be out of sight of each other.
 *  - A pad toggles on RELEASE unless encoder 3 was turned while it was down (hold + turn = set the amount).
 *  - Accessibility: ON = a solid jack with a centre pin, OFF = a ring. The amount is a triangle that points UP from a
 *    centre tick for + and DOWN for − and grows with the size, so sign and size read without colour. Jack colours follow the banana
 *    convention (blue = control voltage, orange = pulse); the scopes scroll in audio time while something plays
 *    (still in silence and in MOTION CALM), the lamps go through rpui_lamp: nothing flashes.
 *  - SOURCES / SVS are ordinary track parameters and go through the core (rpw_param / rpui_param_turn), so they can
 *    be parameter-locked like everything else while a step is held.
 *  - Only RP is written here (control flow), always followed by rp_edit_touch(); ST is read only.
 */
#include "rp_ui.h"

enum { T_ROUTER, T_SOURCES, T_SVS };
static const char *const TABS[] = { "ROUTER", "SOURCES", "SVS" };

/* one colour per source for its chip on the display and its routes on the pads */
static const uint32_t SRC_COL[RP_SRC_COUNT] = { RPC_YELLOW, RPC_BLUE, RPC_VIOLET, RPC_ORANGE,        /* ENV MOD RANDOM PULSER */
                                                RPC_GREEN, RPC_WHITE, RPC_PANEL_HI, RPC_SILVER };   /* PRESS KEY SVS PRESET */
/* which sources swing both ways (rp.h: MOD, RANDOM, KEY are -1..+1) */
static const uint8_t SRC_BIPOLAR[RP_SRC_COUNT] = { 0, 1, 1, 0, 0, 1, 0, 0 };

static int      cs, cd;            /* the cursor route: source row, destination column */
static int      wr, wc;            /* the pad window's top left corner, 0..4 each */
static uint16_t pad_held, pad_edited;
static int      held_pad = -1;     /* the pad whose route encoder 3 sets while it is down */
static int      svs_row;           /* SVS: 0 = stages 1-4 on the encoders, 1 = stage 5 / STAGES / CLOCK */
static int      strike_held;       /* STRIKE (ROUTER SHIFT + F6, SOURCES / SVS F4) is down (R22) */
/* FOCUS items (rpui_focus_item, R03) */
enum { F_JACK = 0,                 /* + source * 8 + destination: the 16 jacks of the pad window */
       F_TRIG = 100,               /* + 0..2: SOURCES' ENV TRIG switch */
       F_SLIDER = 200, F_STAGES = 210, F_CLOCK = 220 };   /* SVS */
static float    acc[6];            /* detent accumulators: encoders 1-4, A, B */

#define HIST 104
#define HIST_MS 25u
static float hist[2][HIST];        /* SOURCES: the pulser's and the random's last values, one every HIST_MS (audio time) */
static int   hist_w, hist_track = -1;
static unsigned hist_ms;           /* audio time of the last sample taken */
static rpui_level lamp_lv[RP_SRC_COUNT];   /* the source lamps (pulser on ROUTER, envelope on SOURCES): calm (R02) */

static char *cat(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *cati(char *d, int v) { char b[16]; vg_itoa(v, b); return cat(d, b); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int detents(int i, float v) { acc[i] += v; int n = (int)acc[i]; acc[i] -= (float)n; return n; }

/* ---- routes --------------------------------------------------------------------------------------------------- */
static int  route_on(int s, int d) { return (rp_snd(UI.track)->mtx_on[s] >> d) & 1; }
static int  route_amt(int s, int d) { return rp_snd(UI.track)->mtx_amt[s][d]; }
static void route_set(int s, int d, int on)
{
  rp_sound *k = rp_snd(UI.track);
  /* plugged at the amount the route keeps (factory sounds keep +40, PITCH +8, on every route they leave unplugged –
     rp_factory.c); only a route whose amount is 0 (turned down to 0 with encoder 3) comes back at +50 */
  if (on) { k->mtx_on[s] |= (uint8_t)(1u << d); if (!k->mtx_amt[s][d]) k->mtx_amt[s][d] = 50; }
  else k->mtx_on[s] &= (uint8_t)~(1u << d);
  rp_edit_touch();
}
static void route_amount(int s, int d, int delta)
{
  rp_sound *k = rp_snd(UI.track);
  int a = clampi((route_on(s, d) ? k->mtx_amt[s][d] : 0) + delta, -100, 100);   /* an OFF route counts as 0 */
  k->mtx_amt[s][d] = (int8_t)a;
  if (a) k->mtx_on[s] |= (uint8_t)(1u << d); else k->mtx_on[s] &= (uint8_t)~(1u << d);          /* 0 = unplugged */
  rp_edit_touch();
}

/* keep window and cursor together */
static void window_to_cursor(void)
{
  if (cs < wr) wr = cs;
  if (cs > wr + 3) wr = cs - 3;
  if (cd < wc) wc = cd;
  if (cd > wc + 3) wc = cd - 3;
}
static void cursor_to_window(void) { cs = clampi(cs, wr, wr + 3); cd = clampi(cd, wc, wc + 3); }
static void set_cursor(int s, int d) { cs = clampi(s, 0, RP_SRC_COUNT - 1); cd = clampi(d, 0, RP_DST_COUNT - 1); window_to_cursor(); }
static void set_window(int r, int c) { wr = clampi(r, 0, 4); wc = clampi(c, 0, 4); cursor_to_window(); }

int rpui_matrix_window(int v) { if (v >= 0) set_window(v / 8 % 8, v % 8); return wr * 8 + wc; }

static void mtx_enter(void) { pad_held = pad_edited = 0; held_pad = -1; }

/* ================================================================================================================
 * ROUTER
 * ==============================================================================================================*/
#define RCX(c)  (124 + (c) * 44)       /* a column's centre */
#define RCH     13                     /* row pitch */
#define RCY(r)  (93 + (r) * RCH)       /* a row's centre (the field ends at y 191, clear of the legend strip) */
#define RCW     44

static void draw_jack(int x, int y, uint32_t col, int on)
{
  if (on) { vg_circle((float)x, (float)y, 5.5f, col); vg_circle((float)x, (float)y, 2.0f, RPC_CREAM); }
  else { vg_circle((float)x, (float)y, 5.0f, vg_mix(col, RPC_BG, 0.1f)); vg_circle((float)x, (float)y, 3.2f, RPC_BG); }   /* R12: 3.2 : 1 */
}

static void draw_router(void)
{
  int t = UI.track;
  /* the window the pads cover: a lighter ground + a cream frame */
  vg_rect(RCX(wc) - RCW / 2, RCY(wr) - 6, 4 * RCW, 4 * RCH, RPC_CELL);
  for (int d = 0; d < RP_DST_COUNT; d++) {
    if (d == cd) vg_rect(RCX(d) - 18, 85, 36, 1, RPC_CREAM);
    vg_text(RP_DST_NAME[d], RCX(d), 72, d == cd ? VG_BOLD : VG_SMALL, d == cd ? RPC_CREAM : RPC_DIM, VG_CENTER);
  }
  for (int s = 0; s < RP_SRC_COUNT; s++) {
    int y = RCY(s);
    float v = ST.src[t][s];
    uint32_t jc = s == RP_SRC_PULSER ? RPC_ORANGE : RPC_BLUE;
    vg_rect(10, y - 5, 4, 10, SRC_COL[s]);                                   /* the source's chip (= its pad colour) */
    vg_text(RP_SRC_NAME[s], 18, y - 8, s == cs ? VG_BOLD : VG_SMALL, s == cs ? RPC_CREAM : RPC_DIM, VG_LEFT);
    /* live: a lamp for the pulser, a bar for voltages (from the centre for the bipolar ones) */
    /* (R19: the live bars start at x 78, clear of the bold RANDOM) */
    if (s == RP_SRC_PULSER) rpw_led(91, y, 3, RPC_ORANGE, rpui_lamp(&lamp_lv[s], v, 0.7f));   /* calm: a fast pulser does not flash */
    else {
      vg_rect(78, y - 2, 27, 4, RPC_CELL);
      if (SRC_BIPOLAR[s]) {
        int w = clampi((int)(v * 13.0f), -13, 13);
        if (w >= 0) vg_rect(91, y - 2, w + 1, 4, RPC_BLUE); else vg_rect(91 + w, y - 2, -w + 1, 4, RPC_BLUE);
        vg_rect(91, y - 3, 1, 6, RPC_DIM);
      } else vg_rect(78, y - 2, clampi((int)(v * 27.0f), 0, 27), 4, RPC_BLUE);
    }
    for (int d = 0; d < RP_DST_COUNT; d++) {
      int x = RCX(d), on = route_on(s, d), a = route_amt(s, d);
      draw_jack(x - 8, y, jc, on);
      if (on) {          /* the amount: a triangle pointing UP for +, DOWN for −, taller with |amount| (R16: readable even small) */
        float h = 3.0f + (float)(a < 0 ? -a : a) * 3.0f / 100.0f;
        vg_rect(x + 3, y, 12, 1, RPC_DIM);
        if (a >= 0) vg_tri((float)x + 5, (float)y - 1, (float)x + 13, (float)y - 1, (float)x + 9, (float)y - 1 - h, RPC_CREAM);
        else vg_tri((float)x + 5, (float)y + 2, (float)x + 13, (float)y + 2, (float)x + 9, (float)y + 2 + h, RPC_CREAM);
      }
      if (s >= wr && s < wr + 4 && d >= wc && d < wc + 4) rpui_focus_item(F_JACK + s * 8 + d, x - 19, y - 6, 38, RCH);
    }
  }
  vg_frame(RCX(wc) - RCW / 2, RCY(wr) - 6, 4 * RCW, 4 * RCH, 1, RPC_CREAM);
  /* the cursor route: a frame with side marks around its cell (yellow and thick while its pad is held for the amount) */
  {
    int x = RCX(cd) - 19, y = RCY(cs) - 6, w = 38, h = RCH;
    uint32_t c = held_pad >= 0 ? RPC_LOCK : RPC_CREAM;
    vg_frame(x, y, w, h, held_pad >= 0 ? 2 : 1, c);
    vg_rect(x - 2, y + h / 2 - 1, 3, 2, c); vg_rect(x + w - 1, y + h / 2 - 1, 3, 2, c);
  }
}

static void values_router(void)
{
  char b[16];
  int on = route_on(cs, cd), a = on ? route_amt(cs, cd) : 0;
  float v = ST.src[UI.track][cs];
  rpw_value(0, "SOURCE", RP_SRC_NAME[cs], SRC_BIPOLAR[cs] ? 0.5f + 0.5f * v : v, SRC_BIPOLAR[cs], SRC_COL[cs], 0);
  rpw_value(1, "DEST", RP_DST_NAME[cd], (float)cd / 7.0f, 0, RPC_CREAM, 0);
  if (on) { char *e = b; if (a > 0) e = cat(e, "+"); cati(e, a); } else cat(b, "OFF");
  rpw_value(2, "AMOUNT", b, 0.5f + (float)a / 200.0f, 1, cs == RP_SRC_PULSER ? RPC_ORANGE : RPC_BLUE, 0);
  char *e = cat(b, "R"); e = cati(e, wr + 1); e = cat(e, " C"); cati(e, wc + 1);
  rpw_value(3, UI.shift ? "WIN COL" : "WIN ROW", b, UI.shift ? (float)wc / 4.0f : (float)wr / 4.0f, 0, RPC_CREAM, 0);
}

static void routes_clear(int all)         /* F5 CLEAR / SHIFT + F5 CLR ALL – R05: asks first, UNDO after */
{
  int act = all ? RPUI_ACT_ROUTES_CLEAR : RPUI_ACT_ROUTE_CLEAR;
  rp_sound *k = rp_snd(UI.track);
  char b[28];
  if (rpui_undo_take(act)) return;
  if (all) cat(cati(cat(b, "ALL ROUTES OF T"), UI.track + 1), " OFF?");
  else cat(cat(cat(cat(cat(b, "CLEAR "), RP_SRC_NAME[cs]), ">"), RP_DST_NAME[cd]), "?");
  if (!rpui_confirm(act, b)) return;
  rpui_undo_save(act, RPUI_UNDO_ROUTES, UI.track);
  if (all) { for (int s = 0; s < RP_SRC_COUNT; s++) k->mtx_on[s] = 0; rp_edit_touch(); rpui_toast("ALL OFF. AGAIN = UNDO"); }
  else { k->mtx_amt[cs][cd] = 0; route_set(cs, cd, 0); rpui_toast("CLEARED. AGAIN = UNDO"); }
}
static void jack_press(int s, int d)      /* a tap / FOCUS press on a jack: the first only moves the cursor (R15) */
{
  if (s == cs && d == cd) route_set(cs, cd, !route_on(cs, cd));
  else set_cursor(s, d);
}

static int ev_router(const vibe_event *e)
{
  if (e->type == VIBE_EV_PAD) {
    if (e->id > 15) return 0;
    uint16_t bit = (uint16_t)(1u << e->id);
    int s = wr + e->id / 4, d = wc + e->id % 4;
    if (e->down) { pad_held |= bit; pad_edited &= (uint16_t)~bit; held_pad = e->id; cs = s; cd = d; return 1; }
    if (!(pad_held & bit)) return 1;
    pad_held &= (uint16_t)~bit;
    if (!(pad_edited & bit)) route_set(s, d, !route_on(s, d));
    if (held_pad == e->id) held_pad = -1;
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    int d;
    switch (e->id) {
    case VE_A: case VE_B: if (UI.shift) return 0;                 /* R06: SHIFT + A / B = track / sound, as everywhere */
      /* fall through */
    case VE_1: case VE_2:
      if (e->id == VE_1 || e->id == VE_A) { d = detents(e->id == VE_1 ? 0 : 4, e->value); if (d) set_cursor(cs + d, cd); }
      else { d = detents(e->id == VE_2 ? 1 : 5, e->value); if (d) set_cursor(cs, cd + d); }
      return 1;
    case VE_3:
      d = detents(2, e->value);
      if (d) { route_amount(cs, cd, d * (UI.shift ? 1 : 2)); if (held_pad >= 0) pad_edited |= (uint16_t)(1u << held_pad); }
      return 1;
    case VE_4: d = detents(3, e->value); if (d) { if (UI.shift) set_window(wr, wc + d); else set_window(wr + d, wc); } return 1;
    default: return 0;                                             /* DATA: the pattern (global) */
    }
  }
  if (e->type == VIBE_EV_TOUCH) {
    if (e->id != VIBE_TOUCH_DOWN) return 0;
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (x < RCX(0) - RCW / 2 || x >= RCX(7) + RCW / 2 || y < RCY(0) - 6 || y >= RCY(7) + 7) return 0;
    jack_press((y - RCY(0) + 6) / RCH, (x - RCX(0) + RCW / 2) / RCW);
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (e->id == VB_F6 && (UI.shift || strike_held)) { strike_held = e->down; rpui_trig(e->down); return 1; }   /* R22: STRIKE */
  if (!e->down) return e->id <= VB_F6;
  switch (e->id) {
  case VB_F1: set_window(0, 0); return 1;
  case VB_F2: set_window(0, 4); return 1;
  case VB_F3: set_window(4, 0); return 1;
  case VB_F4: set_window(4, 4); return 1;
  case VB_F5: routes_clear(UI.shift); return 1;
  case VB_F6: {
    rp_sound *k = rp_snd(UI.track);
    k->mtx_amt[cs][cd] = (int8_t)-k->mtx_amt[cs][cd]; rp_edit_touch();
    if (held_pad >= 0) pad_edited |= (uint16_t)(1u << held_pad);
    return 1; }
  case VB_DATA_PUSH: case VB_ENTER: route_set(cs, cd, !route_on(cs, cd)); return 1;
  default: return 0;
  }
}

/* ================================================================================================================
 * SOURCES
 * ==============================================================================================================*/
static void scope(int x, int y, int w, int h, const float *buf, int bipolar, uint32_t col)
{
  vg_round(x, y, w, h, 3, RPC_BLACK);
  int mid = bipolar ? y + h / 2 : y + h - 4;
  vg_rect(x + 3, mid, w - 6, 1, RPC_PANEL_DK);
  float px = 0, py = 0;
  for (int i = 0; i < HIST; i++) {
    float v = buf[(hist_w + i) % HIST];
    if (v > 1.0f) v = 1.0f;
    if (v < -1.0f) v = -1.0f;
    float fx = (float)(x + 4) + (float)i * (float)(w - 8) / (float)(HIST - 1);
    float fy = bipolar ? (float)(y + h / 2) - v * (float)(h / 2 - 4) : (float)(y + h - 4) - v * (float)(h - 8);
    if (i) vg_line(px, py, fx, fy, 1.5f, col);
    px = fx; py = fy;
  }
}

static void draw_sources(void)
{
  int t = UI.track;
  const float *p = rp_snd(t)->p;
  char b[16];
  /* the scopes scroll in AUDIO time (R13): one sample every HIST_MS whatever the frame rate (104 x 25 ms = 2.6 s across),
     and only while something plays – in silence, and always in MOTION CALM, they stand still */
  {
    unsigned now = rpui_ms();
    int live = !rpui_motion_calm() && (ST.playing || ST.gate[t]);
    if (hist_track != t) { memset(hist, 0, sizeof hist); hist_track = t; hist_ms = now; }
    if (!live || now - hist_ms > HIST * HIST_MS) hist_ms = now;   /* (re)start without a jump */
    while (now - hist_ms >= HIST_MS) {
      hist[0][hist_w] = ST.src[t][RP_SRC_PULSER]; hist[1][hist_w] = ST.src[t][RP_SRC_RANDOM];
      hist_w = (hist_w + 1) % HIST; hist_ms += HIST_MS;
    }
  }

  rpw_panel(10, 72, 150, 126, "PULSER");
  scope(18, 99, 134, 66, hist[0], 0, RPC_ORANGE);
  draw_jack(26, 182, RPC_ORANGE, 1);
  rp_param_format_snd(RP_PULSE_RATE, p, b);             /* Hz (FREE) or a division (SYNC) */
  const char *const *pm = RP_PARAM[RP_PULSE_MODE].choices;
  vg_text(pm ? pm[rp_param_choice(RP_PULSE_MODE, p[RP_PULSE_MODE])] : "", 38, 174, VG_SMALL, RPC_CREAM, VG_LEFT);
  vg_text(b, 152, 174, VG_SMALL, RPC_CREAM, VG_RIGHT);

  rpw_panel(165, 72, 150, 126, "RANDOM");
  scope(173, 99, 134, 66, hist[1], 1, RPC_BLUE);
  draw_jack(181, 182, RPC_BLUE, 1);
  rp_param_format(RP_RND_RATE, p[RP_RND_RATE], b);
  vg_text(p[RP_RND_SMOOTH] < 0.33f ? "STEPPED" : (p[RP_RND_SMOOTH] < 0.67f ? "SLEWED" : "SMOOTH"), 193, 174, VG_SMALL, RPC_CREAM, VG_LEFT);
  vg_text(b, 307, 174, VG_SMALL, RPC_CREAM, VG_RIGHT);

  /* who strikes the envelope: a three-position switch, the lever on the choice */
  rpw_panel(320, 72, 150, 126, "ENV TRIG");
  static const char *const WHO[3] = { "KEY", "PULSER", "BOTH" };
  int sel = rp_param_choice(RP_ENV_TRIG, p[RP_ENV_TRIG]);
  vg_round(336, 100, 10, 62, 5, RPC_BLACK);
  for (int i = 0; i < 3; i++) {
    int y = 108 + i * 23;
    if (i == sel) { vg_circle(341, (float)y, 8, RPC_SILVER); vg_circle(341, (float)y, 4, RPC_BLACK); vg_rect(352, y - 1, 8, 2, RPC_CREAM); }
    vg_text(WHO[i], 364, y - 8, i == sel ? VG_BOLD : VG_SMALL, RPC_CREAM, VG_LEFT);
    rpui_focus_item(F_TRIG + i, 328, y - 11, 134, 23);
  }
  rpw_led(341, 182, 5, RPC_YELLOW, rpui_lamp(&lamp_lv[RP_SRC_ENV], ST.src[t][RP_SRC_ENV], 0.7f));   /* calm (R02) */
  vg_text("ENVELOPE", 354, 174, VG_SMALL, RPC_CREAM, VG_LEFT);
}

/* ================================================================================================================
 * SVS – the five-stage sequential voltage source
 * ==============================================================================================================*/
static int svs_stages(void) { return 3 + rp_param_choice(RP_SVS_STAGES, rp_snd(UI.track)->p[RP_SVS_STAGES]); }

/* the stage that is up, as the voice reports it (ST.svs_stage) */
static int svs_active(void) { return clampi(ST.svs_stage[UI.track], 0, svs_stages() - 1); }

#define SVS_X(i) (22 + (i) * 54)

static void draw_svs(void)
{
  int t = UI.track, n = svs_stages(), act = svs_active();
  const float *p = rp_snd(t)->p;
  static const uint32_t CAP[5] = { RPC_BLUE, RPC_PANEL_HI, RPC_ORANGE, RPC_YELLOW, RPC_GREEN };
  static const char *const NUM[5] = { "1", "2", "3", "4", "5" };
  char b[16];
  rpw_panel(10, 72, 290, 126, "SEQUENTIAL VOLTAGE SOURCE");
  for (int i = 0; i < 5; i++) {
    int used = i < n, on_enc = svs_row ? i == 4 : i < 4, x = SVS_X(i);
    int locked = 0; float v = rpui_param_get(RP_SVS_1 + i, &locked);
    rpw_led(x + 20, 101, 3, RPC_ORANGE, used && i == act ? 1.0f : 0.0f);      /* the stage that is up */
    rpw_slider(x, 105, 40, 92, v, used ? CAP[i] : RPC_DIM, used ? NUM[i] : "-", on_enc);
    if (locked) vg_tri((float)x + 28, 96, (float)x + 40, 96, (float)x + 40, 108, RPC_LOCK);   /* R20: the cap keeps its colour, a lock flag */
    rpui_focus_item(F_SLIDER + i, x, 96, 40, 100);
  }
  rpw_panel(306, 72, 164, 126, "STAGES / CLOCK");
  for (int i = 0; i < 3; i++) {                                              /* 3 / 4 / 5 stages: the choice is a solid disc */
    int x = 330 + i * 46;
    if (n == 3 + i) { vg_circle((float)x, 108, 10, RPC_CREAM); vg_text(NUM[2 + i], x, 100, VG_BOLD, RPC_BLACK, VG_CENTER); }
    else {
      vg_circle((float)x, 108, 10, RPC_CREAM); vg_circle((float)x, 108, 8.5f, RPC_PANEL_DK);
      vg_text(NUM[2 + i], x, 100, VG_SMALL, RPC_CREAM, VG_CENTER);
    }
    rpui_focus_item(F_STAGES + i, x - 12, 96, 24, 24);
  }
  int ck = rp_param_choice(RP_SVS_CLOCK, p[RP_SVS_CLOCK]);
  vg_text("STEPS ON", 318, 126, VG_SMALL, RPC_CREAM, VG_LEFT);
  draw_jack(326, 152, RPC_ORANGE, 1);
  vg_text(ck ? "THE PULSER" : "EACH KEY / TRIG", 338, 144, VG_BOLD, RPC_CREAM, VG_LEFT);
  rpui_focus_item(F_CLOCK, 312, 122, 154, 40);
  vg_text("OUT", 318, 170, VG_SMALL, RPC_CREAM, VG_LEFT);
  rpw_meter(346, 174, 80, 8, ST.src[t][RP_SRC_SVS], RPC_BLUE);
  rp_param_format(RP_SVS_1 + act, ST.src[t][RP_SRC_SVS], b);
  vg_text(b, 462, 170, VG_SMALL, RPC_CREAM, VG_RIGHT);
}

/* ---- draw / event / pads -------------------------------------------------------------------------------------- */
static void mtx_draw(void)
{
  int tab = UI.tab[RPP_MATRIX];
  const char *cap[6] = { "-", "-", "-", "-", "-", "-" }; unsigned lit = 0;
  if (tab == T_ROUTER) {
    draw_router(); values_router();
    /* R06: A / B walk the field here, SHIFT gives them back their global jobs */
    if (UI.shift) rpui_legend("TRACK", "BROWSE", 0, "PLUG");
    else rpui_legend("SOURCE", "DEST", 0, "PLUG");
    cap[0] = "TOP L"; cap[1] = "TOP R"; cap[2] = "BOT L"; cap[3] = "BOT R";
    cap[4] = UI.shift ? rpui_cap(RPUI_ACT_ROUTES_CLEAR, "CLR ALL") : rpui_cap(RPUI_ACT_ROUTE_CLEAR, "CLEAR");
    cap[5] = UI.shift || strike_held ? "STRIKE" : "INVERT";
    if ((wr == 0 || wr == 4) && (wc == 0 || wc == 4)) lit = 1u << ((wr ? 2 : 0) + (wc ? 1 : 0));
    if (rpui_armed(RPUI_ACT_ROUTE_CLEAR) || rpui_armed(RPUI_ACT_ROUTES_CLEAR)) lit |= 1u << 4;
    if (strike_held) lit |= 1u << 5;
  } else if (tab == T_SOURCES) {
    draw_sources();
    rpw_param(0, RP_PULSE_RATE); rpw_param(1, RP_PULSE_MODE); rpw_param(2, RP_RND_RATE); rpw_param(3, RP_RND_SMOOTH);
    cap[0] = "KEY"; cap[1] = "PULSER"; cap[2] = "BOTH"; cap[3] = "STRIKE"; cap[4] = "MUTE"; cap[5] = UI.shift ? "TRACK-" : "TRACK+";
    lit = 1u << rp_param_choice(RP_ENV_TRIG, rp_snd(UI.track)->p[RP_ENV_TRIG]);
  } else {
    draw_svs();
    if (!svs_row) for (int i = 0; i < 4; i++) rpw_param(i, RP_SVS_1 + i);
    else { rpw_param(0, RP_SVS_5); rpw_param(1, RP_SVS_STAGES); rpw_param(2, RP_SVS_CLOCK); rpw_empty(3); }
    cap[0] = svs_row ? "ROW 2>1" : "ROW 1>2"; cap[1] = "STAGES"; cap[2] = "CLOCK"; cap[3] = "STRIKE"; cap[4] = "MUTE";
    cap[5] = UI.shift ? "TRACK-" : "TRACK+";
    lit = svs_row ? 1u : 0u;
  }
  if (tab != T_ROUTER) {
    if (strike_held) lit |= 1u << 3;
    if (rp_track_muted(UI.track)) lit |= 1u << 4;
  }
  rpw_softkeys(cap, lit);
}

/* a stepped track parameter set outright (soft keys). Sound, not lock: a switch position is a property of the patch */
static void set_choice(int param, int i)
{
  rp_snd(UI.track)->p[param] = rp_param_from_choice(param, i % RP_PARAM[param].steps);
  rp_edit_touch();
}

static int ev_params(const vibe_event *e, int tab)
{
  if (e->type == VIBE_EV_PAD) {                                    /* pads 1-8: the track (nothing else for them here) */
    if (e->down && e->id < RP_TRACKS) rpui_set_track(e->id);
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER && e->id <= VE_4) {
    static const uint8_t SRC_P[4] = { RP_PULSE_RATE, RP_PULSE_MODE, RP_RND_RATE, RP_RND_SMOOTH };
    static const uint8_t SVS_P[2][4] = { { RP_SVS_1, RP_SVS_2, RP_SVS_3, RP_SVS_4 }, { RP_SVS_5, RP_SVS_STAGES, RP_SVS_CLOCK, 0xFF } };
    int p = tab == T_SOURCES ? SRC_P[e->id] : SVS_P[svs_row][e->id];
    if (p < RP_P_COUNT) rpui_param_turn(p, e->value);
    return 1;
  }
  if (e->type == VIBE_EV_TOUCH && e->id == VIBE_TOUCH_DOWN) {
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (tab == T_SOURCES && x >= 328 && x < 462 && y >= 97 && y < 166) { set_choice(RP_ENV_TRIG, clampi((y - 97) / 23, 0, 2)); return 1; }
    if (tab == T_SVS && x >= 308 && y >= 96 && y < 122) { set_choice(RP_SVS_STAGES, clampi((x - 307) / 46, 0, 2)); return 1; }
    if (tab == T_SVS && x >= 308 && y >= 122 && y < 166) {
      set_choice(RP_SVS_CLOCK, !rp_param_choice(RP_SVS_CLOCK, rp_snd(UI.track)->p[RP_SVS_CLOCK]));
      return 1;
    }
    /* a tap on a slider brings it onto the encoders */
    if (tab == T_SVS && x >= SVS_X(0) && x < SVS_X(5) && y >= 96) { svs_row = (x - SVS_X(0)) / 54 >= 4; return 1; }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (e->id == VB_F4) { strike_held = e->down; rpui_trig(e->down); return 1; }          /* R22: hear the track here */
  if (!e->down) return e->id <= VB_F6;
  if (e->id == VB_F5) { rpui_mute_toggle(UI.track); return 1; }
  if (e->id == VB_F6) { rpui_set_track((UI.track + (UI.shift ? RP_TRACKS - 1 : 1)) % RP_TRACKS); return 1; }
  if (tab == T_SOURCES) {
    if (e->id <= VB_F3) { set_choice(RP_ENV_TRIG, e->id - VB_F1); return 1; }
  } else {
    const float *p = rp_snd(UI.track)->p;
    if (e->id == VB_F1) { svs_row = !svs_row; return 1; }
    if (e->id == VB_F2) { set_choice(RP_SVS_STAGES, rp_param_choice(RP_SVS_STAGES, p[RP_SVS_STAGES]) + 1); return 1; }
    if (e->id == VB_F3) { set_choice(RP_SVS_CLOCK, rp_param_choice(RP_SVS_CLOCK, p[RP_SVS_CLOCK]) + 1); return 1; }
  }
  return e->id <= VB_F6;                                           /* an unlabelled soft key does nothing; the rest is global */
}

static int mtx_event(const vibe_event *e)
{
  int tab = UI.tab[RPP_MATRIX];
  if (tab != T_ROUTER && pad_held) { pad_held = pad_edited = 0; held_pad = -1; }   /* the tab changed under a held pad */
  if (strike_held && e->type == VIBE_EV_BUTTON && !e->down && (e->id == VB_F4 || e->id == VB_F6)) {   /* the STRIKE key up, whatever tab */
    strike_held = 0; rpui_trig(0); return 1;
  }
  return tab == T_ROUTER ? ev_router(e) : ev_params(e, tab);
}

static void mtx_pads(void)
{
  if (UI.tab[RPP_MATRIX] != T_ROUTER) {
    for (int i = 0; i < 16; i++) vibe_led_pad(i, i < RP_TRACKS ? RPC_TRACK[i] : 0, i < RP_TRACKS ? (i == UI.track ? 1.0f : 0.15f) : 0.0f);
    return;
  }
  for (int p = 0; p < 16; p++) {
    int s = wr + p / 4, d = wc + p % 4, on = route_on(s, d), a = route_amt(s, d), cursor = s == cs && d == cd;
    float lv = on ? 0.35f + 0.65f * (float)(a < 0 ? -a : a) / 100.0f : 0.0f;
    uint32_t c = SRC_COL[s];
    if (cursor) { c = on ? vg_mix(c, RPC_WHITE, 0.6f) : RPC_CREAM; lv = on ? 1.0f : 0.25f; }   /* the cursor: whitened, never dark */
    vibe_led_pad(p, c, lv);
  }
}

/* HOME (R08): one overview per tab, the VIBE Box's way first (no pads, no ENTER, no < > there). 11 rows at most. */
#define MF_ROW "SHIFT / FOCUS", "tap = latch; DATA held 0.6 s; SHIFT+REC: PROJECT"
static const char *const HELP[] = {     /* ROUTER */
  "A / B", "the source (row) / destination (column)",
  "SHIFT + A / B", "track / browse sounds, as on every page",
  "PUSH", "the cursor route on / off at its kept amount (0: +50)",
  "ENCODER 3", "its amount -100..+100 (SHIFT fine), 0 = off",
  "ENC 1 2 / ENC 4", "as A / B  /  the window (SHIFT: left / right)",
  "F1-F4", "the window to a quarter TOP L ... BOT R",
  "F5 CLEAR", "the route (SHIFT: all): twice (SURE?), then UNDO",
  "F6 INVERT", "the amount's sign  (SHIFT + F6: STRIKE the track)",
  "TOUCH", "tap a jack = cursor there; tap it again = on / off",
  "PADS (VIBE FM)", "the framed 4 x 4: tap = on/off, hold + ENC 3 = amount",
  MF_ROW,
};
static const char *const HELP_SRC[] = {
  "ENCODER 1-4", "P.RATE, P.MODE, R.RATE, SMOOTH",
  "A / B", "track / browse sounds (UNDO SOUND chip)",
  "DATA", "the pattern",
  "F1 F2 F3", "the envelope is struck by KEY / PULSER / BOTH",
  "F4 STRIKE", "play the track while held",
  "F5 MUTE", "mute / unmute the track",
  "F6 TRACK+", "next track (SHIFT: back)",
  "LOCKS", "hold a step (SEQ GRID F1 LOCK) and turn 1-4",
  "TOUCH", "tap KEY / PULSER / BOTH",
  "PADS (VIBE FM)", "pads 1-8 = the track",
  MF_ROW,
};
static const char *const HELP_SVS[] = {
  "ENCODER 1-4", "ROW 1: stages 1-4;  ROW 2: stage 5, STAGES, CLOCK",
  "A / B", "track / browse sounds (UNDO SOUND chip)",
  "DATA", "the pattern",
  "F1 ROW 1>2", "flip the encoder row",
  "F2 STAGES", "3 / 4 / 5 stages",
  "F3 CLOCK", "steps on each KEY / TRIG or THE PULSER",
  "F4 / F5", "STRIKE (while held) / MUTE the track",
  "F6 TRACK+", "next track (SHIFT: back)",
  "LOCK FLAG", "a yellow corner flag = that stage is locked",
  "TOUCH", "a slider (its row), a stage disc, the clock",
  MF_ROW,
};
static int mtx_help(const char *const **rows)
{
  static const char *const *const H[3] = { HELP, HELP_SRC, HELP_SVS };
  static const int N[3] = { sizeof HELP / sizeof HELP[0] / 2, sizeof HELP_SRC / sizeof HELP_SRC[0] / 2,
                            sizeof HELP_SVS / sizeof HELP_SVS[0] / 2 };
  int t = UI.tab[RPP_MATRIX];
  if (t < 0 || t > 2) t = 0;
  *rows = H[t];
  return N[t];
}

/* FOCUS pressed one of this page's things (R03): the same as a tap on it */
static void mtx_focus(int item)
{
  const float *p = rp_snd(UI.track)->p;
  if (item >= F_JACK && item < F_JACK + 64) jack_press(item / 8, item % 8);
  else if (item >= F_TRIG && item < F_TRIG + 3) set_choice(RP_ENV_TRIG, item - F_TRIG);
  else if (item >= F_SLIDER && item < F_SLIDER + 5) svs_row = item - F_SLIDER >= 4;
  else if (item >= F_STAGES && item < F_STAGES + 3) set_choice(RP_SVS_STAGES, item - F_STAGES);
  else if (item == F_CLOCK) set_choice(RP_SVS_CLOCK, !rp_param_choice(RP_SVS_CLOCK, p[RP_SVS_CLOCK]));
}

const rp_page RP_PG_MATRIX = { "MATRIX", TABS, 3, mtx_enter, mtx_draw, mtx_event, mtx_pads, HELP, (int)(sizeof HELP / sizeof HELP[0] / 2),
                               mtx_help, mtx_focus };
