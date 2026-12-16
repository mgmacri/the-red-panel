/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_factory.c: the factory sounds, the default kit and the demo pattern.
 *
 * A sound is written as a short list of differences from the INIT sound (the defaults of RP_PARAM[]) plus its
 * matrix routes – the same way you would describe a patch on a West Coast instrument: "sliders like so, a little
 * fold, envelope to the gate, random to the scan". Every sound patches ENV -> LPG: the router is the only path from
 * the envelope to the gate (see rp_voice.c), and the percussive ones live on the vactrol's ring more than on the
 * envelope.
 *
 * The values are normalised. Handy conversions (rp_params.c): TUNE 0.5 + st / 48 · env decay 0.25 = 33 ms,
 * 0.4 = 105 ms, 0.5 = 220 ms, 0.6 = 480 ms, 0.7 = 1 s · attack 0.3 = 10 ms, 0.6 = 95 ms, 0.8 = 440 ms ·
 * mod ratio 0.333 = 1:1, 0.431 = 1:1.5, 0.5 = 1:2, 0.5975 = 1:3, 0.667 = 1:4 · LFO 0.43 = 1 Hz, 0.667 = 5 Hz.
 *
 * The demo (pattern A01) is a D dorian / D minor pentatonic groove: three vactrol drums, a log bass, a marimba
 * figure with the scan centre locked step by step, kalimba answers, a folded lead that only enters every other bar
 * and a slowly breathing drone. It has to sound good the moment PLAY is pressed (house rule 1).
 */
#include "rp.h"

typedef struct { uint8_t p; float v; } fpar;
typedef struct { uint8_t src, dst; int8_t amt; } froute;
#define NPAR 26
#define NROUTE 7
#define END { 0xFF, 0.0f }
typedef struct {
  const char *name;
  fpar   p[NPAR];              /* ends at p = 0xFF */
  froute r[NROUTE];            /* ends at amt = 0 */
} fsound;

#define HARM(a, b, c, d, e, f, g, h) \
  { RP_H1, a }, { RP_H2, b }, { RP_H3, c }, { RP_H4, d }, { RP_H5, e }, { RP_H6, f }, { RP_H7, g }, { RP_H8, h }
#define ENV RP_SRC_ENV
#define MOD RP_SRC_MOD
#define RND RP_SRC_RANDOM
#define PUL RP_SRC_PULSER
#define PRS RP_SRC_PRESSURE
#define KEY RP_SRC_KEY
#define SVS RP_SRC_SVS
#define PRE RP_SRC_PRESET

static const fsound SOUNDS[] = {
  /* ---- the default kit: tracks 1..8 ---- */
  { "BONGO LO",
    { HARM(1.0f, 0.35f, 0.15f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_FOLD, 0.08f }, { RP_WOOD, 0.55f }, { RP_WOOD_TONE, 0.35f },
      { RP_MOD_RATE, 0.416f }, { RP_FM, 0.12f }, { RP_LPG_DECAY, 0.45f }, { RP_LPG_RESO, 0.35f }, { RP_LPG_VEL, 0.7f },
      { RP_ENV_DEC, 0.25f }, { RP_PAN, 0.4f }, { RP_SEND, 0.22f }, { RP_LEVEL, 0.8f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_PITCH, 6 }, { ENV, RP_DST_FM, 30 }, { PRS, RP_DST_FOLD, 40 } } },
  { "BONGO HI",
    { HARM(1.0f, 0.5f, 0.1f, 0.15f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_FOLD, 0.1f }, { RP_WOOD, 0.5f }, { RP_WOOD_TONE, 0.6f },
      { RP_MOD_RATE, 0.445f }, { RP_FM, 0.15f }, { RP_LPG_DECAY, 0.32f }, { RP_LPG_RESO, 0.4f }, { RP_LPG_VEL, 0.75f },
      { RP_ENV_DEC, 0.2f }, { RP_SCAN_MIX, 0.2f }, { RP_SCAN_CENTER, 0.1f }, { RP_PAN, 0.62f }, { RP_SEND, 0.25f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_PITCH, 8 }, { ENV, RP_DST_FM, 35 }, { RND, RP_DST_SCAN, 15 }, { PRS, RP_DST_FOLD, 40 } } },
  { "WOODBLOCK",
    { HARM(0.8f, 0.2f, 0.6f, 0.0f, 0.3f, 0.0f, 0.1f, 0.0f), { RP_FOLD, 0.2f }, { RP_WOOD, 0.9f }, { RP_WOOD_TONE, 0.85f },
      { RP_LPG_DECAY, 0.12f }, { RP_LPG_RESO, 0.5f }, { RP_ENV_DEC, 0.15f }, { RP_PAN, 0.7f }, { RP_SEND, 0.3f },
      { RP_LEVEL, 0.8f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_PITCH, 10 }, { RND, RP_DST_PAN, 15 } } },
  { "LOG BASS",
    { HARM(1.0f, 0.6f, 0.3f, 0.15f, 0.05f, 0.0f, 0.0f, 0.0f), { RP_FOLD, 0.25f }, { RP_WOOD, 0.6f }, { RP_WOOD_TONE, 0.1f },
      { RP_LPG_DECAY, 0.55f }, { RP_LPG_RESO, 0.25f }, { RP_ENV_DEC, 0.5f }, { RP_SEND, 0.06f }, { RP_LEVEL, 0.82f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FOLD, 35 }, { PRS, RP_DST_FOLD, 40 }, { ENV, RP_DST_PITCH, 3 } } },
  { "MARIMBA",
    { HARM(1.0f, 0.1f, 0.1f, 0.5f, 0.0f, 0.1f, 0.0f, 0.0f), { RP_FOLD, 0.05f }, { RP_WOOD, 0.7f }, { RP_WOOD_TONE, 0.55f },
      { RP_SCAN_MIX, 0.3f }, { RP_SCAN_CENTER, 0.15f }, { RP_SCAN_WIDTH, 0.3f }, { RP_LPG_DECAY, 0.5f }, { RP_ENV_DEC, 0.42f },
      { RP_RND_SMOOTH, 0.0f }, { RP_PAN, 0.36f }, { RP_SEND, 0.3f }, { RP_LEVEL, 0.9f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_SCAN, 30 }, { RND, RP_DST_PAN, 20 }, { PRS, RP_DST_FM, 30 } } },
  { "KALIMBA",
    { HARM(1.0f, 0.2f, 0.0f, 0.0f, 0.3f, 0.4f, 0.0f, 0.1f), { RP_WOOD, 0.4f }, { RP_WOOD_TONE, 0.7f }, { RP_MOD_RATE, 0.5975f },
      { RP_FM, 0.12f }, { RP_LPG_MODE, 0.0f }, { RP_LPG_DECAY, 0.6f }, { RP_LPG_RESO, 0.45f }, { RP_ENV_DEC, 0.5f },
      { RP_FOLD, 0.05f }, { RP_PAN, 0.68f }, { RP_SEND, 0.38f }, { RP_LEVEL, 0.62f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FM, 40 }, { RND, RP_DST_SCAN, 10 }, { PRS, RP_DST_FOLD, 30 } } },
  { "FOLD LEAD",
    { HARM(1.0f, 0.5f, 0.33f, 0.25f, 0.2f, 0.16f, 0.14f, 0.12f), { RP_FOLD, 0.42f }, { RP_SYM, 0.56f }, { RP_WOOD, 0.2f },
      { RP_MOD_RANGE, 0.0f }, { RP_MOD_RATE, 0.68f }, { RP_LPG_DECAY, 0.4f }, { RP_LPG_RESO, 0.3f }, { RP_ENV_ATK, 0.2f },
      { RP_ENV_DEC, 0.5f }, { RP_ENV_MODE, 0.5f }, { RP_PORTA, 0.35f }, { RP_SEND, 0.32f }, { RP_LEVEL, 0.8f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FOLD, 30 }, { PRS, RP_DST_FOLD, 50 }, { MOD, RP_DST_PITCH, 1 }, { PRE, RP_DST_SCAN, 50 } } },
  { "DRONE",
    { HARM(0.7f, 0.6f, 0.6f, 0.5f, 0.5f, 0.5f, 0.4f, 0.4f), { RP_SCAN_MIX, 0.8f }, { RP_SCAN_CENTER, 0.3f }, { RP_SCAN_WIDTH, 0.3f },
      { RP_FOLD, 0.2f }, { RP_WOOD, 0.3f }, { RP_WOOD_TONE, 0.2f }, { RP_MOD_RANGE, 0.0f }, { RP_MOD_RATE, 0.1f },
      { RP_LPG_MODE, 0.0f }, { RP_LPG_DECAY, 0.8f }, { RP_ENV_ATK, 0.8f }, { RP_ENV_DEC, 0.75f }, { RP_ENV_MODE, 0.5f },
      { RP_RND_RATE, 0.3f }, { RP_RND_SMOOTH, 1.0f }, { RP_SEND, 0.5f }, { RP_LEVEL, 0.52f }, END },
    { { ENV, RP_DST_LPG, 70 }, { RND, RP_DST_SCAN, 50 }, { MOD, RP_DST_WIDTH, 20 }, { MOD, RP_DST_PAN, 40 }, { PRS, RP_DST_FOLD, 50 } } },

  /* ---- the rest of the pool ---- */
  { "HARM SWEEP",
    { HARM(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f), { RP_SCAN_MIX, 1.0f }, { RP_SCAN_CENTER, 0.0f }, { RP_SCAN_WIDTH, 0.12f },
      { RP_FOLD, 0.0f }, { RP_WOOD, 0.15f }, { RP_LPG_MODE, 1.0f }, { RP_LPG_DECAY, 0.5f }, { RP_ENV_ATK, 0.72f },
      { RP_ENV_DEC, 0.72f }, { RP_SEND, 0.4f }, { RP_LEVEL, 0.7f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_SCAN, 100 }, { PRS, RP_DST_WIDTH, 60 }, { KEY, RP_DST_SCAN, -20 } } },
  { "BELL 148",
    { HARM(1.0f, 0.0f, 0.6f, 0.0f, 0.5f, 0.3f, 0.0f, 0.4f), { RP_MOD_RATE, 0.6346f }, { RP_FM, 0.3f }, { RP_FOLD, 0.05f },
      { RP_WOOD, 0.1f }, { RP_LPG_DECAY, 0.85f }, { RP_LPG_RESO, 0.3f }, { RP_ENV_DEC, 0.72f }, { RP_SEND, 0.45f },
      { RP_LEVEL, 0.7f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FM, 40 }, { PRS, RP_DST_FM, 40 }, { RND, RP_DST_PAN, 25 } } },
  { "CLAVE",
    { HARM(1.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_TUNE, 0.75f }, { RP_FOLD, 0.1f }, { RP_WOOD, 0.8f },
      { RP_WOOD_TONE, 1.0f }, { RP_LPG_MODE, 1.0f }, { RP_LPG_DECAY, 0.05f }, { RP_ENV_DEC, 0.1f }, { RP_SEND, 0.3f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_PITCH, 4 } } },
  { "ZAP",
    { HARM(1.0f, 0.4f, 0.2f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_FOLD, 0.45f }, { RP_WOOD, 0.1f }, { RP_LPG_DECAY, 0.3f },
      { RP_LPG_RESO, 0.5f }, { RP_ENV_DEC, 0.36f }, { RP_SEND, 0.25f }, { RP_LEVEL, 0.7f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_PITCH, 100 }, { ENV, RP_DST_FOLD, 50 }, { PRS, RP_DST_MODRATE, 50 } } },
  { "BRASS 259",
    { HARM(1.0f, 0.7f, 0.5f, 0.4f, 0.3f, 0.25f, 0.2f, 0.15f), { RP_FOLD, 0.3f }, { RP_SYM, 0.6f }, { RP_WOOD, 0.15f },
      { RP_MOD_RANGE, 0.0f }, { RP_MOD_RATE, 0.667f }, { RP_LPG_MODE, 0.0f }, { RP_LPG_DECAY, 0.3f }, { RP_ENV_ATK, 0.45f },
      { RP_ENV_DEC, 0.45f }, { RP_ENV_MODE, 0.5f }, { RP_SEND, 0.25f }, { RP_LEVEL, 0.7f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FOLD, 45 }, { PRS, RP_DST_FOLD, 40 }, { MOD, RP_DST_PITCH, 1 } } },
  { "SUB PLUCK",
    { HARM(1.0f, 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_TUNE, 0.25f }, { RP_FOLD, 0.1f }, { RP_WOOD, 0.25f },
      { RP_WOOD_TONE, 0.0f }, { RP_LPG_MODE, 0.0f }, { RP_LPG_DECAY, 0.5f }, { RP_ENV_DEC, 0.45f }, { RP_SEND, 0.0f },
      { RP_LEVEL, 0.8f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FOLD, 20 }, { PRS, RP_DST_FOLD, 50 } } },
  { "KRELL BLIP",
    { HARM(1.0f, 0.3f, 0.5f, 0.1f, 0.3f, 0.0f, 0.2f, 0.0f), { RP_SCAN_MIX, 0.5f }, { RP_SCAN_WIDTH, 0.25f }, { RP_FOLD, 0.2f },
      { RP_LPG_DECAY, 0.35f }, { RP_LPG_RESO, 0.4f }, { RP_ENV_ATK, 0.1f }, { RP_ENV_SUS, 0.3f }, { RP_ENV_DEC, 0.38f },
      { RP_ENV_MODE, 1.0f }, { RP_RND_RATE, 0.2f }, { RP_SVS_CLOCK, 0.0f }, { RP_SEND, 0.4f }, { RP_LEVEL, 0.7f }, END },
    { { ENV, RP_DST_LPG, 100 }, { RND, RP_DST_PITCH, 40 }, { RND, RP_DST_PAN, 60 }, { RND, RP_DST_SCAN, 50 }, { ENV, RP_DST_FOLD, 25 } } },
  { "UNCERTAIN",
    { HARM(1.0f, 0.5f, 0.4f, 0.3f, 0.3f, 0.2f, 0.2f, 0.1f), { RP_SCAN_MIX, 0.6f }, { RP_SCAN_WIDTH, 0.3f }, { RP_FOLD, 0.25f },
      { RP_MOD_RATE, 0.572f }, { RP_FM, 0.2f }, { RP_LPG_DECAY, 0.5f }, { RP_ENV_DEC, 0.4f }, { RP_ENV_TRIG, 1.0f },
      { RP_PULSE_MODE, 1.0f }, { RP_PULSE_RATE, 0.556f }, { RP_RND_RATE, 0.45f }, { RP_RND_SMOOTH, 0.5f }, { RP_SEND, 0.4f },
      { RP_LEVEL, 0.7f }, END },
    { { ENV, RP_DST_LPG, 100 }, { RND, RP_DST_SCAN, 80 }, { RND, RP_DST_FOLD, 40 }, { RND, RP_DST_MODRATE, 30 },
      { RND, RP_DST_PAN, 50 } } },
  { "TABLA",
    { HARM(1.0f, 0.5f, 0.2f, 0.3f, 0.0f, 0.1f, 0.0f, 0.0f), { RP_FOLD, 0.12f }, { RP_WOOD, 0.65f }, { RP_WOOD_TONE, 0.4f },
      { RP_MOD_RATE, 0.426f }, { RP_FM, 0.2f }, { RP_LPG_DECAY, 0.55f }, { RP_LPG_RESO, 0.6f }, { RP_ENV_DEC, 0.45f },
      { RP_SEND, 0.25f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_PITCH, -5 }, { PRS, RP_DST_PITCH, 12 }, { ENV, RP_DST_FM, 25 } } },
  { "STEP HARM",
    { HARM(1.0f, 0.8f, 0.8f, 0.7f, 0.7f, 0.6f, 0.6f, 0.5f), { RP_SCAN_MIX, 0.9f }, { RP_SCAN_WIDTH, 0.1f }, { RP_SCAN_CENTER, 0.0f },
      { RP_FOLD, 0.1f }, { RP_LPG_DECAY, 0.45f }, { RP_ENV_DEC, 0.42f }, { RP_SVS_1, 0.0f }, { RP_SVS_2, 0.43f }, { RP_SVS_3, 0.14f },
      { RP_SVS_4, 0.71f }, { RP_SVS_5, 0.29f }, { RP_SEND, 0.35f }, { RP_LEVEL, 0.72f }, END },
    { { ENV, RP_DST_LPG, 100 }, { SVS, RP_DST_SCAN, 100 }, { PRE, RP_DST_FOLD, 40 }, { RND, RP_DST_PAN, 20 } } },
  { "POSSUM",
    { HARM(1.0f, 0.6f, 0.5f, 0.5f, 0.3f, 0.3f, 0.2f, 0.2f), { RP_TUNE, 0.25f }, { RP_FOLD, 0.6f }, { RP_SYM, 0.7f }, { RP_WOOD, 0.5f },
      { RP_WOOD_TONE, 0.3f }, { RP_MOD_RATE, 0.1667f }, { RP_AM, 0.5f }, { RP_FM, 0.15f }, { RP_LPG_DECAY, 0.4f },
      { RP_LPG_RESO, 0.5f }, { RP_ENV_ATK, 0.35f }, { RP_ENV_DEC, 0.5f }, { RP_ENV_MODE, 0.5f }, { RP_SEND, 0.2f },
      { RP_LEVEL, 0.85f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FOLD, 30 }, { PRS, RP_DST_FOLD, 40 }, { ENV, RP_DST_PITCH, -4 },
      { RND, RP_DST_MODRATE, 20 } } },
};
#define NSOUNDS ((int)(sizeof SOUNDS / sizeof SOUNDS[0]))

int rp_factory_sound_count(void) { return NSOUNDS; }

const char *rp_factory_sound_name(int i) { return i >= 0 && i < NSOUNDS ? SOUNDS[i].name : ""; }

void rp_factory_sound(int i, rp_sound *out)
{
  if (i < 0 || i >= NSOUNDS) i = 0;
  const fsound *f = &SOUNDS[i];
  memset(out, 0, sizeof *out);
  for (int p = 0; p < RP_P_COUNT; p++) out->p[p] = RP_PARAM[p].def;
  for (int k = 0; k < NPAR && f->p[k].p < RP_P_COUNT; k++) out->p[f->p[k].p] = f->p[k].v;
  for (int k = 0; k < NROUTE && f->r[k].amt; k++) {
    out->mtx_amt[f->r[k].src][f->r[k].dst] = f->r[k].amt;
    out->mtx_on[f->r[k].src] |= (uint8_t)(1u << f->r[k].dst);
  }
  /* routes that are OFF still get a useful amount, so switching one on from the pads does something at once */
  for (int s = 0; s < RP_SRC_COUNT; s++)
    for (int d = 0; d < RP_DST_COUNT; d++)
      if (!out->mtx_amt[s][d]) out->mtx_amt[s][d] = d == RP_DST_PITCH ? 8 : 40;
  out->preset_v[0] = 0; out->preset_v[1] = 85; out->preset_v[2] = 170; out->preset_v[3] = 255;
  strncpy(out->name, f->name, sizeof out->name - 1);
}

void rp_factory_kit(rp_sound kit[RP_TRACKS])
{
  for (int t = 0; t < RP_TRACKS; t++) rp_factory_sound(t, &kit[t]);
}

/* ---- the demo ------------------------------------------------------------------------------------------------------ */
/* the A:B conditions follow each other as 1:2 2:2 1:3 2:3 3:3 1:4 … */
#define AB(a, b) (RP_C_AB + ((b) - 1) * (b) / 2 - 1 + ((a) - 1))

static void trig(rp_track_seq *s, int step, int note, int vel, int len, int micro, int cond, int flags)
{
  rp_step *x = &s->step[step];
  x->flags = (uint8_t)(RP_ST_TRIG | flags);
  x->note = (uint8_t)note; x->vel = (uint8_t)vel; x->len = (uint8_t)len;
  x->micro = (int8_t)micro; x->cond = (uint8_t)cond; x->retrig = 0;
}

static void lock(rp_track_seq *s, int lane, int param, int step, float v)
{
  s->lock_param[lane] = (uint8_t)param;
  s->lock_val[lane][step] = (uint8_t)(1.0f + v * 254.0f + 0.5f);
}

static void demo(rp_pattern *p)
{
  rp_track_seq *s;
  p->used = 1; p->length = 16; p->swing = 54; p->scale = 4; p->per_track = 0; p->bpm = 108.0f;
  strcpy(p->name, "POSSUM STRUT");
  for (int t = 0; t < RP_TRACKS; t++) {
    s = &p->seq[t];
    memset(s, 0, sizeof *s);
    memset(s->lock_param, 0xFF, sizeof s->lock_param);
    s->length = 16; s->scale = 4;
    for (int i = 0; i < RP_STEPS; i++) { s->step[i].note = 60; s->step[i].vel = 100; s->step[i].len = 4; }
  }
  /* 1 BONGO LO – a tresillo on D */
  s = &p->seq[0];
  trig(s, 0, 50, 112, 2, 0, RP_C_NONE, 0);  trig(s, 3, 50, 84, 2, 0, RP_C_NONE, 0);   trig(s, 6, 50, 98, 2, 0, RP_C_NONE, 0);
  trig(s, 10, 48, 104, 2, 0, RP_C_NONE, 0); trig(s, 13, 50, 72, 2, 3, RP_C_P50, 0);
  /* 2 BONGO HI – answers in the gaps; the accents ring longer (LPG DECAY locked) */
  s = &p->seq[1];
  trig(s, 2, 57, 92, 2, 0, RP_C_NONE, 0);   trig(s, 5, 57, 70, 2, 5, RP_C_NONE, 0);   trig(s, 7, 60, 106, 2, 0, RP_C_NONE, 0);
  trig(s, 9, 57, 62, 2, 4, AB(1, 2), 0);    trig(s, 11, 57, 86, 2, 0, RP_C_NONE, 0);  trig(s, 14, 60, 108, 2, 0, RP_C_NONE, 0);
  trig(s, 15, 62, 78, 2, 0, RP_C_FILL, 0);
  lock(s, 0, RP_LPG_DECAY, 2, 0.2f); lock(s, 0, RP_LPG_DECAY, 7, 0.6f); lock(s, 0, RP_LPG_DECAY, 14, 0.66f);
  /* 3 WOODBLOCK – the backbeat, a ghost now and then */
  s = &p->seq[2];
  trig(s, 4, 74, 104, 2, 0, RP_C_NONE, 0);  trig(s, 12, 74, 108, 2, 0, RP_C_NONE, 0);
  trig(s, 10, 81, 58, 2, 6, RP_C_P25, 0);   trig(s, 15, 74, 66, 2, 4, AB(2, 2), 0);
  /* 4 LOG BASS – D, up through A and F, a slide into G */
  s = &p->seq[3];
  trig(s, 0, 38, 116, 6, 0, RP_C_NONE, 0);  trig(s, 3, 38, 86, 3, 0, RP_C_NONE, 0);   trig(s, 6, 45, 98, 4, 0, RP_C_NONE, 0);
  trig(s, 8, 41, 104, 8, 0, RP_C_NONE, 0);  trig(s, 11, 43, 90, 4, 0, RP_C_NONE, RP_ST_SLIDE);
  trig(s, 14, 36, 96, 4, 0, RP_C_P75, 0);
  /* 5 MARIMBA – D minor pentatonic; the scan centre climbs through the bar (locks), off-beats lean back */
  s = &p->seq[4];
  {
    static const uint8_t ST_[] = { 0, 2, 3, 5, 6, 8, 10, 11, 13, 14, 15 };
    static const uint8_t NT[] = { 62, 69, 72, 67, 65, 74, 69, 67, 72, 65, 62 };
    static const uint8_t VL[] = { 104, 80, 92, 74, 88, 106, 78, 90, 72, 84, 80 };
    for (int i = 0; i < 11; i++) {
      int st = ST_[i];
      trig(s, st, NT[i], VL[i], 3, (st & 1) ? 4 : 0, st == 14 ? AB(1, 2) : (st == 15 ? AB(2, 2) : RP_C_NONE), 0);
      lock(s, 0, RP_SCAN_CENTER, st, 0.08f + 0.045f * (float)st);
    }
    lock(s, 1, RP_LPG_DECAY, 8, 0.68f);
  }
  /* 6 KALIMBA – sparse answers high up */
  s = &p->seq[5];
  trig(s, 4, 81, 84, 4, 0, RP_C_NONE, 0);   trig(s, 7, 77, 76, 4, 5, RP_C_NONE, 0);   trig(s, 10, 84, 70, 4, 0, RP_C_P50, 0);
  trig(s, 12, 79, 82, 6, 0, AB(1, 2), 0);   trig(s, 13, 74, 74, 6, 4, AB(2, 2), 0);
  /* 7 FOLD LEAD – only every other bar: D .. F .. A, the last time round a G */
  s = &p->seq[6];
  trig(s, 0, 62, 96, 14, 0, AB(2, 2), 0);   trig(s, 4, 65, 90, 14, 0, AB(2, 2), RP_ST_SLIDE);
  trig(s, 8, 69, 100, 20, 0, AB(2, 2), RP_ST_SLIDE);  trig(s, 14, 67, 88, 8, 0, AB(4, 4), RP_ST_SLIDE);
  lock(s, 0, RP_FOLD, 8, 0.6f);
  /* 8 DRONE – one long D that breathes with the random scan */
  s = &p->seq[7];
  trig(s, 0, 50, 90, 255, 0, RP_C_NONE, 0);
}

void rp_factory_load(void)
{
  rp_sound kit[RP_TRACKS];
  rp_factory_kit(kit);
  for (int i = 0; i < RP_PATTERNS; i++) {
    rp_pattern *p = &RP.pat[i];
    rp_pattern_init(p);
    /* whatever the editor's idea of an empty pattern is, these must hold for the engine and the voices */
    if (!p->sound[0].name[0]) memcpy(p->sound, kit, sizeof kit);
    p->length = 16; p->swing = 50; p->scale = 4; p->bpm = 108.0f;
    for (int t = 0; t < RP_TRACKS; t++) { p->seq[t].length = 16; p->seq[t].scale = 4; }
  }
  memcpy(RP.pat[0].sound, kit, sizeof kit);
  demo(&RP.pat[0]);

  RP.bpm = 108.0f;
  RP.song_len = 0; RP.song_loop = 0; RP.song_mode = 0; RP.tempo_per_pattern = 0;
  RP.mute = 0; RP.solo = 0; RP.rec = 0; RP.metronome = 0;
  for (int i = 0; i < RP_FX_COUNT; i++) RP.fx[i] = RP_FX_PARAM[i].def;
  memset(&RP.keys, 0, sizeof RP.keys);
  RP.keys.arp_mode = RP_ARP_UP; RP.keys.arp_rate = 3; RP.keys.arp_octaves = 1; RP.keys.arp_gate = 50;
}
