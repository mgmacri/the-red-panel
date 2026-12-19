/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_ui_pages.c: the pages PLAY, SOUND, GATE, KEYS and FX.
 *
 * Every page is the same skeleton (rp_ui.c draws header + tabs): a body of red panel sections (y 70-199) that SHOWS
 * what the four values below it do, the four values (encoders 1-4), six captioned soft keys.
 * The soft keys keep their places on every page so the hands learn them once:
 *     F1 / F2  the page's own pair (which four values, or two switches)      F3  a third switch where there is one
 *     F4 STRIKE  play the selected track (the VIBE Box has no pads or keys)  F5 MUTE the selected track
 *     F6       the page's performance key (PLAY: FILL, MIXER: SOLO, KEYS: next preset voltage)
 *
 *   PLAY   tabs = the eight tracks. The sound's name big, its eight harmonics live, the vactrol lamp, the mascot.
 *   SOUND  HARMONICS (eight Easel sliders) · SCAN (the window over the harmonics) · TIMBRE (the folder's transfer
 *          curve + the wood block) · MOD OSC (its wave) · PITCH/MIX · NOISE (the 266-style noise: colour and level)
 *   GATE   LPG (the vactrol's response as a curve that lengthens with DECAY + the lamp) · ENV (attack / sustain / decay) · FUNCTION (the 281e-style
 *          second envelope: its times, mode and three depths; beside ENV so the two envelopes are found together)
 *   KEYS   ARP · KEYBOARD · PRESETS over a stylised touch-plate keyboard; the pads are the Easel's touch plates
 *   FX     SPRING (a tank whose springs sway with what is sent into it) · LEVELER (a cream VU meter showing gain
 *          reduction) · MIXER (eight strips)
 *
 * All track values go through rpw_param / rpui_param_turn, so while a step is held (UI.held_step >= 0) the same four
 * values show and edit that step's parameter locks, marked with a frame and an "L".
 * The sketches (scan window, fold curve, decay curve, envelope) are pictures of what the knobs do, not the DSP's exact
 * maths: they only need to move the right way, cheaply (each is a few dozen short lines).
 */
#include "rp_ui.h"

#define BX 10                 /* the body */
#define BY RPL_BODY_Y
#define BW 460
#define BH 130
#define RPC_LAMP 0xFFB23A     /* the vactrol's lamp: a warm incandescent orange */

static const uint32_t CAP8[8] = { RPC_BLUE, RPC_PANEL_HI, RPC_ORANGE, RPC_YELLOW, RPC_GREEN, RPC_WHITE, RPC_BLUE, RPC_ORANGE };
static int trig_held, fill_held;

static float clamp01(float v) { return v >= 0.0f ? (v > 1.0f ? 1.0f : v) : 0.0f; }   /* (NaN -> 0) */
static float fsin(float turns) { turns -= (float)(int)turns; if (turns < 0.0f) turns += 1.0f; return vd_sin(turns); }
static float pv(int param) { return rpui_param_get(param, 0); }
static void label(const char *s, int x, int y) { vg_text(s, x, y, VG_SMALL, RPC_CREAM, VG_LEFT); }
static void cell(int x, int y, int w, int h) { vg_round(x, y, w, h, 4, RPC_BLACK); }

/* F4 STRIKE and F5 MUTE: the same on every page */
static int common_keys(const vibe_event *e)
{
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (e->id == VB_F4) { trig_held = e->down; rpui_trig(e->down); return 1; }
  if (e->id == VB_F5) { if (e->down) rpui_mute_toggle(UI.track); return 1; }
  return 0;
}
static unsigned common_lit(void) { return (trig_held ? 8u : 0u) | (rp_track_muted(UI.track) ? 16u : 0u); }
static void page_enter(void) { trig_held = 0; fill_held = 0; }

/* =====================================================================================================================
 * PLAY
 * ===================================================================================================================*/
static const char *const PLAY_TABS[8] = { "T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8" };
/* The start page's four knobs must each do something on EVERY sound (polish 2026-12-16). They were CENTER, FOLD,
   DECAY, WOOD – but CENTER moves the scan window, and a sound with S.MIX 0 (five of the eight kit sounds) does not use
   the window. TILT acts on the eight harmonics whatever S.MIX is (rp_osc.c: 6 dB per harmonic at the ends): left darker,
   right thinner. One rule, four real parameters, the same lock / DAW path (rpui_param_turn) as every other value. */
static const int PLAY_P[4] = { RP_SCAN_TILT, RP_FOLD, RP_LPG_DECAY, RP_WOOD };
/* HOME (R08): the VIBE Box's way first (no ENTER, no < >, no pads there), the names as on the screen */
static const char *const PLAY_HELP[] = {
  "ENCODER 1-4", "TILT FOLD DECAY WOOD, on every sound (SHIFT: fine)",
  "A / B / DATA", "track / browse sounds (UNDO SOUND chip) / pattern",
  "TABS", "the eight tracks: tap one (or A)",
  "K1-K6", "SOUND  GATE  MATRIX  KEYS  FX  SEQ",
  "F1 F2 / F3", "to HARMONICS, GATE / MOTION: FULL or CALM (still)",
  "F4 / F5 / F6", "strike / mute the track / FILL (SHIFT + F6: stays on)",
  "SHIFT", "tap = latch (chip bottom right); SHIFT + REC = PROJECT",
  "FOCUS", "hold DATA pressed 0.6 s: DATA walks, a push uses",
  "PLAY STOP REC", "the sequencer (SHIFT + PLAY continues)",
  "OCT - / +", "keyboard octave (shown as OCT in the strip)",
  "PADS (VIBE FM)", "1-8 play the tracks, 9-16 mute them",
};

static void harm_bars(int x, int y, int w, int h, int t)
{
  for (int i = 0; i < RP_HARM; i++) {
    char n[4]; int bx = x + i * (w / 8), bw = w / 8 - 8, f = (int)(clamp01(ST.harm[t][i]) * (float)(h - 4) + 0.5f);
    int s = (int)(clamp01(pv(RP_H1 + i)) * (float)(h - 4) + 0.5f);
    vg_rect(bx, y, bw, h, RPC_BLACK);
    if (f > 0) vg_rect(bx + 2, y + h - 2 - f, bw - 4, f, CAP8[i]);
    vg_rect(bx, y + h - 2 - s, bw, 1, RPC_CREAM);                  /* where the slider stands */
    vg_text(vg_itoa(i + 1, n), bx + bw / 2, y + h + 1, VG_SMALL, RPC_CREAM, VG_CENTER);
  }
}

static void play_draw(void)
{
  /* F3 was MATRIX (the same as K3): now MOTION – FULL (smoothed) / CALM (still), lit while CALM (R02) */
  static const char *const cap[6] = { "HARM", "GATE", "MOTION", "STRIKE", "MUTE", "FILL" };
  static rpui_level mood;
  int t = UI.track, font = VG_BIG | VG_X2;
  float g = rpui_glow(t), pk = clamp01(ST.peak_l > ST.peak_r ? ST.peak_l : ST.peak_r), raw = clamp01(ST.glow[t]);
  const char *name = rp_snd(t)->name[0] ? rp_snd(t)->name : "NO NAME";
  rpw_panel(BX, BY, 306, BH, "HARMONIC OSCILLATOR");
  if (vg_text_width(name, font) > 290) font = VG_BIG;
  vg_text(name, BX + 10, BY + (font == VG_BIG ? 36 : 25), font, RPC_CREAM, VG_LEFT);
  harm_bars(BX + 12, BY + 76, 288, 38, t);
  rpw_panel(320, BY, 150, BH, "LOW PASS GATE");
  rpw_led(346, BY + 58, 13, RPC_LAMP, g);
  vg_text("LAMP", 346, BY + 76, VG_SMALL, RPC_CREAM, VG_CENTER);
  vg_text(RP_PARAM[RP_LPG_MODE].choices ? RP_PARAM[RP_LPG_MODE].choices[rp_param_choice(RP_LPG_MODE, pv(RP_LPG_MODE))] : "", 328, BY + 94,
          VG_SMALL, RPC_CREAM, VG_LEFT);       /* (R19: left-aligned inside the panel; LOWPASS no longer pokes out) */
  /* it shrieks when the gate opens – smoothed so it never flashes; in MOTION CALM it sits still (idle / playing pose) */
  rpw_possum(374, BY + 30, 88, rpui_mouth(&mood, raw > pk ? raw : pk, RPUI_GAPE_PANEL));
  vg_rect(372, BY + 118, 92, 1, RPC_CREAM);                        /* the ledge it sits on */
  if (rpui_motion_calm()) {                                        /* the lasting state, not only the toast */
    vg_round(326, BY + 113, 40, 15, 3, RPC_CREAM);
    vg_text("CALM", 346, BY + 113, VG_BOLD, RPC_BLACK, VG_CENTER);
  }
  for (int i = 0; i < 4; i++) rpw_param(i, PLAY_P[i]);
  rpw_softkeys(cap, common_lit() | (fill_held || rpui_fill_latched() ? 32u : 0u) | (rpui_motion_calm() ? 4u : 0u));
}

static int play_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER && e->id <= VE_4) { rpui_param_turn(PLAY_P[e->id], e->value); return 1; }
  if (common_keys(e)) return 1;
  if (e->type != VIBE_EV_BUTTON) return 0;
  switch (e->id) {
    case VB_F1: if (e->down) { rpui_goto(RPP_SOUND); rpui_set_tab(0); } return 1;
    case VB_F2: if (e->down) rpui_goto(RPP_GATE); return 1;
    case VB_F3: if (e->down) rpui_motion_toggle(); return 1;
    case VB_F6:                          /* FILL while held; SHIFT + F6 latches it (R04: no held gesture needed) */
      if (UI.shift) { if (e->down) rpui_fill_latch(); return 1; }
      fill_held = e->down; rpui_fill(e->down); return 1;
    default: return 0;
  }
}

const rp_page RP_PG_PLAY = { "PLAY", PLAY_TABS, 8, page_enter, play_draw, play_event, 0, PLAY_HELP, sizeof PLAY_HELP / sizeof PLAY_HELP[0] / 2, 0, 0 };

/* =====================================================================================================================
 * SOUND and GATE: table-driven. A tab = one or two sets of four parameters (F1 / F2 choose) + a picture.
 * ===================================================================================================================*/
typedef struct { const char *cap[2]; int p[2][4]; void (*body)(int set); } tabdef;
static uint8_t set_of[2][6];             /* which set each tab shows: [0] SOUND, [1] GATE */

static void body_harm(int set)
{
  static const char *const NM[8] = { "H1", "H2", "H3", "H4", "H5", "H6", "H7", "H8" };
  int t = UI.track;
  rpw_panel(BX, BY, BW, BH, "HARMONICS  \xC2\xB7  SLIDERS AND WHAT SOUNDS NOW");
  for (int i = 0; i < 8; i++) {
    int x = BX + 8 + i * 56, h = (int)(clamp01(ST.harm[t][i]) * 69.0f + 0.5f);
    rpw_slider(x, BY + 24, 44, 104, pv(RP_H1 + i), CAP8[i], NM[i], i / 4 == set);
    vg_rect(x + 42, BY + 32, 6, 69, RPC_BLACK);                   /* the level in force, beside its slider */
    if (h > 0) vg_rect(x + 43, BY + 32 + 69 - h, 4, h, RPC_CREAM);
  }
}

static void body_scan(int set)
{
  int t = UI.track, x0 = BX + 30, y0 = BY + 30, h = 76;
  float c = pv(RP_SCAN_CENTER) * 7.0f, wd = 0.6f + pv(RP_SCAN_WIDTH) * 7.0f, tilt = (pv(RP_SCAN_TILT) - 0.5f) * 2.0f, px = 0, py = 0;
  (void)set;
  rpw_panel(BX, BY, BW, BH, "HARMONIC SCAN  \xC2\xB7  THE WINDOW");
  /* SERIES (appended param): the state in words, on both F1 / F2 sets; the F2 set puts it on encoder 1 beside TILT */
  { float sr = clamp01(pv(RP_SERIES));
    vg_text(sr > 0.0f ? "SERIES ON: HARMONICS 9 UP" : "SERIES OFF: 8 HARMONICS", BX + BW - 8, BY + 5, VG_SMALL, RPC_CREAM, VG_RIGHT); }
  for (int i = 0; i < 8; i++) {
    char n[4]; int bx = x0 + i * 50 + 7, s = (int)(clamp01(pv(RP_H1 + i)) * (float)(h - 4)), f = (int)(clamp01(ST.harm[t][i]) * (float)(h - 4));
    vg_rect(bx, y0, 36, h, RPC_BLACK);
    if (s > 0) vg_rect(bx + 2, y0 + h - 2 - s, 32, s, RPC_PANEL_DK);          /* the slider */
    if (f > 0) vg_rect(bx + 10, y0 + h - 2 - f, 16, f, CAP8[i]);              /* what sounds */
    vg_text(vg_itoa(i + 1, n), bx + 18, y0 + h + 2, VG_SMALL, RPC_CREAM, VG_CENTER);
  }
  for (int k = 0; k <= 40; k++) {                                              /* the window: a cream outline */
    float hh = (float)k * 0.2f - 0.5f, d = (hh - c) / wd, v, x, y;
    if (d < 0) d = -d;
    v = d >= 1.0f ? 0.0f : 1.0f - d;
    v = clamp01(v * (1.0f + tilt * (hh - 3.5f) / 3.5f));
    x = (float)x0 + 25.0f + hh * 50.0f; y = (float)(y0 + h - 2) - v * (float)(h - 6);
    if (k) vg_line(px, py, x, y, 2.0f, RPC_CREAM);
    px = x; py = y;
  }
}

static void body_timbre(int set)
{
  float fold = pv(RP_FOLD), sym = (pv(RP_SYM) - 0.5f) * 2.0f, wood = pv(RP_WOOD), tone = pv(RP_WOOD_TONE), px = 0, py = 0;
  int cx = 124, cy = BY + 76, bw, bh, n;
  uint32_t wc;
  (void)set;
  rpw_panel(BX, BY, 226, BH, "WAVEFOLDER  \xC2\xB7  IN / OUT");
  cell(BX + 10, BY + 28, 206, 96);
  vg_rect(BX + 14, cy, 198, 1, RPC_DIM); vg_rect(cx, BY + 32, 1, 88, RPC_DIM);
  for (int k = 0; k <= 48; k++) {                                              /* y = fold(x): more depth, more turns */
    float xin = (float)k / 24.0f - 1.0f, s = xin * (1.0f + fold * 5.0f) + sym * 0.6f * (0.3f + fold), x, y;
    x = (float)cx + xin * 96.0f; y = (float)cy - fsin(s * 0.25f) * 40.0f;
    if (k) vg_line(px, py, x, y, 2.0f, RPC_ORANGE);
    px = x; py = y;
  }
  rpw_panel(240, BY, 230, BH, "WOOD BODY");
  /* TONE: a big dark log .. a small bright block.  WOOD: how much grain, how much it rings. */
  bw = 150 - (int)(tone * 90.0f); bh = 72 - (int)(tone * 36.0f);
  wc = vg_mix(0x5A3418, 0xD9A066, tone);
  vg_round(330 - bw / 2 - 2, BY + 76 - bh / 2 - 2, bw + 4, bh + 4, 6, RPC_BLACK);
  vg_round(330 - bw / 2, BY + 76 - bh / 2, bw, bh, 5, wc);
  n = (int)(wood * 5.0f + 0.5f);
  for (int i = 0; i < n; i++) vg_rect(330 - bw / 2 + 6, BY + 76 - bh / 2 + (i + 1) * bh / (n + 1), bw - 12, 2, vg_mix(wc, RPC_BLACK, 0.55f));
  for (int i = 0; i < n; i++) { int hh = 44 - i * 8; vg_rect(416 + i * 9, BY + 76 - hh / 2, 3, hh, RPC_CREAM); }
}

static float mod_wave(float ph, float shape)       /* sine -> triangle -> saw -> square */
{
  float a = fsin(ph), tri = ph < 0.25f ? ph * 4.0f : ph < 0.75f ? 2.0f - ph * 4.0f : ph * 4.0f - 4.0f;
  float saw = ph < 0.5f ? ph * 2.0f : ph * 2.0f - 2.0f, sq = ph < 0.5f ? 1.0f : -1.0f, s = clamp01(shape) * 3.0f;
  if (s < 1.0f) return a + (tri - a) * s;
  if (s < 2.0f) return tri + (saw - tri) * (s - 1.0f);
  return saw + (sq - saw) * (s - 2.0f);
}

static void body_mod(int set)
{
  float rate = pv(RP_MOD_RATE), shape = pv(RP_MOD_SHAPE), cyc = 1.0f + rate * 5.0f, px = 0, py = 0;
  int hi = rp_param_choice(RP_MOD_RANGE, pv(RP_MOD_RANGE));
  (void)set;
  rpw_panel(BX, BY, BW, BH, "MODULATION OSCILLATOR");
  cell(BX + 10, BY + 28, 300, 96);
  vg_rect(BX + 14, BY + 76, 292, 1, RPC_DIM);
  for (int k = 0; k <= 96; k++) {
    float ph = (float)k / 96.0f * cyc, x = (float)(BX + 16) + (float)k * 3.0f, y;
    ph -= (float)(int)ph;
    y = (float)(BY + 76) - mod_wave(ph, shape) * 38.0f;
    if (k) vg_line(px, py, x, y, 2.0f, RPC_BLUE);
    px = x; py = y;
  }
  label("RANGE", 332, BY + 28);
  vg_round(384, BY + 26, 76, 20, 3, RPC_CREAM);
  vg_text(hi ? "HIGH" : "LOW", 422, BY + 28, VG_BOLD, RPC_BLACK, VG_CENTER);
  label(hi ? "audio rate: ratio" : "slow: free Hz", 332, BY + 50);
  label("FM", 332, BY + 76); rpw_meter(360, BY + 77, 100, 12, pv(RP_FM), RPC_BLUE);
  label("AM", 332, BY + 100); rpw_meter(360, BY + 101, 100, 12, pv(RP_AM), RPC_ORANGE);
}

static void pan_slot(int x, int y, int w, float pan, uint32_t c)
{
  int cx = x + 4 + (int)((float)(w - 8) * clamp01(pan));
  vg_rect(x, y, w, 12, RPC_BLACK);
  vg_rect(x + w / 2, y - 2, 1, 16, RPC_CREAM);
  vg_rect(cx - 3, y - 2, 6, 16, RPC_BLACK); vg_rect(cx - 2, y - 1, 4, 14, c);
}

static void body_pitch(int set)
{
  char b[24];
  (void)set;
  rpw_panel(BX, BY, 226, BH, "PITCH");
  rp_param_format(RP_TUNE, pv(RP_TUNE), b);
  vg_text(b, BX + 113, BY + 30, vg_text_width(b, VG_BIG | VG_X2) > 210 ? VG_BIG : (VG_BIG | VG_X2), RPC_CREAM, VG_CENTER);
  label("FINE", BX + 14, BY + 84); rp_param_format(RP_FINE, pv(RP_FINE), b); vg_text(b, BX + 212, BY + 84, VG_BOLD, RPC_CREAM, VG_RIGHT);
  label("PORTAMENTO", BX + 14, BY + 106); rp_param_format(RP_PORTA, pv(RP_PORTA), b); vg_text(b, BX + 212, BY + 106, VG_BOLD, RPC_CREAM, VG_RIGHT);
  rpw_panel(240, BY, 230, BH, "MIX");
  label("LEVEL", 252, BY + 32); rpw_meter(310, BY + 33, 148, 12, pv(RP_LEVEL), RPC_TRACK[UI.track]);
  label("PAN", 252, BY + 64); label("L", 298, BY + 64); pan_slot(310, BY + 66, 136, pv(RP_PAN), RPC_WHITE); label("R", 451, BY + 64);
  label("SEND", 252, BY + 96); rpw_meter(310, BY + 97, 148, 12, pv(RP_SEND), RPC_SILVER);
}

static void body_lpg(int set)
{
  float dec = pv(RP_LPG_DECAY), lvl = pv(RP_LPG_LEVEL), reso = pv(RP_LPG_RESO), tau = 10.0f + dec * dec * 260.0f, px = 0, py = 0;
  float g = clamp01(ST.glow[UI.track]);
  int x0 = BX + 14, yb = BY + 118, h = 82;
  const rp_param_desc *m = &RP_PARAM[RP_LPG_MODE];
  (void)set;
  rpw_panel(BX, BY, 300, BH, "VACTROL RESPONSE");
  cell(BX + 10, BY + 28, 280, 96);
  vg_rect(x0, yb, 272, 1, RPC_DIM);
  if (m->choices) vg_text(m->choices[rp_param_choice(RP_LPG_MODE, pv(RP_LPG_MODE))], BX + 284, BY + 31, VG_SMALL, RPC_CREAM, VG_RIGHT);
  for (int k = 0; k <= 44; k++) {                 /* a strike, then the lamp's slow fall: the tail grows with DECAY */
    float x = (float)(k < 2 ? k * 6 : 12 + (k - 2) * 6), v, y;
    if (k == 0) v = lvl;
    else {
      float tt = (x - 12.0f) / tau;
      v = lvl + (1.0f - lvl) * vd_exp2(-tt * 1.44f) * (1.0f + reso * 0.25f * fsin(tt * 1.5f));
    }
    y = (float)yb - clamp01(v) * (float)h;
    x += (float)x0 + 4.0f;
    if (k) vg_line(px, py, x, y, 2.0f, RPC_LAMP);
    px = x; py = y;
  }
  rpw_panel(314, BY, 156, BH, "LAMP");
  rpw_led(392, BY + 66, 26, RPC_LAMP, rpui_glow(UI.track));        /* the big lamp: calm (R02) */
  rpw_meter(330, BY + 106, 124, 12, g, RPC_LAMP);                  /* the bar under it is the true meter */
}

static void body_env(int set)
{
  float a = pv(RP_ENV_ATK), s = pv(RP_ENV_SUS), d = pv(RP_ENV_DEC), px, py;
  int mode = rp_param_choice(RP_ENV_MODE, pv(RP_ENV_MODE)), x0 = BX + 18, yb = BY + 118, h = 80;
  int wa = 6 + (int)(a * 80.0f), ws = (int)(s * 80.0f), wd = 10 + (int)(d * 120.0f), reps = mode == 2 ? 2 : 1;
  float e = clamp01(ST.src[UI.track][RP_SRC_ENV]);
  const rp_param_desc *m = &RP_PARAM[RP_ENV_MODE], *tr = &RP_PARAM[RP_ENV_TRIG];
  (void)set;
  rpw_panel(BX, BY, 340, BH, "ENVELOPE  \xC2\xB7  ATTACK / SUSTAIN / DECAY");
  cell(BX + 10, BY + 28, 320, 96);
  vg_rect(x0 - 4, yb, 312, 1, RPC_DIM);
  if (mode == 1) ws = ws < 40 ? 40 : ws;         /* SUSTAINED: held as long as the key is */
  px = (float)x0; py = (float)yb;
  for (int r = 0; r < reps; r++) {
    float x = px;
    if (x + (float)(wa + ws + wd) > (float)(x0 + 304)) break;
    vg_line(x, (float)yb, x + (float)wa, (float)(yb - h), 2.0f, RPC_BLUE);
    vg_line(x + (float)wa, (float)(yb - h), x + (float)(wa + ws), (float)(yb - h), 2.0f, RPC_BLUE);
    px = x + (float)(wa + ws); py = (float)(yb - h);
    for (int k = 1; k <= 12; k++) {
      float f = (float)k / 12.0f, xx = x + (float)(wa + ws) + f * (float)wd, yy = (float)yb - (float)h * (1.0f - f) * (1.0f - f);
      vg_line(px, py, xx, yy, 2.0f, RPC_BLUE);
      px = xx; py = yy;
    }
  }
  if (m->choices) vg_text(m->choices[mode], BX + 324, BY + 31, VG_SMALL, RPC_CREAM, VG_RIGHT);
  rpw_panel(354, BY, 116, BH, "NOW");
  { static rpui_level lv[RP_TRACKS]; rpw_led(412, BY + 58, 18, RPC_BLUE, rpui_lamp(&lv[UI.track & 7], e, 0.7f)); }   /* calm (R02) */
  rpw_meter(366, BY + 88, 92, 12, e, RPC_BLUE);                    /* the true meter */
  if (tr->choices) vg_text(tr->choices[rp_param_choice(RP_ENV_TRIG, pv(RP_ENV_TRIG))], 412, BY + 106, VG_SMALL, RPC_CREAM, VG_CENTER);
}

/* NOISE (SOUND tab 6): the Buchla 266's noise, one generator a voice, mixed into the gate's input beside the oscillator.
   The picture is the spectrum the colour makes: LOW falls 3 dB an octave, FLAT is level, HIGH rises 3 dB an octave; the
   line sits higher the louder NOISE is. The colour and the level are also written in words (not colour alone). */
static void body_noise(int set)
{
  int col = rp_param_choice(RP_NOISE_COLOR, pv(RP_NOISE_COLOR)), off = pv(RP_NOISE) < 0.001f, x0 = BX + 16, yb = BY + 116, h = 78;
  float db = off ? -60.0f : 12.0412f * vd_log2(pv(RP_NOISE)), slope = col == 0 ? -3.0f : col == 2 ? 3.0f : 0.0f, px = 0, py = 0;
  const rp_param_desc *m = &RP_PARAM[RP_NOISE_COLOR];
  char b[24];
  static const char *const WORDS[3] = { "more bass", "even hiss", "more top" }, *const SLOPE[3] = { "-3 dB per octave", "0 dB per octave", "+3 dB per octave" };
  (void)set;
  rpw_panel(BX, BY, 300, BH, "NOISE  \xC2\xB7  WHAT IT SOUNDS LIKE");
  cell(BX + 10, BY + 28, 280, 96);
  vg_rect(x0 - 4, yb, 272, 1, RPC_DIM);
  for (int k = 0; k <= 20; k++) {                  /* 10 octaves, 20 Hz .. 20 kHz; 0 dB at the middle */
    float oct = (float)k * 0.5f, d = db + slope * (oct - 5.0f), v = (d + 40.0f) / 55.0f, x = (float)x0 + (float)k * 12.5f, y;
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    y = (float)yb - v * (float)h;
    if (k) vg_line(px, py, x, y, 2.0f, off ? RPC_DIM : RPC_ORANGE);
    px = x; py = y;
  }
  vg_text("20 Hz", BX + 14, BY + 106 + 0, VG_SMALL, RPC_DIM, VG_LEFT);
  vg_text("20 kHz", BX + 286, BY + 106 + 0, VG_SMALL, RPC_DIM, VG_RIGHT);
  if (m->choices) vg_text(m->choices[col], BX + 284, BY + 31, VG_SMALL, RPC_CREAM, VG_RIGHT);
  rpw_panel(314, BY, 156, BH, "INTO THE GATE");
  rp_param_format(RP_NOISE, pv(RP_NOISE), b);
  label("LEVEL", 324, BY + 28);
  vg_text(b, 462, BY + 26, VG_BOLD, RPC_CREAM, VG_RIGHT);
  vg_text(off ? "NOISE IS OFF" : "NOISE IS ON", 324, BY + 48, VG_BOLD, RPC_CREAM, VG_LEFT);
  vg_text(m->choices ? m->choices[col] : "", 324, BY + 68, VG_BOLD, RPC_CREAM, VG_LEFT);
  label(WORDS[col], 324 + 52, BY + 70);
  label(SLOPE[col], 324, BY + 88);
  label("with the oscillator", 324, BY + 108);
}

/* FUNCTION (GATE tab 3): the 281e-style function generator, a second envelope. The picture is its shape: a straight rise
   and a curved fall, drawn from F.ATK / F.DEC (the picture's time scale is its own, as ENV's is), a repeat when the mode
   is CYCLE and a hold when it is SUSTAINED. The three depths are written beside it in words with their signs. */
static void body_func(int set)
{
  float a = pv(RP_FG_ATK), d = pv(RP_FG_DEC), fg = clamp01(ST.fg[UI.track & 7]), px, py;
  int mode = rp_param_choice(RP_FG_MODE, pv(RP_FG_MODE)), x0 = BX + 14, yb = BY + 118, h = 80, reps = mode == 2 ? 2 : 1;
  int wa = 4 + (int)(a * 40.0f), wd = 10 + (int)(d * 54.0f), ws = mode == 1 ? 24 : 0;
  const rp_param_desc *m = &RP_PARAM[RP_FG_MODE];
  char b[24];
  static const int DP[3] = { RP_FG_PITCH, RP_FG_LPG, RP_FG_NOISE };
  static const char *const DN[3] = { "TO PITCH", "TO GATE", "TO NOISE" };
  (void)set;
  rpw_panel(BX, BY, 330, BH, "FUNCTION GENERATOR  \xC2\xB7  2ND ENVELOPE");
  cell(BX + 10, BY + 28, 170, 96);
  vg_rect(x0 - 2, yb, 162, 1, RPC_DIM);
  px = (float)x0; py = (float)yb;
  for (int r = 0; r < reps; r++) {
    float x = px;
    if (x + (float)(wa + ws + wd) > (float)(x0 + 158)) break;
    vg_line(x, (float)yb, x + (float)wa, (float)(yb - h), 2.0f, RPC_GREEN);
    vg_line(x + (float)wa, (float)(yb - h), x + (float)(wa + ws), (float)(yb - h), 2.0f, RPC_GREEN);
    px = x + (float)(wa + ws); py = (float)(yb - h);
    for (int k = 1; k <= 12; k++) {
      float f = (float)k / 12.0f, xx = x + (float)(wa + ws) + f * (float)wd, yy = (float)yb - (float)h * (1.0f - f) * (1.0f - f);
      vg_line(px, py, xx, yy, 2.0f, RPC_GREEN);
      px = xx; py = yy;
    }
  }
  if (m->choices) vg_text(m->choices[mode], BX + 174, BY + 31, VG_SMALL, RPC_CREAM, VG_RIGHT);
  for (int i = 0; i < 3; i++) {                     /* the depths, in words with their signs: 0 = no effect */
    int y = BY + 32 + i * 30;
    label(DN[i], BX + 190, y);
    rp_param_format(DP[i], pv(DP[i]), b);
    vg_text(b, BX + 322, y + 14, VG_BOLD, RPC_CREAM, VG_RIGHT);
  }
  rpw_panel(344, BY, 126, BH, "NOW");
  { static rpui_level lv[RP_TRACKS]; rpw_led(407, BY + 58, 18, RPC_GREEN, rpui_lamp(&lv[UI.track & 7], fg, 0.7f)); }   /* calm (R02) */
  rpw_meter(356, BY + 88, 102, 12, fg, RPC_GREEN);                 /* the true meter */
  vg_text("F.GEN", 407, BY + 106, VG_SMALL, RPC_CREAM, VG_CENTER);
}

static const char *const SOUND_TABS[6] = { "HARMONICS", "SCAN", "TIMBRE", "MOD OSC", "PITCH/MIX", "NOISE" };
static const tabdef SOUND_DEF[6] = {
  { { "H 1-4", "H 5-8" }, { { RP_H1, RP_H2, RP_H3, RP_H4 }, { RP_H5, RP_H6, RP_H7, RP_H8 } }, body_harm },
  { { "SCAN", "SERIES" }, { { RP_SCAN_CENTER, RP_SCAN_WIDTH, RP_SCAN_TILT, RP_SCAN_MIX }, { RP_SERIES, RP_SCAN_TILT, -1, -1 } }, body_scan },
  { { "", "" }, { { RP_FOLD, RP_SYM, RP_WOOD, RP_WOOD_TONE }, { -1, -1, -1, -1 } }, body_timbre },
  { { "FM", "AM" }, { { RP_MOD_RANGE, RP_MOD_RATE, RP_MOD_SHAPE, RP_FM }, { RP_MOD_RANGE, RP_MOD_RATE, RP_MOD_SHAPE, RP_AM } }, body_mod },
  { { "PITCH", "MIX" }, { { RP_TUNE, RP_FINE, RP_PORTA, -1 }, { RP_LEVEL, RP_PAN, RP_SEND, -1 } }, body_pitch },
  { { "", "" }, { { RP_NOISE, RP_NOISE_COLOR, RP_FG_NOISE, -1 }, { -1, -1, -1, -1 } }, body_noise },
};
static const char *const GATE_TABS[3] = { "LOW PASS GATE", "ENVELOPE", "FUNCTION" };
static const tabdef GATE_DEF[3] = {
  { { "RESO", "VEL" }, { { RP_LPG_MODE, RP_LPG_LEVEL, RP_LPG_DECAY, RP_LPG_RESO }, { RP_LPG_MODE, RP_LPG_LEVEL, RP_LPG_DECAY, RP_LPG_VEL } }, body_lpg },
  { { "MODE", "TRIG" }, { { RP_ENV_ATK, RP_ENV_SUS, RP_ENV_DEC, RP_ENV_MODE }, { RP_ENV_ATK, RP_ENV_SUS, RP_ENV_DEC, RP_ENV_TRIG } }, body_env },
  { { "TIMES", "DEPTHS" }, { { RP_FG_ATK, RP_FG_DEC, RP_FG_MODE, -1 }, { RP_FG_PITCH, RP_FG_LPG, RP_FG_NOISE, RP_FG_DEC } }, body_func },
};

static const tabdef *cur_def(int *which, int *tab)
{
  int g = UI.page == RPP_GATE, n = g ? 3 : 6, t = UI.tab[UI.page];
  if (t < 0 || t >= n) t = 0;
  *which = g; *tab = t;
  return g ? &GATE_DEF[t] : &SOUND_DEF[t];
}

static void table_draw(void)
{
  int g, t, set; const tabdef *d = cur_def(&g, &t);
  const char *cap[6] = { d->cap[0][0] ? d->cap[0] : "-", d->cap[1][0] ? d->cap[1] : "-", "-", "STRIKE", "MUTE",
                         g ? "-" : rpui_cap(RPUI_ACT_SOUND_INIT, "TO INIT") };   /* SOUND F6: the track's sound to INIT (ADR 0028) */
  set = d->cap[1][0] ? set_of[g][t] & 1 : 0;
  d->body(set);
  for (int i = 0; i < 4; i++) { if (d->p[set][i] >= 0) rpw_param(i, d->p[set][i]); else rpw_empty(i); }
  rpw_softkeys(cap, common_lit() | (d->cap[1][0] ? 1u << set : 0u) | (!g && rpui_armed(RPUI_ACT_SOUND_INIT) ? 32u : 0u));
}

static int table_event(const vibe_event *e)
{
  int g, t, set; const tabdef *d = cur_def(&g, &t);
  set = d->cap[1][0] ? set_of[g][t] & 1 : 0;
  if (e->type == VIBE_EV_ENCODER && e->id <= VE_4) { if (d->p[set][e->id] >= 0) rpui_param_turn(d->p[set][e->id], e->value); return 1; }
  if (common_keys(e)) return 1;
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_F1 || e->id == VB_F2)) {
    if (e->down && d->cap[1][0]) set_of[g][t] = (uint8_t)(e->id - VB_F1);
    return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->id == VB_F6 && !g) {       /* INIT SOUND: SURE?, then UNDO on the same key (R05) */
    char b[24], n[4];
    if (!e->down) return 1;
    if (rpui_undo_take(RPUI_ACT_SOUND_INIT)) return 1;
    rpui_app(rpui_app(rpui_app(b, "T"), vg_itoa(UI.track + 1, n)), " TO INIT SOUND?");
    if (!rpui_confirm(RPUI_ACT_SOUND_INIT, b)) return 1;
    rpui_undo_save(RPUI_ACT_SOUND_INIT, RPUI_UNDO_TRACK, UI.track);
    rpui_sound_init(UI.track);
    return 1;
  }
  return 0;
}

static const char *const SOUND_HELP[] = {
  "ENCODER 1-4", "the four values shown (SHIFT: fine)",
  "TABS", "HARMONICS SCAN TIMBRE MOD OSC PITCH/MIX NOISE",
  "F1 / F2", "H 1-4 / H 5-8, SCAN / SERIES, FM / AM, PITCH / MIX",
  "SERIES NOISE", "SCAN F2: SERIES; NOISE tab: NOISE, N.COLOR, F>NOISE",
  "F4 F5 / F6", "STRIKE, MUTE / TO INIT: the track's sound to INIT (twice)",
  "A / B / DATA", "track / browse sounds (INIT first; UNDO SOUND) / pattern",
  "LOCK S5 (header)", "a SEQ step is latched: the values LOCK it (L)",
  "SHIFT", "tap = latch (chip bottom right); SHIFT + REC = PROJECT",
  "FOCUS", "hold DATA pressed 0.6 s: DATA walks, a push uses",
  "RETURN", "back to PLAY (first lets go of a latched step)",
  "PADS / < >", "VIBE FM: pads 1-8 play, 9-16 mute; < > = tabs",
};
static const char *const GATE_HELP[] = {
  "ENCODER 1-4", "the four values shown (SHIFT: fine)",
  "TABS", "tap: LOW PASS GATE / ENVELOPE / FUNCTION",
  "F1 / F2", "RESO / VEL, E.MODE / E.TRIG, TIMES / DEPTHS",
  "FUNCTION", "F.ATK F.DEC F.MODE | F>PITCH F>GATE F>NOISE",
  "F4 / F5", "STRIKE: play the track (watch the lamp) / MUTE",
  "A / B / DATA", "track / browse sounds (UNDO SOUND chip) / pattern",
  "LOCK S5 (header)", "a SEQ step is latched: the values LOCK it (L)",
  "SHIFT", "tap = latch (chip bottom right); SHIFT + REC = PROJECT",
  "FOCUS", "hold DATA pressed 0.6 s: DATA walks, a push uses",
  "RETURN", "back to PLAY (first lets go of a latched step)",
  "PADS / < >", "VIBE FM: pads 1-8 play, 9-16 mute; < > = tabs",
};
const rp_page RP_PG_SOUND = { "SOUND", SOUND_TABS, 6, page_enter, table_draw, table_event, 0, SOUND_HELP, sizeof SOUND_HELP / sizeof SOUND_HELP[0] / 2, 0, 0 };
const rp_page RP_PG_GATE  = { "GATE", GATE_TABS, 3, page_enter, table_draw, table_event, 0, GATE_HELP, sizeof GATE_HELP / sizeof GATE_HELP[0] / 2, 0, 0 };

/* =====================================================================================================================
 * KEYS – the Easel's keyboard: arpeggiator, hold, legato, octave / transpose, four preset voltages
 * ===================================================================================================================*/
static const char *const KEYS_TABS[3] = { "ARP", "KEYBOARD", "PRESETS" };
static const char *const ARP_MODE[RP_ARP_MODES] = { "UP", "DOWN", "UP-DOWN", "RANDOM", "PLAYED" };
static const char *const ARP_RATE[8] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64" };
static const int PLATE_NOTE[4] = { 60, 64, 67, 72 };
static int plate_held[4];                /* note + 1 of pads 13-16 */
/* R10: the drawn keyboard takes touch (and FOCUS). A tap on a plate plays it on the selected track through the same
   path as the pads 13-16 (RP_CMD_NOTE_ON -> rp_keys: arp, hold, legato apply). The hosts send a tap in the knob columns
   as DOWN + UP together when the finger lifts, so a plate sounds for at least PLATE_MS (released at the next draw). */
#define PLATE_X(i) (BX + 11 + (i) * 17 + ((i) >= 12 ? 4 : 0) + ((i) >= 24 ? 4 : 0))
#define PLATE_MS 300u
static int kb_note, kb_down;             /* note + 1 a touched plate is playing; the finger is still down */
static unsigned kb_off;

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void keys_changed(int reset) { rp_edit_touch_global(); if (reset) rp_send(RP_CMD_KEYS_RESET, 0, 0, 0, 0); }
static void keys_toggle(int which)
{
  if (which == 0) { RP.keys.arp_on = !RP.keys.arp_on; rpui_toast(RP.keys.arp_on ? "ARP ON" : "ARP OFF"); }
  else if (which == 1) { RP.keys.hold = !RP.keys.hold; rpui_toast(RP.keys.hold ? "HOLD ON" : "HOLD OFF"); }
  else { RP.keys.legato = !RP.keys.legato; rpui_toast(RP.keys.legato ? "LEGATO ON" : "LEGATO OFF"); }
  keys_changed(which != 2);
}
static void keys_midi(void)               /* which track a MIDI channel plays: main.c's track_of_channel */
{
  RP.keys.midi_mode = (uint8_t)(RP.keys.midi_mode == RP_MIDI_MULTI ? RP_MIDI_OMNI : RP_MIDI_MULTI);
  rpui_toast(RP.keys.midi_mode == RP_MIDI_MULTI ? "MIDI MULTI: CH 1-8" : "MIDI OMNI: ALL CH");
  rp_edit_touch_global();
}
static void keys_preset(int i)
{
  char b[16], n[4];
  RP.keys.preset = (uint8_t)(i & 3);
  rpui_app(rpui_app(b, "PRESET "), vg_itoa((i & 3) + 1, n));
  rpui_toast(b); rp_edit_touch_global();
}
static void keys_step(int what, int d)   /* 0 mode 1 rate 2 octaves 3 gate 4 octave 5 transpose */
{
  rp_keys_cfg *k = &RP.keys;
  if (!d) return;
  switch (what) {
    case 0: k->arp_mode = (uint8_t)clampi(k->arp_mode + d, 0, RP_ARP_MODES - 1); break;
    case 1: k->arp_rate = (uint8_t)clampi(k->arp_rate + d, 0, 7); break;
    case 2: k->arp_octaves = (uint8_t)clampi(k->arp_octaves + d, 1, 4); break;
    case 3: k->arp_gate = (uint8_t)clampi(k->arp_gate + d * (UI.shift ? 1 : 5), 5, 100); break;
    case 4: k->octave = (int8_t)clampi(k->octave + d, -4, 4); break;
    default: k->transpose = (int8_t)clampi(k->transpose + d, -12, 12); break;
  }
  keys_changed(what == 0 || what == 2);
}

static void plate_stop(void)
{
  if (kb_note) { rp_send(RP_CMD_NOTE_OFF, UI.track, kb_note - 1, 0, 0); kb_note = 0; }
}
static void plate_play(int i, int held)
{
  plate_stop();
  kb_note = clampi(48 + i + RP.keys.octave * 12 + RP.keys.transpose, 0, 127) + 1;   /* key 0 = note 48, as main.c */
  rp_send(RP_CMD_NOTE_ON, UI.track, kb_note - 1, 0, 0.8f);
  kb_down = held; kb_off = rpui_ms() + PLATE_MS;
}
static int plate_at(int x, int y)        /* the plate under a tap, -1 = none */
{
  if (y < BY + 24 || y >= BY + 72) return -1;
  for (int i = 0; i < 25; i++) if (x >= PLATE_X(i) - 1 && x < PLATE_X(i) + 16) return i;
  return -1;
}

static void chip(int x, int y, int w, const char *s, int on)   /* a switch as on a panel: inverted + a dot when on */
{
  vg_round(x, y, w, 20, 4, on ? RPC_CREAM : RPC_PANEL_DK);
  if (on) vg_circle((float)x + 9.0f, (float)y + 10.0f, 3.5f, RPC_BLACK);
  else { vg_circle((float)x + 9.0f, (float)y + 10.0f, 3.5f, RPC_CREAM); vg_circle((float)x + 9.0f, (float)y + 10.0f, 2.0f, RPC_PANEL_DK); }
  vg_text(s, x + w / 2 + 6, y + 2, VG_BOLD, on ? RPC_BLACK : RPC_CREAM, VG_CENTER);
}

static void signed_text(int v, const char *unit, char *b)
{
  char n[8], *p = b;
  if (v > 0) p = rpui_app(p, "+");
  p = rpui_app(p, vg_itoa(v, n)); rpui_app(p, unit);
}

static void keys_draw(void)
{
  static const uint8_t BLACKKEY[12] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 };
  static const char *const CAP[6] = { "ARP", "HOLD", "LEGATO", "STRIKE", "MUTE", "PRESET" };
  static const char *const CAP_KB[6] = { "ARP", "HOLD", "LEGATO", "STRIKE", "MUTE", "MIDI" };   /* KEYBOARD: F6 = MIDI mode */
  const rp_keys_cfg *k = &RP.keys;
  const int kb = UI.tab[RPP_KEYS] == 1, multi = k->midi_mode == RP_MIDI_MULTI;
  rp_sound *s = rp_snd(UI.track);
  int t = UI.track, held = ST.gate[t] ? ST.note[t] - 48 - k->octave * 12 - k->transpose : -1;
  char b[32], n[8], *p;
  if (kb_note && !kb_down && (int)(rpui_ms() - kb_off) >= 0) plate_stop();   /* a tapped plate's note ends */
  rpw_panel(BX, BY, BW, BH, "TOUCH KEYBOARD");
  /* 25 touch plates from C; the sharps are the short dark ones. The plate of the sounding note is filled + marked. */
  for (int i = 0; i < 25; i++) {
    int x = PLATE_X(i), bk = BLACKKEY[i % 12], on = i == held, ph = bk ? 26 : 42;
    vg_rect(x, BY + 28, 15, ph, on ? RPC_ORANGE : bk ? RPC_BLACK : RPC_CREAM);
    if (bk && !on) vg_frame(x, BY + 28, 15, ph, 1, RPC_CREAM);
    if (on) { vg_circle((float)x + 7.5f, (float)(BY + 28 + ph - 9), 4.0f, RPC_BLACK); vg_tri((float)x + 2, (float)BY + 23, (float)x + 13, (float)BY + 23, (float)x + 7.5f, (float)BY + 28, RPC_CREAM); }
    rpui_focus_item(i, x, BY + 28, 15, ph);
  }
  p = rpui_app(b, "OCT "); signed_text(k->octave, "", p); p = b + strlen(b); p = rpui_app(p, "  TRANSPOSE "); signed_text(k->transpose, "", p);
  vg_text(b, BX + BW - 10, BY + 3, VG_BOLD, RPC_CREAM, VG_RIGHT);
  /* the four preset voltage plates (blue = a control voltage); the live one is inverted + framed */
  for (int i = 0; i < 4; i++) {
    int x = BX + 12 + i * 50, y = BY + 78, on = k->preset == i, vh = (int)((float)s->preset_v[i] * 36.0f / 255.0f);
    vg_round(x, y, 44, 46, 4, on ? RPC_CREAM : RPC_PANEL_DK);
    if (on) vg_frame(x - 2, y - 2, 48, 50, 1, RPC_CREAM);
    vg_text(vg_itoa(i + 1, n), x + 13, y + 12, VG_BIG, on ? RPC_BLACK : RPC_CREAM, VG_CENTER);
    vg_rect(x + 28, y + 5, 10, 36, RPC_BLACK);
    if (vh > 0) vg_rect(x + 30, y + 5 + 36 - vh, 6, vh, RPC_BLUE);
    rpui_focus_item(30 + i, x, y, 44, 46);
  }
  label("PRESET VOLTAGES", BX + 216, BY + 76);
  chip(BX + 216, BY + 96, 72, "ARP", k->arp_on); chip(BX + 294, BY + 96, 72, "HOLD", k->hold); chip(BX + 372, BY + 96, 78, "LEGATO", k->legato);
  rpui_focus_item(40, BX + 216, BY + 96, 72, 20); rpui_focus_item(41, BX + 294, BY + 96, 72, 20); rpui_focus_item(42, BX + 372, BY + 96, 78, 20);
  if (kb) {                              /* KEYBOARD: where MIDI goes (F6) */
    rpui_app(b, multi ? "MIDI MULTI" : "MIDI OMNI");
  } else {
    p = rpui_app(b, ARP_MODE[clampi(k->arp_mode, 0, RP_ARP_MODES - 1)]); p = rpui_app(p, "  \xC2\xB7  "); p = rpui_app(p, ARP_RATE[k->arp_rate & 7]);
    p = rpui_app(p, "  \xC2\xB7  "); p = rpui_app(p, vg_itoa(clampi(k->arp_octaves, 1, 4), n)); rpui_app(p, " OCT");
  }
  vg_text(b, BX + BW - 10, BY + 76, VG_SMALL, RPC_CREAM, VG_RIGHT);
  /* the four values */
  if (UI.tab[RPP_KEYS] == 0) {
    rpw_value(0, "MODE", ARP_MODE[clampi(k->arp_mode, 0, RP_ARP_MODES - 1)], (float)k->arp_mode / (float)(RP_ARP_MODES - 1), 0, RPC_BLUE, 0);
    rpw_value(1, "RATE", ARP_RATE[k->arp_rate & 7], (float)(k->arp_rate & 7) / 7.0f, 0, RPC_ORANGE, 0);
    rpw_value(2, "OCTAVES", vg_itoa(clampi(k->arp_octaves, 1, 4), n), (float)(clampi(k->arp_octaves, 1, 4) - 1) / 3.0f, 0, RPC_GREEN, 0);
    rpui_app(rpui_app(b, vg_itoa(k->arp_gate, n)), " %");
    rpw_value(3, "GATE", b, (float)(clampi(k->arp_gate, 5, 100) - 5) / 95.0f, 0, RPC_WHITE, 0);
  } else if (UI.tab[RPP_KEYS] == 1) {
    signed_text(k->octave, "", b); rpw_value(0, "OCTAVE", b, (float)(k->octave + 4) / 8.0f, 1, RPC_BLUE, 0);
    signed_text(k->transpose, " st", b); rpw_value(1, "TRANSP", b, (float)(k->transpose + 12) / 24.0f, 1, RPC_ORANGE, 0);
    rpw_param(2, RP_PORTA);
    rpw_value(3, "PRESET", vg_itoa((k->preset & 3) + 1, n), (float)(k->preset & 3) / 3.0f, 0, RPC_WHITE, 0);
  } else {
    static const char *const PN[4] = { "PRESET 1", "PRESET 2", "PRESET 3", "PRESET 4" };
    static const uint32_t PC[4] = { RPC_BLUE, RPC_ORANGE, RPC_GREEN, RPC_WHITE };
    for (int i = 0; i < 4; i++) {        /* shown as the Easel's 0-10 V */
      rpui_app(rpui_app(b, vg_ftoa((float)s->preset_v[i] * 10.0f / 255.0f, 1, n)), " V");
      rpw_value(i, PN[i], b, (float)s->preset_v[i] / 255.0f, 0, PC[i], 0);
    }
  }
  rpw_softkeys(kb ? CAP_KB : CAP, (k->arp_on ? 1u : 0u) | (k->hold ? 2u : 0u) | (k->legato ? 4u : 0u) | common_lit() | (kb && multi ? 32u : 0u));
}

static int keys_event(const vibe_event *e)
{
  rp_keys_cfg *k = &RP.keys;
  if (e->type == VIBE_EV_ENCODER && e->id <= VE_4) {
    int tab = UI.tab[RPP_KEYS], i = e->id;
    if (tab == 0) keys_step(i, rpui_steps(i, e->value));
    else if (tab == 1) {
      if (i == 2) rpui_param_turn(RP_PORTA, e->value);
      else if (i == 3) { int d = rpui_steps(i, e->value); if (d) keys_preset(clampi((k->preset & 3) + d, 0, 3)); }
      else keys_step(4 + i, rpui_steps(i, e->value));
    } else {
      rp_sound *s = rp_snd(UI.track);
      float v = (float)s->preset_v[i] + e->value * (UI.shift ? 1.0f : 255.0f / 100.0f);
      int q = clampi((int)(v + (e->value > 0 ? 0.999f : 0.0f)), 0, 255);
      if (q != s->preset_v[i]) { s->preset_v[i] = (uint8_t)q; rp_edit_touch(); }
    }
    return 1;
  }
  if (common_keys(e)) return 1;
  if (e->type == VIBE_EV_BUTTON) {
    if (e->id <= VB_F3) { if (e->down) keys_toggle(e->id - VB_F1); return 1; }
    if (e->id == VB_F6) { if (e->down) { if (UI.tab[RPP_KEYS] == 1) keys_midi(); else keys_preset((k->preset + 1) & 3); } return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_TOUCH) {                  /* R10: plates, preset plates and the three switches answer a tap */
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e), i;
    if (e->id == VIBE_TOUCH_UP) { kb_down = 0; return 0; }
    if (e->id != VIBE_TOUCH_DOWN) return 0;
    if ((i = plate_at(x, y)) >= 0) { plate_play(i, 1); return 1; }
    for (i = 0; i < 4; i++) if (x >= BX + 12 + i * 50 && x < BX + 56 + i * 50 && y >= BY + 76 && y < BY + 126) { keys_preset(i); return 1; }
    if (y >= BY + 94 && y < BY + 118) {
      if (x >= BX + 216 && x < BX + 290) { keys_toggle(0); return 1; }
      if (x >= BX + 294 && x < BX + 368) { keys_toggle(1); return 1; }
      if (x >= BX + 372 && x < BX + 452) { keys_toggle(2); return 1; }
    }
    return 0;
  }
  if (e->type == VIBE_EV_PAD && e->id < 16) {      /* the pads are the touch plates */
    int i = e->id;
    if (i >= 12) {
      int j = i - 12;
      if (plate_held[j]) { rp_send(RP_CMD_NOTE_OFF, UI.track, plate_held[j] - 1, 0, 0); plate_held[j] = 0; }
      if (e->down) {
        plate_held[j] = clampi(PLATE_NOTE[j] + k->octave * 12 + k->transpose, 0, 127) + 1;
        rp_send(RP_CMD_NOTE_ON, UI.track, plate_held[j] - 1, 0, e->value > 0.05f ? e->value : 0.8f);
      }
      return 1;
    }
    if (!e->down) return 1;
    if (i < 4) keys_preset(i);
    else if (i < 7) keys_toggle(i - 4);
    else if (i == 7) { k->arp_mode = (uint8_t)((k->arp_mode + 1) % RP_ARP_MODES); rpui_toast(ARP_MODE[k->arp_mode]); keys_changed(1); }
    else if (i < 10) { char b[16], *p = rpui_app(b, "OCTAVE "); keys_step(4, i == 8 ? -1 : 1); signed_text(k->octave, "", p); rpui_toast(b); }
    else { keys_step(1, i == 10 ? -1 : 1); rpui_toast(ARP_RATE[k->arp_rate & 7]); }
    return 1;
  }
  return 0;
}

static void keys_pads(void)
{
  const rp_keys_cfg *k = &RP.keys;
  for (int i = 0; i < 4; i++) vibe_led_pad(i, RPC_BLUE, k->preset == i ? 1.0f : 0.2f);
  vibe_led_pad(4, RPC_ORANGE, k->arp_on ? 1.0f : 0.15f);
  vibe_led_pad(5, RPC_ORANGE, k->hold ? 1.0f : 0.15f);
  vibe_led_pad(6, RPC_ORANGE, k->legato ? 1.0f : 0.15f);
  vibe_led_pad(7, RPC_WHITE, 0.35f);
  for (int i = 8; i < 12; i++) vibe_led_pad(i, RPC_WHITE, 0.35f);
  for (int i = 0; i < 4; i++) vibe_led_pad(12 + i, RPC_TRACK[UI.track], plate_held[i] ? 1.0f : 0.3f);
}

static void keys_focus(int item)          /* FOCUS (R03): a plate plays (PLATE_MS), a preset plate / a switch is chosen */
{
  if (item < 25) plate_play(item, 0);
  else if (item >= 30 && item < 34) keys_preset(item - 30);
  else if (item >= 40 && item < 43) keys_toggle(item - 40);
}

static void keys_enter(void)
{
  page_enter();
  kb_down = 0; plate_stop();
  for (int i = 0; i < 4; i++) if (plate_held[i]) { rp_send(RP_CMD_NOTE_OFF, UI.track, plate_held[i] - 1, 0, 0); plate_held[i] = 0; }
}

static const char *const KEYS_HELP[] = {
  "TABS", "tap: ARP / KEYBOARD / PRESETS",
  "ENCODER 1-4", "the four values shown",
  "TOUCH", "a plate plays it; tap preset 1-4, ARP, HOLD, LEGATO",
  "F1 F2 F3", "ARP, HOLD, LEGATO on / off (lit = on)",
  "F4 / F5 / F6", "strike / mute / next preset (KEYBOARD: MIDI)",
  "A / B / DATA", "track / browse sounds (UNDO SOUND chip) / pattern",
  "SHIFT", "tap = latch (chip bottom right); SHIFT + REC = PROJECT",
  "FOCUS", "hold DATA pressed 0.6 s: DATA walks, a push uses",
  "RETURN", "back to PLAY",
  "PADS 1-8 (FM)", "preset 1-4, ARP, HOLD, LEGATO, arp mode",
  "PADS 9-16 (FM)", "octave -/+, rate -/+, plates C E G C",
};
const rp_page RP_PG_KEYS = { "KEYS", KEYS_TABS, 3, keys_enter, keys_draw, keys_event, keys_pads, KEYS_HELP, sizeof KEYS_HELP / sizeof KEYS_HELP[0] / 2,
                             0, keys_focus };

/* =====================================================================================================================
 * FX – the spring, the levelling amplifier, the mixer
 * ===================================================================================================================*/
static const char *const FX_TABS[3] = { "SPRING", "LEVELER", "MIXER" };

static void fx_spring(void)
{
  float drive = 0, amp, ph;
  for (int t = 0; t < RP_TRACKS; t++) drive += rpui_glow(t) * rp_snd(t)->p[RP_SEND];   /* calm lamps, not the raw glow */
  /* the springs sway with what is sent into the tank: slowly (0.8 Hz), a few pixels, and not at all in silence –
     nor in MOTION CALM */
  amp = rpui_motion_calm() ? 0.0f : clamp01(drive) * (2.0f + 5.0f * RP.fx[RP_FX_SPRING_DRIP]);
  ph = (float)(rpui_ms() % 1250u) / 1250.0f;
  rpw_panel(BX, BY, BW, BH, "SPRING REVERB  \xC2\xB7  THE TANK");
  vg_round(BX + 12, BY + 28, BW - 24, 96, 6, RPC_SILVER);
  vg_round(BX + 16, BY + 32, BW - 32, 88, 4, RPC_BLACK);
  vg_rect(BX + 30, BY + 40, 6, 72, RPC_SILVER); vg_rect(BX + BW - 36, BY + 40, 6, 72, RPC_SILVER);
  for (int s = 0; s < 3; s++) {
    float yc = (float)(BY + 52 + s * 24), px = (float)(BX + 36), py = yc;
    for (int k = 1; k <= 48; k++) {
      float x = (float)(BX + 36) + (float)k * 8.083f, env = k == 48 ? 0.0f : fsin((float)k / 96.0f);
      float y = yc + (k == 48 ? 0.0f : (k & 1 ? -6.0f : 6.0f)) + amp * env * fsin(ph + (float)k * 0.045f + (float)s * 0.31f);
      vg_line(px, py, x, y, 1.5f, s == 1 ? RPC_SILVER : RPC_CREAM);
      px = x; py = y;
    }
  }
}

static void fx_leveler(void)
{
  /* a VU meter as on a levelling amplifier: cream face, 0 at the right, the needle swings left as the gain is reduced */
  static const int MARK[7] = { 0, 1, 3, 5, 7, 10, 20 };
  int px = BX + 133, py = BY + 172, on = RP.fx[RP_FX_COMP_ON] > 0.5f;
  float gr = ST.gr_db >= 0.0f ? (ST.gr_db > 20.0f ? 20.0f : ST.gr_db) : 0.0f, a, sn, cs, pk;
  char b[16], n[12];
  { /* VU ballistics (R02): the needle (and its number) follow the gain reduction with a ~300 ms one-pole in audio
       time, as a real VU does, instead of jumping with every note */
    static float vu; static unsigned vu_t; static int vu_init;
    unsigned now = rpui_ms(), dt = now - vu_t;
    if (!vu_init || dt > 2000u) { vu = gr; vu_init = 1; dt = 0; }
    vu_t = now;
    if (dt) vu += (gr - vu) * (1.0f - vd_exp2(-(float)dt / (300.0f * 0.693147f)));
    gr = vu;
  }
  rpw_panel(BX, BY, 266, BH, 0);
  vg_round(BX + 8, BY + 8, 250, 114, 6, RPC_CREAM);
  for (int i = 0; i < 7; i++) {
    a = (38.0f - 76.0f * vd_sqrt((float)MARK[i] / 20.0f)) / 360.0f; sn = fsin(a); cs = fsin(a + 0.25f);
    vg_line((float)px + sn * 118.0f, (float)py - cs * 118.0f, (float)px + sn * 130.0f, (float)py - cs * 130.0f, 2.0f, RPC_BLACK);
    vg_text(vg_itoa(MARK[i], n), px + (int)(sn * 142.0f), py - (int)(cs * 142.0f) - 8, VG_SMALL, RPC_BLACK, VG_CENTER);
  }
  for (int k = 0; k < 12; k++) {         /* the scale's arc */
    float a0 = (-38.0f + 76.0f * (float)k / 12.0f) / 360.0f, a1 = (-38.0f + 76.0f * (float)(k + 1) / 12.0f) / 360.0f;
    vg_line((float)px + fsin(a0) * 118.0f, (float)py - fsin(a0 + 0.25f) * 118.0f, (float)px + fsin(a1) * 118.0f, (float)py - fsin(a1 + 0.25f) * 118.0f, 2.0f, RPC_BLACK);
  }
  /* R19: the words sit left of where the needle rests (it rests at the right, at 0), so it never runs through them */
  vg_text("GAIN RED.", BX + 22, BY + 96, VG_SMALL, RPC_BLACK, VG_LEFT);
  vg_text("dB", BX + 22, BY + 110, VG_SMALL, RPC_BLACK, VG_LEFT);
  a = (38.0f - 76.0f * vd_sqrt(gr / 20.0f)) / 360.0f; sn = fsin(a); cs = fsin(a + 0.25f);
  vg_line((float)px + sn * 62.0f, (float)py - cs * 62.0f, (float)px + sn * 126.0f, (float)py - cs * 126.0f, 2.5f, RPC_PANEL_DK);
  rpw_panel(280, BY, 190, BH, "LEVELLING AMP");
  rpw_led(300, BY + 42, 8, RPC_GREEN, on ? 1.0f : 0.0f);
  vg_text(on ? "IN CIRCUIT" : "BYPASSED", 316, BY + 33, VG_BOLD, RPC_CREAM, VG_LEFT);
  rpui_app(rpui_app(rpui_app(b, gr >= 0.05f ? "-" : ""), vg_ftoa(gr, 1, n)), " dB");
  vg_text(b, 375, BY + 56, VG_BIG, RPC_CREAM, VG_CENTER);
  pk = clamp01(ST.peak_l); label("L", 292, BY + 88); rpw_meter(308, BY + 90, 150, 10, pk, RPC_GREEN);
  pk = clamp01(ST.peak_r); label("R", 292, BY + 106); rpw_meter(308, BY + 108, 150, 10, pk, RPC_GREEN);
}

static void fx_mixer(void)
{
  rpw_panel(BX, BY, BW, BH, 0);
  for (int t = 0; t < RP_TRACKS; t++) {
    static const char *const NM[8] = { "T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8" };
    const rp_sound *s = rp_snd(t);
    int x = BX + 4 + t * 57, sel = t == UI.track, m = (RP.mute >> t) & 1, so = (RP.solo >> t) & 1;
    /* the selected strip: a cream frame (R12: a dark ground under it took the slider slot below 3 : 1) + its label inverted */
    if (sel) vg_frame(x, BY + 2, 53, BH - 4, 2, RPC_CREAM);
    rpui_focus_item(t, x, BY + 2, 53, BH - 4);
    rpw_led(x + 11, BY + 13, 5, RPC_LAMP, rpui_glow(t));             /* calm (R02) */
    /* M / S: always lettered; when on, inverted in a cream box */
    if (m) vg_round(x + 21, BY + 5, 14, 16, 2, RPC_CREAM);
    vg_text("M", x + 28, BY + 5, m ? VG_BOLD : VG_SMALL, m ? RPC_BLACK : RPC_CREAM, VG_CENTER);
    if (so) vg_round(x + 37, BY + 5, 14, 16, 2, RPC_CREAM);
    vg_text("S", x + 44, BY + 5, so ? VG_BOLD : VG_SMALL, so ? RPC_BLACK : RPC_CREAM, VG_CENTER);
    rpw_slider(x + 2, BY + 22, 49, 90, s->p[RP_LEVEL], RPC_TRACK[t], NM[t], sel);
    pan_slot(x + 6, BY + 116, 41, s->p[RP_PAN], RPC_CREAM);
  }
}

static void fx_draw(void)
{
  int tab = UI.tab[RPP_FX];
  if (tab == 0) {
    static const char *const cap[6] = { "-", "-", "-", "STRIKE", "MUTE", "-" };
    fx_spring();
    for (int i = 0; i < 4; i++) rpw_fx(i, RP_FX_SPRING_MIX + i);
    rpw_softkeys(cap, common_lit());
  } else if (tab == 1) {
    static const char *const cap[6] = { "ON", "LIMIT", "-", "STRIKE", "MUTE", "-" };
    fx_leveler();
    for (int i = 0; i < 4; i++) rpw_fx(i, RP_FX_COMP_PEAK + i);
    rpw_softkeys(cap, (RP.fx[RP_FX_COMP_ON] > 0.5f ? 1u : 0u) | (RP.fx[RP_FX_COMP_MODE] > 0.5f ? 2u : 0u) | common_lit());
  } else {
    static const char *const cap[6] = { "-", "-", "-", "STRIKE", "MUTE", "SOLO" };
    fx_mixer();
    rpw_param(0, RP_LEVEL); rpw_param(1, RP_PAN); rpw_param(2, RP_SEND); rpw_fx(3, RP_FX_MASTER);
    rpw_softkeys(cap, common_lit() | ((RP.solo >> UI.track) & 1 ? 32u : 0u));
  }
}

static int fx_event(const vibe_event *e)
{
  int tab = UI.tab[RPP_FX];
  if (e->type == VIBE_EV_ENCODER && e->id <= VE_4) {
    if (tab == 0) rpui_fx_turn(RP_FX_SPRING_MIX + e->id, e->value);
    else if (tab == 1) rpui_fx_turn(RP_FX_COMP_PEAK + e->id, e->value);
    else if (e->id == VE_4) rpui_fx_turn(RP_FX_MASTER, e->value);
    else rpui_param_turn(e->id == VE_1 ? RP_LEVEL : e->id == VE_2 ? RP_PAN : RP_SEND, e->value);
    return 1;
  }
  if (common_keys(e)) return 1;
  if (tab == 2 && e->type == VIBE_EV_TOUCH && e->id == VIBE_TOUCH_DOWN) {   /* a tap on a strip selects its track */
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (y >= BY && y < BY + BH && x >= BX + 4 && x < BX + 4 + 8 * 57) { rpui_set_track((x - BX - 4) / 57); return 1; }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (tab == 1 && (e->id == VB_F1 || e->id == VB_F2)) {
    int fx = e->id == VB_F1 ? RP_FX_COMP_ON : RP_FX_COMP_MODE;
    if (e->down) { RP.fx[fx] = RP.fx[fx] > 0.5f ? 0.0f : 1.0f; rp_edit_touch_global(); }
    return 1;
  }
  if (tab == 2 && e->id == VB_F6) {
    if (e->down) { RP.solo ^= (uint8_t)(1u << UI.track); rp_edit_touch_global(); rpui_toast((RP.solo >> UI.track) & 1 ? "SOLO ON" : "SOLO OFF"); }
    return 1;
  }
  return 0;
}

static const char *const FX_HELP[] = {
  "TABS", "tap: SPRING / LEVELER / MIXER",
  "SPRING 1-4", "SPRING (its level), DECAY, TONE, DRIP",
  "LEVELER 1-4", "PEAK RD, GAIN, MODE, ON;  F1 ON, F2 LIMIT",
  "MIXER 1-4", "LEVEL, PAN, SEND of the strip + MASTER",
  "MIXER", "A or a tap on a strip = the track;  F6 SOLO",
  "F4 / F5", "strike the track / mute it",
  "A / B / DATA", "track / browse sounds (UNDO SOUND chip) / pattern",
  "SHIFT", "tap = latch (chip bottom right); SHIFT + REC = PROJECT",
  "FOCUS", "hold DATA pressed 0.6 s: DATA walks, a push uses",
  "RETURN", "back to PLAY",
  "PADS (VIBE FM)", "1-8 play the tracks, 9-16 mute them",
};
static void fx_focus(int item) { if (UI.tab[RPP_FX] == 2 && item < RP_TRACKS) rpui_set_track(item); }
const rp_page RP_PG_FX = { "FX", FX_TABS, 3, page_enter, fx_draw, fx_event, 0, FX_HELP, sizeof FX_HELP / sizeof FX_HELP[0] / 2, 0, fx_focus };
