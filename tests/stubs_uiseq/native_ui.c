/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ native test only: the UI core's services and the SDK's drawing / light calls as recording no-ops, so the two
 * pages' logic runs on the host under ASan / UBSan (tests/stubs_uiseq/test_uiseq.c). The widgets check what the pages
 * hand them (caption lengths, column numbers, value ranges) – a page that breaks the house rules fails the test. */
#include <stdio.h>
#include <string.h>
#include "rp_ui.h"
#include "native_ui.h"

rp_ui_state UI;
const uint32_t RPC_TRACK[RP_TRACKS] = { RPC_BLUE, RPC_PANEL_HI, RPC_ORANGE, RPC_YELLOW, RPC_GREEN, RPC_VIOLET, RPC_WHITE, RPC_SILVER };
nat_state NAT;

static void bad(const char *what, const char *s) { printf("FAIL widget: %s \"%s\"\n", what, s ? s : "(null)"); NAT.violations++; }

/* ---- the core's services ---- */
void rpui_goto(int page) { UI.page = page; }
void rpui_set_tab(int tab) { UI.tab[UI.page] = tab; }
void rpui_set_track(int t) { UI.track = t < 0 ? 0 : t >= RP_TRACKS ? RP_TRACKS - 1 : t; }
void rpui_toast(const char *t) { strncpy(NAT.toast, t, sizeof NAT.toast - 1); if (strlen(t) > 26) bad("toast too long", t); }
int  rpui_blink(void) { return (int)(UI.frame & 1u); }
void rpui_fill(int on) { NAT.fill = on; }  /* (the latch: see rpui_fill_latch below) */
float rpui_param_get(int param, int *locked)
{
  float v = UI.held_step >= 0 ? rp_edit_lock_get(UI.track, UI.held_step, param) : -1.0f;
  if (locked) *locked = v >= 0.0f;
  return v >= 0.0f ? v : rp_snd(UI.track)->p[param];
}
void rpui_param_turn(int param, float detents)
{
  const rp_param_desc *d = &RP_PARAM[param];
  float v = rpui_param_get(param, 0);
  if (d->steps > 1) v = rp_param_from_choice(param, rp_param_choice(param, v) + (int)detents); else v += detents * 0.01f;
  v = v < 0 ? 0 : v > 1 ? 1 : v;
  if (UI.held_step >= 0) rp_edit_lock_set(UI.track, UI.held_step, param, v); else rp_snd(UI.track)->p[param] = v;
  rp_edit_touch();
}
void rpui_fx_turn(int fx, float detents) { (void)fx; (void)detents; }
/* calm motion (R02): the real smoothing is rp_ui.c's (measured by tests/a11y/flash-check.sh); here only the plumbing */
unsigned rpui_ms(void) { return NAT.ms; }
int   rpui_motion_calm(void) { return RP.keys.motion == RP_MOTION_CALM; }
float rpui_calm(rpui_level *s, float l) { (void)s; return l >= 0.0f ? (l > 1.0f ? 1.0f : l) : 0.0f; }
float rpui_lamp(rpui_level *s, float l, float on) { float y = rpui_calm(s, l); return rpui_motion_calm() ? (y > 0.1f ? on : 0.0f) : y; }
float rpui_glow(int t) { static rpui_level lv[RP_TRACKS]; NAT.glow_calls++; return rpui_lamp(&lv[t & 7], ST.glow[t & 7], 0.7f); }

/* the legend, FOCUS items, confirm / undo (R03, R05, R06): rp_ui.c's semantics, the snapshot a plain copy */
static int conf_seen;
static struct { int kind, pat, track; rp_pattern p; rp_song_row song[RP_SONG_ROWS]; uint8_t song_len; } undo;
static void leg_put(int i, const char *s)
{
  if (s && strlen(s) > 12) bad("legend meaning > 12", s);
  strncpy(NAT.legend[i], s ? s : "", sizeof NAT.legend[0] - 1); NAT.legend[i][sizeof NAT.legend[0] - 1] = 0;
}
void rpui_legend(const char *a, const char *b, const char *data, const char *push) { leg_put(0, a); leg_put(1, b); leg_put(2, data); leg_put(3, push); NAT.legend_calls++; }
void rpui_focus_item(int item, int x, int y, int w, int h)
{
  if (item < 0 || item >= 1000 || w <= 0 || h <= 0 || x < 0 || x + w > 480 || y < RPL_BODY_Y || y + h > RPL_LEG_Y + 1) { printf("FAIL focus item %d at %d %d %d %d\n", item, x, y, w, h); NAT.violations++; }
  NAT.focus_items++;
}
void nat_frame(void) { memset(NAT.legend, 0, sizeof NAT.legend); NAT.legend_calls = 0; NAT.focus_items = 0; }
void nat_action(void) { if (!conf_seen) { NAT.conf_act = 0; NAT.undo_act = 0; } conf_seen = 0; }
int rpui_armed(int act) { return act && NAT.conf_act == act && (int)(NAT.conf_until - NAT.ms) > 0; }
int rpui_confirm(int act, const char *q)
{
  conf_seen = 1;
  if (rpui_armed(act)) { NAT.conf_act = 0; return 1; }
  NAT.conf_act = act; NAT.conf_until = NAT.ms + 3000; NAT.undo_act = 0;
  rpui_toast(q);
  return 0;
}
static int act_key(int a) { return a == RPUI_ACT_PAT_CLEAR ? RPUI_ACT_TRACK_CLEAR : a == RPUI_ACT_PAT_PASTE ? RPUI_ACT_TRACK_PASTE : a == RPUI_ACT_ROUTES_CLEAR ? RPUI_ACT_ROUTE_CLEAR : a; }
static int undo_for(int act) { return act && NAT.undo_act && act_key(NAT.undo_act) == act_key(act); }
const char *rpui_cap(int act, const char *cap) { return rpui_armed(act) ? "SURE?" : (undo_for(act) ? "UNDO" : cap); }
void rpui_undo_save(int act, int kind, int track)
{
  conf_seen = 1;
  undo.kind = kind; undo.track = track & 7; undo.pat = ST.pattern < 0 || ST.pattern >= RP_PATTERNS ? 0 : ST.pattern;
  if (kind == RPUI_UNDO_SONG) { memcpy(undo.song, RP.song, sizeof undo.song); undo.song_len = RP.song_len; }
  else undo.p = RP.pat[undo.pat];
  NAT.undo_act = act;
}
int rpui_undo_take(int act)
{
  conf_seen = 1;
  if (!undo_for(act)) return 0;
  NAT.undo_act = 0; NAT.conf_act = 0;
  rp_pattern *p = &RP.pat[undo.pat];
  if (undo.kind == RPUI_UNDO_SONG) { memcpy(RP.song, undo.song, sizeof RP.song); RP.song_len = undo.song_len; }
  else if (undo.kind == RPUI_UNDO_ROUTES) {
    memcpy(p->sound[undo.track].mtx_amt, undo.p.sound[undo.track].mtx_amt, sizeof p->sound[0].mtx_amt);
    memcpy(p->sound[undo.track].mtx_on, undo.p.sound[undo.track].mtx_on, sizeof p->sound[0].mtx_on);
  } else if (undo.kind == RPUI_UNDO_TRACK) { p->seq[undo.track] = undo.p.seq[undo.track]; p->sound[undo.track] = undo.p.sound[undo.track]; }
  else *p = undo.p;
  rpui_toast("UNDONE: AS BEFORE");
  return 1;
}
void rpui_shift_latch(int on) { UI.shift_latched = on < 0 ? !UI.shift_latched : on ? 1 : 0; UI.shift = UI.shift_latched; }
static int fill_latched;
void rpui_fill_latch(void) { fill_latched = !fill_latched; NAT.fill = fill_latched; rpui_toast(fill_latched ? "FILL STAYS ON" : "FILL OFF"); }
int  rpui_fill_latched(void) { return fill_latched; }
void rpui_trig(int down) { NAT.trig = down; }
void rpui_mute_toggle(int t) { RP.mute ^= (uint8_t)(1u << (t & 7)); NAT.mutes_toggled++; }

/* ---- widgets ---- */
void rpw_panel(int x, int y, int w, int h, const char *title) { if (x < 0 || y < RPL_BODY_Y || x + w > 480 || y + h > RPL_LEG_Y) bad("panel outside the body", title); }
void rpw_tabs_hit_test(int x, int y, int *tab) { (void)x; (void)y; *tab = -1; }
void rpw_value(int col, const char *label, const char *text, float v01, int bipolar, uint32_t color, int locked)
{
  (void)bipolar; (void)color; (void)locked;
  if (col < 0 || col > 3) bad("value column", label);
  if (!label || strlen(label) > 7) bad("value label > 7", label);
  if (!text || strlen(text) > 11) bad("value text > 11", text);
  if (!(v01 >= -0.001f && v01 <= 1.001f)) bad("value out of 0..1", label);
  NAT.values |= 1u << col;
  strncpy(NAT.vtext[col], text ? text : "", sizeof NAT.vtext[0] - 1); strncpy(NAT.vlabel[col], label ? label : "", sizeof NAT.vlabel[0] - 1);
}
void rpw_param(int col, int param) { char b[24]; int lk; float v = rpui_param_get(param, &lk); rp_param_format(param, v, b); rpw_value(col, RP_PARAM[param].abbr, b, v, 0, 0, lk); }
void rpw_fx(int col, int fx) { (void)fx; NAT.values |= 1u << col; }
void rpw_empty(int col) { if (col < 0 || col > 3) bad("value column", "empty"); NAT.values |= 1u << col; }
void rpw_softkeys(const char *const cap[6], unsigned lit)
{
  NAT.softkeys++; NAT.lit = lit;
  for (int i = 0; i < 6; i++) { if (!cap[i] || strlen(cap[i]) > 7) bad("soft key caption > 7", cap[i]); strncpy(NAT.cap[i], cap[i] ? cap[i] : "", 7); NAT.cap[i][7] = 0; }
}
void rpw_slider(int x, int y, int w, int h, float v, uint32_t cap, const char *label, int sel) { (void)x; (void)y; (void)w; (void)h; (void)v; (void)cap; (void)label; (void)sel; }
void rpw_led(int x, int y, int r, uint32_t c, float l) { (void)x; (void)y; (void)r; (void)c; (void)l; }
void rpw_jack(int x, int y, uint32_t c, int p) { (void)x; (void)y; (void)c; (void)p; }
void rpw_meter(int x, int y, int w, int h, float v, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)v; (void)c; }
void rpw_possum(int x, int y, int h, float mood) { (void)x; (void)y; (void)h; (void)mood; }

/* ---- the SDK: drawing into nothing, lights into NAT ---- */
static void box(int x, int y, int w, int h) { if (w < 0 || h < 0 || x < -2 || y < RPL_BODY_Y - 2 || x + w > 482 || y + h > RPL_LEG_Y + 1) { NAT.violations++; printf("FAIL draw outside the body: %d %d %d %d\n", x, y, w, h); } }
void vg_rect(int x, int y, int w, int h, uint32_t c) { (void)c; box(x, y, w, h); }
void vg_rect_a(int x, int y, int w, int h, uint32_t c, float a) { (void)c; (void)a; box(x, y, w, h); }
void vg_round(int x, int y, int w, int h, int r, uint32_t c) { (void)r; (void)c; box(x, y, w, h); }
void vg_frame(int x, int y, int w, int h, int t, uint32_t c) { (void)t; (void)c; box(x, y, w, h); }
void vg_line(float x0, float y0, float x1, float y1, float w, uint32_t c) { (void)x0; (void)y0; (void)x1; (void)y1; (void)w; (void)c; }
void vg_circle(float cx, float cy, float r, uint32_t c) { (void)c; box((int)(cx - r), (int)(cy - r), (int)(2 * r), (int)(2 * r)); }
void vg_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) { (void)x0; (void)y0; (void)x1; (void)y1; (void)x2; (void)y2; (void)c; }
int  vg_text_width(const char *s, int font) { (void)font; return (int)strlen(s) * 7; }
int  vg_font_height(int font) { (void)font; return 16; }
int  vg_text(const char *s, int x, int y, int font, uint32_t c, int align)
{
  (void)c;
  int w = vg_text_width(s, font), x0 = align == VG_CENTER ? x - w / 2 : align == VG_RIGHT ? x - w : x;
  if (x0 < 0 || x0 + w > 480 || y < RPL_BODY_Y - 1 || y + 14 > RPL_LEG_Y) { NAT.violations++; printf("FAIL text outside the body: \"%s\" at %d,%d\n", s, x, y); }
  NAT.texts++;
  return w;
}
char *vg_itoa(int v, char *b) { sprintf(b, "%d", v); return b; }
char *vg_ftoa(float v, int dec, char *b) { sprintf(b, "%.*f", dec, (double)v); return b; }
uint32_t vg_mix(uint32_t a, uint32_t b, float t)
{
  uint32_t o = 0;
  for (int s = 0; s < 24; s += 8) { float x = (float)((a >> s) & 255), y = (float)((b >> s) & 255); o |= (uint32_t)(x + (y - x) * t) << s; }
  return o;
}
void vibe_led_pad(int pad, uint32_t rgb, float level)
{
  if (pad < 0 || pad > 15 || !(level >= 0.0f && level <= 1.0f)) { NAT.violations++; printf("FAIL pad light %d level %f\n", pad, (double)level); return; }
  NAT.pad_rgb[pad] = rgb; NAT.pad_lv[pad] = level; NAT.pads_set |= 1u << pad;
}
void vibe_led_ring(int e, float v, int b) { (void)e; (void)v; (void)b; }
void vibe_label(int b, const char *t) { (void)b; (void)t; }
