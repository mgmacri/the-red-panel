/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_core.c: the project, the status, and the control -> audio command ring. */
#include "rp.h"

rp_project RP;
rp_status  ST;
float      RP_SR = 48000.0f;

#define QN 256
static rp_cmd q[QN];
static volatile uint32_t qw, qr;   /* qw: control flow only, qr: audio flow only */

/* What must never be lost (a lost NOTE_OFF hangs a note until the audio flow is told otherwise) while the audio flow
   may stall for a while (a DAW that suspends processing) and a mod wheel / aftertouch stream keeps coming:
   - continuous controllers (PRESSURE, BEND) only go in while the ring is at most half full; otherwise the latest value
     per track waits in a register (coalesced) and goes in later;
   - everything else but the critical commands leaves the last Q_RESERVE slots free;
   - a critical command (NOTE_OFF, ALL_OFF, STOP, the pedal let go) that still finds the ring full waits in a small
     pending list, in order, retried at every push and from vibe_on_draw (rp_cmd_retry). While any waits, no other
     command overtakes it.
   All of this is control-flow state: the ring stays single-writer / single-reader and lock-free. */
#define Q_RESERVE 32
#define PN        16
static rp_cmd pend[PN];            /* [C] */
static int    npend;               /* [C] */
static float  cc_val[2][RP_TRACKS];    /* [C] the latest PRESSURE / BEND per track not yet in the ring */
static uint8_t cc_wait[2][RP_TRACKS];

static int critical(rp_cmd c)        /* (the pedal let go is a note off for every latched note) */
{
  return c.type == RP_CMD_NOTE_OFF || c.type == RP_CMD_ALL_OFF || c.type == RP_CMD_STOP || (c.type == RP_CMD_PEDAL && !c.a);
}

static int put(rp_cmd c, uint32_t limit)
{
  uint32_t w = qw, r = qr;
  VIBE_ACQUIRE();                  /* the reader's counter before the slot is overwritten (review A13) */
  if (w - r >= limit) return 0;
  q[w % QN] = c;
  VIBE_RELEASE();                  /* the data before the counter */
  qw = w + 1;
  return 1;
}

static void pend_add(rp_cmd c)
{
  if (npend < PN) { pend[npend++] = c; return; }
  /* the audio flow has been away for a long time: whatever waits collapses into "everything off" (+ the STOP) */
  int stop = c.type == RP_CMD_STOP;
  for (int i = 0; i < npend; i++) stop |= pend[i].type == RP_CMD_STOP;
  rp_cmd all = { RP_CMD_ALL_OFF, 0xFF, 0, 0, 0.0f }, st = { RP_CMD_STOP, 0, 0, 0, 0.0f };
  npend = 0;
  pend[npend++] = all;
  if (stop) pend[npend++] = st;
}

void rp_cmd_retry(void)
{
  int i = 0;
  while (i < npend && put(pend[i], QN)) i++;
  if (i) { for (int k = i; k < npend; k++) pend[k - i] = pend[k]; npend -= i; }
  if (npend) return;
  for (int k = 0; k < 2; k++)
    for (int t = 0; t < RP_TRACKS; t++)
      if (cc_wait[k][t]) {
        rp_cmd c = { (uint8_t)(k ? RP_CMD_BEND : RP_CMD_PRESSURE), (uint8_t)t, 0, 0, cc_val[k][t] };
        if (!put(c, QN / 2)) return;
        cc_wait[k][t] = 0;
      }
}

int rp_cmd_push(rp_cmd c)
{
  rp_cmd_retry();
  if (critical(c)) {
    if (npend || !put(c, QN)) pend_add(c);
    return 1;                      /* queued or waiting: it will arrive, in order */
  }
  if (npend) return 0;             /* nothing overtakes a waiting note off */
  if (c.type == RP_CMD_PRESSURE || c.type == RP_CMD_BEND) {
    int k = c.type == RP_CMD_BEND;
    if (c.track >= RP_TRACKS) return 0;
    cc_val[k][c.track] = c.f;      /* the newest value wins, whenever it goes in */
    cc_wait[k][c.track] = !put(c, QN / 2);
    return 1;
  }
  return put(c, QN - Q_RESERVE);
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
  npend = 0;
  memset(cc_wait, 0, sizeof cc_wait);
  ST.cued = -1; ST.song_row = -1;
  for (int t = 0; t < RP_TRACKS; t++) ST.step[t] = -1;
  rp_factory_load();                   /* every setting of a fresh project: data/factory/project.txt (ADR 0026) */
  ST.bpm = RP.bpm;
}
