/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_ui.c: the UI core. Shared UI state, the global controls, the header, the tab row, the widgets,
 * FOCUS, touch, the HOME overview, the toast and the default pad lights. The pages live in rp_ui_pages.c (PLAY, SOUND,
 * GATE, KEYS, FX) and in UI-SEQ's files (MATRIX, SEQ); the mascot (rpw_possum) is the ART module's.
 *
 * What it models: a Buchla-style panel on the 480 x 320 display – deep red fields on a warm black ground, cream
 * silk-screen lettering and thin cream rules, Easel-style slider caps. Flat colours only (cheap to draw: every frame
 * is one vg_clear plus a few hundred rectangles; there is no per-pixel loop here).
 *
 * ACCESSIBILITY (a requirement, not a nicety):
 *   - colour is never the only carrier: a locked value has a frame AND an "L" tag, the open tab is inverted AND
 *     underlined, a lit soft key is inverted AND has a dot, a muted track loses its cap to an X and is struck through, play / stop / rec are a
 *     triangle / square / disc, a cued pattern has a frame and an arrow.
 *   - all lettering is cream or white on red / black, or black on cream (contrast >= 4.5 : 1). No text sits on a
 *     track colour.
 *   - the only thing that blinks is the cued pattern in the header: 1.25 Hz, a 40 x 24 px field. Nothing flashes.
 *   - nothing moves while nothing sounds (every animation is driven by ST: lamps, bars, the mascot).
 *   - nothing that follows the sound may flash faster than 2 Hz: every lamp, glow, pad brightness and the mascot's
 *     mood goes through rpui_calm / rpui_lamp / rpui_glow (time-based, a turn limit; tests/a11y/flash-check.sh).
 *     MOTION CALM (RP.keys.motion, PLAY F3) makes them still: a fixed pose / steady lamps, no scrolling scopes.
 *   - every page has the same skeleton: header 0-39, tabs 41-67, body 70-199, legend strip 200-215, four values 217-278,
 *     soft keys 282-319.
 *
 * EVENT DISPATCH – the exact order of rp_ui_event() (UI-SEQ relies on it):
 *   0. Events that are not BUTTON / ENCODER / PAD / TOUCH / NOTE are not the UI's: return 0.
 *   1. FOCUS (vf_event). While FOCUS is on it takes DATA, ENTER / DATA push, RETURN; a click on a value cell, a soft
 *      key or a tab is taken here too (a tab arrives as VF_PRESS and opens it). Taken -> return 1.
 *   2. SHIFT is tracked in UI.shift (always, return 1).
 *   3. While the HOME overview is open: HOME or RETURN closes it; notes pass (return 0, main.c plays them); everything
 *      else is swallowed (return 1).
 *   4. HOME pressed opens the overview (held notes of the pads / TRIG / FILL are released first).
 *   5. PAGE FIRST – only on the SEQ and MATRIX pages: pads, encoders (1-4, A, B, DATA), DATA push, F1-F6 and notes go
 *      to the page's event() BEFORE any global meaning. If it returns 1 the event is done.
 *   6. GLOBAL KEYS: K1 SOUND, K2 GATE, K3 MATRIX, K4 KEYS, K5 FX, K6 SEQ, RETURN -> PLAY (but first, if a step is
 *      held / latched for locks, RETURN lets it go and stays), LEFT / RIGHT = previous /
 *      next tab (only when the page has tabs), PLAY (SHIFT + PLAY = continue), STOP, REC, OCT - / +, and a tap on the
 *      tab row or on the track badge in the header. No page can override these.
 *   7. The page's event() for everything still open (on SEQ / MATRIX: whatever step 5 did not already offer – ENTER,
 *      MENU, touches in the body, LEFT / RIGHT on a page without tabs …).
 *   8. GLOBAL DEFAULTS: encoder A = track, B = BROWSE the factory pool (the sound before browsing is kept: the UNDO chip
 *      in the legend strip puts it back), DATA = pattern (cued), pads
 *      1-8 play the tracks, pads 9-16 toggle the mutes. Every remaining button / encoder / pad / touch returns 1;
 *      a note returns 0 (main.c plays it on rp_ui_track()).
 * Pages get button releases too. A page that starts something on "down" (a held note) must end it on "up"; the core
 * ends its own held things (pad notes, TRIG, FILL) whenever the page changes or the overview opens.
 */
#include "rp_ui.h"
#include "rp_art.h"

rp_ui_state UI;
const uint32_t RPC_TRACK[RP_TRACKS] = { RPC_BLUE, RPC_PANEL_HI, RPC_ORANGE, RPC_YELLOW, RPC_GREEN, RPC_VIOLET, RPC_WHITE, RPC_SILVER };

static const rp_page *const PG[RPP_COUNT] = { &RP_PG_PLAY, &RP_PG_SOUND, &RP_PG_GATE, &RP_PG_MATRIX, &RP_PG_KEYS, &RP_PG_FX, &RP_PG_SEQ,
                                              &RP_PG_PROJECT };
static const char *const KNAME[6] = { "SOUND", "GATE", "MATRIX", "KEYS", "FX", "SEQ" };
static const int KPAGE[6] = { RPP_SOUND, RPP_GATE, RPP_MATRIX, RPP_KEYS, RPP_FX, RPP_SEQ };

#define FO_TAB    100          /* FOCUS ids of the tabs */
#define RPC_FOCUS 0x6FE0FF     /* the FOCUS frame: a light cyan used for nothing else, clear on red and on black */
#define RPC_REC   0xFF4A3A

static char     toast[32];
static unsigned toast_until;
static float    acc[8];
static int      pad_note[8];            /* note + 1 a track pad is holding */
static int      trig_note, trig_track;  /* note + 1 the TRIG key is holding */
static int      fill_on;
static int      cue_want = -1;          /* the pattern DATA asked for, shown until the audio flow has seen the request */
static unsigned cue_ms, cue_frame;      /* when it was asked for (audio time / draws) */
#define CUE_GRACE_MS     250            /* after that the header shows only what ST.cued says (a dropped cue vanishes) */
#define CUE_GRACE_FRAMES 15             /* … or after this many draws, should the audio clock stand still */
static int      snd_idx[RP_TRACKS];     /* each track's place in the factory pool, -1 = not looked up yet */
/* B BROWSES (NFR-A11Y-012: nothing is lost without a way back). The first detent of a browse takes a snapshot of the
   track's sound as it was; every detent loads the next factory sound into the track, so it can be heard at once (pads,
   STRIKE, keys, the sequencer). The browse stays open – the UNDO chip in the legend strip offers the snapshot back – as
   long as the track still holds exactly the sound the last detent loaded, in the same pattern: auditioning (notes,
   STRIKE, other pages, other tracks) keeps it; an edit of the browsed sound or UNDO ends it, and the next detent then
   snapshots afresh. One per track. */
static struct { rp_sound before, loaded; int pat, on; } brw[RP_TRACKS];
static int      undo_chip_x0 = -1, undo_chip_x1 = -1;   /* where the UNDO chip was drawn (touch), -1 = not shown */
static float    turn_acc; static int turn_param = -1;
static int      locks_shown;            /* this draw: a value column showed a track parameter while a step is held */
static int      lanes_full = -1;        /* the held step whose last lock write found no free lane (R09: shown, not only toasted) */
static int      fill_latched;           /* SHIFT + FILL (R04) */
/* SHIFT (R04): held, or latched by a tap (SHIFT pressed and let go with nothing in between). The tap is committed at the
   next event or 250 ms later – unless a note comes first: the host's PLAY KEYS (SHIFT + K1-K6) let SHIFT go just before
   their note, and that must not latch. The SHIFT chip (legend strip, tap or FOCUS) latches too. */
static int      shift_down, shift_other, shift_pending;
static unsigned shift_ms;
#define SHIFT_TAP_MS 250u
/* confirm + undo (R05) */
static int      conf_act, conf_seen, ev_depth, undo_act, conf_toast;
static unsigned conf_until;
#define CONFIRM_MS 3000u
/* the legend (R06), set by the page while it draws */
static const char *leg[4];
/* FOCUS stand-ins for the header (R03): the track, its sound, the pattern – vf_values the core owns */
#define FO_TRACK  200
#define FO_SOUND  201
#define FO_PAT    202
#define FO_SHIFT  203
#define FO_UNDO   204
#define FO_PROJECT 205
static float    fo_track, fo_sound, fo_pat;

/* ------------------------------------------------------------------------------------------------------------------ */
char *rpui_app(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }

unsigned rpui_ms(void) { float sr = RP_SR > 1000.0f ? RP_SR : 48000.0f; return (unsigned)(vibe_frames() * 1000u / (uint64_t)sr); }
int rpui_blink(void) { return rpui_motion_calm() ? 1 : (int)((rpui_ms() / 400u) & 1u); }

/* ---- calm motion (R02). One smoother for every "sound level -> light / mood" on the display and the pads.
   Why a turn limit and not only a slow one-pole: a one-pole still ripples at the note rate (a 108 BPM 16th pattern
   through a 200 ms filter is a visible 7 Hz shimmer). Limiting how often the OUTPUT may turn round bounds the flash
   rate by construction: turns are >= CALM_TURN_MS apart, a bright-dark cycle is two turns, so <= 2 cycles a second.
   The one-pole in front makes the movement itself slow and soft. tests/a11y/flash-check.sh measures the result. ---- */
#define CALM_ATTACK_MS   180.0f
#define CALM_RELEASE_MS  350.0f
#define CALM_TURN_MS     300u          /* turns >= 300 ms apart: <= 1.67 cycles a second (limit 2), with a margin */
#define CALM_HYST        0.03f
#define STILL_ON         0.10f         /* MOTION CALM: "sounding" above this (smoothed) … */
#define STILL_OFF        0.03f         /* … quiet below this */
#define STILL_DWELL_MS   1000u         /* a still lamp / pose changes at most once a second … */
#define STILL_QUIET_MS   1500u         /* … and goes dark only after this long below STILL_OFF */

int rpui_motion_calm(void) { return RP.keys.motion == RP_MOTION_CALM; }

void rpui_motion_toggle(void)
{
  RP.keys.motion = (uint8_t)(rpui_motion_calm() ? RP_MOTION_FULL : RP_MOTION_CALM);
  rp_edit_touch_view();                  /* saved, but the player's set-up, not a song change: no UNSAVED (ADR 0028) */
  rpui_toast(rpui_motion_calm() ? "MOTION: CALM" : "MOTION: FULL");
}

float rpui_calm(rpui_level *s, float in)
{
  unsigned now = rpui_ms(), dt;
  float d;
  int want;
  if (!(in >= 0.0f)) in = 0.0f;          /* (NaN -> 0) */
  if (in > 1.0f) in = 1.0f;
  if (!s->init) { s->init = 1; s->x = s->y = in; s->t = s->t_turn = s->t_sw = now; s->dir = 0; s->on = in > STILL_ON; return in; }
  dt = now - s->t; s->t = now;
  if (dt > 2000u) dt = 2000u;            /* back on a page after a while: catch up, do not overflow */
  if (dt) {
    float tau = in > s->x ? CALM_ATTACK_MS : CALM_RELEASE_MS;
    s->x += (in - s->x) * (1.0f - vd_exp2(-(float)dt / (tau * 0.693147f)));
  }
  d = s->x - s->y;
  want = d > 0.0f ? 1 : (d < 0.0f ? -1 : 0);
  if (!want) return s->y;
  if (want == s->dir) s->y = s->x;                                   /* going on the same way: follow */
  else if (now - s->t_turn >= CALM_TURN_MS && (d > CALM_HYST || d < -CALM_HYST || s->x < 0.005f)) {
    s->dir = want; s->t_turn = now; s->y = s->x;                     /* a turn: allowed again only CALM_TURN_MS later */
  }                                                                  /* else: hold (the peak stays a moment) */
  return s->y;
}

float rpui_lamp(rpui_level *s, float level, float on_level)
{
  float y = rpui_calm(s, level);
  unsigned now = rpui_ms();
  if (!rpui_motion_calm()) return y;
  if (y > STILL_OFF) s->t_sw = s->on ? now : s->t_sw;               /* while lit, every sound restarts the quiet clock */
  if (!s->on && y > STILL_ON && now - s->t_sw >= STILL_DWELL_MS) { s->on = 1; s->t_sw = now; }
  else if (s->on && y < STILL_OFF && now - s->t_sw >= STILL_QUIET_MS) { s->on = 0; s->t_sw = now; }
  return s->on ? on_level : 0.0f;
}

static rpui_level glow_lv[RP_TRACKS];
float rpui_mouth(rpui_level *s, float level, float full_at)
{
  float m = rpui_lamp(s, level, full_at) / full_at;
  return m < 0.0f ? 0.0f : m > 1.0f ? 1.0f : m;
}
float rpui_glow(int track) { return rpui_lamp(&glow_lv[track & 7], ST.glow[track & 7], 0.7f); }

int rpui_steps(int slot, float turn)
{
  float a = acc[slot & 7] + turn; int n = (int)a;
  acc[slot & 7] = a - (float)n;
  return n;
}

void rpui_toast(const char *text)
{
  int i = 0;
  for (; text && text[i] && i < (int)sizeof toast - 1; i++) toast[i] = text[i];
  toast[i] = 0;
  conf_toast = 0;
  toast_until = rpui_ms() + 2200u;       /* R09: >= 2 s; a newer message replaces the older one (both are on the page) */
}

static int track_note(int t) { int n = ST.note[t]; return n > 0 && n < 128 ? n : 60; }

static void release_held(void)
{
  for (int t = 0; t < 8; t++) if (pad_note[t]) { rp_send(RP_CMD_NOTE_OFF, t, pad_note[t] - 1, 0, 0); pad_note[t] = 0; }
  if (trig_note) { rp_send(RP_CMD_NOTE_OFF, trig_track, trig_note - 1, 0, 0); trig_note = 0; }
  if (fill_on && !fill_latched) { rp_send(RP_CMD_FILL, 0, 0, 0, 0); fill_on = 0; }
}

void rpui_trig(int down)
{
  if (trig_note) { rp_send(RP_CMD_NOTE_OFF, trig_track, trig_note - 1, 0, 0); trig_note = 0; }
  if (down) { trig_track = UI.track; trig_note = track_note(UI.track) + 1; rp_send(RP_CMD_NOTE_ON, trig_track, trig_note - 1, 0, 0.8f); }
}

void rpui_fill(int on)
{
  on = on || fill_latched ? 1 : 0;        /* latched: letting go of the key changes nothing */
  if (on != fill_on) { fill_on = on; rp_send(RP_CMD_FILL, 0, on, 0, 0); }
}
void rpui_fill_latch(void)
{
  fill_latched = !fill_latched;
  rpui_fill(fill_latched);
  rpui_toast(fill_latched ? "FILL STAYS ON" : "FILL OFF");
}
int rpui_fill_latched(void) { return fill_latched; }

/* ---- SHIFT latch (R04) ------------------------------------------------------------------------------------------- */
void rpui_shift_latch(int on)
{
  UI.shift_latched = on < 0 ? !UI.shift_latched : on ? 1 : 0;
  UI.shift = shift_down || UI.shift_latched;
  shift_pending = 0;
}
static void shift_commit(int force)       /* a pending tap becomes a latch toggle */
{
  if (shift_pending && (force || rpui_ms() - shift_ms >= SHIFT_TAP_MS)) rpui_shift_latch(-1);
}

/* ---- confirm before destroy, one level of undo (R05) -------------------------------------------------------------- */
int rpui_armed(int act) { return act && conf_act == act && (int)(conf_until - rpui_ms()) > 0; }
/* UNDO belongs to the KEY: CLEAR and SHIFT + CLEAR P (or CLEAR / CLR ALL) are one key, whichever SHIFT state follows */
static int act_key(int a)
{
  switch (a) {
    case RPUI_ACT_PAT_CLEAR: return RPUI_ACT_TRACK_CLEAR;
    case RPUI_ACT_PAT_PASTE: return RPUI_ACT_TRACK_PASTE;
    case RPUI_ACT_ROUTES_CLEAR: return RPUI_ACT_ROUTE_CLEAR;
    default: return a;
  }
}
static int undo_for(int act) { return act && undo_act && act_key(undo_act) == act_key(act); }
int rpui_confirm(int act, const char *question)
{
  conf_seen = 1;
  if (rpui_armed(act)) { conf_act = 0; return 1; }
  conf_act = act; conf_until = rpui_ms() + CONFIRM_MS; undo_act = 0;
  rpui_toast(question);
  conf_toast = 1;                        /* the question goes with the arming (rp_ui_event) */
  return 0;
}
const char *rpui_cap(int act, const char *cap) { return rpui_armed(act) ? "SURE?" : (undo_for(act) ? "UNDO" : cap); }

/* The snapshot. Restoring writes the sequencer's data in an order that is safe without the editor's seqlock (rp_edit.c's
   bulk_begin is private): first every trig of the track goes off and its lock values to 0, then the lanes' parameters,
   then step contents and lock values, last the trigs. The sequencer, reading at any moment, sees either no trig, or a
   whole step with locks that belong to its lanes – at worst the track sits one tick out, as during a paste. Floats (the
   sound) are copied as whole words, as rp_edit.c does. */
typedef uint32_t __attribute__((may_alias)) ui_word;
static struct { int kind, pat, track; rp_pattern p; rp_song_row song[RP_SONG_ROWS]; uint8_t song_len; } undo;
static void put_words(void *dst, const void *src, size_t n)
{
  volatile ui_word *d = (volatile ui_word *)dst; const ui_word *q = (const ui_word *)src;
  for (size_t i = 0; i < n / 4; i++) d[i] = q[i];
}
static void put_track(rp_track_seq *dst, const rp_track_seq *src)
{
  volatile uint8_t *v;
  for (int s = 0; s < RP_STEPS; s++) ((volatile rp_track_seq *)dst)->step[s].flags = 0;
  VIBE_RELEASE();
  v = &dst->lock_val[0][0]; for (int i = 0; i < RP_LOCK_LANES * RP_STEPS; i++) v[i] = 0;
  VIBE_RELEASE();
  v = dst->lock_param; for (int k = 0; k < RP_LOCK_LANES; k++) v[k] = src->lock_param[k];
  VIBE_RELEASE();
  for (int s = 0; s < RP_STEPS; s++) {
    volatile rp_step *d = &((volatile rp_track_seq *)dst)->step[s]; const rp_step *q = &src->step[s];
    d->note = q->note; d->vel = q->vel; d->len = q->len; d->micro = q->micro; d->cond = q->cond; d->retrig = q->retrig;
  }
  v = &dst->lock_val[0][0]; for (int i = 0; i < RP_LOCK_LANES * RP_STEPS; i++) v[i] = (&src->lock_val[0][0])[i];
  ((volatile rp_track_seq *)dst)->length = src->length; ((volatile rp_track_seq *)dst)->scale = src->scale;
  VIBE_RELEASE();
  for (int s = 0; s < RP_STEPS; s++) ((volatile rp_track_seq *)dst)->step[s].flags = src->step[s].flags;
}
void rpui_undo_save(int act, int kind, int track)
{
  conf_seen = 1;
  undo.kind = kind; undo.track = track & 7; undo.pat = ST.pattern < 0 || ST.pattern >= RP_PATTERNS ? 0 : ST.pattern;
  if (kind == RPUI_UNDO_SONG) { memcpy(undo.song, RP.song, sizeof undo.song); undo.song_len = RP.song_len; }
  else undo.p = RP.pat[undo.pat];
  undo_act = act;
}
int rpui_undo_take(int act)
{
  rp_pattern *p;
  conf_seen = 1;
  if (!undo_for(act)) return 0;
  undo_act = 0; conf_act = 0;
  p = &RP.pat[undo.pat];
  switch (undo.kind) {
    case RPUI_UNDO_SONG:
      if (undo.song_len >= RP.song_len) { put_words(RP.song, undo.song, sizeof RP.song); VIBE_RELEASE(); RP.song_len = undo.song_len; }
      else { RP.song_len = undo.song_len; VIBE_RELEASE(); put_words(RP.song, undo.song, sizeof RP.song); }
      rp_edit_touch_global();
      break;
    case RPUI_UNDO_ROUTES:
      put_words(p->sound[undo.track].mtx_amt, undo.p.sound[undo.track].mtx_amt, sizeof p->sound[0].mtx_amt);
      for (int s = 0; s < RP_SRC_COUNT; s++) ((volatile uint8_t *)p->sound[undo.track].mtx_on)[s] = undo.p.sound[undo.track].mtx_on[s];
      rp_edit_touch();
      break;
    case RPUI_UNDO_TRACK:
      put_track(&p->seq[undo.track], &undo.p.seq[undo.track]);
      put_words(&p->sound[undo.track], &undo.p.sound[undo.track], sizeof(rp_sound));
      rp_edit_touch();
      break;
    default:                               /* the whole pattern: its tracks, its kit, its settings */
      for (int t = 0; t < RP_TRACKS; t++) { put_track(&p->seq[t], &undo.p.seq[t]); put_words(&p->sound[t], &undo.p.sound[t], sizeof(rp_sound)); }
      p->length = undo.p.length; p->per_track = undo.p.per_track; p->swing = undo.p.swing; p->scale = undo.p.scale;
      p->bpm = undo.p.bpm; memcpy(p->name, undo.p.name, sizeof p->name);
      rp_edit_touch();
      break;
  }
  rpui_toast("UNDONE: AS BEFORE");
  return 1;
}

/* ---- the legend (R06) and FOCUS items of the pages (R03) ---------------------------------------------------------- */
void rpui_legend(const char *a, const char *b, const char *data, const char *push) { leg[0] = a; leg[1] = b; leg[2] = data; leg[3] = push; }
void rpui_focus_item(int item, int x, int y, int w, int h) { if (vf_active()) vf_button(RPUI_FO_PAGE + item, x, y, w, h); }

void rpui_mute_toggle(int track)
{
  char b[20], n[4], *p;
  RP.mute ^= (uint8_t)(1u << track);
  rp_edit_touch_global();
  p = rpui_app(b, "T"); p = rpui_app(p, vg_itoa(track + 1, n)); rpui_app(p, (RP.mute >> track) & 1 ? " MUTED" : " ON");
  rpui_toast(b);
}

void rpui_goto(int page)
{
  if (page < 0 || page >= RPP_COUNT) return;
  if (page != UI.page) rpui_hold_close(1);  /* a page change takes an open warning away: nothing done (ADR 0028) */
  release_held();
  UI.help = 0;
  if (page != UI.page) { UI.page = page; if (PG[page]->enter) PG[page]->enter(); }
}

void rpui_set_track(int track)
{
  if (track < 0) track = 0;
  if (track >= RP_TRACKS) track = RP_TRACKS - 1;
  UI.track = track;
  UI.tab[RPP_PLAY] = track;            /* PLAY's tab row IS the eight tracks */
}

void rpui_set_tab(int tab)
{
  int n = PG[UI.page]->ntabs;
  if (n <= 0) return;
  if (tab < 0) tab = 0;
  if (tab >= n) tab = n - 1;
  UI.tab[UI.page] = tab;
  if (UI.page == RPP_PLAY) rpui_set_track(tab);
}

int rp_ui_track(void) { return UI.track; }

/* ---- parameters: the sound, or the held step's locks ------------------------------------------------------------- */
float rpui_param_get(int param, int *locked)
{
  float v = -1.0f;
  if (UI.held_step >= 0 && UI.held_step < RP_STEPS) v = rp_edit_lock_get(UI.track, UI.held_step, param);
  if (locked) *locked = v >= 0.0f;
  return v >= 0.0f ? v : rp_snd(UI.track)->p[param];
}

/* one detent = one choice for a stepped value, 1/100 of the range otherwise (SHIFT: 1/400) */
static float turned(const rp_param_desc *d, int key, float v, float detents)
{
  if (d->steps > 1) {
    int n = d->steps, i = (int)(v * (float)(n - 1) + 0.5f), k;
    if (turn_param != key) { turn_param = key; turn_acc = 0; }
    turn_acc += detents; k = (int)turn_acc; turn_acc -= (float)k;
    i += k; if (i < 0) i = 0; if (i > n - 1) i = n - 1;
    return (float)i / (float)(n - 1);
  }
  v += detents * (UI.shift ? 0.0025f : 0.01f);
  return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

void rpui_param_turn(int param, float detents)
{
  if (param < 0 || param >= RP_P_COUNT) return;
  float v = turned(&RP_PARAM[param], param, rpui_param_get(param, 0), detents);
  if (UI.held_step >= 0 && UI.held_step < RP_STEPS) {
    if (!rp_edit_lock_set(UI.track, UI.held_step, param, v)) { rpui_toast("NO FREE LOCK LANE"); lanes_full = UI.held_step; return; }
    lanes_full = -1;
  } else {
    if (v == rp_snd(UI.track)->p[param]) return;
    rp_snd(UI.track)->p[param] = v;
  }
  rp_edit_touch();
}

void rpui_fx_turn(int fx, float detents)
{
  if (fx < 0 || fx >= RP_FX_COUNT) return;
  float v = turned(&RP_FX_PARAM[fx], 1000 + fx, RP.fx[fx], detents);
  if (v == RP.fx[fx]) return;
  RP.fx[fx] = v;
  rp_edit_touch_global();
}

/* ---- widgets ----------------------------------------------------------------------------------------------------- */
static void text_fit(const char *s, int cx, int y, int maxw, int font, int small, uint32_t c)
{
  if (vg_text_width(s, font) > maxw) { y += (vg_font_height(font) - vg_font_height(small)) / 2; font = small; }
  vg_text(s, cx, y, font, c, VG_CENTER);
}

void rpw_panel(int x, int y, int w, int h, const char *title)
{
  vg_round(x, y, w, h, 6, RPC_PANEL);
  if (title && title[0]) {
    vg_text(title, x + 9, y + 3, VG_BOLD, RPC_CREAM, VG_LEFT);
    vg_rect(x + 8, y + 21, w - 16, 1, RPC_CREAM);
  }
}

static void tab_field(int i, int n, int *x, int *w) { int fw = 466 / n; *x = 10 + i * fw; *w = fw - 6; }

void rpw_tabs_hit_test(int x, int y, int *tab)
{
  int n = PG[UI.page]->ntabs;
  *tab = -1;
  if (n <= 0 || y < RPL_TAB_Y - 1 || y > RPL_TAB_Y + RPL_TAB_H + 1) return;
  for (int i = 0; i < n; i++) { int fx, fw; tab_field(i, n, &fx, &fw); if (x >= fx - 3 && x < fx + fw + 3) { *tab = i; return; } }
}

static void cap_h(int cx, int y, uint32_t color)   /* a slider cap on a horizontal slot */
{
  vg_round(cx - 7, y - 1, 14, 20, 3, RPC_BLACK);
  vg_round(cx - 6, y, 12, 18, 2, color);
  vg_rect(cx - 1, y + 3, 2, 12, RPC_BLACK);
}

void rpw_value(int col, const char *label, const char *text, float v01, int bipolar, uint32_t color, int locked)
{
  if (col < 0 || col > 3) return;
  int x = RPL_COL_X(col) + 2, y = RPL_VAL_Y, w = RPL_COL_W - 4, h = RPL_VAL_H;
  int x0 = x + 14, x1 = x + w - 14, cx;
  if (!(v01 >= 0.0f)) v01 = 0.0f;
  if (v01 > 1.0f) v01 = 1.0f;
  cx = x0 + (int)((float)(x1 - x0) * v01 + 0.5f);
  /* 62 px high since the legend strip took 12 px (R06): label y+2, slot y+22..30, cap y+17..35, value y+38..60 */
  vg_round(x, y, w, h, 5, RPC_PANEL);
  vg_text(label ? label : "", x + w / 2, y + 2, VG_BOLD, RPC_CREAM, VG_CENTER);
  vg_round(x + 7, y + 22, w - 14, 9, 4, RPC_BLACK);
  if (bipolar) {
    int m = (x0 + x1) / 2;
    vg_rect(cx < m ? cx : m, y + 25, cx < m ? m - cx : cx - m, 3, color);
    vg_rect(m, y + 19, 1, 15, RPC_CREAM);
  } else vg_rect(x0, y + 25, cx - x0, 3, color);
  cap_h(cx, y + 17, color);
  text_fit(text ? text : "", x + w / 2, y + 38, w - 8, VG_BIG, VG_MED, locked ? RPC_LOCK : RPC_CREAM);
  if (locked) {                          /* a locked value: frame + "L" tag + colour */
    vg_frame(x, y, w, h, 2, RPC_LOCK);
    vg_round(x + w - 19, y + 2, 16, 16, 3, RPC_LOCK);
    vg_text("L", x + w - 11, y + 2, VG_BOLD, RPC_BLACK, VG_CENTER);
  }
  vibe_led_ring(VE_1 + col, v01, bipolar);
  vibe_link_encoder(VE_1 + col, label ? label : "", text ? text : "");
  vf_encoder(VE_1 + col, x, y, w, h);
}

static const uint32_t COLC[4] = { RPC_BLUE, RPC_ORANGE, RPC_GREEN, RPC_WHITE };

void rpw_param(int col, int param)
{
  char b[24]; int lk = 0; float v;
  if (param < 0 || param >= RP_P_COUNT) { rpw_empty(col); return; }
  if (UI.held_step >= 0) locks_shown = 1;  /* this page's encoders write the held step's locks: the header says LOCK */
  v = rpui_param_get(param, &lk);
  if (param == RP_MOD_RATE || param == RP_PULSE_RATE) {   /* their unit depends on the sound's RANGE / MODE */
    float p[RP_P_COUNT];
    memcpy(p, rp_snd(UI.track)->p, sizeof p);
    p[param] = v;
    rp_param_format_snd(param, p, b);
  } else rp_param_format(param, v, b);
  rpw_value(col, RP_PARAM[param].abbr, b, v, RP_PARAM[param].bipolar, COLC[col & 3], lk);
}

void rpw_fx(int col, int fx)
{
  char b[24];
  if (fx < 0 || fx >= RP_FX_COUNT) { rpw_empty(col); return; }
  rp_fx_format(fx, RP.fx[fx], b);
  rpw_value(col, RP_FX_PARAM[fx].abbr, b, RP.fx[fx], RP_FX_PARAM[fx].bipolar, COLC[col & 3], 0);
}

void rpw_empty(int col)
{
  if (col < 0 || col > 3) return;
  int x = RPL_COL_X(col) + 2, w = RPL_COL_W - 4;
  vg_round(x, RPL_VAL_Y, w, RPL_VAL_H, 5, RPC_CELL);
  vg_rect(x + w / 2 - 8, RPL_VAL_Y + RPL_VAL_H / 2 - 1, 16, 2, RPC_DIM);
}

void rpw_softkeys(const char *const cap[6], unsigned lit_mask)
{
  for (int i = 0; i < 6; i++) {
    int x = i * 80 + 3, y = RPL_SOFT_Y + 3, w = 74, h = 32, lit = (lit_mask >> i) & 1;
    const char *c = cap && cap[i] ? cap[i] : "";
    if (!c[0] || !strcmp(c, "-")) {     /* a dead key: visibly dead (a dim dash), not a blank (R14) */
      vibe_label(VB_F1 + i, "-");
      vg_round(x, y, w, h, 5, RPC_CELL);
      vg_rect(x + w / 2 - 8, y + h / 2 - 1, 16, 2, RPC_DIM);
      continue;
    }
    vibe_label(VB_F1 + i, c);
    vg_round(x, y, w, h, 5, lit ? RPC_CREAM : RPC_PANEL_DK);
    if (lit) {                           /* the dot gets a column of its own (x+6..12); the caption fits beside it (x+18..68) */
      vg_circle((float)x + 9.0f, (float)y + (float)h * 0.5f, 3.0f, RPC_BLACK);
      text_fit(c, x + w / 2 + 6, y + 7, w - 24, VG_MED, VG_SMALL, RPC_BLACK);
    } else {
      vg_rect(x + 6, y + h - 5, w - 12, 1, RPC_CREAM);
      text_fit(c, x + w / 2, y + 7, w - 6, VG_MED, VG_SMALL, RPC_CREAM);
    }
    vf_key(VB_F1 + i, x, y, w, h);
  }
}

void rpw_slider(int x, int y, int w, int h, float v01, uint32_t cap, const char *label, int selected)
{
  int lh = label ? 19 : 0, sy = y + 8, sh = h - lh - 16, cx = x + w / 2, cw = w - 10 > 26 ? 26 : w - 10, cy;
  if (!(v01 >= 0.0f)) v01 = 0.0f;
  if (v01 > 1.0f) v01 = 1.0f;
  if (sh < 8) sh = 8;
  vg_round(cx - 3, sy - 3, 6, sh + 6, 3, RPC_BLACK);
  for (int i = 0; i <= 4; i++) vg_rect(cx - 12, sy + sh - i * sh / 4, 5, 1, RPC_CREAM);
  cy = sy + sh - (int)((float)sh * v01 + 0.5f);
  vg_round(cx - cw / 2 - 1, cy - 7, cw + 2, 14, 3, RPC_BLACK);
  vg_round(cx - cw / 2, cy - 6, cw, 12, 2, cap);
  vg_rect(cx - cw / 2 + 2, cy - 1, cw - 4, 2, RPC_BLACK);
  if (label) {
    if (selected) vg_round(x + 3, y + h - 18, w - 6, 17, 3, RPC_CREAM);
    vg_text(label, cx, y + h - 17, selected ? VG_BOLD : VG_SMALL, selected ? RPC_BLACK : RPC_CREAM, VG_CENTER);
  }
}

void rpw_led(int x, int y, int r, uint32_t color, float level)
{
  if (!(level >= 0.0f)) level = 0.0f;
  if (level > 1.0f) level = 1.0f;
  uint32_t c = vg_mix(vg_mix(color, RPC_BLACK, 0.78f), color, level);
  vg_circle((float)x, (float)y, (float)r + 2.0f, RPC_BLACK);
  vg_circle((float)x, (float)y, (float)r, c);
  if (level > 0.5f) vg_circle((float)x - (float)r * 0.3f, (float)y - (float)r * 0.3f, (float)r * 0.32f, vg_mix(c, RPC_WHITE, level - 0.5f));
}

void rpw_jack(int x, int y, uint32_t color, int plugged)
{
  vg_circle((float)x, (float)y, 10.0f, RPC_SILVER);
  vg_circle((float)x, (float)y, 8.0f, color);
  vg_circle((float)x, (float)y, 4.5f, RPC_BLACK);
  if (plugged) { vg_circle((float)x, (float)y, 6.5f, RPC_CREAM); vg_circle((float)x, (float)y, 2.5f, RPC_BLACK); }
}

void rpw_meter(int x, int y, int w, int h, float v01, uint32_t color)
{
  if (!(v01 >= 0.0f)) v01 = 0.0f;
  if (v01 > 1.0f) v01 = 1.0f;
  int f = (int)((float)(w - 4) * v01 + 0.5f);
  vg_rect(x, y, w, h, RPC_BLACK);
  if (f > 0) { vg_rect(x + 2, y + 2, f, h - 4, color); vg_rect(x + 1 + f, y + 1, 2, h - 2, RPC_CREAM); }
}

/* ---- the header and the tab row ---------------------------------------------------------------------------------- */
static void pat_name(int p, char *b)
{
  if (p < 0) p = 0;
  if (p >= RP_PATTERNS) p = RP_PATTERNS - 1;
  b[0] = (char)('A' + p / 16); b[1] = (char)('0' + (p % 16 + 1) / 10); b[2] = (char)('0' + (p % 16 + 1) % 10); b[3] = 0;
}

static int pat_base(void) { return cue_want >= 0 ? cue_want : ST.cued >= 0 ? ST.cued : ST.pattern; }

/* where in the factory pool is this track's sound? (by name; -1 = not there) */
static int sound_find(int t)
{
  int n = rp_factory_sound_count(), i = snd_idx[t];
  if (i < 0 || i >= n || strcmp(rp_factory_sound_name(i), rp_snd(t)->name))
    for (i = -1; ++i < n;) if (!strcmp(rp_factory_sound_name(i), rp_snd(t)->name)) break;
  return i < n ? i : -1;
}
static int sound_index(int t) { int i = sound_find(t); return i < 0 ? 0 : i; }
static int cur_pat(void) { return ST.pattern < 0 || ST.pattern >= RP_PATTERNS ? 0 : ST.pattern; }

int rpui_sound_browsing(int t)
{
  t &= 7;
  return brw[t].on && brw[t].pat == cur_pat() && !memcmp(rp_snd(t), &brw[t].loaded, sizeof(rp_sound));
}

/* the sound differs from the factory sound of its name (or has a name the pool does not know): browsing would lose it */
int rpui_sound_edited(int t)
{
  rp_sound f; const rp_sound *s = rp_snd(t & 7);
  int i = sound_find(t & 7);
  if (i < 0) return 1;
  rp_factory_sound(i, &f);
  return memcmp(s->p, f.p, sizeof f.p) || memcmp(s->mtx_amt, f.mtx_amt, sizeof f.mtx_amt) ||
         memcmp(s->mtx_on, f.mtx_on, sizeof f.mtx_on) || memcmp(s->preset_v, f.preset_v, sizeof f.preset_v);
}

/* B (and FOCUS on the header's sound name): load factory sound i into track t as a preview – snapshot first */
static void browse_to(int t, int i)
{
  char b[32], *p;
  int n = rp_factory_sound_count();
  if (n <= 0) return;
  if (i < 0) i = 0;
  if (i >= n) i = n - 1;
  if (!rpui_sound_browsing(t)) { brw[t].before = *rp_snd(t); brw[t].pat = cur_pat(); brw[t].on = 1; }
  snd_idx[t] = i;
  rp_factory_sound(i, rp_snd(t));
  brw[t].loaded = *rp_snd(t);
  rp_edit_touch();
  p = rpui_app(b, rp_factory_sound_name(i)); rpui_app(p, "  \xC2\xB7  UNDO RESTORES");   /* the preview + the way back */
  rpui_toast(b);
}

/* the UNDO chip: the sound from before the browse comes back, bit for bit (whole words, as the R05 UNDO writes a sound) */
int rpui_sound_undo(void)
{
  int t = UI.track;
  if (!rpui_sound_browsing(t)) return 0;
  put_words(&RP.pat[brw[t].pat].sound[t], &brw[t].before, sizeof(rp_sound));
  brw[t].on = 0; snd_idx[t] = -1;
  rp_edit_touch();
  rpui_toast("UNDONE: SOUND AS BEFORE");
  return 1;
}
void rpui_sound_init(int track)
{
  rp_sound kit[RP_TRACKS];
  char b[28], n[4];
  track &= 7;
  rp_factory_kit(kit);                       /* the empty pattern's kit: INIT on every track (blank.txt) */
  put_words(rp_snd(track), &kit[track], sizeof(rp_sound));
  brw[track].on = 0; snd_idx[track] = -1;
  rp_edit_touch();
  rpui_app(rpui_app(rpui_app(b, "T"), vg_itoa(track + 1, n)), " IS INIT. AGAIN = UNDO");
  rpui_toast(b);
}

static void turn_sound(int steps)
{
  int t = UI.track, n = rp_factory_sound_count(), i = sound_find(t);
  if (n <= 0 || !steps) return;
  if (i < 0) i = steps > 0 ? -1 : n;     /* an edited / renamed sound: start at the top (or the bottom) */
  browse_to(t, i + steps);
}

static void turn_pattern(int steps)
{
  char b[20];
  int base = pat_base(), p = base + steps;
  if (!steps) return;
  if (p < 0) p = 0;
  if (p >= RP_PATTERNS) p = RP_PATTERNS - 1;
  if (p == base) return;
  cue_want = p; cue_ms = rpui_ms(); cue_frame = UI.frame;
  rp_edit_select_pattern(p, UI.cue_now);  /* R17: SEQ PATTERN's AT ONCE mode is DATA's too */
  pat_name(p, rpui_app(b, "PATTERN "));
  rpui_toast(b);
}

#define HD_TRACK_X0 104
#define HD_TRACK_X1 256

static void draw_header(const rp_page *pg)
{
  char b[24], n[8], *p;
  int t = UI.track, cue;
  vg_rect(0, 0, 480, RPL_HEAD_H, RPC_PANEL);
  vg_rect(8, 36, 464, 1, RPC_CREAM);
  vg_text(pg->name, 10, 6, VG_BIG, RPC_CREAM, VG_LEFT);
  /* the track: a slider cap in its colour, "T3", the sound's name (or the step whose locks are being edited) */
  vg_round(HD_TRACK_X0 + 4, 6, 16, 24, 3, RPC_BLACK);
  vg_round(HD_TRACK_X0 + 6, 8, 12, 20, 2, RPC_TRACK[t]);
  vg_rect(HD_TRACK_X0 + 8, 17, 8, 2, RPC_BLACK);
  p = rpui_app(b, "T"); rpui_app(p, vg_itoa(t + 1, n));
  vg_text(b, HD_TRACK_X0 + 26, 6, VG_BIG, RPC_CREAM, VG_LEFT);
  if (UI.held_step < 0) {                /* the sound's name; a name that has to be cut ends in "." (R24) */
    int i = 0, cut = 0, ed = rpui_sound_edited(t); const char *s = rp_snd(t)->name;
    for (; i < 11 && s[i]; i++) b[i] = s[i];
    cut = s[i] != 0; b[i] = 0;
    while (i > 1 && vg_text_width(b, VG_MED) > HD_TRACK_X1 - HD_TRACK_X0 - 54) { b[--i] = 0; cut = 1; }
    if (cut && i > 1) { b[i - 1] = '.'; }
    /* EDITED: the sound is not (any longer) the factory sound of its name – B would replace it (UNDO can bring it back).
       A word under the name, not a colour: cream tag, black letters. */
    vg_text(b, HD_TRACK_X0 + 54, ed ? 2 : 10, VG_MED, RPC_CREAM, VG_LEFT);
    if (ed) {
      int w = vg_text_width("EDITED", VG_SMALL) + 8;
      vg_round(HD_TRACK_X0 + 54, 20, w, 15, 3, RPC_CREAM);
      vg_text("EDITED", HD_TRACK_X0 + 58, 20, VG_SMALL, RPC_BLACK, VG_LEFT);
    }
  }
  /* FOCUS (R03): the track, its sound and the pattern, each a value DATA turns while it is edited – on every page,
     whatever A / B / DATA do there. Registered only while FOCUS is on, so a plain tap on the badge stays "next track". */
  if (vf_active()) {
    int n = rp_factory_sound_count();
    fo_track = (float)t; vf_value(FO_TRACK, HD_TRACK_X0 + 4, 4, 46, 28, &fo_track, 0.0f, (float)(RP_TRACKS - 1), 1.0f);
    fo_sound = (float)sound_index(t);
    if (n > 0) vf_value(FO_SOUND, HD_TRACK_X0 + 52, 4, HD_TRACK_X1 - HD_TRACK_X0 - 52, 28, &fo_sound, 0.0f, (float)(n - 1), 1.0f);
    fo_pat = (float)pat_base(); vf_value(FO_PAT, 258, 4, 52, 28, &fo_pat, 0.0f, (float)(RP_PATTERNS - 1), 1.0f);
  }
  /* the pattern; a cued one sits in a frame with an arrow and blinks gently while the sequencer holds it (ST.cued).
     The request itself is shown only for a short grace period, until the audio flow has had the time to take it. */
  if (cue_want >= 0 && (cue_want == ST.cued || cue_want == ST.pattern || rpui_ms() - cue_ms > CUE_GRACE_MS ||
                        UI.frame - cue_frame > CUE_GRACE_FRAMES)) cue_want = -1;
  cue = cue_want >= 0 ? cue_want : ST.cued;
  if (cue == ST.pattern) cue = -1;
  if (cue >= 0) {                        /* R11: the name stays cream; only the pointer pulses (filled / hollow), 1.25 Hz */
    pat_name(cue, b);
    vg_frame(258, 5, 50, 26, 1, RPC_CREAM);
    vg_tri(262, 12, 262, 24, 268, 18, RPC_CREAM);
    if (!rpui_blink()) vg_tri(263.5f, 15, 263.5f, 21, 266, 18, RPC_PANEL);
    vg_text(b, 271, 6, VG_BIG, RPC_CREAM, VG_LEFT);
  } else { pat_name(ST.pattern, b); vg_text(b, 266, 6, VG_BIG, RPC_CREAM, VG_LEFT); }
  /* tempo */
  { int w = vg_text(vg_itoa((int)(ST.bpm + 0.5f), b), 316, 6, VG_BIG, RPC_CREAM, VG_LEFT); vg_text("BPM", 320 + w, 13, VG_SMALL, RPC_CREAM, VG_LEFT); }
  /* transport: shape first, colour second */
  vg_round(386, 5, 48, 27, 4, RPC_BLACK);
  if (ST.playing) vg_tri(393, 11, 393, 26, 407, 18.5f, RPC_GREEN); else vg_rect(394, 12, 13, 13, RPC_CREAM);
  if (RP.rec) vg_circle(421.0f, 18.5f, 6.5f, RPC_REC);
  else { vg_circle(421.0f, 18.5f, 6.5f, RPC_DIM); vg_circle(421.0f, 18.5f, 4.5f, RPC_BLACK); }
  /* the mascot listens to the output – calmly (R02): smoothed, or in MOTION CALM a still pose, idle or playing */
  { static rpui_level lv; rpw_possum(442, 2, 32, rpui_mouth(&lv, ST.peak_l > ST.peak_r ? ST.peak_l : ST.peak_r, RPUI_GAPE_HEADER)); }
}

/* a step held / latched for locks (UI.held_step): drawn after the page, which tells (locks_shown) whether its four
   values really are that step's LOCKS here. Then a filled yellow "LOCK S5"; on a page whose encoders do something
   else (SEQ STEP / PATTERN / SONG, ROUTER, FX …) an outlined "S5 HELD": the latch is still there, nothing locks (R07). */
static void draw_hold_badge(void)
{
  char b[24], n[8];
  if (UI.held_step < 0) return;
  vg_itoa(UI.held_step + 1, n);
  if (locks_shown) {
    rpui_app(rpui_app(b, "LOCK S"), n);
    vg_round(HD_TRACK_X0 + 52, 7, 92, 22, 3, RPC_LOCK);
    vg_text(b, HD_TRACK_X0 + 98, 10, VG_BOLD, RPC_BLACK, VG_CENTER);
  } else {
    rpui_app(rpui_app(rpui_app(b, "S"), n), " HELD");
    vg_frame(HD_TRACK_X0 + 52, 7, 92, 22, 2, RPC_LOCK);
    vg_text(b, HD_TRACK_X0 + 98, 10, VG_BOLD, RPC_CREAM, VG_CENTER);
  }
}

static void draw_tabs(const rp_page *pg)
{
  int n = pg->ntabs, cur = UI.tab[UI.page];
  for (int i = 0; i < n; i++) {
    int x, w, on = i == cur, tx;
    tab_field(i, n, &x, &w);
    vg_round(x, RPL_TAB_Y, w, RPL_TAB_H, 5, on ? RPC_CREAM : RPC_PANEL_DK);
    if (on) vg_rect(x + 5, RPL_TAB_Y + RPL_TAB_H + 1, w - 10, 2, RPC_CREAM);   /* the open tab: inverted + underlined */
    tx = x + w / 2;
    if (UI.page == RPP_PLAY) {           /* a track: its cap colour */
      int cx = x + 6;
      vg_round(cx - 1, RPL_TAB_Y + 5, 12, 16, 2, RPC_BLACK);
      if (rp_track_muted(i)) {           /* muted: the cap gives way to an X (R18: no rule through the name any more) */
        vg_line((float)cx + 1, (float)RPL_TAB_Y + 8, (float)cx + 9, (float)RPL_TAB_Y + 18, 2.0f, RPC_CREAM);
        vg_line((float)cx + 1, (float)RPL_TAB_Y + 18, (float)cx + 9, (float)RPL_TAB_Y + 8, 2.0f, RPC_CREAM);
      } else vg_rect(cx + 1, RPL_TAB_Y + 7, 8, 12, RPC_TRACK[i]);
      tx = x + w / 2 + 8;
    }
    text_fit(pg->tabs[i], tx, RPL_TAB_Y + 5, w - 6, VG_MED, VG_SMALL, on ? RPC_BLACK : RPC_CREAM);
    vf_button(FO_TAB + i, x, RPL_TAB_Y, w, RPL_TAB_H);
  }
}

/* ---- the legend strip (R06, R04, R09): y 200..215, the same on every page ----------------------------------------
   left: what A, B, DATA and DATA push do on this page ("A STEP · B NOTE · DATA PATTERN · PUSH TRIG"); a toast covers it
   for 2.2 s (the legend is also in the HOME overview, so the toast hides nothing that is not shown elsewhere).
   right: chips for states that hold on every page – OCT (when not 0), FILL (latched), LOCKS FULL (the held step's last
   lock found no free lane), and SHIFT (always there: dim = off, framed = held, filled = latched; tap it to latch). */
#define LEG_TY (RPL_LEG_Y + 1)
static int leg_item(int x, const char *key, const char *what, int draw)
{
  int w = vg_text_width(key, VG_BOLD);
  if (draw) vg_text(key, x, LEG_TY, VG_BOLD, RPC_CREAM, VG_LEFT);
  x += w + 5;
  w = vg_text_width(what, VG_SMALL);
  if (draw) vg_text(what, x, LEG_TY, VG_SMALL, RPC_CREAM, VG_LEFT);
  return x + w + 16;
}
static int leg_chip(int xr, const char *t, uint32_t ground, uint32_t ink)   /* a chip ending at xr; returns its left edge */
{
  int w = vg_text_width(t, VG_BOLD) + 12, x = xr - w;
  vg_round(x, RPL_LEG_Y, w, RPL_LEG_H, 3, ground);
  vg_text(t, x + w / 2, LEG_TY, VG_BOLD, ink, VG_CENTER);
  return x;
}
static int shift_chip_x0 = 410;
static int proj_x0 = -1, proj_x1 = -1;         /* the PROJECT chip (touch: opens / leaves PROJECT) */
static void draw_legend(void)
{
  static const char *const KEY[4] = { "A", "B", "DATA", "PUSH" }, *const DEF[4] = { "TRACK", "BROWSE", "PATTERN", 0 };
  const char *what[4];
  int xr = 470, x, n = 4, y = RPL_LEG_Y;
  /* SHIFT: an up arrow (shape) + the word; held = framed, latched = filled + LATCH */
  {
    const char *t = UI.shift_latched ? "SHIFT LATCH" : "SHIFT";
    int w = vg_text_width(t, VG_BOLD) + 26, on = UI.shift;
    uint32_t ink = UI.shift_latched ? RPC_BLACK : on ? RPC_CREAM : RPC_DIM;
    x = xr - w; shift_chip_x0 = x;
    if (UI.shift_latched) vg_round(x, y, w, RPL_LEG_H, 3, RPC_CREAM);
    else vg_frame(x, y, w, RPL_LEG_H, on ? 2 : 1, ink);
    vg_tri((float)x + 5, (float)y + 9, (float)x + 15, (float)y + 9, (float)x + 10, (float)y + 3, ink);
    vg_rect(x + 8, y + 9, 4, 4, ink);
    vg_text(t, x + 19, LEG_TY, VG_BOLD, ink, VG_LEFT);
    vf_button(FO_SHIFT, x, y, w, RPL_LEG_H);
    xr = x - 6;
  }
  /* PROJECT (ADR 0028): always there, always in the same place – its right edge where the widest SHIFT chip ends – on every page. A tap
     or FOCUS opens the PROJECT section (on it: goes back). A star and a pencil tip (a word mark and a shape, never only a
     colour) say the project has changes its slot does not hold. While SHIFT is on it shows its key: REC. */
  {
    int sw = vg_text_width("SHIFT LATCH", VG_BOLD) + 26, ch = rp_store_proj_changed(), on = UI.page == RPP_PROJECT;
    const char *t = UI.shift ? "REC: PROJECT" : ch ? "PROJECT *" : "PROJECT";
    int w = vg_text_width(t, VG_BOLD) + 22, x1 = 470 - sw - 6;   /* its right edge never moves; it is as wide as its word */
    x = x1 - w;
    vg_round(x, y, w, RPL_LEG_H, 3, on ? RPC_CREAM : RPC_PANEL_DK);
    vg_frame(x, y, w, RPL_LEG_H, 1, RPC_CREAM);
    if (ch && !UI.shift) vg_tri((float)x + 5, (float)y + 12, (float)x + 8, (float)y + 4, (float)x + 12, (float)y + 8, on ? RPC_BLACK : RPC_CREAM);
    else { vg_rect(x + 5, y + 5, 8, 7, on ? RPC_BLACK : RPC_CREAM); vg_rect(x + 5, y + 3, 4, 2, on ? RPC_BLACK : RPC_CREAM); }   /* a folder */
    vg_text(t, x + 16, LEG_TY, VG_BOLD, on ? RPC_BLACK : RPC_CREAM, VG_LEFT);
    proj_x0 = x; proj_x1 = x1;
    vf_button(FO_PROJECT, x, y, w, RPL_LEG_H);
    if (xr > x - 6) xr = x - 6;
  }
  /* UNDO (B browsed this track's sound): the way back, while the browsed sound is still untouched. Tap or FOCUS press */
  undo_chip_x0 = undo_chip_x1 = -1;
  if (rpui_sound_browsing(UI.track)) {
    int x1 = xr, w = vg_text_width("UNDO SOUND", VG_BOLD) + 22;
    xr = x1 - w;
    vg_round(xr, y, w, RPL_LEG_H, 3, RPC_CREAM);
    vg_tri((float)xr + 4, (float)y + 8, (float)xr + 11, (float)y + 3, (float)xr + 11, (float)y + 13, RPC_BLACK);   /* a back arrow */
    vg_text("UNDO SOUND", xr + 15, LEG_TY, VG_BOLD, RPC_BLACK, VG_LEFT);
    undo_chip_x0 = xr; undo_chip_x1 = x1;
    vf_button(FO_UNDO, xr, y, x1 - xr, RPL_LEG_H);
    xr -= 6;
  }
  if (fill_latched) xr = leg_chip(xr, "FILL ON", RPC_CREAM, RPC_BLACK) - 6;
  if (RP.keys.octave) {
    char b[12], nb[8], *p = rpui_app(b, "OCT ");
    if (RP.keys.octave > 0) p = rpui_app(p, "+");
    rpui_app(p, vg_itoa(RP.keys.octave, nb));
    xr = leg_chip(xr, b, RPC_PANEL_DK, RPC_CREAM) - 6;
  }
  if (UI.held_step >= 0 && lanes_full == UI.held_step) xr = leg_chip(xr, "LOCKS FULL", RPC_LOCK, RPC_BLACK) - 6;
  else if (UI.held_step != lanes_full) lanes_full = -1;
  /* the toast lies over the legend, never over a value or the header */
  if (toast[0] && (int)(toast_until - rpui_ms()) > 0) {
    vg_round(8, y, xr - 10, RPL_LEG_H, 3, RPC_CREAM);
    { char t[sizeof toast]; int n = 0;             /* the chips leave less room: a toast that does not fit ends in "." */
      for (; toast[n]; n++) t[n] = toast[n];
      t[n] = 0;
      while (n > 2 && vg_text_width(t, VG_SMALL) > xr - 20) { t[--n] = 0; t[n - 1] = '.'; }
      text_fit(t, 8 + (xr - 10) / 2, LEG_TY, xr - 20, VG_BOLD, VG_SMALL, RPC_BLACK); }
    return;
  }
  toast[0] = 0;
  for (int i = 0; i < 4; i++) what[i] = leg[i] ? leg[i] : DEF[i];
  if (!what[3]) n = 3;
  for (;;) {                              /* too long next to the chips: drop the push item, then DATA */
    x = 10;
    for (int i = 0; i < n; i++) x = leg_item(x, KEY[i], what[i], 0);
    if (x - 16 <= xr || n <= 2) break;
    n--;
  }
  x = 10;
  for (int i = 0; i < n; i++) {
    if (i) vg_text("\xC2\xB7", x - 10, LEG_TY, VG_SMALL, RPC_DIM, VG_CENTER);
    x = leg_item(x, KEY[i], what[i], 1);
  }
}

/* default pad lights: 1-8 the tracks (their colour, as bright as the vactrol lamp), 9-16 the mutes */
static void default_pads(void)
{
  for (int t = 0; t < RP_TRACKS; t++) {
    float g = rpui_glow(t); int m = rp_track_muted(t);   /* smoothed / still (R02): a pad never flashes */
    vibe_led_pad(t, RPC_TRACK[t], (t == UI.track ? 0.4f : 0.2f) + (t == UI.track ? 0.6f : 0.8f) * g);
    vibe_led_pad(8 + t, m ? RPC_REC : RPC_WHITE, m ? 0.2f : 0.75f);   /* playing: bright white; muted: dim red */
  }
}

/* RP.view follows the UI (saved with the project); a change is a project edit, so the autosave stores it */
static void view_sync(void)
{
  rp_view v;
  int w = rpui_matrix_window(-1);
  v.track = (uint8_t)(UI.track & 7); v.seq_follow = (uint8_t)(rpui_seq_follow(-1) ? 1 : 0);
  v.mtx_row = (uint8_t)(w / 8); v.mtx_col = (uint8_t)(w % 8);
  if (memcmp(&v, &RP.view, sizeof v)) { RP.view = v; rp_edit_touch_view(); }   /* saved, but not an UNSAVED change (ADR 0028) */
}

void rp_ui_draw(uint16_t *fb)
{
  const rp_page *pg = PG[UI.page];
  view_sync();
  vg_begin(fb);
  rpa_target(fb, VIBE_SCREEN_W, VIBE_SCREEN_H);   /* the mascot's pixels go straight into this frame (rp_art.h, ADR 0027) */
  for (int i = 0; i < 6; i++) {
    vibe_label(VB_K1 + i, KNAME[i]);
    vibe_led_button(VB_K1 + i, RPC_CREAM, KPAGE[i] == UI.page ? 1.0f : 0.12f);
  }
  vibe_led_button(VB_PLAY, RPC_GREEN, ST.playing ? 1.0f : 0.12f);
  vibe_led_button(VB_REC, RPC_REC, RP.rec ? 1.0f : 0.12f);
  vibe_link_page(pg->name);
  if (rpui_hold_active()) rpui_hold_pads(); else if (pg->pads) pg->pads(); else default_pads();
  UI.frame++;
  if (UI.help) {                         /* HOME: the open tab's overview where the page has one (R08) */
    const char *const *rows = pg->help; int n = pg->nhelp;
    char title[32], *p = rpui_app(title, pg->name);
    if (pg->help_tab) n = pg->help_tab(&rows);
    if (pg->ntabs > 0 && UI.page != RPP_PLAY) { p = rpui_app(p, "  \xC2\xB7  "); rpui_app(p, pg->tabs[UI.tab[UI.page] % pg->ntabs]); }
    vg_controls(title, rows, n);
    vf_begin(); vf_end(RPC_FOCUS);       /* nothing to frame in the overview */
    return;
  }
  shift_commit(0);
  vg_clear(RPC_BG);
  vf_begin();                            /* FOCUS walks top to bottom: header, tabs, body, values, soft keys, SHIFT */
  draw_header(pg);
  draw_tabs(pg);
  locks_shown = 0;
  leg[0] = leg[1] = leg[2] = leg[3] = 0;
  if (rpui_hold_active()) { rpui_hold_draw(); vf_end(RPC_FOCUS); return; }   /* the warning covers body, legend, values, keys */
  if (pg->draw) pg->draw();
  draw_legend();
  vf_end(RPC_FOCUS);
  draw_hold_badge();
}

/* ---- events ------------------------------------------------------------------------------------------------------ */
static int global_keys(const vibe_event *e)
{
  const rp_page *pg = PG[UI.page];
  if (e->type == VIBE_EV_TOUCH) {
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e), tab;
    if (e->id != VIBE_TOUCH_DOWN) return 0;
    rpw_tabs_hit_test(x, y, &tab);
    if (tab >= 0) { rpui_set_tab(tab); return 1; }
    if (y < RPL_HEAD_H && x >= HD_TRACK_X0 && x < HD_TRACK_X1) { rpui_set_track((UI.track + 1) % RP_TRACKS); return 1; }
    if (y >= RPL_LEG_Y - 2 && y < RPL_LEG_Y + RPL_LEG_H + 2 && x >= shift_chip_x0 - 3) { rpui_shift_latch(-1); return 1; }
    if (y >= RPL_LEG_Y - 2 && y < RPL_LEG_Y + RPL_LEG_H + 2 && undo_chip_x0 >= 0 && x >= undo_chip_x0 - 2 && x < undo_chip_x1 + 2) {
      rpui_sound_undo(); return 1;
    }
    if (y >= RPL_LEG_Y - 2 && y < RPL_LEG_Y + RPL_LEG_H + 2 && proj_x0 >= 0 && x >= proj_x0 - 2 && x < proj_x1 + 2) {
      if (UI.page == RPP_PROJECT) rpui_proj_back(); else rpui_proj_open();
      return 1;
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (e->id >= VB_K1 && e->id <= VB_K6) { if (e->down) rpui_goto(KPAGE[e->id - VB_K1]); return 1; }
  switch (e->id) {
    case VB_RETURN:                      /* a held / latched step is let go first (R01: the Box's way out of a LOCK) */
      if (UI.page == RPP_PROJECT) return 0;             /* PROJECT: back one level, then to the page it came from */
      if (e->down) { if (UI.held_step >= 0) { UI.held_step = -1; rpui_toast("STEP RELEASED"); } else rpui_goto(RPP_PLAY); }
      return 1;
    case VB_LEFT: case VB_RIGHT:
      if (pg->ntabs <= 0) return 0;
      if (e->down) rpui_set_tab(UI.tab[UI.page] + (e->id == VB_LEFT ? -1 : 1));
      return 1;
    case VB_PLAY: if (e->down) rp_send(RP_CMD_PLAY, 0, UI.shift ? 1 : 0, 0, 0); return 1;
    case VB_STOP: if (e->down) rp_send(RP_CMD_STOP, 0, 0, 0, 0); return 1;
    case VB_REC:                         /* SHIFT + REC: PROJECT, from every page (ADR 0028); REC alone: record */
      if (e->down && UI.shift) { rpui_proj_open(); return 1; }
      if (e->down) { RP.rec = !RP.rec; rpui_toast(RP.rec ? "RECORD ARMED" : "RECORD OFF"); }
      return 1;
    case VB_MENU: if (e->down) rpui_proj_open(); return 1;   /* MENU (VIBE FM, controllers): PROJECT too */
    case VB_OCT_DOWN: case VB_OCT_UP:
      if (e->down) {
        char b[16], n[8], *p; int o = RP.keys.octave + (e->id == VB_OCT_UP ? 1 : -1);
        if (o < -4) o = -4;
        if (o > 4) o = 4;
        RP.keys.octave = (int8_t)o; rp_edit_touch_global();
        p = rpui_app(b, "OCTAVE "); if (o > 0) p = rpui_app(p, "+"); rpui_app(p, vg_itoa(o, n));
        rpui_toast(b);
      }
      return 1;
    default: return 0;
  }
}

static int global_defaults(const vibe_event *e)
{
  if (e->type == VIBE_EV_NOTE) return 0;
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_A) { int s = rpui_steps(4, e->value); if (s) rpui_set_track(UI.track + s); }
    else if (e->id == VE_B) turn_sound(rpui_steps(5, e->value));
    else if (e->id == VE_DATA) turn_pattern(rpui_steps(6, e->value));
    return 1;
  }
  if (e->type == VIBE_EV_PAD) {
    int t = e->id & 7;
    if (e->id >= 16) return 1;
    if (e->id < 8) {
      if (pad_note[t]) { rp_send(RP_CMD_NOTE_OFF, t, pad_note[t] - 1, 0, 0); pad_note[t] = 0; }
      if (e->down) {
        rpui_set_track(t);
        pad_note[t] = track_note(t) + 1;
        rp_send(RP_CMD_NOTE_ON, t, pad_note[t] - 1, 0, e->value > 0.05f ? e->value : 0.8f);
      }
    } else if (e->down) rpui_mute_toggle(t);
    return 1;
  }
  return 1;
}

static int page_first(const vibe_event *e)
{
  if (e->type == VIBE_EV_PAD || e->type == VIBE_EV_NOTE || e->type == VIBE_EV_ENCODER) return 1;
  return e->type == VIBE_EV_BUTTON && (e->id <= VB_F6 || e->id == VB_DATA_PUSH);
}

/* an event that is a deliberate act of the player (it disarms a confirm, ends an UNDO offer, makes SHIFT "used") */
static int is_action(const vibe_event *e)
{
  if (e->type == VIBE_EV_BUTTON) return e->down && e->id != VB_SHIFT;
  if (e->type == VIBE_EV_PAD) return e->down;
  if (e->type == VIBE_EV_TOUCH) return e->id == VIBE_TOUCH_DOWN;
  return e->type == VIBE_EV_ENCODER;
}

static int ui_event(const vibe_event *e)
{
  const rp_page *pg = PG[UI.page];
  int id = -1, r, asked = 0;
  if (e->type != VIBE_EV_BUTTON && e->type != VIBE_EV_ENCODER && e->type != VIBE_EV_PAD && e->type != VIBE_EV_TOUCH &&
      e->type != VIBE_EV_NOTE) return 0;                                                            /* 0 */
  if (shift_pending) {                   /* a SHIFT tap: a note right behind it was the host's PLAY KEYS, not a latch */
    if (e->type == VIBE_EV_NOTE) shift_pending = 0;
    else if (is_action(e)) shift_commit(1);
  }
  if (shift_down && (is_action(e) || e->type == VIBE_EV_NOTE)) shift_other = 1;
  if (rpui_hold_active() && rpui_hold_event(e)) return 1;                                        /* the warning first (ADR 0028) */
  r = vf_event(e, &id);                                                                             /* 1 */
  if (r == VF_PRESS && id >= FO_TAB && id < FO_TAB + 16) rpui_set_tab(id - FO_TAB);
  else if (r == VF_PRESS && id == FO_SHIFT) rpui_shift_latch(-1);
  else if (r == VF_CHANGED && id == FO_TRACK) rpui_set_track((int)(fo_track + 0.5f));
  else if (r == VF_CHANGED && id == FO_SOUND) browse_to(UI.track, (int)(fo_sound + 0.5f));
  else if (r == VF_PRESS && id == FO_UNDO) rpui_sound_undo();
  else if (r == VF_PRESS && id == FO_PROJECT) { if (UI.page == RPP_PROJECT) rpui_proj_back(); else rpui_proj_open(); }
  else if (r == VF_CHANGED && id == FO_PAT) turn_pattern((int)(fo_pat + 0.5f) - pat_base());
  else if ((r == VF_PRESS || r == VF_CHANGED) && id >= RPUI_FO_PAGE && pg->focus) pg->focus(id - RPUI_FO_PAGE);
  if (r != VF_NO) return 1;
  if (e->type == VIBE_EV_BUTTON && e->id == VB_SHIFT) {                                             /* 2 */
    if (e->down) { shift_down = 1; shift_other = 0; shift_pending = 0; }
    else if (shift_down) { shift_down = 0; if (!shift_other) { shift_pending = 1; shift_ms = rpui_ms(); } }
    UI.shift = shift_down || UI.shift_latched;
    return 1;
  }
  if (UI.help) {                                                                                    /* 3 */
    if (e->type == VIBE_EV_NOTE) return 0;
    if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_HOME || e->id == VB_RETURN)) UI.help = 0;
    return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->id == VB_HOME) { if (e->down) { release_held(); UI.help = 1; } return 1; }   /* 4 */
  if ((UI.page == RPP_SEQ || UI.page == RPP_MATRIX) && page_first(e)) {                             /* 5 */
    asked = 1;
    if (pg->event && pg->event(e)) return 1;
  }
  if (global_keys(e)) return 1;                                                                     /* 6 */
  if (!asked && pg->event && pg->event(e)) return 1;                                                /* 7 */
  return global_defaults(e);                                                                        /* 8 */
}

int rp_ui_event(const vibe_event *e)
{
  int outer = ev_depth++ == 0, r;
  if (outer) conf_seen = 0;              /* (FOCUS hands its stand-in keys in from inside vf_event: one act, not two) */
  r = ui_event(e);
  ev_depth--;
  if (outer && !conf_seen && is_action(e)) {                     /* anything else disarms (R05) … */
    if (conf_toast && rpui_armed(conf_act)) toast[0] = 0;         /* … and takes its question away with it */
    conf_act = 0; undo_act = 0; conf_toast = 0;
  }
  return r;
}

void rp_ui_init(void)
{
  memset(&UI, 0, sizeof UI);
  UI.held_step = -1;
  UI.page = RPP_PLAY;
  for (int t = 0; t < RP_TRACKS; t++) { snd_idx[t] = -1; pad_note[t] = 0; brw[t].on = 0; }
  undo_chip_x0 = undo_chip_x1 = -1;
  for (int i = 0; i < 8; i++) acc[i] = 0;
  toast[0] = 0; trig_note = 0; fill_on = 0; fill_latched = 0; cue_want = -1; turn_param = -1; turn_acc = 0;
  shift_down = shift_other = shift_pending = 0; conf_act = undo_act = 0; ev_depth = 0; lanes_full = -1;
  rpui_set_track(RP.view.track & 7);    /* come back where the player was (RP.view: loaded by rp_store_init) */
  rpui_seq_follow(RP.view.seq_follow ? 1 : 0);
  rpui_matrix_window((RP.view.mtx_row > 4 ? 4 : RP.view.mtx_row) * 8 + (RP.view.mtx_col > 4 ? 4 : RP.view.mtx_col));
  vf_mode(VF_ON_HOLD);                   /* DATA is the pattern here: ENTER held 0.6 s turns FOCUS on */
  vf_clicks(1);                          /* a click on a value, a soft key or a tab does what the control does */
  if (PG[UI.page]->enter) PG[UI.page]->enter();
}
