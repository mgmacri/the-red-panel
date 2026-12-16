/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ private build only: a stand-in main.c. The four callbacks wired to the real UI core and a toy sequencer
 * (stub_seq.c) that moves ST without making sound, so the SEQ and MATRIX pages have something to show. */
#include "rp.h"

VIBE_PARALLEL_AUDIO

void stub_seq_run(int frames);

void vibe_on_init(float sr)
{
  RP_SR = sr;
  rp_core_init();
  rp_ui_init();
  vibe_notes(VIBE_NOTES);
}

void vibe_on_event(const vibe_event *e)
{
  if (rp_ui_event(e)) return;
  if (e->type == VIBE_EV_NOTE) {
    if (e->down) rp_send(RP_CMD_NOTE_ON, rp_ui_track(), e->id, 0, e->value);
    else rp_send(RP_CMD_NOTE_OFF, rp_ui_track(), e->id, 0, 0);
  }
}

void vibe_on_audio(const float *in, float *l, float *r, int frames)
{
  (void)in;
  for (int i = 0; i < frames; i++) l[i] = r[i] = 0.0f;
  stub_seq_run(frames);
}

void vibe_on_draw(uint16_t *fb) { rp_ui_draw(fb); }
