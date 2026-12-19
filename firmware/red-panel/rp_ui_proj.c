/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_ui_proj.c: the PROJECT tab of SEQ (ADR 0028). The owner calls the project "the song".
 *
 * What it models: the project menu of an Elektron box (a flow, not a skin): SAVE to the project's slot, SAVE AS a slot
 * under a name, LOAD a slot (or the factory demo), NEW (a blank project), and two big clears – plus UNDO of the last of
 * these. The working project is what plays and what the autosave keeps; slots are copies saved on purpose.
 *
 * Three views, one tab:
 *   MENU    left: the project – its name, its slot, SAVED / UNSAVED (a word and a mark); right: the seven actions as a
 *           list (DATA walks it, DATA pressed / ENTER / a tap / pads 1-7 / FOCUS open it); the soft keys are the same
 *           actions (F1 SAVE · F2 SAVE AS · F3 LOAD · F4 NEW · F5 CLR PAT, SHIFT + F5 CLR TRK · F6 UNDO).
 *   SAVE AS the seven slots, the name (12 characters) and a keyboard of its characters. Encoders 1-3 = SLOT, POSITION,
 *           LETTER (DATA = LETTER, A = POSITION); touch: a slot, a character box, a key; pads: 1-7 slot, 9/10 position,
 *           11/12 letter, 13 delete, 16 save. A slot that holds another project is replaced only through the warning.
 *   LOAD    the seven slots (name, patterns in use, EMPTY / DAMAGED) and FACTORY DEMO. Unsaved changes: the warning.
 * Every destructive step goes through the one warning + hold panel (rp_ui_hold.c). The texts here are the plain words of
 * the warnings: exactly what is erased and what is kept.
 */
#include "rp_ui.h"

enum { M_MENU, M_SAVEAS, M_LOAD };
enum { I_SAVE, I_SAVEAS, I_LOAD, I_NEW, I_CLRPAT, I_CLRTRK, I_UNDO, I_COUNT };
static const char *const ITEM[I_COUNT] = { "SAVE", "SAVE AS...", "LOAD...", "NEW PROJECT...", "CLEAR ALL PATTERNS...",
                                           "CLEAR ALL TRACKS...", "UNDO" };
static const char *const ITEM_KEY[I_COUNT] = { "F1", "F2", "F3", "F4", "F5", "SH+F5", "F6" };
/* the name editor's characters: the display font has them all; nothing else can be typed */
static const char CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";
#define NCHARS ((int)sizeof CHARS - 1)
#define FO 300                       /* rp_ui_seq.c hands FOCUS items >= 300 to rpui_proj_focus */
enum { FO_ITEM = 0, FO_SLOT = 10, FO_BOX = 20, FO_KEY = 40, FO_ROW = 90 };

static int  mode, item, slot_sel = 1, load_sel = 1, pos, slots_stale = 1;
static char nm[RP_NAME_LEN + 1];
static int  sstate[RP_SLOTS + 1], spats[RP_SLOTS + 1];
static char sname[RP_SLOTS + 1][RP_NAME_LEN + 1];
static float acc[8];

static char *cat(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *cati(char *d, int v) { char b[16]; vg_itoa(v, b); return cat(d, b); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int detents(int i, float v) { acc[i & 7] += v; int n = (int)acc[i & 7]; acc[i & 7] -= (float)n; return n; }

static void refresh_slots(void)
{
  for (int k = 1; k <= RP_SLOTS; k++) { sname[k][0] = 0; spats[k] = 0; sstate[k] = rp_store_slot_info(k, sname[k], &spats[k]); }
  slots_stale = 0;
}
static const char *shown_name(const char *n) { return n && n[0] ? n : "NO NAME"; }
static int name_len(void) { int n = 0; while (n < RP_NAME_LEN && nm[n]) n++; return n; }

void rpui_proj_open(void) { rpui_goto(RPP_SEQ); rpui_set_tab(4); mode = M_MENU; slots_stale = 1; }
void rpui_proj_enter(void) { mode = M_MENU; slots_stale = 1; }

/* ---- the warnings (texts) ------------------------------------------------------------------------------------------- */
static const char *after_stop = "THE SEQUENCER STOPPED. PRESS PLAY TO HEAR IT.";
static char t_title[40], t_line[3][72], t_done[24];
static int  pend_slot;                 /* the slot a LOAD / REPLACE warning is about */

static const char *fail_load(int r)
{
  return r == RP_SLOT_NEWER ? "THE SLOT WAS SAVED BY A NEWER FIRMWARE."
       : r == RP_SLOT_EMPTY ? "THE SLOT IS EMPTY."
       : "THE SLOT IS DAMAGED: A FILE FAILED ITS CHECK.";
}
static const char *fail_save(int r) { (void)r; return "THE STORE IS FULL. THE SLOT IS AS IT WAS."; }

static int do_new(void) { return rp_proj_new(); }
static int do_clrpat(void) { return rp_proj_clear_patterns(); }
static int do_clrtrk(void) { return rp_proj_clear_tracks(); }
static int do_load(void) { slots_stale = 1; mode = M_MENU; return pend_slot ? rp_proj_load(pend_slot) : rp_proj_load_factory(); }
static int do_replace(void)
{
  int r = rp_proj_save_as(pend_slot, nm);
  slots_stale = 1;
  if (!r) mode = M_MENU;
  return r;
}

static const rpui_hold_spec SPEC_NEW = { "NEW PROJECT", {
    "Erased: all 64 patterns, every kit, the song.",
    "Kept: effects, keyboard, MOTION and your saved slots.",
    "The sequencer stops. UNDO in PROJECT brings it back." },
  "ERASE", "NEW PROJECT READY", "THE SEQUENCER STOPPED. EVERY PATTERN IS EMPTY.", do_new, 0, 1 };
static const rpui_hold_spec SPEC_CLRPAT = { "CLEAR ALL PATTERNS", {
    "Erased: every trig and lock in all 64 patterns, and the song.",
    "Kept: every sound (kit), lengths, tempos, effects, slots.",
    "The sequencer stops. UNDO in PROJECT brings it back." },
  "ERASE", "ALL PATTERNS CLEARED", "THE SEQUENCER STOPPED. THE SOUNDS ARE STILL THERE.", do_clrpat, 0, 1 };
static const rpui_hold_spec SPEC_CLRTRK = { "CLEAR ALL TRACKS", {
    "All 64 patterns: every track's sound goes back to the blank kit.",
    "Kept: every trig and lock, the song, tempos, effects, slots.",
    "The sequencer stops. UNDO in PROJECT brings the sounds back." },
  "RESET", "ALL TRACKS RESET", "THE SEQUENCER STOPPED. THE NOTES ARE STILL THERE.", do_clrtrk, 0, 1 };
static rpui_hold_spec spec_load = { t_title, { t_line[0], t_line[1], t_line[2] }, "LOAD", t_done, 0, do_load, fail_load, 1 };
static rpui_hold_spec spec_replace = { t_title, { t_line[0], t_line[1], t_line[2] }, "REPLACE", t_done,
  "WHAT PLAYS NOW BELONGS TO THIS SLOT.", do_replace, fail_save, 0 };

static void warn_load(int slot)
{
  char *d;
  pend_slot = slot;
  if (slot) { d = cat(cati(cat(t_title, "LOAD SLOT "), slot), ": "); cat(d, shown_name(sname[slot])); }
  else cat(t_title, "LOAD THE FACTORY DEMO");
  cat(t_line[0], "Your project has unsaved changes. Loading replaces it.");
  cat(t_line[1], "Your saved slots stay as they are.");
  cat(t_line[2], "The sequencer stops. UNDO in PROJECT brings it back.");
  if (slot) cati(cat(t_done, "LOADED: SLOT "), slot); else cat(t_done, "FACTORY DEMO LOADED");
  spec_load.after = after_stop;
  rpui_hold_open(&spec_load);
}

static void warn_replace(int slot)
{
  char *d;
  pend_slot = slot;
  d = cat(cati(cat(t_title, "REPLACE SLOT "), slot), ": "); cat(d, shown_name(sname[slot]));
  d = cat(cati(cat(t_line[0], "Slot "), slot), " holds "); cat(cat(d, shown_name(sname[slot])), ", saved before.");
  d = cat(t_line[1], "It is replaced by what plays now, named "); cat(cat(d, shown_name(nm)), ".");
  cat(t_line[2], "The old copy is gone for good: this cannot be undone.");
  cati(cat(t_done, "SAVED: SLOT "), slot);
  rpui_hold_open(&spec_replace);
}

/* ---- the actions -------------------------------------------------------------------------------------------------- */
static void toast_saved(int slot)
{
  char b[40], *d = cat(cati(cat(b, "SAVED: SLOT "), slot), " ");
  cat(d, shown_name(rp_store_proj_name()));
  rpui_toast(b);
}

static void open_saveas(void)
{
  int cur = rp_store_proj_slot();
  if (slots_stale) refresh_slots();
  slot_sel = cur;
  if (slot_sel < 1) { slot_sel = 1; for (int k = RP_SLOTS; k >= 1; k--) if (sstate[k] == RP_SLOT_EMPTY) slot_sel = k; }
  memset(nm, 0, sizeof nm);
  for (int i = 0; i < RP_NAME_LEN && rp_store_proj_name()[i]; i++) nm[i] = rp_store_proj_name()[i];
  pos = clampi(name_len(), 0, RP_NAME_LEN - 1);
  mode = M_SAVEAS;
}

static void do_item(int i)
{
  switch (i) {
  case I_SAVE: {
    int s = rp_store_proj_slot();
    if (s < 1) { open_saveas(); rpui_toast("NO SLOT YET: CHOOSE ONE"); return; }
    if (rp_proj_save() != 0) { rpui_toast("STORE FULL: NOT SAVED"); return; }
    slots_stale = 1; toast_saved(s);
    return; }
  case I_SAVEAS: open_saveas(); return;
  case I_LOAD: if (slots_stale) refresh_slots(); load_sel = rp_store_proj_slot() > 0 ? rp_store_proj_slot() : 1; mode = M_LOAD; return;
  case I_NEW: rpui_hold_open(&SPEC_NEW); return;
  case I_CLRPAT: rpui_hold_open(&SPEC_CLRPAT); return;
  case I_CLRTRK: rpui_hold_open(&SPEC_CLRTRK); return;
  default:
    if (!rp_proj_undo_what()) { rpui_toast("NOTHING TO UNDO"); return; }
    rp_proj_undo();
    rpui_toast(rp_proj_undo_redo() ? "UNDONE: AS BEFORE" : "REDONE");
    return;
  }
}

static void save_now(void)
{
  if (slots_stale) refresh_slots();
  if (sstate[slot_sel] != RP_SLOT_EMPTY && slot_sel != rp_store_proj_slot()) { warn_replace(slot_sel); return; }
  if (rp_proj_save_as(slot_sel, nm) != 0) { slots_stale = 1; rpui_toast("STORE FULL: NOT SAVED"); return; }
  slots_stale = 1; mode = M_MENU; toast_saved(slot_sel);
}

static void load_now(void)
{
  char b[32];
  if (load_sel > RP_SLOTS) { if (rp_store_proj_changed()) warn_load(0); else { rp_proj_load_factory(); mode = M_MENU; rpui_toast("FACTORY DEMO LOADED"); } return; }
  if (slots_stale) refresh_slots();
  if (sstate[load_sel] != RP_SLOT_USED) {
    cat(cati(cat(b, "SLOT "), load_sel), sstate[load_sel] == RP_SLOT_EMPTY ? " IS EMPTY" : sstate[load_sel] == RP_SLOT_NEWER ? ": NEWER FIRMWARE" : " IS DAMAGED");
    rpui_toast(b); return;
  }
  if (rp_store_proj_changed()) { warn_load(load_sel); return; }
  int r = rp_proj_load(load_sel);
  if (r) { rpui_toast(r == RP_SLOT_NEWER ? "NEWER FIRMWARE: NOT LOADED" : "DAMAGED: NOT LOADED"); slots_stale = 1; return; }
  mode = M_MENU;
  cati(cat(b, "LOADED: SLOT "), load_sel); rpui_toast(b);
}

/* the name editor */
static int char_index(char c) { for (int i = 0; i < NCHARS; i++) if (CHARS[i] == c) return i; return NCHARS - 2; }   /* (0 = a space) */
static void put_char(int at, char c)
{
  int n = name_len();
  if (at > n) at = n;                       /* no holes: a character goes after the last one at most */
  if (at >= RP_NAME_LEN) return;
  nm[at] = c;
}
static void turn_letter(int d)
{
  if (!d) return;
  int n = name_len(), at = pos > n ? n : pos;
  char c = at < n ? nm[at] : ' ';
  int i = ((char_index(c) + d) % NCHARS + NCHARS) % NCHARS;
  put_char(at, CHARS[i]);
  if (CHARS[i] == ' ' && at == name_len() - 1) nm[at] = 0;   /* a space at the end is no letter (no trailing spaces) */
  pos = at;
}
static void type_char(char c) { int n = name_len(); if (pos > n) pos = n; put_char(pos, c); if (pos < RP_NAME_LEN - 1) pos++; }
static void delete_char(void)
{
  int n = name_len();
  if (pos >= n) { if (n > 0) { nm[n - 1] = 0; pos = n - 1; } return; }
  for (int i = pos; i < RP_NAME_LEN; i++) nm[i] = nm[i + 1];
}
static void move_pos(int d) { pos = clampi(pos + d, 0, clampi(name_len(), 0, RP_NAME_LEN - 1)); }

/* ---- drawing -------------------------------------------------------------------------------------------------------- */
#define LX 240
#define LY(i) (72 + (i) * 18)
static void draw_menu(void)
{
  char b[48];
  int s = rp_store_proj_slot(), ch = rp_store_proj_changed(), u = rp_proj_undo_what();
  rpw_panel(10, 72, 222, 126, "THE PROJECT");
  vg_text(shown_name(rp_store_proj_name()), 22, 98, VG_BIG, RPC_CREAM, VG_LEFT);
  if (s) cati(cat(b, "IN SLOT "), s); else cat(b, "NOT IN A SLOT YET");
  vg_text(b, 22, 126, VG_MED, RPC_CREAM, VG_LEFT);
  if (ch) {                                  /* the state as a word and a shape: a pencil tip = changed, a tick = saved */
    vg_tri(22, 160, 26, 149, 31, 154, RPC_CREAM);
    vg_text(s ? "UNSAVED CHANGES" : "NOT SAVED IN A SLOT", 38, 146, VG_BOLD, RPC_CREAM, VG_LEFT);
  } else {
    vg_line(21, 153, 25, 158, 2.0f, RPC_CREAM); vg_line(25, 158, 33, 148, 2.0f, RPC_CREAM);
    vg_text(s ? "SAVED IN ITS SLOT" : "NOTHING CHANGED YET", 38, 146, VG_BOLD, RPC_CREAM, VG_LEFT);
  }
  if (u) {
    static const char *const W[] = { "", "NEW PROJECT", "LOAD", "LOAD FACTORY", "CLEAR PATTERNS", "CLEAR TRACKS", "UNDO" };
    cat(cat(b, rp_proj_undo_redo() ? "REDO KEEPS: " : "UNDO KEEPS: "), u >= 1 && u <= 6 ? W[u] : "");
    vg_text(b, 22, 174, VG_SMALL, RPC_CREAM, VG_LEFT);
  } else vg_text("UNDO: NOTHING KEPT YET", 22, 174, VG_SMALL, RPC_CREAM, VG_LEFT);
  for (int i = 0; i < I_COUNT; i++) {
    int y = LY(i), sel = i == item, dim = i == I_UNDO && !u;
    const char *t = ITEM[i];
    if (i == I_UNDO && u) t = rp_proj_undo_redo() ? "REDO" : "UNDO";
    vg_round(LX, y, 230, 16, 3, sel ? RPC_CREAM : RPC_CELL);
    if (sel) vg_tri((float)LX + 4, (float)y + 3, (float)LX + 4, (float)y + 13, (float)LX + 10, (float)y + 8, RPC_BLACK);
    vg_text(t, LX + 14, y, VG_BOLD, sel ? RPC_BLACK : (dim ? RPC_DIM : RPC_CREAM), VG_LEFT);
    vg_text(ITEM_KEY[i], LX + 224, y, VG_SMALL, sel ? RPC_BLACK : RPC_DIM, VG_RIGHT);
    rpui_focus_item(FO + FO_ITEM + i, LX, y, 230, 16);
  }
}

static void slot_label(int k, char *b)
{
  if (sstate[k] == RP_SLOT_USED) cat(b, shown_name(sname[k]));
  else cat(b, sstate[k] == RP_SLOT_EMPTY ? "EMPTY" : sstate[k] == RP_SLOT_NEWER ? "NEWER FIRMWARE" : "DAMAGED");
}

static void draw_saveas(void)
{
  char b[48], *d;
  for (int k = 1; k <= RP_SLOTS; k++) {      /* the seven slots: number, a dot when it holds a project */
    int x = 10 + (k - 1) * 66, sel = k == slot_sel;
    vg_round(x, 72, 60, 22, 4, sel ? RPC_CREAM : RPC_CELL);
    if (!sel) vg_frame(x, 72, 60, 22, 1, RPC_PANEL_DK);
    vg_text(vg_itoa(k, b), x + 22, 75, VG_BOLD, sel ? RPC_BLACK : RPC_CREAM, VG_CENTER);
    if (sstate[k] == RP_SLOT_USED) vg_circle((float)x + 44, 83, 4, sel ? RPC_BLACK : RPC_CREAM);
    rpui_focus_item(FO + FO_SLOT + k - 1, x, 72, 60, 22);
  }
  d = cat(cati(cat(b, "SLOT "), slot_sel), ": ");
  slot_label(slot_sel, d);
  if (sstate[slot_sel] != RP_SLOT_EMPTY && slot_sel != rp_store_proj_slot()) cat(b + strlen(b), "  (REPLACED: ASKS FIRST)");
  vg_text(b, 12, 97, VG_SMALL, RPC_CREAM, VG_LEFT);
  /* the name: twelve boxes, the cursor framed + underlined */
  vg_text("NAME", 12, 122, VG_BOLD, RPC_CREAM, VG_LEFT);
  for (int i = 0; i < RP_NAME_LEN; i++) {
    int x = 52 + i * 26, cur = i == pos;
    char c[2] = { nm[i] && nm[i] != ' ' ? nm[i] : 0, 0 };
    vg_round(x, 116, 24, 26, 3, RPC_BLACK);
    vg_frame(x, 116, 24, 26, cur ? 2 : 1, cur ? RPC_CREAM : RPC_PANEL_DK);
    if (cur) vg_rect(x + 3, 143, 18, 2, RPC_CREAM);
    if (c[0]) vg_text(c, x + 12, 118, VG_BIG, RPC_CREAM, VG_CENTER);
    rpui_focus_item(FO + FO_BOX + i, x, 116, 24, 26);
  }
  vg_text(vg_itoa(name_len(), b), 372, 122, VG_SMALL, RPC_DIM, VG_LEFT);
  vg_text("/ 12", 388, 122, VG_SMALL, RPC_DIM, VG_LEFT);
  /* the keyboard: every character the name can hold, two rows */
  for (int i = 0; i < NCHARS; i++) {
    int x = 12 + (i % 19) * 24, y = 152 + (i / 19) * 24;
    char c[2] = { CHARS[i], 0 };
    vg_round(x, y, 22, 22, 3, RPC_PANEL_DK);
    vg_text(CHARS[i] == ' ' ? "SP" : c, x + 11, y + 3, CHARS[i] == ' ' ? VG_SMALL : VG_BOLD, RPC_CREAM, VG_CENTER);
    rpui_focus_item(FO + FO_KEY + i, x, y, 22, 22);
  }
}

static void draw_load(void)
{
  char b[48];
  for (int i = 0; i <= RP_SLOTS; i++) {      /* seven slots, then the factory demo */
    int y = 72 + i * 16, k = i + 1, sel = k == load_sel;
    vg_round(10, y, 312, 15, 3, sel ? RPC_CREAM : RPC_CELL);
    uint32_t ink = sel ? RPC_BLACK : RPC_CREAM;
    if (k <= RP_SLOTS) {
      vg_text(vg_itoa(k, b), 22, y, VG_BOLD, ink, VG_CENTER);
      b[0] = 0; slot_label(k, b);
      vg_text(b, 36, y, VG_BOLD, sstate[k] == RP_SLOT_USED || sel ? ink : RPC_DIM, VG_LEFT);
      if (sstate[k] == RP_SLOT_USED) { cat(cati(b, spats[k]), spats[k] == 1 ? " PATTERN" : " PATTERNS"); vg_text(b, 314, y, VG_SMALL, ink, VG_RIGHT); }
      if (k == rp_store_proj_slot()) vg_text("YOURS", 228, y, VG_SMALL, ink, VG_RIGHT);
    } else vg_text("FACTORY DEMO (what a fresh instrument plays)", 36, y, VG_BOLD, ink, VG_LEFT);
    rpui_focus_item(FO + FO_ROW + i, 10, y, 312, 15);
  }
  rpw_panel(330, 72, 140, 126, "LOAD");
  if (rp_store_proj_changed()) {
    vg_text("YOUR PROJECT HAS", 338, 96, VG_SMALL, RPC_CREAM, VG_LEFT);
    vg_text("UNSAVED CHANGES:", 338, 112, VG_SMALL, RPC_CREAM, VG_LEFT);
    vg_text("LOAD ASKS FIRST", 338, 128, VG_BOLD, RPC_CREAM, VG_LEFT);
  } else vg_text("NOTHING UNSAVED", 338, 96, VG_SMALL, RPC_CREAM, VG_LEFT);
  vg_text("UNDO BRINGS BACK", 338, 148, VG_SMALL, RPC_CREAM, VG_LEFT);
  vg_text("WHAT A LOAD", 338, 163, VG_SMALL, RPC_CREAM, VG_LEFT);
  vg_text("REPLACED", 338, 178, VG_SMALL, RPC_CREAM, VG_LEFT);
}

void rpui_proj_draw(void)
{
  const char *cap[6]; unsigned lit = 0;
  char b[8], l[8];
  if (slots_stale) refresh_slots();
  if (mode == M_SAVEAS) {
    draw_saveas();
    rpw_value(0, "SLOT", vg_itoa(slot_sel, b), (float)(slot_sel - 1) / (float)(RP_SLOTS - 1), 0, RPC_CREAM, 0);
    rpw_value(1, "POSITION", vg_itoa(pos + 1, l), (float)pos / (float)(RP_NAME_LEN - 1), 0, RPC_CREAM, 0);
    { char c[3] = { nm[pos] && nm[pos] != ' ' ? nm[pos] : 0, 0, 0 }; if (!c[0]) { c[0] = 'S'; c[1] = 'P'; }
      rpw_value(2, "LETTER", c, (float)char_index(nm[pos] ? nm[pos] : ' ') / (float)(NCHARS - 1), 0, RPC_CREAM, 0); }
    rpw_empty(3);
    rpui_legend("POSITION", "LETTER", "LETTER", "NEXT");
    cap[0] = "CANCEL"; cap[1] = "<"; cap[2] = ">"; cap[3] = "DELETE"; cap[4] = "CLEAR"; cap[5] = "SAVE";
    lit = 32u;
  } else if (mode == M_LOAD) {
    draw_load();
    rpw_value(0, "SLOT", load_sel > RP_SLOTS ? "DEMO" : vg_itoa(load_sel, b), (float)(load_sel - 1) / (float)RP_SLOTS, 0, RPC_CREAM, 0);
    rpw_empty(1); rpw_empty(2); rpw_empty(3);
    rpui_legend(0, 0, "SLOT", "LOAD");
    cap[0] = "CANCEL"; cap[1] = "-"; cap[2] = "-"; cap[3] = "-"; cap[4] = "-"; cap[5] = "LOAD";
    lit = 32u;
  } else {
    draw_menu();
    for (int i = 0; i < 4; i++) rpw_empty(i);
    rpui_legend(0, 0, "ITEM", "OPEN");
    cap[0] = "SAVE"; cap[1] = "SAVE AS"; cap[2] = "LOAD"; cap[3] = "NEW";
    cap[4] = UI.shift ? "CLR TRK" : "CLR PAT"; cap[5] = rp_proj_undo_what() ? (rp_proj_undo_redo() ? "REDO" : "UNDO") : "-";
  }
  rpw_softkeys(cap, lit);
}

/* ---- events --------------------------------------------------------------------------------------------------------- */
static int ev_menu(const vibe_event *e)
{
  if (e->type == VIBE_EV_PAD) { if (e->down && e->id < I_COUNT) { item = e->id; do_item(item); } return 1; }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) { item = clampi(item + detents(6, e->value), 0, I_COUNT - 1); return 1; }
    return e->id <= VE_4;                                     /* the four values are empty here; A / B stay global */
  }
  if (e->type == VIBE_EV_TOUCH) {
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (e->id != VIBE_TOUCH_DOWN) return 0;
    for (int i = 0; i < I_COUNT; i++) if (x >= LX && x < LX + 230 && y >= LY(i) - 1 && y < LY(i) + 17) { item = i; do_item(i); return 1; }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (!e->down) return e->id <= VB_F6;
  switch (e->id) {
  case VB_F1: do_item(I_SAVE); return 1;
  case VB_F2: do_item(I_SAVEAS); return 1;
  case VB_F3: do_item(I_LOAD); return 1;
  case VB_F4: do_item(I_NEW); return 1;
  case VB_F5: do_item(UI.shift ? I_CLRTRK : I_CLRPAT); return 1;
  case VB_F6: do_item(I_UNDO); return 1;
  case VB_DATA_PUSH: case VB_ENTER: do_item(item); return 1;
  default: return 0;
  }
}

static int ev_saveas(const vibe_event *e)
{
  if (e->type == VIBE_EV_PAD) {
    if (!e->down || e->id > 15) return 1;
    if (e->id < RP_SLOTS) slot_sel = e->id + 1;
    else if (e->id == 8) move_pos(-1);
    else if (e->id == 9) move_pos(1);
    else if (e->id == 10) turn_letter(-1);
    else if (e->id == 11) turn_letter(1);
    else if (e->id == 12) delete_char();
    else if (e->id == 15) save_now();
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    int d = detents(e->id, e->value);
    if (e->id == VE_1) slot_sel = clampi(slot_sel + d, 1, RP_SLOTS);
    else if (e->id == VE_2 || e->id == VE_A) move_pos(d);
    else if (e->id == VE_3 || e->id == VE_DATA || e->id == VE_B) turn_letter(d);
    return 1;
  }
  if (e->type == VIBE_EV_TOUCH) {
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (e->id != VIBE_TOUCH_DOWN) return 0;
    if (y >= 70 && y < 96) { int k = (x - 10) / 66 + 1; if (x >= 10 && k >= 1 && k <= RP_SLOTS) slot_sel = k; return 1; }
    if (y >= 114 && y < 146 && x >= 52 && x < 52 + RP_NAME_LEN * 26) { pos = clampi((x - 52) / 26, 0, clampi(name_len(), 0, RP_NAME_LEN - 1)); return 1; }
    if (y >= 150 && y < 200 && x >= 12 && x < 12 + 19 * 24) {
      int i = (y - 150) / 24 * 19 + (x - 12) / 24;
      if (i >= 0 && i < NCHARS) type_char(CHARS[i]);
      return 1;
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (!e->down) return e->id <= VB_F6;
  switch (e->id) {
  case VB_F1: mode = M_MENU; rpui_toast("NOT SAVED"); return 1;
  case VB_F2: move_pos(-1); return 1;
  case VB_F3: move_pos(1); return 1;
  case VB_F4: delete_char(); return 1;
  case VB_F5: memset(nm, 0, sizeof nm); pos = 0; return 1;
  case VB_F6: save_now(); return 1;
  case VB_DATA_PUSH: case VB_ENTER: move_pos(1); return 1;
  default: return 0;
  }
}

static int ev_load(const vibe_event *e)
{
  if (e->type == VIBE_EV_PAD) {
    if (!e->down || e->id > 15) return 1;
    if (e->id <= RP_SLOTS) load_sel = e->id + 1;
    else if (e->id == 15) load_now();
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA || e->id == VE_1) { load_sel = clampi(load_sel + detents(e->id, e->value), 1, RP_SLOTS + 1); return 1; }
    return e->id <= VE_4;
  }
  if (e->type == VIBE_EV_TOUCH) {
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (e->id != VIBE_TOUCH_DOWN) return 0;
    if (x >= 10 && x < 322 && y >= 72 && y < 72 + (RP_SLOTS + 1) * 16) {
      int k = (y - 72) / 16 + 1;
      if (k == load_sel) load_now(); else load_sel = k;           /* a second tap on the chosen row loads it */
      return 1;
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (!e->down) return e->id <= VB_F6;
  switch (e->id) {
  case VB_F1: mode = M_MENU; return 1;
  case VB_F6: case VB_DATA_PUSH: case VB_ENTER: load_now(); return 1;
  case VB_F2: case VB_F3: case VB_F4: case VB_F5: return 1;
  default: return 0;
  }
}

int rpui_proj_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_RETURN && mode != M_MENU) { mode = M_MENU; return 1; }   /* back, one level */
  if (e->type == VIBE_EV_NOTE) return 0;
  if (mode == M_SAVEAS) return ev_saveas(e);
  if (mode == M_LOAD) return ev_load(e);
  return ev_menu(e);
}

void rpui_proj_focus(int item_id)
{
  if (item_id >= FO_ITEM && item_id < FO_ITEM + I_COUNT && mode == M_MENU) { item = item_id; do_item(item_id); }
  else if (item_id >= FO_SLOT && item_id < FO_SLOT + RP_SLOTS && mode == M_SAVEAS) slot_sel = item_id - FO_SLOT + 1;
  else if (item_id >= FO_BOX && item_id < FO_BOX + RP_NAME_LEN && mode == M_SAVEAS) pos = clampi(item_id - FO_BOX, 0, clampi(name_len(), 0, RP_NAME_LEN - 1));
  else if (item_id >= FO_KEY && item_id < FO_KEY + NCHARS && mode == M_SAVEAS) type_char(CHARS[item_id - FO_KEY]);
  else if (item_id >= FO_ROW && item_id <= FO_ROW + RP_SLOTS && mode == M_LOAD) {
    int k = item_id - FO_ROW + 1;
    if (k == load_sel) load_now(); else load_sel = k;
  }
}

void rpui_proj_pads(void)
{
  for (int i = 0; i < 16; i++) vibe_led_pad(i, 0, 0.0f);
  if (mode == M_MENU) {
    for (int i = 0; i < I_COUNT; i++) vibe_led_pad(i, i == item ? RPC_WHITE : RPC_PANEL_HI, i == item ? 0.9f : (i == I_UNDO && !rp_proj_undo_what() ? 0.05f : 0.35f));
  } else if (mode == M_SAVEAS) {
    for (int k = 1; k <= RP_SLOTS; k++) vibe_led_pad(k - 1, k == slot_sel ? RPC_WHITE : RPC_PANEL_HI, k == slot_sel ? 0.9f : (sstate[k] == RP_SLOT_USED ? 0.4f : 0.1f));
    for (int i = 8; i <= 12; i++) vibe_led_pad(i, RPC_CREAM, 0.3f);
    vibe_led_pad(15, RPC_GREEN, 0.8f);
  } else {
    for (int k = 1; k <= RP_SLOTS + 1; k++) vibe_led_pad(k - 1, k == load_sel ? RPC_WHITE : RPC_PANEL_HI,
                                                         k == load_sel ? 0.9f : (k > RP_SLOTS || sstate[k] == RP_SLOT_USED ? 0.4f : 0.05f));
    vibe_led_pad(15, RPC_GREEN, 0.8f);
  }
}

static const char *const HELP_MENU[] = {
  "SHIFT+F1 ON PLAY", "comes here (or K6, then the PROJECT tab)",
  "DATA / PUSH", "an action of the list / open it (pads 1-7, a tap)",
  "F1 SAVE", "into the project's slot (none yet: SAVE AS)",
  "F2 SAVE AS", "choose a slot (1-7), type a name, F6 SAVE",
  "F3 LOAD", "a slot or the factory demo",
  "F4 NEW", "a blank project: asks first, hold to confirm",
  "F5 / SHIFT+F5", "CLEAR ALL PATTERNS / TRACKS: asks first, hold",
  "HOLD", "F6, pad 16 or the button 1.5 s; or DATA right, press",
  "F6 UNDO", "takes NEW, LOAD or a CLEAR back (again = REDO)",
  "UNSAVED", "the chip by SHIFT: changes not in the slot; tap it",
  "RETURN", "back one level; on the list: to PLAY",
};
static const char *const HELP_SAVEAS[] = {
  "ENCODER 1", "the slot 1-7 (pads 1-7, a tap)",
  "ENC 2 / A", "the position in the name (F2 < F3 >, pads 9 10)",
  "ENC 3 / B / DATA", "the letter there (pads 11 12)",
  "TOUCH", "a key types it; a box moves there",
  "PUSH / ENTER", "the next position",
  "F4 / F5", "delete the letter / clear the name",
  "F6 SAVE", "a slot holding another project: asks, hold",
  "F1 / RETURN", "cancel: nothing saved",
};
static const char *const HELP_LOAD[] = {
  "DATA / ENC 1", "the slot (pads 1-8; a tap)",
  "F6 / PUSH", "load it (a second tap on the row too)",
  "UNSAVED", "changes: it asks first, hold to load",
  "UNDO", "on the list brings your project back",
  "F1 / RETURN", "cancel",
};
int rpui_proj_help(const char *const **rows)
{
  if (mode == M_SAVEAS) { *rows = HELP_SAVEAS; return (int)(sizeof HELP_SAVEAS / sizeof HELP_SAVEAS[0] / 2); }
  if (mode == M_LOAD) { *rows = HELP_LOAD; return (int)(sizeof HELP_LOAD / sizeof HELP_LOAD[0] / 2); }
  *rows = HELP_MENU; return (int)(sizeof HELP_MENU / sizeof HELP_MENU[0] / 2);
}
