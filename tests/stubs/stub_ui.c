/* SPDX-License-Identifier: GPL-3.0-or-later
 * PLATFORM's stub of the UI: the name, the open page, a meter; K1-K6 / RETURN change the page, HOME shows vg_controls,
 * PLAY / STOP / REC work the transport, A selects the track, encoder 1 turns a parameter (so storage and the DAW sync
 * have something to do). Nothing of the real look. */
#include "rp_ui.h"

rp_ui_state UI;
const uint32_t RPC_TRACK[RP_TRACKS] = { RPC_BLUE, RPC_PANEL_HI, RPC_ORANGE, RPC_YELLOW, RPC_GREEN, RPC_VIOLET, RPC_WHITE, RPC_SILVER };
static const char *const PAGE[RPP_COUNT] = { "PLAY", "SOUND", "GATE", "MATRIX", "KEYS", "FX", "SEQ" };
static const char *const HELP[] = { "KEYS", "play the selected track", "K1-K6", "the pages", "A", "select the track", "1", "fold",
                                    "PLAY / STOP", "the sequencer", "REC", "arm recording", "RETURN", "the start page" };

void rpui_set_track(int t) { UI.track = t < 0 ? 0 : (t >= RP_TRACKS ? RP_TRACKS - 1 : t); }
void rpui_goto(int page) { if (page >= 0 && page < RPP_COUNT) UI.page = page; }
int  rp_ui_track(void) { return UI.track; }
void rp_ui_init(void) { memset(&UI, 0, sizeof UI); UI.held_step = -1; }

int rp_ui_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_BUTTON) {
    if (e->id == VB_SHIFT) { UI.shift = e->down; return 1; }
    if (e->id == VB_OCT_DOWN || e->id == VB_OCT_UP) return 0;           /* main's fallback moves the octave */
    if (!e->down) return 1;
    if (e->id == VB_HOME) { UI.help = !UI.help; return 1; }
    if (UI.help) { UI.help = 0; if (e->id == VB_RETURN) return 1; }
    if (e->id >= VB_K1 && e->id <= VB_K6) rpui_goto(RPP_SOUND + (e->id - VB_K1));
    else if (e->id == VB_RETURN) rpui_goto(RPP_PLAY);
    else if (e->id == VB_PLAY) rp_send(RP_CMD_PLAY, 0, 0, 0, 0.0f);
    else if (e->id == VB_STOP) rp_send(RP_CMD_STOP, 0, 0, 0, 0.0f);
    else if (e->id == VB_REC) RP.rec = !RP.rec;
    else if (e->id == VB_MENU) RP.metronome = !RP.metronome;
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_A) rpui_set_track(UI.track + (e->value > 0 ? 1 : -1));
    else if (e->id == VE_1) {
      float *p = &rp_snd(UI.track)->p[RP_FOLD], v = *p + e->value * 0.01f;
      *p = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
      rp_edit_touch();
    }
    return 1;
  }
  if (e->type == VIBE_EV_PAD) { if (e->down && e->id < RP_TRACKS) rpui_set_track(e->id); return 1; }
  if (e->type == VIBE_EV_TOUCH) return 1;
  return 0;                                                               /* notes, MIDI, the pedal: main's */
}

void rp_ui_draw(uint16_t *fb)
{
  char n[4] = { 'T', (char)('1' + UI.track), 0, 0 };
  vg_begin(fb);
  UI.frame++;
  if (UI.help) { vg_controls(PAGE[UI.page], HELP, (int)(sizeof HELP / sizeof HELP[0] / 2)); return; }
  vg_clear(RPC_BG);
  vg_rect(0, 0, 480, RPL_HEAD_H, RPC_PANEL);
  vg_text("THE RED PANEL", 10, 8, VG_MED, RPC_CREAM, VG_LEFT);
  vg_text(n, 470, 8, VG_MED, RPC_TRACK[UI.track], VG_RIGHT);
  vg_text(PAGE[UI.page], 240, 120, VG_HUGE, RPC_CREAM, VG_CENTER);
  vg_text(ST.playing ? "PLAYING" : "STOPPED", 240, 180, VG_SMALL, RPC_DIM, VG_CENTER);
  vg_rect(10, 230, (int)(460.0f * (ST.peak_l > 1.0f ? 1.0f : ST.peak_l)), 8, RPC_GREEN);
  vg_rect(10, 242, (int)(460.0f * (ST.peak_r > 1.0f ? 1.0f : ST.peak_r)), 8, RPC_GREEN);
  for (int t = 0; t < RP_TRACKS; t++) vibe_led_pad(t, RPC_TRACK[t], t == UI.track ? 1.0f : 0.2f + 0.8f * ST.glow[t]);
}
