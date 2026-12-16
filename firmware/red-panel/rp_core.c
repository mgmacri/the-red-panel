/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_core.c: the project, the status, and the control -> audio command ring. */
#include "rp.h"

rp_project RP;
rp_status  ST;
float      RP_SR = 48000.0f;

#define QN 256
static rp_cmd q[QN];
static volatile uint32_t qw, qr;   /* qw: control flow only, qr: audio flow only */

int rp_cmd_push(rp_cmd c)
{
  uint32_t w = qw;
  if (w - qr >= QN) return 0;
  q[w % QN] = c;
  VIBE_RELEASE();                  /* the data before the counter */
  qw = w + 1;
  return 1;
}

int rp_cmd_pop(rp_cmd *c)
{
  uint32_t w = qw, r = qr;
  VIBE_ACQUIRE();
  if (r == w) return 0;
  *c = q[r % QN];
  VIBE_RELEASE();
  qr = r + 1;
  return 1;
}

void rp_core_init(void)
{
  memset(&RP, 0, sizeof RP);
  memset(&ST, 0, sizeof ST);
  qw = qr = 0;
  ST.cued = -1; ST.song_row = -1;
  for (int t = 0; t < RP_TRACKS; t++) ST.step[t] = -1;
  RP.bpm = 112.0f;
  RP.keys.arp_octaves = 1; RP.keys.arp_gate = 50; RP.keys.arp_rate = 3;
  rp_factory_load();
  ST.bpm = RP.bpm;
}
