/* SPDX-License-Identifier: GPL-3.0-or-later – UI-SEQ native test only: what the recording stand-ins saw. */
#ifndef NATIVE_UI_H
#define NATIVE_UI_H
#include <stdint.h>
typedef struct {
  int      violations;          /* house-rule breaks seen by the widgets / drawing calls */
  int      fill;                /* rpui_fill's last argument */
  char     toast[40];
  unsigned values;              /* bit c = value column c was drawn this frame */
  char     vtext[4][24], vlabel[4][24];
  int      softkeys; unsigned lit; char cap[6][8];
  int      texts;
  uint32_t pad_rgb[16]; float pad_lv[16]; unsigned pads_set;
  unsigned ms;                  /* rpui_ms(): the test moves the clock */
  int      glow_calls;          /* rpui_glow() was asked (a pad / lamp follows the sound only through it) */
  char     legend[4][16];       /* rpui_legend: A, B, DATA, PUSH as the page said this frame ("" = the global meaning) */
  int      legend_calls;
  int      focus_items;         /* rpui_focus_item calls this frame */
  int      conf_act, undo_act;  /* the confirm / undo stand-in (rp_ui.c's semantics) */
  unsigned conf_until;
  int      trig;                /* rpui_trig: 1 while the STRIKE key is down */
  int      mutes_toggled;       /* rpui_mute_toggle calls */
} nat_state;
extern nat_state NAT;
void nat_frame(void);           /* clear the per-frame records before a page draws */
void nat_action(void);          /* rp_ui.c's event wrapper: an action that neither confirmed nor undid disarms both */
#endif
