/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_ui.h: THE UI CONTRACT. Palette, layout, shared UI state, widgets and the page interface.
 * rp_ui.c (UI-CORE) implements everything declared here except the pages marked UI-SEQ.
 * Do not edit from a page task – notes/<module>-contract.md instead. Every UI function used by more than one file is
 * declared here, never by a local prototype. All of it is control flow ([C]).
 *
 * LOOK: a Buchla panel. The red panel itself (deep red, cream lettering, thin cream rules), banana-jack colour coding,
 * blue / red / orange / yellow / green / white slider caps as on the Music Easel. Flat, silk-screened, no gradients.
 */
#ifndef RP_UI_H
#define RP_UI_H
#include "rp.h"
#include "vibe_gfx.h"

/* ---- palette (0xRRGGBB) ---- */
#define RPC_BG        0x1A0706   /* the display's ground: almost black, warm */
#define RPC_PANEL     0xB3221B   /* THE red panel */
#define RPC_PANEL_HI  0xD8362C
#define RPC_PANEL_DK  0x6E130F
#define RPC_CELL      0x2B0F0D   /* a recessed cell on the dark ground */
#define RPC_CREAM     0xF3E9D2   /* silk-screen lettering */
#define RPC_DIM       0xA8887C   /* secondary lettering */
#define RPC_SILVER    0xC9CCD0   /* aluminium (200 series) */
#define RPC_BLACK     0x000000   /* pure black: a slot on the red panel then reads 3.16 : 1 (review R12) */
#define RPC_BLUE      0x2F6FDB   /* Buchla blue: control voltages */
#define RPC_ORANGE    0xF28A1C   /* pulses */
#define RPC_YELLOW    0xF4C61A
#define RPC_GREEN     0x41A85C
#define RPC_VIOLET    0x8C52D2
#define RPC_WHITE     0xFFFFFF
#define RPC_LOCK      0xF4C61A   /* a parameter-locked value */
extern const uint32_t RPC_TRACK[RP_TRACKS];   /* one cap colour per track: blue red orange yellow green violet white silver */

/* ---- layout (480 x 320), the house layout so touch works by itself ---- */
#define RPL_HEAD_H    40         /* header: y 0..39 */
#define RPL_TAB_Y     41         /* tab row: y 41..67 */
#define RPL_TAB_H     26
#define RPL_BODY_Y    70         /* free body: y 70..199 */
#define RPL_LEG_Y     200        /* the key legend strip: y 200..215 – what A / B / DATA / DATA push do HERE, the SHIFT chip,
                                    the toasts (review R06 / R04 / R09). The same place on every page. */
#define RPL_LEG_H     16
#define RPL_COL_X(i)  (10 + (i) * 115)   /* four value columns, 115 px each, x 10..470 */
#define RPL_COL_W     115
#define RPL_VAL_Y     217        /* the four values' cells: y 217..278 */
#define RPL_VAL_H     62
#define RPL_SOFT_Y    282        /* soft keys: y 282..319, six fields of 80 px */

/* ---- pages ---- */
enum rp_page_id { RPP_PLAY, RPP_SOUND, RPP_GATE, RPP_MATRIX, RPP_KEYS, RPP_FX, RPP_SEQ, RPP_PROJECT, RPP_COUNT };
/*   RETURN = PLAY (the start page)   K1 SOUND   K2 GATE (LPG + ENV)   K3 MATRIX (sources + router)   K4 KEYS (Easel keyboard / ARP)
     K5 FX (SPRING, LEVELER, MIXER)   K6 SEQ (GRID, STEP, PATTERN, SONG)
     PROJECT (no K key; ADR 0028): the PROJECT chip in the legend strip on every page, SHIFT + REC, MENU. BACK returns. */
typedef struct {
  const char *name;                        /* in the header */
  const char *const *tabs; int ntabs;      /* the tab row (0 = none) */
  void (*enter)(void);                     /* the page opens (may be 0) */
  void (*draw)(void);                      /* body + the four values + soft keys. The core has drawn bg + header + tabs. */
  int  (*event)(const vibe_event *e);      /* 1 = taken. Called after the core's global handling (see rp_ui.c). */
  void (*pads)(void);                      /* set all 16 pad lights for this page (0 = the core's default: tracks + mutes) */
  const char *const *help; int nhelp;      /* HOME: name / what pairs for vg_controls */
  /* optional (0 = none; positional initialisers may leave them out): */
  int  (*help_tab)(const char *const **rows);   /* HOME for the open tab: rows + count (overrides help / nhelp) */
  void (*focus)(int item);                 /* FOCUS pressed / changed one of the page's own items (rpui_focus_item) */
} rp_page;
extern const rp_page RP_PG_PLAY, RP_PG_SOUND, RP_PG_GATE, RP_PG_KEYS, RP_PG_FX;   /* UI-CORE: rp_ui_pages.c */
extern const rp_page RP_PG_MATRIX, RP_PG_SEQ;                                      /* UI-SEQ:  rp_ui_matrix.c, rp_ui_seq.c */
extern const rp_page RP_PG_PROJECT;                                                /* rp_ui_proj.c (ADR 0028) */

/* ---- shared UI state (control flow) ---- */
typedef struct {
  int page;            /* enum rp_page_id */
  int tab[RPP_COUNT];  /* each page's open tab */
  int track;           /* selected track 0..7 */
  int shift;           /* SHIFT in force: held OR latched (a tap on SHIFT, the SHIFT chip) – pages only read this */
  int shift_latched;   /* SHIFT latched (review R04: no function needs two controls held at once) */
  int cue_now;         /* SEQ PATTERN's mode: 1 = DATA / pads change the pattern at once, 0 = at the pattern's end */
  int held_step;       /* SEQ: the step held on the pads / chosen for editing, -1 = none: the four values then edit its parameter LOCKS */
  int help;            /* HOME overview open */
  int seq_page;        /* SEQ: which 16 steps the pads show, 0..3 */
  unsigned frame;      /* counts draws (blinking) */
} rp_ui_state;
extern rp_ui_state UI;

/* ---- core services (rp_ui.c) ---- */
void rpui_goto(int page);                              /* open a page (calls enter) */
void rpui_set_tab(int tab);
void rpui_set_track(int track);
void rpui_toast(const char *text);                     /* a short message in the legend strip for 2.2 s – never the only trace */
/* the value of a track parameter as shown: the held step's lock if there is one, else the sound's value */
float rpui_param_get(int param, int *locked);
/* turn a track parameter by encoder detents: writes a LOCK when UI.held_step >= 0, else the sound (RP) + marks dirty.
   Stepped parameters move one choice per detent, continuous ones 1/100 (SHIFT: 1/400). */
void rpui_param_turn(int param, float detents);
void rpui_fx_turn(int fx, float detents);              /* the same for RP.fx[] */
unsigned rpui_ms(void);                                /* milliseconds of AUDIO time (vibe_frames): toast + blink, not the frame rate */
int   rpui_blink(void);                                /* 1 / 0 at 1.25 Hz (audio time) – the one blink: a cued pattern (CALM: steady 1) */
/* ---- calm motion (review R02, NFR-A11Y-003 / -010). EVERY lamp, glow, pad brightness or mascot mood that follows the
   sound goes through these; true meters (bars, a needle) may follow faster. Time comes from rpui_ms(), never frames. ---- */
typedef struct { float x, y; unsigned t, t_turn, t_sw; int dir, init, on; } rpui_level;   /* zero = fresh */
/* level -> display: a one-pole (attack 180 ms, release 350 ms) whose output may turn round (rise <-> fall) only
   300 ms after its last turn and only by more than a small hysteresis: turns 300 ms apart = < 2 bright-dark cycles a second,
   whatever the music does. Call once per draw per state (a second call in the same ms changes nothing). */
float rpui_calm(rpui_level *s, float level);
/* a lamp / mood: rpui_calm in MOTION FULL; in MOTION CALM a steady 0 or `on_level`: it lights at most once a second
   and goes dark only after 1.5 s of quiet */
float rpui_lamp(rpui_level *s, float level, float on_level);
/* the mascot's mouth: rpui_lamp, scaled so that a smoothed level of `full_at` is the full gape (mood 1). In MOTION CALM the
   pose is still: shut, or the full gape while there is sound. */
#define RPUI_GAPE_PANEL  0.50f   /* the page panel: loud playing smooths to about 0.6 (measured, notes/art.md), so loud notes reach the full gape */
#define RPUI_GAPE_HEADER 0.25f   /* the header follows the master peak, which smooths to about 0.3 in the demo (measured, notes/art.md) */
float rpui_mouth(rpui_level *s, float level, float full_at);
float rpui_glow(int track);                            /* ST.glow[track] as every lamp / pad shows it (rpui_lamp, one state a track) */
int   rpui_motion_calm(void);                          /* RP.keys.motion == RP_MOTION_CALM */
void  rpui_motion_toggle(void);                        /* FULL <-> CALM, saved with the project, toast "MOTION: CALM / FULL" */
int   rpui_steps(int slot, float turn);                /* whole detents out of fractional encoder turns; slot 0..7 keeps the remainder */
void  rpui_trig(int down);                             /* play / release the selected track at its last note (the TRIG / STRIKE key) */
void  rpui_fill(int on);                               /* FILL held – through the core, so it is let go when the page changes */
void  rpui_fill_latch(void);                           /* SHIFT + FILL: FILL stays on (across pages) until SHIFT + FILL again (R04) */
int   rpui_fill_latched(void);
void  rpui_mute_toggle(int track);                     /* RP.mute bit + toast */
char *rpui_app(char *d, const char *s);                /* append s at d, returns the new end (d's terminator) */
/* the pages' bits of RP.view (rp_ui.c saves / restores them): v >= 0 sets, v < 0 only asks; both return the value */
int   rpui_seq_follow(int v);                          /* UI-SEQ: FOLLOW 0 / 1 */
int   rpui_matrix_window(int v);                       /* UI-SEQ: the router's pad window, row * 8 + column (0..4 each) */

/* ---- the legend strip (R06): what A / B / DATA / DATA push do on this page, drawn by the core after the page in
   the strip at RPL_LEG_Y. A page calls it from draw() when a meaning differs from the global one (0 = the global:
   A TRACK, B SOUND, DATA PATTERN, push: none). The page knows UI.shift and passes the SHIFT meanings while it is on. ---- */
void  rpui_legend(const char *a, const char *b, const char *data, const char *push);
/* ---- FOCUS for the page's own things (R03): a step, a pattern cell, a jack … Registers vf_button(RPUI_FO_PAGE + item)
   only while FOCUS is on (so a plain tap stays the page's touch handling); a press arrives at page->focus(item). ---- */
#define RPUI_FO_PAGE 1000
void  rpui_focus_item(int item, int x, int y, int w, int h);
/* ---- confirm before destroy + one level of UNDO (R05, NFR-A11Y-012). The first press of a destructive key ARMS it
   (rpui_confirm returns 0, the caption reads SURE?, the question is toasted); the same key again within 3 s returns 1:
   do it. Anything else (another button, an encoder, a pad, a tap) disarms. Before doing it call rpui_undo_save: the key
   then reads UNDO until anything else is done, and pressing it puts the snapshot back (rpui_undo_take returns 1). ---- */
enum { RPUI_ACT_NONE, RPUI_ACT_TRACK_CLEAR, RPUI_ACT_TRACK_PASTE, RPUI_ACT_PAT_CLEAR, RPUI_ACT_PAT_PASTE, RPUI_ACT_STEP_PASTE,
       RPUI_ACT_STEP_NOLOCK, RPUI_ACT_SONG_DELETE, RPUI_ACT_ROUTE_CLEAR, RPUI_ACT_ROUTES_CLEAR, RPUI_ACT_SOUND_INIT };
enum { RPUI_UNDO_TRACK, RPUI_UNDO_PATTERN, RPUI_UNDO_SONG, RPUI_UNDO_ROUTES };   /* what a snapshot holds */
int   rpui_confirm(int act, const char *question);     /* 1 = confirmed: do it now */
int   rpui_armed(int act);                             /* 1 while armed (the key is lit and reads SURE?) */
const char *rpui_cap(int act, const char *cap);        /* the key's caption: SURE? / UNDO / cap */
void  rpui_undo_save(int act, int kind, int track);    /* snapshot of the open pattern's track / pattern / the song / routes */
int   rpui_undo_take(int act);                         /* this key offers UNDO: restore + 1; else 0 */
void  rpui_shift_latch(int on);                        /* on < 0: toggle */
/* ---- B BROWSES the factory pool (polish 2026-12-16): each detent loads the next sound into the track (heard at once);
   the sound from before the first detent is kept per track, and the UNDO SOUND chip in the legend strip (tap, or FOCUS
   press) puts it back bit for bit – as long as the browsed sound is untouched and the pattern the same. ---- */
int   rpui_sound_browsing(int track);                  /* 1 = a browse of this track can be undone (the chip shows) */
int   rpui_sound_undo(void);                           /* the selected track: restore the sound from before browsing, 1 = done */
int   rpui_sound_edited(int track);                    /* 1 = not the factory sound of its name: the header says EDITED */
/* INIT SOUND (SOUND page F6, ADR 0028): the track's sound becomes the empty pattern's sound for that track – INIT, from
   data/factory/blank.txt – as one whole-word copy. The caller asks first (rpui_confirm) and keeps the UNDO (rpui_undo_save). */
void  rpui_sound_init(int track);

/* ---- WARNING + HOLD TO CONFIRM (rp_ui_hold.c, ADR 0028): the ONE way a project-wide destructive action is confirmed.
   A full-width warning over body, values and legend: the action's name, up to three plain lines (what is lost, what is
   kept, whether UNDO brings it back), CANCEL (F1, pad 1, the on-screen button, RETURN, ENTER / DATA pressed while the
   bar is empty – the first and default control) and the confirm control: HOLD it (F6, pad 16 or the on-screen button)
   for RPUI_HOLD_MS of audio time while a bar fills; letting go early resets it with nothing done. The same without a
   hold (NFR-A11Y-011; FOCUS cannot deliver a held ENTER: the SDK keeps a long ENTER for FOCUS on / off): turn DATA
   right until the bar is full (any speed), then press DATA, ENTER or F6. Anything else – another key, pad, encoder or
   a tap outside – closes it with nothing done; so does RPUI_HOLD_IDLE_MS without a touch. fire() runs exactly once. ---- */
#define RPUI_HOLD_MS      1500u    /* the owner's 1.5 s (ADR 0028), audio time (rpui_ms), never frames */
#define RPUI_HOLD_TURNS   12       /* DATA detents that fill the bar without a hold: deliberate, never fast (ADR 0028) */
#define RPUI_HOLD_IDLE_MS 60000u   /* a warning left alone a minute closes: no pressure before the hold starts */
typedef struct {
  const char *title;               /* capitals, names the action: "NEW PROJECT" */
  const char *line[3];             /* plain words: what is lost, what is kept, UNDO or "This cannot be undone" */
  const char *verb;                /* the confirm control's word, <= 7 characters: "ERASE", "LOAD", "REPLACE" */
  const char *done;                /* the result, <= 20 characters: "ERASED", "LOADED" */
  const char *after;               /* one line under the result: "THE SEQUENCER STOPPED. PLAY TO HEAR IT." */
  int  (*fire)(void);              /* does it: 0 = done; else a failure, put in words by fail() */
  const char *(*fail)(int r);
  int  undo;                       /* 1: the result offers UNDO (rp_proj_undo) on F6 / pad 16 / its button */
} rpui_hold_spec;
void rpui_hold_open(const rpui_hold_spec *spec);       /* the spec must outlive the warning (static) */
int  rpui_hold_active(void);                           /* 1 while the warning (or its result) is on the screen */
void rpui_hold_close(int cancelled);                   /* a page change: cancelled (toast) */
/* the core's hooks (rp_ui.c): draw over the page, take events first, light the pads */
void rpui_hold_draw(void);
int  rpui_hold_event(const vibe_event *e);             /* 1 = taken; 0 = pass on (notes; page keys after closing it) */
void rpui_hold_pads(void);
/* the bare state machine (tests): times in ms, sources 1 = key, 2 = pad, 3 = touch */
enum { RPUI_HS_CLOSED, RPUI_HS_WAIT, RPUI_HS_HOLD, RPUI_HS_READY, RPUI_HS_DONE, RPUI_HS_FAILED };
int  rpui_hold_state(void);
int  rpui_hold_fired(void);                            /* how many times fire() ran since boot */
float rpui_hold_progress(void);                        /* 0..1: the bar */

/* ---- the PROJECT section (rp_ui_proj.c, ADR 0028): a page of its own, on no K key. Opened from EVERY page by the
   PROJECT chip of the legend strip (tap or FOCUS), SHIFT + REC, or MENU; BACK (F1, RETURN) goes to the page it came from ---- */
void rpui_proj_open(void);
void rpui_proj_back(void);

/* ---- widgets (rp_ui.c). All draw with vg_*; those marked (F) also register FOCUS + vibe_led_ring where it applies ---- */
void rpw_panel(int x, int y, int w, int h, const char *title);          /* a red panel section with a cream rule + title */
void rpw_tabs_hit_test(int x, int y, int *tab);                         /* *tab = -1 or the tab at x / y of the open page */
/* the four values: draws column i (0..3) at RPL_VAL_Y: abbr on top, a slider-cap bar, the value text. (F) */
void rpw_value(int col, const char *label, const char *text, float v01, int bipolar, uint32_t color, int locked);
void rpw_param(int col, int param);                                     /* rpw_value for a track parameter (uses rpui_param_get, rp_param_format) (F) */
void rpw_fx(int col, int fx);                                           /* … for an fx parameter (F) */
void rpw_empty(int col);                                                /* an unused column */
/* the six soft keys: captions (<= 7 chars, "" or "-" = a dead key, drawn as a dim dash) + which are lit; calls vibe_label for F1-F6 and registers vf_key */
void rpw_softkeys(const char *const cap[6], unsigned lit_mask);
/* a vertical Easel-style slider (cap colour), value 0..1, with an optional label under it */
void rpw_slider(int x, int y, int w, int h, float v01, uint32_t cap, const char *label, int selected);
void rpw_led(int x, int y, int r, uint32_t color, float level);          /* a lamp, 0..1 */
void rpw_jack(int x, int y, uint32_t color, int plugged);                /* a banana jack (matrix nodes) */
void rpw_meter(int x, int y, int w, int h, float v01, uint32_t color);   /* a horizontal bar meter */
/* the mascot: the opossum with its mouth wide open. mood 0 = idle, 1 = shrieking (driven by sound level); size in px (h) */
void rpw_possum(int x, int y, int h, float mood);

#endif
