/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_factory.c: the factory sounds, the default kit, the MOTM loop (A01), MOTM FULL (C01 .. D03) and
 * the factory song – the demo.
 *
 * A sound is written as a short list of differences from the INIT sound (the defaults of RP_PARAM[]) plus its
 * matrix routes – the same way you would describe a patch on a West Coast instrument: "sliders like so, a little
 * fold, envelope to the gate, random to the scan". Every sound patches ENV -> LPG: the router is the only path from
 * the envelope to the gate (see rp_voice.c), and the percussive ones live on the vactrol's ring more than on the
 * envelope.
 *
 * The values are normalised. Handy conversions (rp_params.c): TUNE 0.5 + st / 48 · env decay 0.25 = 33 ms,
 * 0.3 = 49 ms, 0.35 = 72 ms, 0.4 = 105 ms, 0.5 = 220 ms, 0.6 = 480 ms, 0.7 = 1 s · attack 0.3 = 10 ms, 0.6 = 95 ms ·
 * mod ratio (HIGH) 0.333 = 1:1, 0.445 = 1:1.59 (drum head), 0.5 = 1:2, 0.516 = 1:2.14, 0.5775 = 1:2.76 (bar mode),
 * 0.667 = 1:4, 0.7389 = 1:5.4 (tine) · LFO 0.43 = 1 Hz, 0.667 = 5 Hz · LEVEL is a square law: x 1.059 = +1 dB.
 * FM is squared (index = 8 fm^2), so ENV -> FM needs 50+ to be heard; the envelope's decay sets how long the clang lasts.
 *
 * VOICED BY MEASUREMENT (tools/render/, notes/sound-qa.md): plucks peak at about -8 .. -5.5 dBFS per voice in their own
 * register, sustained sounds at -13 .. -10 dBFS. The plucks get their brightness from the strike (ENV -> FM / FOLD),
 * which the slow vactrol then takes away faster than the loudness: centroid down to 0.2 – 0.4 of the attack by the
 * time the level is -20 dB, then a soft tail of 300 – 800 ms. WOOD is 0.6 – 1.0 on everything that is wood or skin.
 *
 * VELOCITY (the plucks move 8 – 12 dB in peak between velocity 0.3 and 1.0, and get brighter): velocity only scales the
 * strike and the ENV -> LPG route (rp_voice.c, through LPG VEL), and a strike at full velocity drives the vactrol past
 * the knee of its COMBO level law (x ~ 1.5: everything above velocity ~0.5 sounded the same). So the plucks use LPG VEL
 * 1.0, ENV -> LPG 50 and an ENV ATTACK of 0.22 – 0.28 (5 – 10 ms): rp_voice.c softens the strike by 5 ms / attack when
 * ENV -> LPG is patched, which keeps the vactrol in the steep part of its law. The strike's brightness then follows the
 * envelope's few-ms rise, so ENV -> FM / FOLD are a little higher than they would be with an instant attack.
 *
 * THE DEMO is MOTM FULL (song rows 1 .. 19 = C01 .. D03, 3 min 5 s at 95.9 bpm, notes/motm-full.md): the whole synth
 * segment of the reference recording, with its hand sweep written into the bass's velocities and its drum machine played
 * by an additive "606" kit made of the instrument's own modules (sounds 23 .. 28). Song mode is ON in a fresh project, so
 * PLAY runs it with nothing else pressed (house rule 1: it has to sound good the moment PLAY is pressed). A01 "MOTM" is
 * one bar of it to sweep by hand (song mode off: PLAY loops it). Nothing else: the first demo groove A01 "POSSUM STRUT",
 * its breakdown A02 "BACKBONE" and the first acid pattern A03 "ACID" were removed at the owner's request on 2026-12-17
 * (ADR 0025; tests/fixtures/ keeps them as test data for the sequencer), as was the earlier demo song
 * LANTERN (bank B, ADR 0024). The sounds all stay.
 */
#include "rp.h"

typedef struct { uint8_t p; float v; } fpar;
typedef struct { uint8_t src, dst; int8_t amt; } froute;
#define NPAR 32
#define NROUTE 7
#define END { 0xFF, 0.0f }
typedef struct {
  const char *name;
  fpar   p[NPAR];              /* ends at p = 0xFF */
  froute r[NROUTE];            /* ends at amt = 0 */
} fsound;

#define HARM(a, b, c, d, e, f, g, h) \
  { RP_H1, a }, { RP_H2, b }, { RP_H3, c }, { RP_H4, d }, { RP_H5, e }, { RP_H6, f }, { RP_H7, g }, { RP_H8, h }
/* the additive sawtooth: harmonic k at 1/k (sliders through rp_osc.c's taper a = L (0.2 + 0.8 L), L = slider) */
#define SAW HARM(1.0f, 0.675f, 0.533f, 0.448f, 0.39f, 0.348f, 0.316f, 0.29f)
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
  { "BONGO LO",                 /* membrane: FM at the 1.59 drum-head ratio + folds, both opened by the strike */
    { HARM(1.0f, 0.5f, 0.35f, 0.25f, 0.15f, 0.1f, 0.05f, 0.0f), { RP_FOLD, 0.2f }, { RP_SYM, 0.6f }, { RP_WOOD, 0.75f },
      { RP_WOOD_TONE, 0.45f }, { RP_MOD_RATE, 0.445f }, { RP_FM, 0.2f }, { RP_LPG_DECAY, 0.62f }, { RP_LPG_RESO, 0.4f },
      { RP_LPG_VEL, 1.0f }, { RP_ENV_DEC, 0.35f }, { RP_PAN, 0.34f }, { RP_SEND, 0.2f }, { RP_ENV_ATK, 0.25f }, { RP_LEVEL, 0.95f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FM, 90 }, { ENV, RP_DST_FOLD, 45 }, { ENV, RP_DST_PITCH, 4 }, { PRS, RP_DST_FOLD, 40 } } },
  { "BONGO HI",
    { HARM(1.0f, 0.45f, 0.3f, 0.25f, 0.12f, 0.08f, 0.04f, 0.0f), { RP_FOLD, 0.18f }, { RP_SYM, 0.6f }, { RP_WOOD, 0.7f },
      { RP_WOOD_TONE, 0.62f }, { RP_MOD_RATE, 0.516f }, { RP_FM, 0.18f }, { RP_LPG_DECAY, 0.58f }, { RP_LPG_RESO, 0.45f },
      { RP_LPG_VEL, 1.0f }, { RP_ENV_DEC, 0.3f }, { RP_SCAN_MIX, 0.15f }, { RP_SCAN_CENTER, 0.1f }, { RP_PAN, 0.66f },
      { RP_SEND, 0.22f }, { RP_ENV_ATK, 0.25f }, { RP_LEVEL, 0.88f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FM, 85 }, { ENV, RP_DST_FOLD, 45 }, { ENV, RP_DST_PITCH, 5 }, { RND, RP_DST_SCAN, 15 },
      { PRS, RP_DST_FOLD, 40 } } },
  { "WOODBLOCK",                /* hollow odd harmonics + the 2.76 bar mode, a small bright body, a fast gate */
    { HARM(1.0f, 0.0f, 0.5f, 0.0f, 0.25f, 0.0f, 0.1f, 0.0f), { RP_FOLD, 0.1f }, { RP_WOOD, 1.0f }, { RP_WOOD_TONE, 0.9f },
      { RP_MOD_RATE, 0.5775f }, { RP_LPG_DECAY, 0.46f }, { RP_LPG_RESO, 0.6f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_DEC, 0.2f },
      { RP_PAN, 0.76f }, { RP_SEND, 0.3f }, { RP_ENV_ATK, 0.25f }, { RP_LEVEL, 0.79f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FM, 60 }, { ENV, RP_DST_PITCH, 6 }, { RND, RP_DST_PAN, 15 } } },
  { "LOG BASS",                 /* a big hollow log: odd-leaning sliders, the darkest body, folds on the strike */
    { HARM(1.0f, 0.35f, 0.6f, 0.1f, 0.15f, 0.0f, 0.05f, 0.0f), { RP_FOLD, 0.15f }, { RP_SYM, 0.62f }, { RP_WOOD, 0.85f },
      { RP_WOOD_TONE, 0.05f }, { RP_MOD_RATE, 0.333f }, { RP_LPG_DECAY, 0.66f }, { RP_LPG_RESO, 0.3f }, { RP_LPG_VEL, 1.0f },
      { RP_ENV_DEC, 0.45f }, { RP_SEND, 0.05f }, { RP_ENV_ATK, 0.22f }, { RP_LEVEL, 0.95f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FOLD, 55 }, { ENV, RP_DST_FM, 55 }, { PRS, RP_DST_FOLD, 40 }, { ENV, RP_DST_PITCH, 2 } } },
  { "MARIMBA",                  /* the tuned bar: fundamental + 4th (+ a hint of the 10th), the mallet opens the scan */
    { HARM(1.0f, 0.0f, 0.06f, 0.5f, 0.0f, 0.12f, 0.0f, 0.15f), { RP_FOLD, 0.06f }, { RP_WOOD, 0.8f }, { RP_WOOD_TONE, 0.6f },
      { RP_SCAN_MIX, 0.3f }, { RP_SCAN_CENTER, 0.15f }, { RP_SCAN_WIDTH, 0.3f }, { RP_MOD_RATE, 0.667f }, { RP_LPG_DECAY, 0.72f },
      { RP_LPG_RESO, 0.3f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_DEC, 0.35f }, { RP_PAN, 0.3f }, { RP_SEND, 0.28f }, { RP_ENV_ATK, 0.25f },
      { RP_LEVEL, 0.90f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_SCAN, 55 }, { ENV, RP_DST_FM, 35 }, { ENV, RP_DST_FOLD, 20 }, { RND, RP_DST_PAN, 20 },
      { PRS, RP_DST_FM, 30 } } },
  { "KALIMBA",                  /* a tine: an inharmonic clang (FM at 5.4) that dies at once over a long sine ring */
    { HARM(1.0f, 0.08f, 0.0f, 0.0f, 0.1f, 0.25f, 0.0f, 0.0f), { RP_FOLD, 0.03f }, { RP_WOOD, 0.6f }, { RP_WOOD_TONE, 0.85f },
      { RP_MOD_RATE, 0.7389f }, { RP_LPG_DECAY, 0.82f }, { RP_LPG_RESO, 0.25f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_DEC, 0.42f },
      { RP_PAN, 0.72f }, { RP_SEND, 0.35f }, { RP_ENV_ATK, 0.25f }, { RP_LEVEL, 0.79f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FM, 60 }, { RND, RP_DST_SCAN, 10 }, { PRS, RP_DST_FOLD, 30 } } },
  { "FOLD LEAD",                /* the 259: a saw-like slider set into the folder, the envelope and pressure open it */
    { HARM(1.0f, 0.5f, 0.33f, 0.25f, 0.2f, 0.16f, 0.14f, 0.12f), { RP_FOLD, 0.3f }, { RP_SYM, 0.56f }, { RP_WOOD, 0.35f },
      { RP_MOD_RANGE, 0.0f }, { RP_MOD_RATE, 0.68f }, { RP_LPG_DECAY, 0.45f }, { RP_LPG_RESO, 0.3f }, { RP_ENV_ATK, 0.25f },
      { RP_ENV_DEC, 0.55f }, { RP_ENV_MODE, 0.5f }, { RP_PORTA, 0.35f }, { RP_SEND, 0.3f }, { RP_LPG_VEL, 0.9f },
      { RP_LEVEL, 0.65f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FOLD, 35 }, { PRS, RP_DST_FOLD, 50 }, { MOD, RP_DST_PITCH, 1 }, { PRE, RP_DST_SCAN, 50 } } },
  { "DRONE",                    /* self-cycling swells (E.MODE CYCLE): one held key / a HOLD / an endless step and it
                                   breathes by itself – the cycle runs only while the gate is up, so STOP and ALL OFF
                                   still silence it (rp_mod.c); random scan, a slow LFO walking it across the field */
    { HARM(0.7f, 0.6f, 0.6f, 0.5f, 0.5f, 0.5f, 0.4f, 0.4f), { RP_SCAN_MIX, 0.8f }, { RP_SCAN_CENTER, 0.3f }, { RP_SCAN_WIDTH, 0.3f },
      { RP_FOLD, 0.2f }, { RP_WOOD, 0.5f }, { RP_WOOD_TONE, 0.15f }, { RP_MOD_RANGE, 0.0f }, { RP_MOD_RATE, 0.1f },
      { RP_LPG_MODE, 0.0f }, { RP_LPG_DECAY, 0.8f }, { RP_ENV_ATK, 0.8f }, { RP_ENV_DEC, 0.75f }, { RP_ENV_MODE, 1.0f },
      { RP_RND_RATE, 0.3f }, { RP_RND_SMOOTH, 1.0f }, { RP_SEND, 0.45f }, { RP_LEVEL, 0.53f }, END },
    { { ENV, RP_DST_LPG, 70 }, { RND, RP_DST_SCAN, 50 }, { MOD, RP_DST_WIDTH, 20 }, { MOD, RP_DST_PAN, 40 }, { PRS, RP_DST_FOLD, 50 } } },

  /* ---- the rest of the pool ---- */
  { "HARM SWEEP",               /* a narrow window walking up the harmonic series and back down */
    { HARM(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f), { RP_SCAN_MIX, 1.0f }, { RP_SCAN_CENTER, 0.0f }, { RP_SCAN_WIDTH, 0.15f },
      { RP_FOLD, 0.0f }, { RP_WOOD, 0.3f }, { RP_WOOD_TONE, 0.4f }, { RP_MOD_RANGE, 0.0f }, { RP_MOD_RATE, 0.3f },
      { RP_LPG_MODE, 0.5f }, { RP_LPG_DECAY, 0.6f }, { RP_ENV_ATK, 0.72f }, { RP_ENV_DEC, 0.75f }, { RP_SEND, 0.4f },
      { RP_LPG_VEL, 0.9f }, { RP_LEVEL, 0.66f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_SCAN, 100 }, { MOD, RP_DST_WIDTH, 20 }, { PRS, RP_DST_WIDTH, 60 },
      { KEY, RP_DST_SCAN, -20 } } },
  { "BELL 148",                 /* FM at the inharmonic 2.76 ratio over odd-heavy sliders, a long slow vactrol */
    { HARM(1.0f, 0.0f, 0.6f, 0.0f, 0.5f, 0.3f, 0.0f, 0.4f), { RP_MOD_RATE, 0.5775f }, { RP_FM, 0.25f }, { RP_FOLD, 0.05f },
      { RP_WOOD, 0.15f }, { RP_WOOD_TONE, 0.9f }, { RP_LPG_DECAY, 0.85f }, { RP_LPG_RESO, 0.3f }, { RP_ENV_DEC, 0.6f },
      { RP_SEND, 0.45f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.25f }, { RP_LEVEL, 0.72f }, END },
    { { ENV, RP_DST_LPG, 60 }, { ENV, RP_DST_FM, 40 }, { PRS, RP_DST_FM, 40 }, { RND, RP_DST_PAN, 25 } } },
  { "CLAVE",                    /* a hard little stick: an octave up, nearly pure, the bar mode on the click */
    { HARM(1.0f, 0.0f, 0.15f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_TUNE, 0.75f }, { RP_FOLD, 0.05f }, { RP_WOOD, 0.9f },
      { RP_WOOD_TONE, 1.0f }, { RP_MOD_RATE, 0.5775f }, { RP_LPG_DECAY, 0.48f }, { RP_LPG_RESO, 0.55f }, { RP_ENV_DEC, 0.15f },
      { RP_SEND, 0.3f }, { RP_PAN, 0.3f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.25f }, { RP_LEVEL, 0.85f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FM, 45 }, { ENV, RP_DST_PITCH, 3 } } },
  { "ZAP",
    { HARM(1.0f, 0.4f, 0.2f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_FOLD, 0.45f }, { RP_WOOD, 0.1f }, { RP_LPG_DECAY, 0.3f },
      { RP_LPG_RESO, 0.5f }, { RP_ENV_DEC, 0.36f }, { RP_SEND, 0.25f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.22f },
      { RP_LEVEL, 0.80f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_PITCH, 100 }, { ENV, RP_DST_FOLD, 50 }, { PRS, RP_DST_MODRATE, 50 } } },
  { "BRASS 259",                /* a slow envelope into the folder: the timbre opens after the note does */
    { HARM(1.0f, 0.7f, 0.5f, 0.4f, 0.3f, 0.25f, 0.2f, 0.15f), { RP_FOLD, 0.25f }, { RP_SYM, 0.6f }, { RP_WOOD, 0.25f },
      { RP_MOD_RANGE, 0.0f }, { RP_MOD_RATE, 0.667f }, { RP_LPG_MODE, 0.0f }, { RP_LPG_DECAY, 0.4f }, { RP_ENV_ATK, 0.45f },
      { RP_ENV_DEC, 0.5f }, { RP_ENV_MODE, 0.5f }, { RP_SEND, 0.25f }, { RP_LPG_VEL, 0.8f }, { RP_LEVEL, 0.62f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FOLD, 50 }, { PRS, RP_DST_FOLD, 40 }, { MOD, RP_DST_PITCH, 1 } } },
  { "SUB PLUCK",
    { HARM(1.0f, 0.35f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_TUNE, 0.25f }, { RP_FOLD, 0.15f }, { RP_WOOD, 0.4f },
      { RP_WOOD_TONE, 0.0f }, { RP_LPG_MODE, 0.5f }, { RP_LPG_DECAY, 0.62f }, { RP_ENV_DEC, 0.45f }, { RP_SEND, 0.0f },
      { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.22f }, { RP_LEVEL, 0.81f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FOLD, 30 }, { PRS, RP_DST_FOLD, 50 } } },
  { "KRELL BLIP",               /* the self-cycling envelope re-strikes; each cycle draws a new random pitch / scan */
    { HARM(1.0f, 0.3f, 0.5f, 0.1f, 0.3f, 0.0f, 0.2f, 0.0f), { RP_SCAN_MIX, 0.5f }, { RP_SCAN_WIDTH, 0.25f }, { RP_FOLD, 0.2f },
      { RP_WOOD, 0.4f }, { RP_LPG_DECAY, 0.55f }, { RP_LPG_RESO, 0.4f }, { RP_ENV_ATK, 0.28f }, { RP_ENV_SUS, 0.0f },
      { RP_ENV_DEC, 0.42f }, { RP_ENV_MODE, 1.0f }, { RP_RND_RATE, 0.2f }, { RP_SEND, 0.4f }, { RP_LPG_VEL, 1.0f },
      { RP_LEVEL, 0.92f }, END },
    { { ENV, RP_DST_LPG, 50 }, { RND, RP_DST_PITCH, 40 }, { RND, RP_DST_PAN, 60 }, { RND, RP_DST_SCAN, 50 }, { ENV, RP_DST_FOLD, 25 } } },
  { "UNCERTAIN",                /* the pulser strikes the gate, the source of uncertainty moves everything else */
    { HARM(1.0f, 0.5f, 0.4f, 0.3f, 0.3f, 0.2f, 0.2f, 0.1f), { RP_SCAN_MIX, 0.6f }, { RP_SCAN_WIDTH, 0.3f }, { RP_FOLD, 0.25f },
      { RP_WOOD, 0.45f }, { RP_MOD_RATE, 0.572f }, { RP_FM, 0.2f }, { RP_LPG_DECAY, 0.55f }, { RP_ENV_DEC, 0.4f },
      { RP_ENV_TRIG, 1.0f }, { RP_PULSE_MODE, 1.0f }, { RP_PULSE_RATE, 0.556f }, { RP_RND_RATE, 0.45f }, { RP_RND_SMOOTH, 0.5f },
      { RP_SEND, 0.4f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.25f }, { RP_LEVEL, 1.00f }, END },
    { { ENV, RP_DST_LPG, 50 }, { RND, RP_DST_SCAN, 80 }, { RND, RP_DST_FOLD, 40 }, { RND, RP_DST_MODRATE, 30 },
      { RND, RP_DST_PAN, 50 } } },
  { "TABLA",                    /* the pitch rises as the head relaxes; pressure bends it like a palm on the skin */
    { HARM(1.0f, 0.5f, 0.2f, 0.3f, 0.0f, 0.1f, 0.0f, 0.0f), { RP_FOLD, 0.12f }, { RP_WOOD, 0.7f }, { RP_WOOD_TONE, 0.4f },
      { RP_MOD_RATE, 0.426f }, { RP_FM, 0.25f }, { RP_LPG_DECAY, 0.6f }, { RP_LPG_RESO, 0.6f }, { RP_ENV_DEC, 0.45f },
      { RP_SEND, 0.25f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.25f }, { RP_LEVEL, 0.96f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_PITCH, -5 }, { PRS, RP_DST_PITCH, 12 }, { ENV, RP_DST_FM, 45 } } },
  { "STEP HARM",
    { HARM(1.0f, 0.8f, 0.8f, 0.7f, 0.7f, 0.6f, 0.6f, 0.5f), { RP_SCAN_MIX, 0.9f }, { RP_SCAN_WIDTH, 0.1f }, { RP_SCAN_CENTER, 0.0f },
      { RP_FOLD, 0.1f }, { RP_WOOD, 0.5f }, { RP_LPG_DECAY, 0.55f }, { RP_ENV_DEC, 0.42f }, { RP_SVS_1, 0.0f }, { RP_SVS_2, 0.43f },
      { RP_SVS_3, 0.14f }, { RP_SVS_4, 0.71f }, { RP_SVS_5, 0.29f }, { RP_SEND, 0.35f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.25f },
      { RP_LEVEL, 0.96f }, END },
    { { ENV, RP_DST_LPG, 50 }, { SVS, RP_DST_SCAN, 100 }, { PRE, RP_DST_FOLD, 40 }, { RND, RP_DST_PAN, 20 } } },
  { "POSSUM",
    { HARM(1.0f, 0.6f, 0.5f, 0.5f, 0.3f, 0.3f, 0.2f, 0.2f), { RP_TUNE, 0.25f }, { RP_FOLD, 0.6f }, { RP_SYM, 0.7f }, { RP_WOOD, 0.5f },
      { RP_WOOD_TONE, 0.3f }, { RP_MOD_RATE, 0.1667f }, { RP_AM, 0.5f }, { RP_FM, 0.15f }, { RP_LPG_DECAY, 0.45f },
      { RP_LPG_RESO, 0.5f }, { RP_ENV_ATK, 0.35f }, { RP_ENV_DEC, 0.5f }, { RP_ENV_MODE, 0.5f }, { RP_SEND, 0.2f },
      { RP_LPG_VEL, 1.0f }, { RP_LEVEL, 0.84f }, END },
    { { ENV, RP_DST_LPG, 100 }, { ENV, RP_DST_FOLD, 30 }, { PRS, RP_DST_FOLD, 40 }, { ENV, RP_DST_PITCH, -4 },
      { RND, RP_DST_MODRATE, 20 } } },

  /* ---- acid through a low pass gate (notes/acid.md) ---- */
  { "ACID 292",                 /* an additive 1/n saw (the eight sliders), the folder only as a bandwidth extender, into a
                                   resonant LOWPASS gate: plain notes squelch from ~1 kHz, accents from ~3 kHz */
    { SAW, { RP_FOLD, 0.42f }, { RP_WOOD, 0.0f }, { RP_LPG_MODE, 0.0f }, { RP_LPG_DECAY, 0.62f }, { RP_LPG_RESO, 0.88f },
      { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.27f }, { RP_ENV_DEC, 0.35f }, { RP_ENV_MODE, 0.5f }, { RP_PORTA, 0.3f }, { RP_SEND, 0.1f }, { RP_LEVEL, 0.85f }, END },
    { { ENV, RP_DST_LPG, 50 }, { PRS, RP_DST_LPG, 40 }, { RND, RP_DST_FOLD, 3 } } },
  { "ACID COMBO",               /* the same saw through COMBO: the level law is the gate's own, a brighter, plucky bongo-acid */
    { SAW, { RP_FOLD, 0.42f }, { RP_WOOD, 0.0f }, { RP_LPG_MODE, 0.5f }, { RP_LPG_DECAY, 0.5f }, { RP_LPG_RESO, 0.75f },
      { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.27f }, { RP_ENV_DEC, 0.3f }, { RP_ENV_MODE, 0.5f }, { RP_PORTA, 0.3f }, { RP_SEND, 0.12f }, { RP_LEVEL, 0.92f }, END },
    { { ENV, RP_DST_LPG, 50 }, { PRS, RP_DST_LPG, 40 }, { RND, RP_DST_FOLD, 3 } } },
  { "ACID SLOW",                /* a very slow vactrol: long, vowel-like sweeps that overlap, so the memory stacks */
    { SAW, { RP_FOLD, 0.42f }, { RP_WOOD, 0.0f }, { RP_LPG_MODE, 0.0f }, { RP_LPG_DECAY, 0.85f }, { RP_LPG_RESO, 0.9f },
      { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.3f }, { RP_ENV_DEC, 0.5f }, { RP_ENV_MODE, 0.5f }, { RP_PORTA, 0.4f }, { RP_SEND, 0.25f }, { RP_LEVEL, 0.85f }, END },
    { { ENV, RP_DST_LPG, 60 }, { PRS, RP_DST_LPG, 40 }, { RND, RP_DST_FOLD, 3 } } },

  /* ---- matched to the measured reference recording (notes/acid-tuning.md) ---- */
  { "MOTM ACID",                /* the reference: an additive 1/k saw (SERIES on, H1 +4.5 dB) into LOWPASS at Q ~4.8; the sweep
                                   knob is the ENV -> LPG amount (6..13 dark/gated .. 32 mid .. 60 wide open), DECAY the release; GATE
                                   LEVEL a small floor (the dark rests sit ~22 dB down, as the reference's); the gate is a bare
                                   gate (E.DECAY 0): no strike, the cell's own turn-on (notes/acid-tuning.md s. 9) */
    { HARM(1.0f, 0.509f, 0.3925f, 0.2823f, 0.25f, 0.2074f, 0.1993f, 0.1824f), { RP_SERIES, 1.0f }, { RP_FINE, 0.375f },
      { RP_FOLD, 0.0f }, { RP_WOOD, 0.0f }, { RP_LPG_MODE, 0.0f }, { RP_LPG_LEVEL, 0.024f },
      { RP_LPG_DECAY, 0.66f }, { RP_LPG_RESO, 0.70f }, { RP_LPG_VEL, 0.0f }, { RP_ENV_ATK, 0.2f }, { RP_ENV_DEC, 0.0f },
      { RP_ENV_MODE, 0.5f }, { RP_SEND, 0.08f }, { RP_LEVEL, 0.85f }, END },
    { { ENV, RP_DST_LPG, 32 }, { PRS, RP_DST_LPG, 40 } } },

  /* ---- the 606 kit of MOTM FULL (C01 .. D03, notes/motm-full.md, notes/noise-fg.md): a TR-606 read from the
     instrument's own modules – the additive oscillator, the 266-style NOISE source and the 281-style function generator
     (FG) – through the vactrol in GATE mode; no samples ---- */
  { "606 KICK",                 /* a sine (H1 alone) whose pitch the FG pulls 30 semitones down (FG > PITCH, decay
                                   ~200 ms: 228 -> 48 Hz at note 30), through the GATE vactrol; the click is the
                                   strike's FM (ENV -> FM) on a 36 ms envelope */
    { HARM(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_FOLD, 0.0f }, { RP_WOOD, 0.0f }, { RP_MOD_RATE, 0.865f },
      { RP_LPG_MODE, 1.0f }, { RP_LPG_DECAY, 0.692f }, { RP_LPG_RESO, 0.0f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.0f },
      { RP_ENV_DEC, 0.261f }, { RP_SEND, 0.0f }, { RP_LEVEL, 1.0f }, { RP_FG_DEC, 0.573f }, { RP_FG_PITCH, 0.898f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FM, 25 } } },
  { "606 SNARE",                /* a tone (H1 + H3, 4 st down, FM'd at an inharmonic ratio) under a FLAT noise burst
                                   that the FG opens on the strike (FG > NOISE 53 %, ~150 ms); COMBO vactrol */
    { HARM(0.551f, 0.01f, 0.205f, 0.082f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_TUNE, 0.4167f }, { RP_SCAN_TILT, 0.468f },
      { RP_FOLD, 0.0f }, { RP_SYM, 0.614f }, { RP_WOOD, 0.0f }, { RP_WOOD_TONE, 0.0f }, { RP_MOD_RATE, 0.703f },
      { RP_MOD_SHAPE, 0.166f }, { RP_FM, 0.394f }, { RP_AM, 0.311f }, { RP_LPG_MODE, 0.5f }, { RP_LPG_DECAY, 0.763f },
      { RP_LPG_RESO, 0.0f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_ATK, 0.0f }, { RP_ENV_DEC, 0.388f }, { RP_SEND, 0.0f },
      { RP_LEVEL, 1.0f }, { RP_NOISE, 0.943f }, { RP_NOISE_COLOR, 0.5f }, { RP_FG_DEC, 0.545f }, { RP_FG_NOISE, 0.534f },
      END },
    { { ENV, RP_DST_LPG, 50 }, { PRS, RP_DST_FM, 30 } } },
  { "606 HAT",                  /* the series (SERIES) folded and FM'd + AM'd by a bent square at an odd ratio – the
                                   metallic body 4 - 12 kHz – with HIGH noise as the sizzle; a short GATE vactrol */
    { HARM(0.557f, 1.0f, 0.065f, 0.062f, 0.496f, 0.082f, 0.286f, 0.827f), { RP_TUNE, 0.5417f }, { RP_SERIES, 1.0f },
      { RP_SCAN_TILT, 0.760f }, { RP_FOLD, 0.687f }, { RP_SYM, 0.603f }, { RP_WOOD, 0.313f }, { RP_WOOD_TONE, 0.221f },
      { RP_MOD_RATE, 0.754f }, { RP_MOD_SHAPE, 0.862f }, { RP_FM, 0.283f }, { RP_AM, 0.202f }, { RP_LPG_MODE, 1.0f },
      { RP_LPG_DECAY, 0.410f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_DEC, 0.196f }, { RP_SEND, 0.0f }, { RP_LEVEL, 1.0f },
      { RP_NOISE, 0.894f }, { RP_NOISE_COLOR, 1.0f }, { RP_FG_DEC, 0.522f }, { RP_FG_NOISE, 0.272f }, END },
    { { ENV, RP_DST_LPG, 100 }, { PRS, RP_DST_FM, 30 } } },
  { "606 OPENHAT",              /* full sliders under heavy sine FM (index 8) + AM: a peak near 5.8 kHz with skirts, longer */
    { HARM(0.898f, 0.334f, 0.634f, 0.533f, 0.83f, 0.118f, 0.119f, 0.717f), { RP_TUNE, 0.479f }, { RP_SCAN_TILT, 0.525f },
      { RP_FOLD, 0.101f }, { RP_SYM, 0.7f }, { RP_WOOD, 0.016f }, { RP_WOOD_TONE, 0.905f }, { RP_MOD_RATE, 0.53f },
      { RP_MOD_SHAPE, 0.0f }, { RP_FM, 1.0f }, { RP_AM, 0.55f }, { RP_LPG_MODE, 1.0f }, { RP_LPG_DECAY, 0.73f },
      { RP_LPG_VEL, 1.0f }, { RP_ENV_DEC, 0.344f }, { RP_SEND, 0.0f }, { RP_LEVEL, 1.0f }, END },
    { { ENV, RP_DST_LPG, 50 }, { PRS, RP_DST_FM, 30 } } },
  { "606 CYMBAL",               /* the series an octave up (TUNE +12 st), folded, FM'd + AM'd by a near-square
                                   at a non-integer ratio – line clusters 4.5 - 14 kHz – over HIGH noise the FG lifts */
    { HARM(0.0f, 0.266f, 0.315f, 0.544f, 0.409f, 0.188f, 0.921f, 0.720f), { RP_TUNE, 0.75f }, { RP_SERIES, 1.0f },
      { RP_SCAN_TILT, 0.5f }, { RP_FOLD, 0.430f }, { RP_SYM, 0.497f }, { RP_WOOD, 0.083f }, { RP_WOOD_TONE, 0.571f },
      { RP_MOD_RATE, 0.890f }, { RP_MOD_SHAPE, 0.728f }, { RP_FM, 0.335f }, { RP_AM, 0.482f }, { RP_LPG_MODE, 1.0f },
      { RP_LPG_DECAY, 0.7f }, { RP_LPG_RESO, 0.3f }, { RP_LPG_VEL, 1.0f }, { RP_ENV_DEC, 0.303f }, { RP_SEND, 0.0f }, { RP_LEVEL, 1.0f },
      { RP_NOISE, 0.732f }, { RP_NOISE_COLOR, 1.0f }, { RP_FG_DEC, 0.536f }, { RP_FG_NOISE, 0.205f }, END },
    { { ENV, RP_DST_LPG, 50 }, { PRS, RP_DST_FM, 30 } } },
  { "606 TOM",                  /* the kick's recipe a fifth higher: the FG pulls 14 semitones in ~100 ms, a little body */
    { HARM(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f), { RP_FOLD, 0.0f }, { RP_WOOD, 0.2f }, { RP_WOOD_TONE, 0.3f },
      { RP_MOD_RATE, 0.865f }, { RP_LPG_MODE, 1.0f }, { RP_LPG_DECAY, 0.6f }, { RP_LPG_RESO, 0.0f }, { RP_LPG_VEL, 1.0f },
      { RP_ENV_ATK, 0.0f }, { RP_ENV_DEC, 0.3f }, { RP_SEND, 0.05f }, { RP_LEVEL, 0.85f }, { RP_FG_DEC, 0.5f },
      { RP_FG_PITCH, 0.770f }, END },
    { { ENV, RP_DST_LPG, 50 }, { ENV, RP_DST_FM, 18 } } },
};
#define NSOUNDS ((int)(sizeof SOUNDS / sizeof SOUNDS[0]))
/* A sound's place in this pool is not stored anywhere: a pattern keeps full copies of its eight sounds (rp_store.c
   saves the parameters and the name), and the browse finds a track's sound by its name (rp_ui.c sound_find). So a
   sound can be removed or inserted; only the names must stay unique (ADR 0024). */
#define SND_MOTM      22
#define SND_606       23      /* 606 KICK, SNARE, HAT, OPENHAT, CYMBAL, TOM (23 .. 28; notes/motm-full.md) */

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

/* ---- the patterns ---------------------------------------------------------------------------------------------- */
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

static void tracks_clear(rp_pattern *p, int len)
{
  for (int t = 0; t < RP_TRACKS; t++) {
    rp_track_seq *s = &p->seq[t];
    memset(s, 0, sizeof *s);
    memset(s->lock_param, 0xFF, sizeof s->lock_param);
    s->length = (uint8_t)len; s->scale = 4;
    for (int i = 0; i < RP_STEPS; i++) { s->step[i].note = 60; s->step[i].vel = 100; s->step[i].len = 4; }
  }
}

/* A01 "MOTM" (A04 until 2026-12-17, ADR 0025): the reference recording's line (notes/reference-analysis.md,
 * notes/acid-tuning.md). One sawtooth drones
 * the whole time; an 8-step pitch loop F#1 C3 F#1 F#2 C2 F#2 F#2 D#1 runs under a separate 16-step GATE pattern that
 * only lights the vactrol (ON on 0 2 4-5 7-9 11 13-14, a gate is a whole step). The rests are the filter closing; the
 * oscillator never stops (MOTM ACID: LOWPASS, the gate's floor GATE LEVEL keeps it sounding).
 * How the instrument plays it with no special trig type: the trigs sit only on the gate's ON steps (their length = the
 * gate, 1 / 2 / 3 steps), and EVERY step carries a TUNE lock – on a trig it is the note itself (0 st), on the other steps
 * it is a trigless lock trig that moves the pitch without striking or retriggering anything (locks hold until the next
 * trig or lock trig; TUNE is added after portamento, so the jump is instant, as in the reference: no glide).
 * 95.9 bpm stored in the pattern (it plays at it while BPM/PAT is on, as in the factory project). No drums by default:
 * T2 / T3 carry a kick and an 8th hat on the FILL condition – hold FILL for the reference's drum section. */
#define MOTM_PAT 0      /* A01 (it was A04 until 2026-12-17, ADR 0025) */
static void motm(rp_pattern *p)
{
  /* the 16 steps: gate (0 = low, n = a gate of n steps begins here, -1 = held), the pitch (MIDI, A440 – the sound's
     FINE -25 c makes it the reference's), so the note of an ON step and the TUNE lock of every other step follow */
  static const int8_t GATE16[16] = { 1, 0, 1, 0, 2, -1, 0, 3, -1, -1, 0, 1, 0, 2, -1, 0 };
  static const uint8_t PITCH8[8] = { 30, 48, 30, 42, 36, 42, 42, 27 };     /* F#1 C3 F#1 F#2 C2 F#2 F#2 D#1 */
  rp_track_seq *s;
  p->used = 1; p->length = 16; p->swing = 50; p->scale = 4; p->per_track = 0; p->bpm = 95.9f;
  strcpy(p->name, "MOTM");
  tracks_clear(p, 16);
  rp_factory_sound(SND_MOTM, &p->sound[0]);
  rp_factory_sound(0, &p->sound[1]);                                      /* BONGO LO as the kick */
  p->sound[1].p[RP_LEVEL] = 0.85f; p->sound[1].p[RP_SEND] = 0.05f; p->sound[1].p[RP_PAN] = 0.5f;
  p->sound[2].p[RP_LEVEL] = 0.6f;

  s = &p->seq[0];
  int base = PITCH8[0];
  for (int st = 0; st < 16; st++) {
    int pitch = PITCH8[st & 7];
    if (GATE16[st] > 0) { trig(s, st, pitch, 100, GATE16[st] * 4, 0, RP_C_NONE, 0); base = pitch; }
    else s->step[st].flags = RP_ST_LOCK;
    lock(s, 0, RP_TUNE, st, 0.5f + (float)(pitch - base) / 48.0f);
  }
  /* 2 BONGO LO – a kick on the quarters, only while FILL is held; 3 WOODBLOCK – a quiet 8th hat, FILL only */
  s = &p->seq[1];
  for (int st = 0; st < 16; st += 4) { trig(s, st, 43, 112, 2, 0, RP_C_FILL, 0); lock(s, 0, RP_LPG_DECAY, st, 0.5f); }
  s = &p->seq[2];
  for (int st = 2; st < 16; st += 4) trig(s, st, 91, 58, 1, 0, RP_C_FILL, 0);
  for (int st = 0; st < 16; st += 4) trig(s, st, 91, 34, 1, 0, RP_C_FILL, 0);
}

/* ---- MOTM FULL: the reference's whole synth segment (63.4 .. 247.6 s) as a chain of 4-bar patterns ------------ */
#define MF_PAT   32             /* C01: the chain's first pattern (C01 .. D03) */
#define MF_BARS  74
#define MF_NPAT  ((MF_BARS + 3) / 4)
#define MF_BASS_LV 0.757f       /* the bass's LEVEL in the chain (MOTM ACID's 0.85 - 2 dB: the drums sit 2 dB under it) */
#define MF_AMT   72             /* the bass's ENV -> LPG amount in the chain: a gate's velocity v sets the sweep v x 72 / 127 */
enum { MB_GATE, MB_PING, MB_HOLD };          /* the bass per bar: the 16-step gate pattern, a ping on every step, legato */
enum { MD_NONE, MD_ENTRY, MD_E1, MD_E1S, MD_SN, MD_SNO, MD_CY, MD_K4, MD_END };   /* the drums per bar */
/* MF-DATA BEGIN – written by tools/render/m606.py gen (the closed-loop sweep fit against the reference); do not edit by hand */
#define MF_PING 3            /* a ping's length in 1/4 steps */
static const uint8_t MF_MODE[MF_BARS] = {
  MB_HOLD, MB_HOLD, MB_HOLD, MB_HOLD, MB_HOLD, MB_GATE, MB_GATE, MB_GATE,
  MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE,
  MB_GATE, MB_PING, MB_PING, MB_PING, MB_PING, MB_PING, MB_PING, MB_PING,
  MB_PING, MB_PING, MB_PING, MB_PING, MB_PING, MB_PING, MB_PING, MB_PING,
  MB_PING, MB_PING, MB_PING, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE,
  MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE,
  MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE,
  MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE,
  MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE, MB_GATE,
  MB_GATE, MB_GATE,
};
static const uint8_t MF_DRUM[MF_BARS] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 4, 4, 4, 4, 4, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
/* MF_VEL: the bass's velocity per step = the hand on the sweep knob (ENV -> LPG = v x MF_AMT / 127), 0 = no note */
static const uint8_t MF_VEL[MF_BARS][16] = {
  {   0,   0,   0,   0,   0,   0,   0,  15,  11,  20,  24,  35,  38,  43,  48,  49 },   /* bar  0   62.3 s H */
  {  50,  51,  52,  46,  49,  41,  44,  46,  46,  46,  47,  44,  46,  44,  44,  44 },   /* bar  1   64.8 s H */
  {  44,  44,  44,  44,  45,  44,  44,  44,  44,  44,  44,  44,  45,  44,  44,  44 },   /* bar  2   67.3 s H */
  {  44,  44,  44,  44,  34,  31,  29,  30,  23,  17,  20,  16,  19,  22,  25,  28 },   /* bar  3   69.8 s H */
  {  33,  36,  40,  43,  48,  50,  50,  50,  39,  33,  32,  26,  11,  22,  22,  23 },   /* bar  4   72.3 s H */
  {  24,   0,  26,   0,  28,   0,   0,  31,   0,   0,   0,  36,   0,  38,   0,   0 },   /* bar  5   74.8 s G */
  {  43,   0,  45,   0,  48,   0,   0,  53,   0,   0,   0,  59,   0,  77,   0,   0 },   /* bar  6   77.3 s G */
  {  80,   0,  80,   0,  69,   0,   0,  58,   0,   0,   0,  50,   0,  54,   0,   0 },   /* bar  7   79.8 s G */
  {  54,   0,  60,   0,  61,   0,   0,  64,   0,   0,   0,  82,   0, 111,   0,   0 },   /* bar  8   82.3 s G */
  { 100,   0, 100,   0,  93,   0,   0,  75,   0,   0,   0,  57,   0,  46,   0,   0 },   /* bar  9   84.8 s G */
  {  70,   0,  82,   0,  96,   0,   0, 106,   0,   0,   0,  65,   0,  60,   0,   0 },   /* bar 10   87.3 s G */
  {  54,   0,  53,   0,  49,   0,   0,  39,   0,   0,   0,  37,   0,  26,   0,   0 },   /* bar 11   89.8 s G */
  {  21,   0,  21,   0,  24,   0,   0,  29,   0,   0,   0,  35,   0,  36,   0,   0 },   /* bar 12   92.3 s G */
  {  36,   0,  45,   0,  51,   0,   0,  55,   0,   0,   0,  61,   0,  62,   0,   0 },   /* bar 13   94.8 s G */
  {  63,   0,  58,   0,  38,   0,   0,  30,   0,   0,   0,  28,   0,  31,   0,   0 },   /* bar 14   97.3 s G */
  {  28,   0,  28,   0,  27,   0,   0,  27,   0,   0,   0,  27,   0,  27,   0,   0 },   /* bar 15   99.8 s G */
  {  27,   0,  27,   0,  26,   0,   0,  27,   0,   0,   0,  27,   0,  27,   0,   0 },   /* bar 16  102.3 s G */
  {  29,  32,  33,  35,  37,  38,  39,  41,  42,  45,  47,  48,  50,  51,  55,  59 },   /* bar 17  104.8 s P */
  {  61,  60,  61,  62,  64,  66,  60,  56,  56,  52,  50,  47,  46,  44,  43,  41 },   /* bar 18  107.3 s P */
  {  39,  37,  36,  34,  33,  30,  30,  29,  31,  33,  35,  36,  38,  39,  40,  42 },   /* bar 19  109.8 s P */
  {  45,  48,  50,  51,  55,  59,  62,  66,  72,  75,  77,  81,  86, 123, 123,  87 },   /* bar 20  112.3 s P */
  {  81,  77,  73,  70,  69,  66,  64,  61,  57,  53,  53,  51,  51,  49,  48,  47 },   /* bar 21  114.8 s P */
  {  45,  42,  41,  40,  38,  36,  33,  31,  29,  28,  26,  27,  26,  27,  26,  26 },   /* bar 22  117.3 s P */
  {  26,  26,  25,  27,  25,  27,  26,  26,  25,  26,  25,  27,  25,  26,  26,  26 },   /* bar 23  119.8 s P */
  {  26,  26,  25,  26,  25,  26,  27,  26,  26,  26,  25,  30,  35,  37,  38,  39 },   /* bar 24  122.3 s P */
  {  40,  39,  41,  42,  45,  46,  46,  42,  38,  44,  46,  49,  52,  55,  48,  51 },   /* bar 25  124.8 s P */
  {  53,  51,  52,  50,  54,  51,  46,  49,  56,  63,  62,  58,  62,  58,  55,  55 },   /* bar 26  127.4 s P */
  {  61,  66,  71,  70,  70,  70,  79,  86,  83,  81,  83, 117,  99, 123, 123, 109 },   /* bar 27  129.9 s P */
  {  84,  67,  64,  61,  56,  60,  69,  56,  45,  39,  38,  37,  33,  32,  33,  36 },   /* bar 28  132.4 s P */
  {  40,  43,  44,  39,  37,  35,  33,  33,  44,  47,  50,  50,  50,  47,  46,  45 },   /* bar 29  134.9 s P */
  {  81,  93, 123,  85,  84,  85,  86,  90, 123, 114, 116, 123,  81,  70,  67,  63 },   /* bar 30  137.4 s P */
  {  59,  55,  53,  50,  50,  50,  55,  56,  54,  47,  47,  46,  47,  45,  46,  46 },   /* bar 31  139.9 s P */
  {  47,  47,  49,  45,  46,  50,  50,  51,  64,  81, 123,  86,  87,  85, 123,  91 },   /* bar 32  142.4 s P */
  { 115,  87, 112,  88,  87,  89, 123,  87, 123,  87, 123, 100,  87,  93, 123,  92 },   /* bar 33  144.9 s P */
  {  97,  87, 123,  94,  93, 123,  11, 120, 123, 118, 123, 123, 117, 123, 123,  81 },   /* bar 34  147.4 s P */
  {  69,   0, 114,   0,  84,   0,   0,  87,   0,   0,   0,  54,   0,  42,   0,   0 },   /* bar 35  149.9 s G */
  {  33,   0,  45,   0,  95,   0,   0,  90,   0,   0,   0,  77,   0, 108,   0,   0 },   /* bar 36  152.4 s G */
  {  54,   0,  45,   0,  39,   0,   0,  44,   0,   0,   0,  36,   0,  36,   0,   0 },   /* bar 37  154.9 s G */
  {  21,   0,  20,   0,  28,   0,   0,  35,   0,   0,   0,  44,   0,  45,   0,   0 },   /* bar 38  157.4 s G */
  {  46,   0,  47,   0,  46,   0,   0,  47,   0,   0,   0,  47,   0,  46,   0,   0 },   /* bar 39  159.9 s G */
  {  47,   0,  47,   0,  40,   0,   0,  37,   0,   0,   0,  25,   0,  26,   0,   0 },   /* bar 40  162.4 s G */
  {  46,   0, 115,   0, 102,   0,   0,  93,   0,   0,   0, 105,   0,  97,   0,   0 },   /* bar 41  164.9 s G */
  {  40,   0,  43,   0,  42,   0,   0,  44,   0,   0,   0,  51,   0,  49,   0,   0 },   /* bar 42  167.4 s G */
  {  49,   0,  54,   0,  50,   0,   0,  36,   0,   0,   0,  45,   0,  39,   0,   0 },   /* bar 43  169.9 s G */
  {  32,   0,  21,   0,  39,   0,   0,  42,   0,   0,   0,  43,   0,  35,   0,   0 },   /* bar 44  172.4 s G */
  {  26,   0,  25,   0,  25,   0,   0,  24,   0,   0,   0,  26,   0,  26,   0,   0 },   /* bar 45  174.9 s G */
  {  25,   0,  24,   0,  25,   0,   0,  27,   0,   0,   0,  28,   0,  28,   0,   0 },   /* bar 46  177.4 s G */
  {  32,   0,  32,   0,  30,   0,   0,  39,   0,   0,   0, 122,   0, 112,   0,   0 },   /* bar 47  179.9 s G */
  { 101,   0, 103,   0,  97,   0,   0,  93,   0,   0,   0, 120,   0, 112,   0,   0 },   /* bar 48  182.4 s G */
  { 106,   0, 103,   0,  99,   0,   0,  92,   0,   0,   0, 123,   0, 114,   0,   0 },   /* bar 49  184.9 s G */
  { 103,   0, 105,   0,  95,   0,   0,  89,   0,   0,   0,  30,   0,  29,   0,   0 },   /* bar 50  187.4 s G */
  {  29,   0,  26,   0,  23,   0,   0,  34,   0,   0,   0,  29,   0,  26,   0,   0 },   /* bar 51  189.9 s G */
  {  35,   0,  40,   0,  41,   0,   0,  42,   0,   0,   0,  36,   0,  29,   0,   0 },   /* bar 52  192.4 s G */
  {  36,   0,  40,   0,  34,   0,   0,  28,   0,   0,   0,  30,   0,  30,   0,   0 },   /* bar 53  194.9 s G */
  {  32,   0,  32,   0,  39,   0,   0,  40,   0,   0,   0,  44,   0,  45,   0,   0 },   /* bar 54  197.4 s G */
  {  40,   0,  40,   0,  39,   0,   0,  44,   0,   0,   0,  49,   0,  50,   0,   0 },   /* bar 55  199.9 s G */
  {  28,   0,  46,   0,  59,   0,   0,  87,   0,   0,   0, 123,   0, 122,   0,   0 },   /* bar 56  202.4 s G */
  {  45,   0,  26,   0,  25,   0,   0,  85,   0,   0,   0,  29,   0, 119,   0,   0 },   /* bar 57  204.9 s G */
  {  57,   0,  71,   0,  68,   0,   0,  69,   0,   0,   0,  70,   0,  76,   0,   0 },   /* bar 58  207.5 s G */
  {  38,   0,  33,   0,  31,   0,   0,  44,   0,   0,   0,  42,   0,  42,   0,   0 },   /* bar 59  210.0 s G */
  {  42,   0,  42,   0,  41,   0,   0,  42,   0,   0,   0,  42,   0,  42,   0,   0 },   /* bar 60  212.5 s G */
  {  42,   0,  52,   0,  51,   0,   0,  53,   0,   0,   0,  56,   0,  42,   0,   0 },   /* bar 61  215.0 s G */
  {  64,   0,  69,   0,  70,   0,   0,  64,   0,   0,   0,  64,   0,  63,   0,   0 },   /* bar 62  217.5 s G */
  {  65,   0,  64,   0,  62,   0,   0,  64,   0,   0,   0,  64,   0,  61,   0,   0 },   /* bar 63  220.0 s G */
  {  49,   0,  33,   0,  30,   0,   0,  19,   0,   0,   0,  20,   0,  21,   0,   0 },   /* bar 64  222.5 s G */
  {  24,   0,  18,   0,  15,   0,   0,  16,   0,   0,   0,  18,   0,  16,   0,   0 },   /* bar 65  225.0 s G */
  {  11,   0,  11,   0,  14,   0,   0,  16,   0,   0,   0,  17,   0,  16,   0,   0 },   /* bar 66  227.5 s G */
  {  12,   0,  13,   0,  13,   0,   0,  15,   0,   0,   0,  18,   0,  18,   0,   0 },   /* bar 67  230.0 s G */
  {  22,   0,  25,   0,  34,   0,   0,  31,   0,   0,   0,  34,   0,  41,   0,   0 },   /* bar 68  232.5 s G */
  {  38,   0,  42,   0,  53,   0,   0,  43,   0,   0,   0,  61,   0,  69,   0,   0 },   /* bar 69  235.0 s G */
  {  42,   0,  37,   0,  24,   0,   0,  39,   0,   0,   0,  45,   0,  45,   0,   0 },   /* bar 70  237.5 s G */
  {  36,   0,  34,   0,  27,   0,   0,  24,   0,   0,   0,  26,   0,  26,   0,   0 },   /* bar 71  240.0 s G */
  {  19,   0,  17,   0,  15,   0,   0,  24,   0,   0,   0,  33,   0,  32,   0,   0 },   /* bar 72  242.5 s G */
  {  41,   0,  47,   0,  55,   0,   0,  55,   0,   0,   0, 123,   0, 108,   0,   0 },   /* bar 73  245.0 s G */
};
/* MF-DATA END */

/* the drums of one bar into steps o .. o + 15: tracks 2 KICK, 3 SNARE, 4 HAT, 5 OPEN HAT, 6 CYMBAL */
static void mf_drums(rp_pattern *p, int o, int sec)
{
  static const uint8_t KICK5[5] = { 0, 4, 8, 11, 12 };
  if (sec == MD_NONE) return;
  if (sec == MD_ENTRY) {
    trig(&p->seq[1], o + 8, 30, 127, 4, 0, RP_C_NONE, 0); trig(&p->seq[1], o + 11, 30, 127, 4, 0, RP_C_NONE, 0);
    trig(&p->seq[1], o + 12, 30, 127, 4, 0, RP_C_NONE, 0);
    trig(&p->seq[3], o + 10, 66, 127, 2, 0, RP_C_NONE, 0); trig(&p->seq[3], o + 14, 66, 127, 2, 0, RP_C_NONE, 0);
    return;
  }
  if (sec == MD_K4 || sec == MD_END) {
    for (int i = 0; i < (sec == MD_END ? 2 : 4); i++) trig(&p->seq[1], o + 4 * i, 30, 127, 4, 0, RP_C_NONE, 0);
    return;
  }
  for (int i = 0; i < 5; i++) trig(&p->seq[1], o + KICK5[i], 30, 127, 4, 0, RP_C_NONE, 0);
  for (int s = 2; s < 16; s += 4) trig(&p->seq[3], o + s, 66, 127, 2, 0, RP_C_NONE, 0);
  if (sec == MD_E1S) trig(&p->seq[2], o + 12, 55, 127, 4, 0, RP_C_NONE, 0);
  if (sec >= MD_SN) { trig(&p->seq[2], o + 4, 55, 127, 4, 0, RP_C_NONE, 0); trig(&p->seq[2], o + 12, 55, 127, 4, 0, RP_C_NONE, 0); }
  if (sec == MD_SNO) { trig(&p->seq[4], o + 13, 66, 100, 4, 0, RP_C_NONE, 0); trig(&p->seq[4], o + 15, 66, 100, 4, 0, RP_C_NONE, 0); }
  if (sec == MD_CY) {
    static const uint8_t OH[4] = { 1, 7, 9, 15 }, CY[4] = { 3, 5, 11, 13 }, CV[4] = { 127, 90, 127, 90 };
    for (int i = 0; i < 4; i++) trig(&p->seq[4], o + OH[i], 66, 100, 4, 0, RP_C_NONE, 0);
    for (int i = 0; i < 4; i++) trig(&p->seq[5], o + CY[i], 54, CV[i], 8, 0, RP_C_NONE, 0);
  }
}

/* pattern `sec` of the chain (bars 4 sec .. 4 sec + 3) */
static void motm_full(rp_pattern *p, int sec)
{
  static const int8_t GATE16[16] = { 1, 0, 1, 0, 2, -1, 0, 3, -1, -1, 0, 1, 0, 2, -1, 0 };
  static const uint8_t PITCH8[8] = { 30, 48, 30, 42, 36, 42, 42, 27 };     /* F#1 C3 F#1 F#2 C2 F#2 F#2 D#1 */
  int b0 = 4 * sec, nb = MF_BARS - b0 < 4 ? MF_BARS - b0 : 4, len = 16 * nb;
  rp_track_seq *s;
  p->used = 1; p->length = (uint8_t)len; p->swing = 50; p->scale = 4; p->per_track = 0; p->bpm = 95.9f;
  p->name[0] = 'M'; p->name[1] = 'F'; p->name[2] = ' ';
  p->name[3] = (char)('0' + (sec + 1) / 10); p->name[4] = (char)('0' + (sec + 1) % 10); p->name[5] = 0;
  tracks_clear(p, len);
  rp_factory_sound(SND_MOTM, &p->sound[0]);
  p->sound[0].p[RP_LPG_VEL] = 1.0f;                                       /* the sweep rides on the velocity */
  p->sound[0].mtx_amt[RP_SRC_ENV][RP_DST_LPG] = MF_AMT;
  p->sound[0].p[RP_LEVEL] = MF_BASS_LV;                                   /* the drums' balance: the bass 4 dB down */
  for (int k = 0; k < 5; k++) rp_factory_sound(SND_606 + k, &p->sound[1 + k]);
  /* the kit's balance (notes/noise-fg.md): snare, hat and cymbal 0.7 dB down (the noise made them louder than the first
     kit), the open hat's tick 6 dB down; the drums sit 1.9 .. 2.3 dB under the bass, true peak -1.8 dBFS */
  p->sound[2].p[RP_LEVEL] = 0.93f; p->sound[3].p[RP_LEVEL] = 0.92f; p->sound[4].p[RP_LEVEL] = 0.5f; p->sound[5].p[RP_LEVEL] = 0.92f;
  for (int t = 6; t < RP_TRACKS; t++) p->sound[t].p[RP_LEVEL] = 0.0f;
  s = &p->seq[0];
  for (int i = 0; i < nb; i++) {
    int b = b0 + i, o = 16 * i, base = PITCH8[0];
    for (int st = 0; st < 16; st++) {
      int pitch = PITCH8[st & 7], v = MF_VEL[b][st];
      if (MF_MODE[b] == MB_GATE) {
        if (GATE16[st] > 0 && v) { trig(s, o + st, pitch, v, GATE16[st] * 4, 0, RP_C_NONE, 0); base = pitch; }
        else s->step[o + st].flags = RP_ST_LOCK;
        lock(s, 0, RP_TUNE, o + st, 0.5f + (float)(pitch - base) / 48.0f);
      } else if (v) {
        trig(s, o + st, pitch, v, MF_MODE[b] == MB_PING ? MF_PING : 4, 0, RP_C_NONE, 0);
        lock(s, 0, RP_TUNE, o + st, 0.5f);
      }
    }
    mf_drums(p, o, MF_DRUM[b]);
  }
}

/* The factory song is MOTM FULL alone: rows 1 .. 19 = C01 .. D03, one pass each, no mutes, END on the last row, LOOP
 * off. It is THE demo (ADR 0025): song mode is ON in a fresh project, so PLAY – with nothing else pressed – runs it from
 * row 1 (the song cursor) at its own 95.9 bpm (BPM/PAT), and it stops by itself after D03 (3 min 5 s), back on row 1:
 * the next PLAY starts it again. STOP pauses, a second STOP rewinds to row 1. SEQ > SONG > F1 SONG turns song mode off:
 * then PLAY loops the open pattern (A01, the MOTM loop, in a fresh project). */
static void song(void)
{
  memset(RP.song, 0, sizeof RP.song);
  for (int i = 0; i < RP_SONG_ROWS; i++) RP.song[i].repeats = 1;
  for (int i = 0; i < MF_NPAT; i++) RP.song[i].pattern = (uint8_t)(MF_PAT + i);
  RP.song[MF_NPAT - 1].flags = 1;
  RP.song_len = MF_NPAT;
  RP.song_loop = 0; RP.song_mode = 1;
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
  memcpy(RP.pat[MOTM_PAT].sound, kit, sizeof kit);
  motm(&RP.pat[MOTM_PAT]);
  for (int i = 0; i < MF_NPAT; i++) motm_full(&RP.pat[MF_PAT + i], i);

  RP.bpm = 108.0f;
  song();
  /* BPM/PAT on: each pattern plays at the tempo stored in it. A01 and MOTM FULL store 95.9; every empty pattern stores
     the project's 108, so it sounds as with BPM/PAT off – with no extra key (ADR 0024) */
  RP.tempo_per_pattern = 1;
  RP.mute = 0; RP.solo = 0; RP.rec = 0; RP.metronome = 0;
  for (int i = 0; i < RP_FX_COUNT; i++) RP.fx[i] = RP_FX_PARAM[i].def;
  memset(&RP.keys, 0, sizeof RP.keys);
  RP.keys.arp_mode = RP_ARP_UP; RP.keys.arp_rate = 3; RP.keys.arp_octaves = 1; RP.keys.arp_gate = 50;
}
