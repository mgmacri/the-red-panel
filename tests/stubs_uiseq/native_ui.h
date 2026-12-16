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
} nat_state;
extern nat_state NAT;
#endif
