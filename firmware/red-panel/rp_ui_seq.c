/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_ui_seq.c: the SEQ page (K6). Tabs GRID · STEP · PATTERN · SONG · PROJECT (the last one is
 * rp_ui_proj.c's: NEW, SAVE, SAVE AS, LOAD, CLEAR ALL – ADR 0028; this file only hands it the tab).
 *
 * What it models: the way an Elektron-style step sequencer is worked (inspiration only: Digitakt) – sixteen trig keys
 * showing one of four pages of a 64-step track, HOLD a trig key and turn a knob to "parameter lock" that step, trig
 * conditions, micro timing, pattern banks with cueing, mutes, and a song made of rows (pattern × repeats, mutes).
 *
 * How:
 *  - One edit target for GRID and STEP: the step HELD on a pad, else the step latched by F1 LOCK (or ENTER), else the
 *    cursor (A). F1 LOCK is the VIBE Box's route to parameter locks (no pads, no ENTER there): see latch_toggle().
 *    UI.held_step is published to the core, so every page's four values write LOCKS while a step is held / latched.
 *  - A pad toggles on RELEASE, and only if nothing was edited meanwhile: holding a trig to lock it must not delete it.
 *  - Everything the pads do is also on A / B / DATA push / ENTER / soft keys (the VIBE Box has no pads) and on touch.
 *  - Accessibility: a note trig, a trigless lock trig, a locked trig and a conditional trig differ in SHAPE (block,
 *    hollow frame, corner flag, centre hole), never in colour alone. The playhead moves; the only blink is the cued
 *    pattern, a gentle two-level pulse well under 2 Hz. Geometry is shared between draw and touch (the GX / GY macros).
 *  - This page only writes RP (control flow) and always calls rp_edit_touch() afterwards; ST is read only.
 */
#include "rp_ui.h"

enum { T_GRID, T_STEP, T_PAT, T_SONG, T_PROJ, T_COUNT };
static const char *const TABS[T_COUNT] = { "GRID", "STEP", "PATTERN", "SONG", "PROJECT" };

/* ---- page state ---------------------------------------------------------------------------------------------- */
static int      cur;               /* the cursor step 0..63 (A) */
static int      latched;           /* ENTER holds the cursor step for lock editing */
static uint16_t pad_held;          /* trig pads physically down */
static uint16_t pad_edited;        /* … whose step was edited while down (so the release does not toggle it) */
static uint8_t  pad_step[16];      /* the step each pad was pressed for (the page may change under a held pad) */
static int      follow;            /* the pad page follows the playhead */
static int      step_row;          /* STEP: 0 = NOTE VEL LEN MICRO, 1 = COND RETRIG SLIDE ACCENT */
static int      bank;              /* PATTERN: the bank the pads show */
static int      now_mode;          /* PATTERN: 1 = change at once, 0 = cue for the pattern's end */
static int      mute_mode;         /* PATTERN: the pads are mutes */
static int      song_cur, song_top;
static float    acc[8];            /* encoder detent accumulators: 0-3 = encoders 1-4, 4 = A, 5 = B, 6 = DATA */

/* FOCUS items of this page (rpui_focus_item, R03): what DATA walks besides the tabs, values and soft keys */
enum { F_STEP = 0,       /* + step 0..63: GRID's shown page / STEP's strip */
       F_ROW = 100,      /* + 0..3: GRID's row numbers (which 16 steps) */
       F_TRACK = 120,    /* + track: GRID's overview rows */
       F_PAT = 200,      /* + 0..15: PATTERN's cells */
       F_MUTE = 230,     /* + track: PATTERN's mute dots */
       F_SONG = 260,     /* + visible row: SONG's rows */
       F_SDOT = 280,     /* + track: the selected song row's dots */
       F_PROJ = 300 };   /* + item: the PROJECT tab's own (rp_ui_proj.c) */

/* the four sound parameters GRID offers for locking straight from the grid (all others: any other page, step latched) */
static const uint8_t GRID_PARAM[4] = { RP_FOLD, RP_SCAN_CENTER, RP_FM, RP_LPG_DECAY };

/* ---- small helpers ------------------------------------------------------------------------------------------- */
static char *cat(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *cati(char *d, int v) { char b[16]; vg_itoa(v, b); return cat(d, b); }
static char *cat2(char *d, int v) { if (v < 10) d = cat(d, "0"); return cati(d, v); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int detents(int i, float v) { acc[i] += v; int n = (int)acc[i]; acc[i] -= (float)n; return n; }

static void note_name(int n, char *b)
{
  static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
  cati(cat(b, N[n % 12]), n / 12 - 1);   /* 60 = C4 */
}
static void pat_name(int p, char *b) { b[0] = (char)('A' + p / 16); b[1] = 0; cat2(b + 1, p % 16 + 1); }
static void len_text(int len, char *b)
{
  static const char *const Q[4] = { "", ".25", ".5", ".75" };
  if (len >= 255) { cat(b, "INF"); return; }
  cat(cati(b, len / 4), Q[len & 3]);
}
static const char *const SCALE_NAME[7] = { "1/8x", "1/4x", "1/2x", "3/4x", "1x", "3/2x", "2x" };

static int track_len(int t)
{
  const rp_pattern *p = rp_pat();
  return clampi(p->per_track ? p->seq[t].length : p->length, 1, RP_STEPS);
}
static rp_step *step_at(int s) { return &rp_pat()->seq[UI.track].step[s]; }
static int edit_step(void) { return UI.held_step >= 0 ? UI.held_step : cur; }

/* something was edited on the held step: its pad's release must not toggle the trig away */
static void mark_edited(void)
{
  for (int i = 0; i < 16; i++) if (((pad_held >> i) & 1) && pad_step[i] == UI.held_step) pad_edited |= (uint16_t)(1u << i);
}

/* on -> off takes the step's locks with it, a lock trig goes the same way (rp_edit.c) */
static void toggle_step(int s) { rp_edit_step_toggle(UI.track, s); rp_edit_touch(); }

/* place a note trig if the step is off (dialling a note in = putting it there) */
static void ensure_trig(int s)
{
  rp_step *st = step_at(s);
  if (st->flags & RP_ST_TRIG) return;
  if (!(st->flags & RP_ST_LOCK)) { rp_edit_step_toggle(UI.track, s); return; }
  /* a lock trig becomes a note trig and keeps its locks: the note goes in before the trig is switched on */
  if (!st->vel) {
    int n = ST.note[UI.track];
    st->note = (uint8_t)(n > 0 && n < 128 ? n : 60); st->vel = 100; st->len = 4;
  }
  st->flags = (uint8_t)((st->flags | RP_ST_TRIG) & ~RP_ST_LOCK);
}
static void set_note(int s, int note)
{
  ensure_trig(s);
  rp_step *st = step_at(s);
  st->note = (uint8_t)clampi(note, 0, 127);
  if (!st->vel) st->vel = 100;
  if (!st->len) st->len = 4;
  rp_edit_touch(); mark_edited();
}
/* turning NOTE on a step without a note puts one there first (the track's last note); the next detent moves it */
static void turn_note(int s, int d)
{
  if (!d) return;
  if (!(step_at(s)->flags & RP_ST_TRIG)) { ensure_trig(s); rp_edit_touch(); mark_edited(); return; }
  set_note(s, step_at(s)->note + d * (UI.shift ? 12 : 1));
}
static void preview(int s)
{
  const rp_step *st = step_at(s);
  rp_send(RP_CMD_PREVIEW, UI.track, st->note, s, (float)(st->vel ? st->vel : 100) / 127.0f);
}

static void move_cursor(int d)
{
  if (!d) return;
  cur = clampi(cur + d, 0, track_len(UI.track) - 1);
  if (latched) UI.held_step = cur;
  if (cur / 16 != UI.seq_page) { UI.seq_page = cur / 16; follow = 0; }
}
static void release_hold(void) { latched = 0; pad_held = 0; pad_edited = 0; UI.held_step = -1; }

/* LOCK (F1 on GRID and STEP; ENTER too): latch the cursor step for parameter locks, or let it go. This is the VIBE Box's
   way to a lock – it has no pads and no ENTER (review R01, OI-19). While latched, A walks the latch along the steps,
   encoders 1-4 write locks (on GRID and on every page that shows track values), DATA push still switches the trig,
   F1 again / RETURN / F6 RELEASE let it go. A pad held down at that moment wins: its release decides. */
static void latch_toggle(void)
{
  char b[24];
  if (pad_held) return;
  if (UI.held_step >= 0) { release_hold(); rpui_toast("STEP RELEASED"); return; }
  latched = 1; UI.held_step = cur;
  if (UI.tab[RPP_SEQ] == T_STEP) cat(cati(cat(b, "S"), cur + 1), " HELD: LOCK ON GRID");   /* STEP's values edit the step */
  else cat(cati(cat(b, "LOCK S"), cur + 1), ": TURN 1-4");
  rpui_toast(b);
}

static void seq_enter(void)
{
  /* a pad still held when the page was left can not be seen coming up: it stays as a latch (that is how a step is
     taken to the other pages for locking), ENTER / RELEASE ends it */
  if (pad_held) { pad_held = 0; pad_edited = 0; latched = UI.held_step >= 0; if (latched) cur = UI.held_step; }
  bank = clampi(ST.pattern / 16, 0, RP_BANKS - 1);
  rpui_proj_enter();                                             /* PROJECT opens on its list */
}

/* ================================================================================================================
 * drawing
 * ==============================================================================================================*/

#define STEP_RIM 0x7D6158        /* vg_mix(RPC_DIM, RPC_BG, 0.3): 3.46 : 1 on the ground (an empty cell alone is 1.09) */

/* one step as a glyph. The states differ in shape:
   off = recessed cell · note trig = solid block · lock trig = hollow frame · + locks = corner flag ·
   conditional = centre hole · accent = full height with a cap · slide = a tail to the next step */
static void draw_step(int x, int y, int w, int h, int t, int s, int in_len)
{
  const rp_track_seq *q = &rp_pat()->seq[t];
  const rp_step *st = &q->step[s];
  uint32_t col = in_len ? RPC_TRACK[t] : vg_mix(RPC_TRACK[t], RPC_BG, 0.65f);
  int big = h >= 16;
  vg_round(x, y, w, h, big ? 2 : 1, in_len ? ((s & 3) == 0 ? 0x4A1D19 : RPC_CELL) : 0x200B0A);
  if (big && in_len) vg_frame(x, y, w, h, 1, STEP_RIM);   /* R12: a step inside the length has a rim of >= 3 : 1 */
  if (st->flags & RP_ST_TRIG) {
    int top = (big && !(st->flags & RP_ST_ACCENT)) ? 5 : 1;
    vg_round(x + 1, y + top, w - 2, h - top - 1, big ? 2 : 1, col);
    if (!big) return;
    if (st->flags & RP_ST_ACCENT) vg_rect(x + 1, y + 1, w - 2, 3, RPC_CREAM);
    if (st->cond != RP_C_NONE) { vg_circle((float)x + (float)w * 0.5f, (float)(y + h - 7), 3.5f, RPC_BLACK); }
    if (st->flags & RP_ST_SLIDE) vg_rect(x + w / 2, y + h - 3, w / 2 + 2, 2, RPC_CREAM);
    if (rp_edit_step_has_locks(t, s)) {
      float fx = (float)(x + w), fy = (float)(y + top);
      vg_tri(fx - 9, fy - 1, fx + 1, fy - 1, fx + 1, fy + 9, RPC_BLACK);
      vg_tri(fx - 6, fy, fx, fy, fx, fy + 6, RPC_LOCK);
    }
  } else if (st->flags & RP_ST_LOCK) {
    if (big) vg_frame(x + 2, y + 6, w - 4, h - 9, 2, in_len ? RPC_LOCK : vg_mix(RPC_LOCK, RPC_BG, 0.65f));
    else vg_frame(x, y + 2, w, h - 4, 1, RPC_LOCK);
  }
}

/* the big grid: 4 rows of 16; shared with touch */
#define GX(i)  (30 + (i) * 18 + ((i) / 4) * 3)
#define GY(r)  (77 + (r) * 26)
#define GW     16
#define GH     21
/* the overview of all eight tracks */
#define OX(i)  (358 + (i) * 7 + ((i) / 4))
#define OY(t)  (77 + (t) * 13)

static void step_summary(int s, char *b)
{
  const rp_step *st = step_at(s);
  char *d = cat2(cat(b, "STEP "), s + 1);
  if (st->flags & RP_ST_TRIG) {
    char n[8]; note_name(st->note, n);
    d = cati(cat(cat(cat(d, "  "), n), "  V"), st->vel);
    if (st->cond != RP_C_NONE) d = cat(cat(d, "  "), rp_cond_name(st->cond));
  } else if (st->flags & RP_ST_LOCK) d = cat(d, "  LOCK TRIG");
  else d = cat(d, "  OFF");
  if (rp_edit_step_has_locks(UI.track, s)) d = cat(d, "  +LOCKS");
}

static void draw_status_line(void)
{
  char b[64]; int x = 10, s = edit_step();
  if (UI.held_step >= 0) {
    vg_round(x, 182, 40, 16, 3, RPC_LOCK);
    vg_text("HOLD", x + 20, 183, VG_BOLD, RPC_BLACK, VG_CENTER);
    x += 46;
  }
  step_summary(s, b);
  vg_text(b, x, 183, VG_SMALL, RPC_CREAM, VG_LEFT);
  const rp_pattern *p = rp_pat();
  char *d = cati(cat(b, "LEN "), track_len(UI.track));
  d = cat(cat(d, "  "), SCALE_NAME[clampi(p->per_track ? p->seq[UI.track].scale : p->scale, 0, 6)]);
  (void)d;
  {                                              /* FOLLOW lasts: a cream chip, not a dim word (R17) */
    int xr = 470;
    if (follow) { vg_round(408, 182, 62, 16, 3, RPC_CREAM); vg_text("FOLLOW", 439, 183, VG_BOLD, RPC_BLACK, VG_CENTER); xr = 402; }
    vg_text(b, xr, 183, VG_SMALL, RPC_DIM, VG_RIGHT);
  }
}

static void draw_grid(void)
{
  int t = UI.track, len = track_len(t), ph = ST.step[t];
  char b[8];
  for (int r = 0; r < 4; r++) {
    int y = GY(r), act = r == UI.seq_page;
    if (act) {                                    /* the row the pads show: framed, its number reversed */
      vg_frame(GX(0) - 4, y - 5, GX(15) + GW + 8 - GX(0), GH + 9, 1, RPC_CREAM);
      vg_round(8, y + 2, 17, 16, 3, RPC_CREAM);
    }
    uint32_t ink = act ? RPC_BLACK : (r * 16 < len ? RPC_CREAM : RPC_DIM);   /* (R11: DIM = 6 : 1, was 2.5) */
    vg_text(vg_itoa(r * 16 + 1, b), 16, y + 3, VG_SMALL, ink, VG_CENTER);
    rpui_focus_item(F_ROW + r, 6, y + 1, 21, 18);          /* FOCUS (R03): the row = which 16 steps */
    for (int i = 0; i < 16; i++) {
      int s = r * 16 + i, x = GX(i);
      draw_step(x, y, GW, GH, t, s, s < len);
      if (s == cur) vg_rect(x, y + GH + 1, GW, 2, RPC_CREAM);                 /* the cursor: a bar under the step */
      if (act && s < len) rpui_focus_item(F_STEP + s, x, y, GW, GH);           /* FOCUS: the 16 steps of the page */
      if (s == ph) {                                                          /* the playhead: a pointer above + a thin frame */
        float cx = (float)x + GW * 0.5f;
        vg_tri(cx - 4, (float)y - 4, cx + 4, (float)y - 4, cx, (float)y + 1, RPC_CREAM);
        vg_frame(x - 1, y - 1, GW + 2, GH + 2, 1, RPC_CREAM);
      }
    }
  }
  /* the held / latched step: a thick yellow frame with solid corner blocks – a SHAPE of its own (the playhead is a thin
     cream frame + pointer, the cursor a bar), drawn after the row so its neighbours do not cover the corners */
  if (UI.held_step >= 0 && UI.held_step < RP_STEPS) {
    int x = GX(UI.held_step % 16), y = GY(UI.held_step / 16);
    vg_frame(x - 2, y - 2, GW + 4, GH + 4, 2, RPC_LOCK);
    vg_rect(x - 4, y - 4, 5, 5, RPC_LOCK); vg_rect(x + GW - 1, y - 4, 5, 5, RPC_LOCK);
    vg_rect(x - 4, y + GH - 1, 5, 5, RPC_LOCK); vg_rect(x + GW - 1, y + GH - 1, 5, 5, RPC_LOCK);
  }
  /* all eight tracks, the 16 steps the pads show */
  for (int k = 0; k < RP_TRACKS; k++) {
    int y = OY(k), muted = rp_track_muted(k), l = track_len(k);
    /* R11: the number is cream (DIM when muted) and the track's colour a chip beside it – text never in a track colour */
    vg_rect(335, y, 3, 10, RPC_TRACK[k]);
    if (k == t) vg_round(340, y - 1, 13, 12, 2, RPC_CREAM);
    vg_text(vg_itoa(k + 1, b), 346, y - 3, VG_SMALL, k == t ? RPC_BLACK : (muted ? RPC_DIM : RPC_CREAM), VG_CENTER);
    if (muted) vg_rect(340, y + 5, 13, 1, k == t ? RPC_BLACK : RPC_CREAM);                 /* struck through = muted */
    rpui_focus_item(F_TRACK + k, 334, y - 1, 136, 12);
    for (int i = 0; i < 16; i++) {
      int s = UI.seq_page * 16 + i;
      draw_step(OX(i), y, 5, 10, k, s, s < l && !muted);
      if (s == ST.step[k]) vg_rect(OX(i), y + 10, 5, 2, RPC_CREAM);
    }
  }
  draw_status_line();
}

static void draw_step_tab(void)
{
  int t = UI.track, s = edit_step(), len = track_len(t), pg = s / 16;
  const rp_step *st = step_at(s);
  char b[48], n[16];
  /* the step's page as a strip, for context */
  for (int i = 0; i < 16; i++) {
    int k = pg * 16 + i, x = 12 + i * 28 + (i / 4) * 4;
    draw_step(x, 74, 24, 18, t, k, k < len);
    if (k == s) vg_frame(x - 2, 72, 28, 22, 2, UI.held_step >= 0 ? RPC_LOCK : RPC_CREAM);
    if (k < len) rpui_focus_item(F_STEP + k, x, 74, 24, 18);
    if (k == ST.step[t]) vg_rect(x, 94, 24, 2, RPC_CREAM);
  }
  /* identity */
  rpw_panel(10, 100, 222, 98, "STEP");
  cat2(b, s + 1);
  vg_text(b, 22, 122, VG_BIG, RPC_CREAM, VG_LEFT);
  const char *type = (st->flags & RP_ST_TRIG) ? "NOTE TRIG" : ((st->flags & RP_ST_LOCK) ? "LOCK TRIG" : "OFF");
  draw_step(58, 123, 16, 21, t, s, 1);
  vg_text(type, 82, 120, VG_BOLD, RPC_CREAM, VG_LEFT);
  if (UI.held_step >= 0) { vg_round(180, 120, 44, 16, 3, RPC_LOCK); vg_text("HOLD", 202, 121, VG_BOLD, RPC_BLACK, VG_CENTER); }
  note_name(st->note, n);
  cati(cat(cat(b, n), "  VEL "), st->vel);
  vg_text((st->flags & RP_ST_TRIG) ? b : "-", 82, 135, VG_SMALL, RPC_CREAM, VG_LEFT);
  /* both rows of values in words: the one on the encoders is marked */
  char *d;
  if (st->flags & RP_ST_TRIG) len_text(st->len, n); else cat(n, "-");
  d = cat(cat(b, "LEN "), n); d = cat(d, "  MICRO ");
  if (st->micro > 0) d = cat(d, "+");
  d = cati(d, st->micro);
  vg_text("1", 24, 156, VG_BOLD, RPC_CREAM, VG_LEFT);
  vg_text(b, 38, 156, step_row == 0 ? VG_BOLD : VG_SMALL, RPC_CREAM, VG_LEFT);
  d = cat(cat(b, "COND "), rp_cond_name(st->cond));
  d = cat(cat(d, "  RTG "), rp_retrig_name(st->retrig));
  if (st->flags & RP_ST_SLIDE) d = cat(d, "  SLIDE");
  if (st->flags & RP_ST_ACCENT) d = cat(d, "  ACC");
  vg_text("2", 24, 174, VG_BOLD, RPC_CREAM, VG_LEFT);
  vg_text(b, 38, 174, step_row == 1 ? VG_BOLD : VG_SMALL, RPC_CREAM, VG_LEFT);
  vg_tri(15, step_row ? 177 : 159, 15, step_row ? 189 : 171, 21, step_row ? 183 : 165, RPC_CREAM);   /* the row on the encoders */
  /* the step's parameter locks */
  const rp_track_seq *q = &rp_pat()->seq[t];
  int nl = 0;
  rpw_panel(240, 100, 230, 98, "LOCKS");
  for (int l = 0; l < RP_LOCK_LANES; l++) {
    int p = q->lock_param[l];
    if (p >= RP_P_COUNT || !q->lock_val[l][s]) continue;
    int x = 250 + (nl / 4) * 112, y = 121 + (nl % 4) * 18;
    rp_param_format(p, (float)(q->lock_val[l][s] - 1) / 254.0f, n);
    vg_rect(x, y + 4, 3, 9, RPC_LOCK);
    vg_text(RP_PARAM[p].abbr, x + 7, y, VG_SMALL, RPC_CREAM, VG_LEFT);
    vg_text(n, x + 104, y, VG_BOLD, RPC_CREAM, VG_RIGHT);   /* R11: cream (yellow 14 px on red was 4.09); the bar marks it */
    nl++;
  }
  if (!nl) {
    vg_text("no parameter locks", 355, 132, VG_SMALL, RPC_CREAM, VG_CENTER);
    vg_text("F1 LOCK, then on GRID (or", 355, 150, VG_SMALL, RPC_CREAM, VG_CENTER);
    vg_text("a sound page) turn 1-4", 355, 166, VG_SMALL, RPC_CREAM, VG_CENTER);
  }
}

/* PATTERN: the 4 x 4 mirror of the pads; shared with touch */
#define PX(i)  (10 + ((i) % 4) * 52)
#define PY(i)  (73 + ((i) / 4) * 32)
#define PW     48
#define PH     28
#define MUTE_X(t) (243 + (t) * 28)
#define MUTE_Y    187

static float cue_pulse(void) { return rpui_blink() ? 1.0f : 0.45f; }   /* two levels at the core's 1.25 Hz, never dark */

static void draw_pattern_tab(void)
{
  const rp_pattern *p = rp_pat();
  char b[48], n[16];
  for (int i = 0; i < 16; i++) {
    int x = PX(i), y = PY(i);
    if (!mute_mode) {
      int pt = bank * 16 + i, used = RP.pat[pt].used, playing = pt == ST.pattern, cued = pt == ST.cued;
      pat_name(pt, n);
      if (playing) {
        vg_round(x, y, PW, PH, 4, RPC_CREAM);
        vg_tri((float)x + 5, (float)y + 8, (float)x + 5, (float)y + 20, (float)x + 13, (float)y + 14, RPC_BLACK);
        vg_text(n, x + 30, y + 6, VG_BOLD, RPC_BLACK, VG_CENTER);
      } else {
        if (used) { vg_round(x, y, PW, PH, 4, RPC_PANEL); vg_circle((float)(x + PW - 7), (float)(y + PH - 7), 2.5f, RPC_CREAM); }  /* R12: a dot = used */
        else { vg_round(x, y, PW, PH, 4, RPC_CELL); vg_frame(x, y, PW, PH, 1, RPC_PANEL_DK); }
        vg_text(n, x + (cued ? 30 : PW / 2), y + 6, VG_BOLD, used || cued ? RPC_CREAM : RPC_DIM, VG_CENTER);
        if (cued) {                                 /* queued: a frame + a pointer; only the pointer's fill pulses, gently */
          vg_frame(x, y, PW, PH, 2, RPC_LOCK);
          vg_tri((float)x + 5, (float)y + 8, (float)x + 5, (float)y + 20, (float)x + 13, (float)y + 14, RPC_LOCK);
          if (cue_pulse() < 1.0f)
            vg_tri((float)x + 7, (float)y + 11, (float)x + 7, (float)y + 17, (float)x + 10, (float)y + 14, used ? RPC_PANEL : RPC_CELL);
        }
      }
    } else if (i < 8) {   /* mutes: plays = cream frame + the track's colour band, muted = dim frame + M, solo = cream + S.
                             R11: the number is cream on the dark cell (black on blue / red / violet was under 4.5 : 1) */
      int solo = (RP.solo >> i) & 1, muted = rp_track_muted(i);
      vg_itoa(i + 1, n);
      cat(cat(b, n), solo ? " S" : " M");
      if (solo) { vg_round(x, y, PW, PH, 4, RPC_CREAM); vg_text(b, x + PW / 2, y + 6, VG_BOLD, RPC_BLACK, VG_CENTER); }
      else if (muted) {
        vg_round(x, y, PW, PH, 4, RPC_CELL); vg_frame(x, y, PW, PH, 2, RPC_DIM);
        vg_text(b, x + PW / 2, y + 6, VG_BOLD, RPC_DIM, VG_CENTER);
      }
      else {
        vg_round(x, y, PW, PH, 4, RPC_CELL); vg_frame(x, y, PW, PH, 1, RPC_CREAM);
        vg_rect(x + 4, y + 4, 7, PH - 8, RPC_TRACK[i]);
        vg_text(n, x + PW / 2 + 4, y + 6, VG_BOLD, RPC_CREAM, VG_CENTER);
      }
    } else {                                        /* the lower eight pads choose the track */
      int t = i - 8;
      vg_round(x, y, PW, PH, 4, RPC_CELL);
      vg_frame(x, y, PW, PH, t == UI.track ? 2 : 1, t == UI.track ? RPC_CREAM : RPC_PANEL_DK);
      cati(cat(b, "TRK "), t + 1);
      vg_text(b, x + PW / 2, y + 6, VG_SMALL, t == UI.track ? RPC_CREAM : RPC_DIM, VG_CENTER);
    }
    rpui_focus_item(F_PAT + i, x, y, PW, PH);
  }
  /* what is going on */
  rpw_panel(226, 72, 244, 126, mute_mode ? "PADS: MUTES  (SHIFT = SOLO)" : "PADS: PATTERNS");
  pat_name(ST.pattern, n);
  vg_text(n, 238, 94, VG_BIG, RPC_CREAM, VG_LEFT);
  vg_text(p->name[0] ? p->name : "(no name)", 290, 99, VG_MED, RPC_CREAM, VG_LEFT);
  vg_text(ST.playing ? "PLAYING" : "STOPPED", 460, 99, VG_SMALL, RPC_CREAM, VG_RIGHT);
  if (ST.cued >= 0) { pat_name(ST.cued, n); cat(cat(b, "NEXT  "), n); }
  else cat(b, now_mode ? "CHANGE: AT ONCE (DATA TOO)" : "CHANGE: AT THE PATTERN'S END");
  vg_text(b, 238, 120, ST.cued >= 0 ? VG_BOLD : VG_SMALL, RPC_CREAM, VG_LEFT);
  cat(cat(b, "TEMPO: "), RP.tempo_per_pattern ? "THIS PATTERN'S OWN" : "THE PROJECT'S");
  vg_text(b, 238, 134, VG_SMALL, RPC_CREAM, VG_LEFT);
  cat(cat(b, "LENGTH + SCALE: "), p->per_track ? "PER TRACK" : "ALL TRACKS");
  vg_text(b, 238, 148, VG_SMALL, RPC_CREAM, VG_LEFT);
  /* the mutes, always visible (tap to toggle): solid = plays, ring = muted, S = solo */
  for (int t = 0; t < RP_TRACKS; t++) {
    float cx = (float)MUTE_X(t), cy = (float)MUTE_Y;
    /* R12: a cream rim on both (a track colour alone on the red panel was 1.35 - 2.7 : 1): solid = plays, ring = muted */
    vg_circle(cx, cy, 8, RPC_CREAM);
    if (rp_track_muted(t)) vg_circle(cx, cy, 6, RPC_PANEL_DK);
    else vg_circle(cx, cy, 6.5f, RPC_TRACK[t]);
    rpui_focus_item(F_MUTE + t, MUTE_X(t) - 10, MUTE_Y - 10, 20, 20);
    vg_text(((RP.solo >> t) & 1) ? "S" : vg_itoa(t + 1, n), MUTE_X(t), MUTE_Y - 24, t == UI.track ? VG_BOLD : VG_SMALL, RPC_CREAM,
            VG_CENTER);
    if (t == UI.track) vg_rect(MUTE_X(t) - 7, MUTE_Y + 9, 14, 2, RPC_CREAM);
  }
}

/* SONG: the row list; shared with touch */
#define SONG_VIS   5                 /* (R21: one row's room went to the column heads, 1-8 over the dots) */
#define SONG_Y(i)  (93 + (i) * 21)
#define SONG_MX(t) (158 + (t) * 16)

static int song_rows(void) { return clampi(RP.song_len, 0, RP_SONG_ROWS); }

static void draw_song_tab(void)
{
  int n = song_rows(), past_end = 0;
  char b[32], s[16];
  song_cur = clampi(song_cur, 0, n < RP_SONG_ROWS ? n : n - 1);
  if (song_cur < song_top) song_top = song_cur;
  if (song_cur >= song_top + SONG_VIS) song_top = song_cur - SONG_VIS + 1;
  for (int i = 0; i < song_top && i < n; i++) if (RP.song[i].flags & 1) past_end = 1;
  /* the column heads: the track numbers over the dots (R21: a dot is a track by number + position, not colour) */
  vg_text("ROW", 26, 73, VG_SMALL, RPC_DIM, VG_LEFT); vg_text("PAT", 58, 73, VG_SMALL, RPC_DIM, VG_LEFT);
  vg_text("REP", 100, 73, VG_SMALL, RPC_DIM, VG_LEFT);
  for (int t = 0; t < RP_TRACKS; t++) {
    char nb[4];
    vg_text(vg_itoa(t + 1, nb), SONG_MX(t), 73, t == UI.track ? VG_BOLD : VG_SMALL, t == UI.track ? RPC_CREAM : RPC_DIM, VG_CENTER);
  }
  for (int i = 0; i < SONG_VIS; i++) {
    int r = song_top + i, y = SONG_Y(i);
    if (r > n || r >= RP_SONG_ROWS) break;
    int sel = r == song_cur, play = r == ST.song_row && RP.song_mode;
    /* R12: every row on the dark cell (the dots on the selected row's dark red were 2.4 : 1); selected = a 2 px frame */
    vg_round(10, y, 322, 19, 3, RPC_CELL);
    if (sel) vg_frame(10, y, 322, 19, 2, RPC_CREAM);
    rpui_focus_item(F_SONG + i, 10, y, 140, 19);
    if (r == n) { vg_text("+  end of the song  (INSERT adds a row)", 36, y + 2, VG_SMALL, RPC_DIM, VG_LEFT); break; }
    const rp_song_row *w = &RP.song[r];
    uint32_t ink = past_end ? RPC_DIM : RPC_CREAM;
    if (play) vg_tri(15, (float)y + 4, 15, (float)y + 15, 24, (float)y + 9.5f, RPC_ORANGE);
    cat2(b, r + 1);
    vg_text(b, 30, y + 2, VG_SMALL, sel ? RPC_CREAM : RPC_DIM, VG_LEFT);
    pat_name(w->pattern, s);
    vg_text(s, 58, y + 2, VG_BOLD, ink, VG_LEFT);
    if (play) { char *d = cati(b, ST.song_rep + 1); cati(cat(d, "/"), w->repeats); }
    else cati(cat(b, "x"), w->repeats);
    vg_text(b, 100, y + 2, VG_SMALL, ink, VG_LEFT);
    for (int t = 0; t < RP_TRACKS; t++) {           /* solid = plays, ring = muted in this row */
      float cx = (float)SONG_MX(t), cy = (float)y + 9.5f;
      if ((w->mutes >> t) & 1) { vg_circle(cx, cy, 5, RPC_DIM); vg_circle(cx, cy, 3.2f, RPC_CELL); }
      else vg_circle(cx, cy, 5, RPC_TRACK[t]);   /* (rows after END: their text is dim; the dots keep >= 3 : 1) */
      if (sel && t == UI.track) vg_rect(SONG_MX(t) - 5, y + 15, 10, 2, RPC_CREAM);
      if (sel) rpui_focus_item(F_SDOT + t, SONG_MX(t) - 7, y + 2, 14, 15);
    }
    if (w->flags & 1) {
      vg_round(290, y + 2, 36, 15, 3, RPC_CREAM); vg_text("END", 308, y + 2, VG_BOLD, RPC_BLACK, VG_CENTER);
      past_end = 1;
    }
  }
  rpw_panel(340, 72, 130, 126, "SONG");
  rpw_led(354, 103, 5, RPC_ORANGE, RP.song_mode ? 1.0f : 0.0f);
  vg_text(RP.song_mode ? "SONG PLAYS" : "PATTERN PLAYS", 366, 95, VG_SMALL, RPC_CREAM, VG_LEFT);
  rpw_led(354, 121, 5, RPC_BLUE, RP.song_loop ? 1.0f : 0.0f);
  vg_text(RP.song_loop ? "LOOPS" : "STOPS AT END", 366, 113, VG_SMALL, RPC_CREAM, VG_LEFT);
  cati(cat(cati(cat(b, "ROW "), n ? clampi(song_cur + 1, 1, n) : 0), " OF "), n);
  vg_text(b, 350, 131, VG_SMALL, RPC_CREAM, VG_LEFT);
  if (ST.song_row >= 0 && RP.song_mode) {
    cati(cat(cati(cat(b, "NOW ROW "), ST.song_row + 1), " REP "), ST.song_rep + 1);
    vg_text(b, 350, 148, VG_BOLD, RPC_CREAM, VG_LEFT);
  } else { cati(cat(b, "MUTES OF T"), UI.track + 1); vg_text(b, 350, 148, VG_SMALL, RPC_CREAM, VG_LEFT); }
  vg_text("PADS 1-8: MUTES", 350, 165, VG_SMALL, RPC_CREAM, VG_LEFT);
  vg_text("PADS 9-13: ROWS", 350, 182, VG_SMALL, RPC_CREAM, VG_LEFT);   /* the five rows shown, top to bottom */
}

/* ---- the four values ------------------------------------------------------------------------------------------ */
static void values_step(void)
{
  const rp_step *st = step_at(edit_step());
  char b[16];
  uint32_t c = RPC_TRACK[UI.track];
  if (!step_row) {
    if (st->flags & RP_ST_TRIG) {
      note_name(st->note, b);          rpw_value(0, "NOTE", b, (float)st->note / 127.0f, 0, c, 0);
      vg_itoa(st->vel, b);             rpw_value(1, "VEL", b, (float)st->vel / 127.0f, 0, c, 0);
      len_text(st->len, b);            rpw_value(2, "LEN", b, st->len >= 64 ? 1.0f : (float)st->len / 64.0f, 0, c, 0);
    } else {                           /* no note here: turning NOTE (or B) places one */
      rpw_value(0, "NOTE", "-", 0.0f, 0, c, 0); rpw_value(1, "VEL", "-", 0.0f, 0, c, 0); rpw_value(2, "LEN", "-", 0.0f, 0, c, 0);
    }
    char *d = b; if (st->micro > 0) d = cat(d, "+");
    cat(cati(d, st->micro), "/24");    rpw_value(3, "MICRO", b, 0.5f + (float)st->micro / 46.0f, 1, c, 0);
  } else {
    rpw_value(0, "COND", rp_cond_name(st->cond), (float)st->cond / (float)(RP_C_COUNT - 1), 0, c, 0);
    rpw_value(1, "RETRIG", rp_retrig_name(st->retrig), (float)st->retrig / 8.0f, 0, c, 0);
    rpw_value(2, "SLIDE", (st->flags & RP_ST_SLIDE) ? "ON" : "OFF", (st->flags & RP_ST_SLIDE) ? 1.0f : 0.0f, 0, c, 0);
    rpw_value(3, "ACCENT", (st->flags & RP_ST_ACCENT) ? "ON" : "OFF", (st->flags & RP_ST_ACCENT) ? 1.0f : 0.0f, 0, c, 0);
  }
}

/* PATTERN: with PER TRACK on, LENGTH / SCALE are the selected track's own – SHIFT reaches the master's */
static int pat_edit_track(void) { return rp_pat()->per_track && !UI.shift; }

static void values_pattern(void)
{
  const rp_pattern *p = rp_pat();
  char b[16], l[12];
  int tr = pat_edit_track(), len = tr ? p->seq[UI.track].length : p->length, sc = clampi(tr ? p->seq[UI.track].scale : p->scale, 0, 6);
  uint32_t c = tr ? RPC_TRACK[UI.track] : RPC_CREAM;
  if (tr) cat(cati(cat(l, "T"), UI.track + 1), " LEN"); else cat(l, p->per_track ? "M.LEN" : "LENGTH");
  rpw_value(0, l, vg_itoa(len, b), (float)len / 64.0f, 0, c, 0);
  if (tr) cat(cati(cat(l, "T"), UI.track + 1), " SCL"); else cat(l, p->per_track ? "M.SCALE" : "SCALE");
  rpw_value(1, l, SCALE_NAME[sc], (float)sc / 6.0f, 0, c, 0);
  cat(cati(b, p->swing), "%");
  rpw_value(2, "SWING", b, (float)(p->swing - 50) / 30.0f, 0, RPC_CREAM, 0);
  float bpm = RP.tempo_per_pattern ? p->bpm : RP.bpm;
  rpw_value(3, RP.tempo_per_pattern ? "PAT BPM" : "TEMPO", vg_ftoa(bpm, 1, b), (bpm - 30.0f) / 270.0f, 0, RPC_CREAM, 0);
}

static void values_song(void)
{
  char b[16];
  int n = song_rows();
  if (song_cur < n) {
    const rp_song_row *w = &RP.song[song_cur];
    pat_name(w->pattern, b);
    rpw_value(0, "PATTERN", b, (float)w->pattern / 63.0f, 0, RPC_CREAM, 0);
    cati(cat(b, "x"), w->repeats);
    rpw_value(1, "REPEATS", b, (float)w->repeats / 64.0f, 0, RPC_CREAM, 0);
    int m = (w->mutes >> UI.track) & 1;
    cat(cati(cat(b, "T"), UI.track + 1), m ? " MUTE" : " PLAYS");
    rpw_value(2, "MUTES", b, m ? 0.0f : 1.0f, 0, RPC_TRACK[UI.track], 0);
  } else { rpw_empty(0); rpw_empty(1); rpw_empty(2); }
  cati(cat(cati(b, song_cur + 1), "/"), n);
  rpw_value(3, "ROW", song_cur >= n ? "END" : b, n ? (float)song_cur / (float)n : 0.0f, 0, RPC_CREAM, 0);
}

static void seq_draw(void)
{
  int tab = UI.tab[RPP_SEQ];
  const char *cap[6]; unsigned lit = 0;
  char c1[8];
  if (tab == T_PROJ) { rpui_proj_draw(); return; }
  if (UI.held_step < 0) latched = 0;                                       /* the core may have let it go */
  if (follow && ST.playing && ST.step[UI.track] >= 0 && !pad_held && !latched) UI.seq_page = clampi(ST.step[UI.track] / 16, 0, 3);
  if (cur >= track_len(UI.track)) cur = track_len(UI.track) - 1;

  UI.cue_now = now_mode;                                                   /* R17: DATA follows the PATTERN tab's mode */
  if (tab == T_GRID || tab == T_STEP)                                      /* R06: A / B / push mean the step here */
    rpui_legend(UI.shift ? "ROTATE" : "STEP", UI.shift ? "OCTAVE" : "NOTE", 0, "TRIG");
  else if (tab == T_PAT) rpui_legend(0, 0, 0, mute_mode ? (UI.shift ? "SOLO" : "MUTE") : 0);
  else rpui_legend(0, 0, "ROW", "GO");
  if (tab == T_GRID) {
    draw_grid();
    for (int i = 0; i < 4; i++) rpw_param(i, GRID_PARAM[i]);
    /* F1 = LOCK (R01): latch the cursor step for locks – lit while a step is held. SHIFT + F1 = FOLLOW (lit when on;
       FOLLOW also has its chip on the status line) */
    cap[0] = UI.shift ? "FOLLOW" : "LOCK"; cap[1] = "FILL";
    /* R05: PASTE / CLEAR ask first (SURE?) and offer UNDO after; R14: the captions say what they act on */
    if (UI.held_step >= 0) {
      cap[2] = "COPY S"; cap[3] = rpui_cap(RPUI_ACT_STEP_PASTE, "PASTE S"); cap[4] = rpui_cap(RPUI_ACT_STEP_NOLOCK, "NO LOCK"); cap[5] = "RELEASE";
      lit = (rpui_armed(RPUI_ACT_STEP_PASTE) ? 8u : 0u) | (rpui_armed(RPUI_ACT_STEP_NOLOCK) ? 16u : 0u);
    } else if (UI.shift) {
      cap[2] = "COPY P"; cap[3] = rpui_cap(RPUI_ACT_PAT_PASTE, "PASTE P"); cap[4] = rpui_cap(RPUI_ACT_PAT_CLEAR, "CLEAR P"); cap[5] = "TRACK-";
      lit = (rpui_armed(RPUI_ACT_PAT_PASTE) ? 8u : 0u) | (rpui_armed(RPUI_ACT_PAT_CLEAR) ? 16u : 0u);
    } else {
      cap[2] = "COPY"; cap[3] = rpui_cap(RPUI_ACT_TRACK_PASTE, "PASTE"); cap[4] = rpui_cap(RPUI_ACT_TRACK_CLEAR, "CLEAR"); cap[5] = "TRACK+";
      lit = (rpui_armed(RPUI_ACT_TRACK_PASTE) ? 8u : 0u) | (rpui_armed(RPUI_ACT_TRACK_CLEAR) ? 16u : 0u);
    }
    lit |= (UI.shift ? (follow ? 1u : 0u) : (UI.held_step >= 0 ? 1u : 0u)) | (ST.fill || rpui_fill_latched() ? 2u : 0u);
  } else if (tab == T_STEP) {
    draw_step_tab();
    values_step();
    /* the same F1 LOCK as on GRID (the hands learn one place); F5 flips the encoder rows (STEP- went: A does it) */
    cap[0] = "LOCK"; cap[1] = "PREVIEW"; cap[2] = rpui_cap(RPUI_ACT_STEP_NOLOCK, "NO LOCK"); cap[3] = "TYPE";
    cap[4] = step_row ? "ROW 2>1" : "ROW 1>2"; cap[5] = "STEP+";
    lit = (UI.held_step >= 0 ? 1u : 0u) | (rpui_armed(RPUI_ACT_STEP_NOLOCK) ? 4u : 0u) | (step_row ? 16u : 0u);
  } else if (tab == T_PAT) {
    draw_pattern_tab();
    values_pattern();
    cat(cat(c1, "BANK "), bank == 0 ? "A" : bank == 1 ? "B" : bank == 2 ? "C" : "D");
    cap[0] = c1; cap[1] = now_mode ? "AT ONCE" : "AT END"; cap[2] = "MUTES"; cap[3] = "CLICK"; cap[4] = "BPM/PAT"; cap[5] = "TRK LEN";
    lit = (now_mode ? 2u : 0u) | (mute_mode ? 4u : 0u) | (RP.metronome ? 8u : 0u) | (RP.tempo_per_pattern ? 16u : 0u) |
          (rp_pat()->per_track ? 32u : 0u);
  } else {
    draw_song_tab();
    values_song();
    cap[0] = "SONG"; cap[1] = "LOOP"; cap[2] = "INSERT"; cap[3] = rpui_cap(RPUI_ACT_SONG_DELETE, "DELETE"); cap[4] = "END"; cap[5] = "GO";
    lit = (RP.song_mode ? 1u : 0u) | (RP.song_loop ? 2u : 0u) | (rpui_armed(RPUI_ACT_SONG_DELETE) ? 8u : 0u) |
          ((song_cur < song_rows() && (RP.song[song_cur].flags & 1)) ? 16u : 0u);
  }
  rpw_softkeys(cap, lit);
}

/* ================================================================================================================
 * events
 * ==============================================================================================================*/

/* the 16 trig keys (GRID and STEP) */
static int ev_trig_pad(const vibe_event *e)
{
  uint16_t bit = (uint16_t)(1u << e->id);
  if (e->down) {
    int s = UI.seq_page * 16 + e->id;
    pad_step[e->id] = (uint8_t)s;
    pad_held |= bit; pad_edited &= (uint16_t)~bit;
    latched = 0; cur = s; UI.held_step = s;
    return 1;
  }
  if (!(pad_held & bit)) return 1;
  pad_held &= (uint16_t)~bit;
  if (!(pad_edited & bit)) toggle_step(pad_step[e->id]);
  UI.held_step = -1;                                             /* another pad still down keeps the hold */
  for (int i = 0; i < 16; i++) if ((pad_held >> i) & 1) UI.held_step = pad_step[i];
  return 1;
}

static void step_turn(int col, float v)
{
  int s = edit_step(), d = detents(col, v);
  rp_step *st = step_at(s);
  if (!d) return;
  if (!step_row) {
    if (col == 0) { turn_note(s, d); return; }
    if (col < 3 && !(st->flags & RP_ST_TRIG)) return;                       /* velocity and length belong to a note */
    if (col == 1) st->vel = (uint8_t)clampi(st->vel + d * (UI.shift ? 10 : 1), 1, 127);
    if (col == 2) st->len = (uint8_t)clampi((st->len ? st->len : 4) + d * (UI.shift ? 4 : 1), 1, 255);
    if (col == 3) st->micro = (int8_t)clampi(st->micro + d, -23, 23);
  } else {
    if (col == 0) st->cond = (uint8_t)clampi(st->cond + d, 0, RP_C_COUNT - 1);
    if (col == 1) st->retrig = (uint8_t)clampi(st->retrig + d, 0, 8);
    if (col == 2) st->flags = (uint8_t)(d > 0 ? st->flags | RP_ST_SLIDE : st->flags & ~RP_ST_SLIDE);
    if (col == 3) st->flags = (uint8_t)(d > 0 ? st->flags | RP_ST_ACCENT : st->flags & ~RP_ST_ACCENT);
  }
  rp_edit_touch(); mark_edited();
}

static void cycle_trig(int s)
{
  rp_step *st = step_at(s);
  if (st->flags & RP_ST_TRIG) st->flags = (uint8_t)((st->flags & ~RP_ST_TRIG) | RP_ST_LOCK);       /* note -> lock */
  else if (st->flags & RP_ST_LOCK) st->flags &= (uint8_t)~RP_ST_LOCK;                              /* lock -> off */
  else ensure_trig(s);                                                                             /* off -> note */
  rp_edit_touch(); mark_edited();
}

/* NO LOCK: the step's locks go (R05: asks first, UNDO after – a step's locks can be a lot of work) */
static void clear_locks(int s)
{
  char b[28];
  if (rpui_undo_take(RPUI_ACT_STEP_NOLOCK)) { mark_edited(); return; }
  if (!rp_edit_step_has_locks(UI.track, s)) { rpui_toast("NO LOCKS ON THIS STEP"); return; }
  cat(cat2(cat(b, "CLEAR LOCKS OF STEP "), s + 1), "?");
  if (!rpui_confirm(RPUI_ACT_STEP_NOLOCK, b)) return;
  rpui_undo_save(RPUI_ACT_STEP_NOLOCK, RPUI_UNDO_TRACK, UI.track);
  rp_edit_lock_clear(UI.track, s, -1); rp_edit_touch(); mark_edited(); rpui_toast("LOCKS GONE. AGAIN = UNDO");
}

static int ev_grid_step(const vibe_event *e, int tab)
{
  if (e->type == VIBE_EV_PAD) return e->id < 16 ? ev_trig_pad(e) : 0;
  if (e->type == VIBE_EV_NOTE) {
    if (UI.held_step < 0 || !e->down) return 0;                 /* not holding: the note plays as always */
    set_note(UI.held_step, e->id);
    step_at(UI.held_step)->vel = (uint8_t)clampi((int)(e->value * 127.0f + 0.5f), 1, 127);
    preview(UI.held_step);
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_A) {
      int d = detents(4, e->value);
      if (!UI.shift) { move_cursor(d); return 1; }
      for (; d > 0; d--) rp_edit_track_shift(UI.track, 1);        /* SHIFT + A: rotate the whole track */
      for (; d < 0; d++) rp_edit_track_shift(UI.track, -1);
      rp_edit_touch();
      return 1;
    }
    if (e->id == VE_B) { turn_note(edit_step(), detents(5, e->value)); return 1; }
    if (e->id <= VE_4) {
      if (tab == T_GRID) { rpui_param_turn(GRID_PARAM[e->id], e->value); if (UI.held_step >= 0) mark_edited(); }
      else step_turn(e->id, e->value);
      return 1;
    }
    return 0;                                                   /* DATA: the pattern (global) */
  }
  if (e->type == VIBE_EV_TOUCH) {
    if (e->id != VIBE_TOUCH_DOWN) return 0;
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (tab == T_GRID) {
      for (int r = 0; r < 4; r++) for (int i = 0; i < 16; i++)
        if (x >= GX(i) - 1 && x < GX(i) + GW + 1 && y >= GY(r) - 2 && y < GY(r) + GH + 3) {
          cur = r * 16 + i; if (latched) UI.held_step = cur;
          toggle_step(cur); return 1;
        }
      if (x >= 338 && y >= OY(0) - 1 && y < OY(RP_TRACKS)) { rpui_set_track(clampi((y - OY(0) + 1) / 13, 0, RP_TRACKS - 1)); return 1; }
    } else if (y >= 70 && y < 98) {                             /* the strip: choose the step */
      int pg = edit_step() / 16;
      for (int i = 0; i < 16; i++) {
        int sx = 12 + i * 28 + (i / 4) * 4;
        if (x >= sx - 2 && x < sx + 26) { move_cursor(pg * 16 + i - cur); return 1; }
      }
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (e->id == VB_F2 && tab == T_GRID) {                       /* FILL while held; SHIFT + F2 latches it (R04) */
    if (UI.shift) { if (e->down) rpui_fill_latch(); } else rpui_fill(e->down);
    return 1;
  }
  if (!e->down) return e->id <= VB_F6;
  int s = edit_step(), t = UI.track;
  char b[32];
  switch (e->id) {
  case VB_DATA_PUSH: toggle_step(s); mark_edited(); return 1;
  case VB_ENTER: latch_toggle(); return 1;                     /* (a VIBE FM / controller ENTER: the same as F1 LOCK) */
  default: break;
  }
  if (tab == T_GRID) switch (e->id) {
  case VB_F1:
    if (UI.shift) { follow = !follow; rpui_toast(follow ? "FOLLOW ON" : "FOLLOW OFF"); }
    else latch_toggle();
    return 1;
  case VB_F3:
    if (UI.held_step >= 0) { rp_edit_copy_step(t, s); mark_edited(); cat2(cat(b, "COPIED: STEP "), s + 1); rpui_toast(b); }
    else if (UI.shift) { rp_edit_copy_pattern(); rpui_toast("COPIED: THE PATTERN"); }
    else { rp_edit_copy_track(t); cati(cat(b, "COPIED: TRACK "), t + 1); rpui_toast(b); }
    return 1;
  /* R05: the first press asks (SURE?), the second does it and offers UNDO on the same key */
  case VB_F4: {
    int act = UI.held_step >= 0 ? RPUI_ACT_STEP_PASTE : UI.shift ? RPUI_ACT_PAT_PASTE : RPUI_ACT_TRACK_PASTE;
    if (rpui_undo_take(act)) { mark_edited(); return 1; }
    if (act == RPUI_ACT_STEP_PASTE) cat(cat2(cat(b, "PASTE ON STEP "), s + 1), "?");
    else if (act == RPUI_ACT_PAT_PASTE) cat(b, "PASTE OVER THE PATTERN?");
    else cat(cati(cat(b, "PASTE OVER TRACK "), t + 1), "?");
    if (!rpui_confirm(act, b)) return 1;
    rpui_undo_save(act, act == RPUI_ACT_PAT_PASTE ? RPUI_UNDO_PATTERN : RPUI_UNDO_TRACK, t);
    if (act == RPUI_ACT_STEP_PASTE) { rp_edit_paste_step(t, s); mark_edited(); rpui_toast("PASTED. AGAIN = UNDO"); }
    else if (act == RPUI_ACT_PAT_PASTE) { rp_edit_paste_pattern(); rpui_toast("PASTED. AGAIN = UNDO"); }
    else { rp_edit_paste_track(t); rpui_toast("PASTED. AGAIN = UNDO"); }
    rp_edit_touch();
    return 1; }
  case VB_F5: {
    int act = UI.held_step >= 0 ? RPUI_ACT_STEP_NOLOCK : UI.shift ? RPUI_ACT_PAT_CLEAR : RPUI_ACT_TRACK_CLEAR;
    if (act == RPUI_ACT_STEP_NOLOCK) { clear_locks(s); return 1; }
    if (rpui_undo_take(act)) return 1;
    if (act == RPUI_ACT_PAT_CLEAR) cat(b, "CLEAR THE WHOLE PATTERN?"); else cat(cati(cat(b, "CLEAR TRACK "), t + 1), "?");
    if (!rpui_confirm(act, b)) return 1;
    rpui_undo_save(act, act == RPUI_ACT_PAT_CLEAR ? RPUI_UNDO_PATTERN : RPUI_UNDO_TRACK, t);
    if (act == RPUI_ACT_PAT_CLEAR) rp_edit_pattern_clear(); else rp_edit_track_clear(t);
    rpui_toast("CLEARED. AGAIN = UNDO");
    rp_edit_touch();
    return 1; }
  case VB_F6:
    if (UI.held_step >= 0) { release_hold(); return 1; }
    rpui_set_track((t + (UI.shift ? RP_TRACKS - 1 : 1)) % RP_TRACKS);
    return 1;
  default: return 0;
  }
  switch (e->id) {
  case VB_F1: latch_toggle(); return 1;
  case VB_F2: preview(s); return 1;
  case VB_F3: clear_locks(s); return 1;
  case VB_F4: cycle_trig(s); return 1;
  case VB_F5: step_row = !step_row; return 1;
  case VB_F6: move_cursor(1); return 1;
  default: return 0;
  }
}

static void toggle_mute(int t, int solo)
{
  if (solo) RP.solo ^= (uint8_t)(1u << t); else RP.mute ^= (uint8_t)(1u << t);
  rp_edit_touch_global();
}

static void pattern_cell(int i)            /* a tap, a FOCUS press or a pad on PATTERN's cell i */
{
  if (!mute_mode) rp_edit_select_pattern(bank * 16 + i, now_mode);
  else if (i < 8) toggle_mute(i, UI.shift);
  else rpui_set_track(i - 8);
}

static int ev_pattern(const vibe_event *e)
{
  rp_pattern *p = rp_pat();
  if (e->type == VIBE_EV_PAD) {
    if (!e->down || e->id > 15) return 1;
    if (!mute_mode) rp_edit_select_pattern(bank * 16 + e->id, now_mode);
    else if (e->id < 8) toggle_mute(e->id, UI.shift);
    else rpui_set_track(e->id - 8);
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER && e->id <= VE_4) {
    int d = detents(e->id, e->value), tr = pat_edit_track();
    if (e->id == VE_4) {                                         /* tempo: whole bpm, SHIFT tenths; fractional turns count */
      float *bpm = RP.tempo_per_pattern ? &p->bpm : &RP.bpm, v = *bpm + (UI.shift ? 0.1f : 1.0f) * (float)d;
      *bpm = v < 30.0f ? 30.0f : (v > 300.0f ? 300.0f : v);
      if (d) { if (RP.tempo_per_pattern) rp_edit_touch(); else rp_edit_touch_global(); }   /* the pattern's or the project's */
      return 1;
    }
    if (!d) return 1;
    if (e->id == VE_1) {
      uint8_t *l = tr ? &p->seq[UI.track].length : &p->length;
      *l = (uint8_t)clampi(*l + d * (UI.shift && !p->per_track ? 16 : 1), 1, RP_STEPS);
    }
    if (e->id == VE_2) { uint8_t *s = tr ? &p->seq[UI.track].scale : &p->scale; *s = (uint8_t)clampi(*s + d, 0, 6); }
    if (e->id == VE_3) p->swing = (uint8_t)clampi(p->swing + d, 50, 80);
    rp_edit_touch();
    return 1;
  }
  if (e->type == VIBE_EV_TOUCH && e->id == VIBE_TOUCH_DOWN) {
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    for (int i = 0; i < 16; i++) if (x >= PX(i) && x < PX(i) + PW && y >= PY(i) && y < PY(i) + PH) { pattern_cell(i); return 1; }
    if (y >= MUTE_Y - 24 && y < MUTE_Y + 12 && x >= MUTE_X(0) - 14 && x < MUTE_X(7) + 14) {
      toggle_mute(clampi((x - MUTE_X(0) + 14) / 28, 0, 7), UI.shift);
      return 1;
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (!e->down) return e->id <= VB_F6;
  switch (e->id) {
  case VB_F1: bank = (bank + (UI.shift ? RP_BANKS - 1 : 1)) % RP_BANKS; return 1;
  case VB_F2: now_mode = !now_mode; return 1;
  case VB_F3: mute_mode = !mute_mode; return 1;
  case VB_F4: RP.metronome = !RP.metronome; rp_edit_touch_global(); return 1;
  case VB_F5:
    RP.tempo_per_pattern = !RP.tempo_per_pattern;
    if (RP.tempo_per_pattern && p->bpm < 30.0f) { p->bpm = RP.bpm; rp_edit_touch(); }   /* a pattern that never had a tempo starts from the project's */
    else rp_edit_touch_global();
    return 1;
  case VB_F6:
    p->per_track = !p->per_track;
    if (p->per_track) for (int t = 0; t < RP_TRACKS; t++)
      if (!p->seq[t].length) { p->seq[t].length = p->length; p->seq[t].scale = p->scale; }
    rp_edit_touch(); return 1;
  case VB_DATA_PUSH:
    if (!mute_mode) return 0;
    toggle_mute(UI.track, UI.shift); return 1;                  /* the mutes without pads: A = track, DATA push = mute */
  default: return 0;
  }
}

static void song_new_row(int r)
{
  int n = song_rows();
  if (n >= RP_SONG_ROWS) { rpui_toast("SONG FULL"); return; }
  r = clampi(r, 0, n);
  rp_edit_song_insert(r);
  /* what a fresh row holds is not in the contract: make it the pattern in front of you, once, nothing muted */
  RP.song[r].pattern = (uint8_t)clampi(ST.pattern, 0, RP_PATTERNS - 1);
  RP.song[r].repeats = 1; RP.song[r].mutes = 0; RP.song[r].flags = 0;
  song_cur = r;
  rp_edit_touch_global();
}

static int ev_song(const vibe_event *e)
{
  int n = song_rows();
  rp_song_row *w = song_cur < n ? &RP.song[song_cur] : 0;
  if (e->type == VIBE_EV_PAD) {
    if (!e->down || e->id > 15) return 1;
    if (e->id < 8) { if (w) { w->mutes ^= (uint8_t)(1u << e->id); rp_edit_touch_global(); } }
    else if (e->id - 8 < SONG_VIS && song_top + e->id - 8 <= n) song_cur = song_top + e->id - 8;   /* 9-13: the five rows on the screen */
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA || e->id == VE_4) {
      song_cur = clampi(song_cur + detents(e->id == VE_DATA ? 6 : 3, e->value), 0, n < RP_SONG_ROWS ? n : n - 1);
      return 1;
    }
    if (e->id > VE_4) return 0;
    int d = detents(e->id, e->value);
    if (!d || !w) return 1;
    if (e->id == VE_1) w->pattern = (uint8_t)clampi(w->pattern + d * (UI.shift ? 16 : 1), 0, RP_PATTERNS - 1);
    if (e->id == VE_2) w->repeats = (uint8_t)clampi(w->repeats + d, 1, 64);
    if (e->id == VE_3) w->mutes = (uint8_t)(d > 0 ? w->mutes & ~(1u << UI.track) : w->mutes | (1u << UI.track));   /* right = plays */
    rp_edit_touch_global();
    return 1;
  }
  if (e->type == VIBE_EV_TOUCH && e->id == VIBE_TOUCH_DOWN) {
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (x < 10 || x >= 332 || y < SONG_Y(0) || y >= SONG_Y(SONG_VIS)) return 0;
    int r = song_top + (y - SONG_Y(0)) / 21;
    if (r > n) return 1;
    if (r == song_cur && r < n && x >= SONG_MX(0) - 8 && x < SONG_MX(7) + 8) {     /* a mute dot of the selected row */
      RP.song[r].mutes ^= (uint8_t)(1u << ((x - SONG_MX(0) + 8) / 16));
      rp_edit_touch_global();
    }
    song_cur = r;
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (!e->down) return e->id <= VB_F6;
  switch (e->id) {
  case VB_F1:
    RP.song_mode = !RP.song_mode; rp_edit_touch_global();
    rpui_toast(RP.song_mode ? "PLAY RUNS THE SONG" : "PLAY LOOPS THE PATTERN");
    return 1;
  case VB_F2: RP.song_loop = !RP.song_loop; rp_edit_touch_global(); return 1;
  case VB_F3: song_new_row(n ? song_cur + 1 : 0); return 1;
  case VB_F4: {                                                 /* R05: asks first, UNDO after */
    char b[24];
    if (rpui_undo_take(RPUI_ACT_SONG_DELETE)) return 1;
    if (!w) return 1;
    cat(cat2(cat(b, "DELETE ROW "), song_cur + 1), "?");
    if (!rpui_confirm(RPUI_ACT_SONG_DELETE, b)) return 1;
    rpui_undo_save(RPUI_ACT_SONG_DELETE, RPUI_UNDO_SONG, 0);
    rp_edit_song_delete(song_cur); rp_edit_touch_global(); if (song_cur > 0 && song_cur >= song_rows()) song_cur--;
    rpui_toast("ROW DELETED. AGAIN = UNDO");
    return 1; }
  case VB_F5:
    if (w) {                                                    /* one END at most */
      int was = w->flags & 1;
      for (int i = 0; i < n; i++) RP.song[i].flags &= (uint8_t)~1u;
      if (!was) w->flags |= 1;
      rp_edit_touch_global();
    }
    return 1;
  case VB_F6: case VB_DATA_PUSH: case VB_ENTER:
    if (!w) return 1;
    if (!RP.song_mode) { RP.song_mode = 1; rp_edit_touch_global(); }
    rp_send(RP_CMD_SONG_ROW, 0, song_cur, 0, 0.0f);
    rpui_toast("SONG GOES TO THIS ROW");
    return 1;
  default: return 0;
  }
}

int rpui_seq_follow(int v) { if (v >= 0) follow = v ? 1 : 0; return follow; }

/* FOCUS pressed one of this page's things (R03): the same as a tap on it */
static void seq_focus(int item)
{
  int tab = UI.tab[RPP_SEQ];
  if (item >= F_STEP && item < F_STEP + RP_STEPS) {
    move_cursor(item - F_STEP - cur);
    if (tab == T_GRID) { if (latched) UI.held_step = cur; toggle_step(cur); }
  } else if (item >= F_ROW && item < F_ROW + 4) {
    move_cursor((item - F_ROW) * 16 - cur); UI.seq_page = clampi(item - F_ROW, 0, 3); follow = 0;
  } else if (item >= F_TRACK && item < F_TRACK + RP_TRACKS) rpui_set_track(item - F_TRACK);
  else if (item >= F_PAT && item < F_PAT + 16) pattern_cell(item - F_PAT);
  else if (item >= F_MUTE && item < F_MUTE + RP_TRACKS) toggle_mute(item - F_MUTE, UI.shift);
  else if (item >= F_SONG && item < F_SONG + SONG_VIS) { if (song_top + item - F_SONG <= song_rows()) song_cur = song_top + item - F_SONG; }
  else if (item >= F_SDOT && item < F_SDOT + RP_TRACKS && song_cur < song_rows()) {
    RP.song[song_cur].mutes ^= (uint8_t)(1u << (item - F_SDOT)); rp_edit_touch_global();
  }
  else if (item >= F_PROJ && tab == T_PROJ) rpui_proj_focus(item - F_PROJ);
}

static int seq_event(const vibe_event *e)
{
  int tab = UI.tab[RPP_SEQ];
  /* a trig pad that went down on GRID / STEP comes up there, whatever tab is open by now */
  if (e->type == VIBE_EV_PAD && !e->down && e->id < 16 && ((pad_held >> e->id) & 1)) return ev_trig_pad(e);
  if (tab == T_GRID || tab == T_STEP) return ev_grid_step(e, tab);
  if (tab == T_PAT) return ev_pattern(e);
  if (tab == T_PROJ) return rpui_proj_event(e);
  return ev_song(e);
}

/* ---- the pad lights ------------------------------------------------------------------------------------------- */
static void seq_pads(void)
{
  int tab = UI.tab[RPP_SEQ], t = UI.track;
  if (tab == T_PROJ) rpui_proj_pads();
  else if (tab == T_GRID || tab == T_STEP) {
    int len = track_len(t);
    for (int i = 0; i < 16; i++) {
      int s = UI.seq_page * 16 + i;
      const rp_step *st = step_at(s);
      uint32_t c = RPC_TRACK[t]; float lv = s < len ? 0.04f : 0.0f;
      if (st->flags & RP_ST_TRIG) lv = rp_edit_step_has_locks(t, s) ? 0.85f : 0.6f;
      else if (st->flags & RP_ST_LOCK) { c = RPC_LOCK; lv = 0.45f; }
      if ((st->flags & RP_ST_TRIG) && rp_edit_step_has_locks(t, s)) c = vg_mix(c, RPC_LOCK, 0.5f);
      if (s == cur && lv < 0.2f) { c = RPC_CREAM; lv = 0.2f; }
      if (s == UI.held_step) { c = RPC_LOCK; lv = 1.0f; }
      if (s == ST.step[t]) { c = RPC_WHITE; lv = 1.0f; }                      /* the playhead runs across */
      vibe_led_pad(i, c, lv);
    }
  } else if (tab == T_PAT && !mute_mode) {
    for (int i = 0; i < 16; i++) {
      int p = bank * 16 + i;
      if (p == ST.pattern) vibe_led_pad(i, RPC_WHITE, 1.0f);
      else if (p == ST.cued) vibe_led_pad(i, RPC_LOCK, cue_pulse());
      else vibe_led_pad(i, RPC_PANEL_HI, RP.pat[p].used ? 0.4f : 0.0f);
    }
  } else if (tab == T_PAT) {
    for (int i = 0; i < 8; i++) {
      if ((RP.solo >> i) & 1) vibe_led_pad(i, RPC_WHITE, 1.0f);
      else vibe_led_pad(i, RPC_TRACK[i], rp_track_muted(i) ? 0.06f : 0.35f + 0.65f * rpui_glow(i));   /* calm (R02) */
      vibe_led_pad(8 + i, RPC_TRACK[i], i == t ? 1.0f : 0.15f);
    }
  } else {
    int n = song_rows();
    for (int i = 0; i < 8; i++) {
      int m = song_cur < n ? (RP.song[song_cur].mutes >> i) & 1 : 1;
      vibe_led_pad(i, RPC_TRACK[i], m ? 0.06f : 0.8f);
      int r = song_top + i;
      if (i >= SONG_VIS || r > n) vibe_led_pad(8 + i, 0, 0.0f);   /* 14-16: no row on the screen, dark (and inert) */
      else if (r == song_cur) vibe_led_pad(8 + i, RPC_WHITE, 1.0f);
      else vibe_led_pad(8 + i, r == ST.song_row ? RPC_ORANGE : RPC_PANEL_HI, r == n ? 0.08f : (r == ST.song_row ? 0.8f : 0.3f));
    }
  }
}

/* HOME (R08): one overview per tab, the VIBE Box's way first (no pads, no ENTER, no < > there). 11 rows at most:
   vg_controls then keeps one wide column. */
#define SF_ROW "SHIFT / FOCUS", "tap SHIFT = latched;  hold DATA pressed 0.6 s"
static const char *const HELP_GRID[] = {
  "A / B", "cursor step / its note (SHIFT: rotate / octave)",
  "DATA / PUSH", "pattern (cued) / the cursor step on-off",
  "ENCODER 1-4", "FOLD CENTER FM DECAY; step latched: its LOCKS",
  "F1 LOCK", "latch the cursor step: A walks it, 1-4 lock it",
  "LET GO", "F1 again, F6 RELEASE or RETURN (locks stay)",
  "F2 FILL", "while held  (SHIFT + F2: stays on)",
  "F3 F4 F5", "COPY / PASTE / CLEAR the track  (SHIFT: pattern)",
  "SURE? / UNDO", "PASTE, CLEAR: press twice; once more = UNDO",
  "F6 / SHIFT+F1", "next track (SHIFT: back) / FOLLOW the playhead",
  "TOUCH / PADS", "a step = on/off; hold a pad + 1-4 = lock it",
  SF_ROW,
};
static const char *const HELP_STEP[] = {
  "A / B", "the step / its note (SHIFT: octave)",
  "DATA / PUSH", "pattern (cued) / the step on-off",
  "1-4  ROW 1", "NOTE VEL LEN MICRO  (SHIFT: coarse)",
  "1-4  ROW 2", "COND RETRIG SLIDE ACCENT",
  "F1 LOCK", "latch the step; lock it on GRID or a sound page",
  "F2 PREVIEW", "hear the step with its locks",
  "F3 NO LOCK", "clear its locks: twice (SURE?), then UNDO",
  "F4 TYPE", "note trig > lock trig > off",
  "F5 / F6", "ROW 1>2 flips the encoder rows / STEP+ next",
  "TOUCH", "tap the strip = that step",
  SF_ROW,
};
static const char *const HELP_PAT[] = {
  "DATA", "the pattern (AT END or AT ONCE, as F2 says)",
  "A / B", "track / browse sounds  (MUTES: PUSH mute, SHIFT solo)",
  "ENCODER 1-4", "LENGTH SCALE SWING TEMPO  (SHIFT: coarse)",
  "F1 BANK", "next bank A-D  (SHIFT: back)",
  "F2", "AT END / AT ONCE: when a new pattern takes over",
  "F3 MUTES", "the cells: mutes 1-8 (SHIFT solo), tracks 9-16",
  "F4 CLICK", "metronome on / off",
  "F5 BPM/PAT", "each pattern keeps its own tempo",
  "F6 TRK LEN", "each track its own length + scale (SHIFT: master)",
  "TOUCH / PADS", "a cell; a mute dot (SHIFT: solo)",
  SF_ROW,
};
static const char *const HELP_SONG[] = {
  "DATA / ENC 4", "the row",
  "PUSH / F6 GO", "the song jumps to this row",
  "ENCODER 1-3", "PATTERN (SHIFT: by bank), REPEATS, MUTES",
  "A / B", "the track for MUTES (the bold number) / browse",
  "F1 SONG", "PLAY runs the song / loops the pattern",
  "F2 LOOP", "the song starts over at its end",
  "F3 INSERT", "a new row after the cursor",
  "F4 DELETE", "the row: twice (SURE?), then UNDO",
  "F5 END", "the song ends after this row",
  "TOUCH / PADS", "a row; a dot = mute (pads 1-8; 9-13 = the 5 rows)",
  SF_ROW,
};
static int seq_help(const char *const **rows)
{
  static const char *const *const H[4] = { HELP_GRID, HELP_STEP, HELP_PAT, HELP_SONG };
  static const int N[4] = { sizeof HELP_GRID / sizeof HELP_GRID[0] / 2, sizeof HELP_STEP / sizeof HELP_STEP[0] / 2,
                            sizeof HELP_PAT / sizeof HELP_PAT[0] / 2, sizeof HELP_SONG / sizeof HELP_SONG[0] / 2 };
  int t = UI.tab[RPP_SEQ];
  if (t == T_PROJ) return rpui_proj_help(rows);
  t &= 3;
  *rows = H[t];
  return N[t];
}

const rp_page RP_PG_SEQ = { "SEQ", TABS, T_COUNT, seq_enter, seq_draw, seq_event, seq_pads, HELP_GRID, (int)(sizeof HELP_GRID / sizeof HELP_GRID[0] / 2),
                            seq_help, seq_focus };
