/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_mod.c: the four generated modulation sources of a track, at control rate.
 *
 * Modelled on the modulation half of an Easel-style instrument (inspirations: Buchla 208 / 266):
 *
 *   ENVELOPE  attack -> sustain DURATION -> decay. The sustain is a time, not a level: the envelope sits at full
 *             for that long. TRANSIENT plays the three stages whatever the key does; SUSTAINED holds at full while
 *             the gate is high (a short trig still gets its whole attack); SELF-CYCLING starts over at the end of
 *             its decay for as long as the gate is high (a gate-less instrument would cycle for ever: here ALL OFF
 *             and STOP must be able to silence a track, so the cycle is tied to the gate). The attack is linear and
 *             starts from wherever the envelope is (no click on a retrigger), the decay is exponential in shape but
 *             ends exactly on time. RP_ENV_TRIG picks what fires it: the KEY gates, the PULSER, or BOTH. The
 *             pulser fires it only while the gate is high, for the same reason: hold a key (or latch it, or give a
 *             step an endless length) and the pulser plays the voice; let go and it stops.
 *   PULSER    a falling ramp 1 -> 0 once per period, FREE in Hz or SYNCed to a tempo division. It fires the moment
 *             it is switched on and (in SYNC) starts over when the sequencer starts.
 *   RANDOM    a new random value at RP_RND_RATE and on every envelope trigger / note. RP_RND_SMOOTH is the part of
 *             the clock period spent sliding to the new value: 0 = the stepped "stored" voltage, 1 = always on
 *             the move, the "fluctuating" voltage.
 *   SVS       the sequential voltage source: 3, 4 or 5 stage sliders, stepped by the key gates or by the pulser.
 *
 *   FG        one channel of a Buchla 281-style function generator (appended, notes/noise-fg.md): a second, independent
 *             envelope. Linear attack from wherever it is (a retrigger never jumps), then the same exponential-looking
 *             decay as the envelope's, which lands on 0 exactly at RP_FG_DEC. TRANSIENT runs attack + decay whatever the
 *             gate does; SUSTAINED holds at the top while the gate is high; CYCLE starts over at the end of each decay
 *             while the gate is high (an LFO / clock; tied to the gate for the reason the envelope's cycle is). It
 *             fires on the events RP_ENV_TRIG picks for the envelope (KEY / PULSER / BOTH), not on the envelope's own
 *             cycle. Not a matrix source: the voice applies it through dedicated depths (RP_FG_PITCH / _LPG / _NOISE).
 *   NOISE     the noise section of a Buchla 266-style source of uncertainty (appended): rp_noise_render() makes audio-
 *             rate noise per track – white from a xorshift32 generator seeded from the track index (renders are
 *             repeatable; tracks are independent), coloured to -3 dB/oct (LOW) or +3 dB/oct (HIGH) by a cascade of five
 *             first-order pole / zero sections (corners fitted numerically for 50 Hz - 15 kHz, within +-0.25 dB at
 *             44.1 / 48 / 96 kHz; HIGH is the exact inverse of LOW). Each colour is scaled to the same RMS at init.
 *
 * rp_mod_tick() runs once per audio chunk (<= 32 frames), so time is counted in seconds per tick and stage changes
 * carry their remainder over: timings do not depend on the chunk size or the sample rate. The only transcendental
 * maths per tick is one vd_exp2 for each decay shape that is running; the rate / time mappings are cached per track.
 */
#include "rp_map.h"

enum { E_IDLE, E_ATK, E_SUS, E_DEC };
enum { C_ATK, C_SUS, C_DEC, C_PULSE, C_RND, C_FGA, C_FGD, C_N };

/* ---- the noise (per track; only ever run while a track's noise is up) ---- */
#define NZ_SEC 5
/* LOW's corners in Hz: poles and zeros of (1 - z_i / z) / (1 - p_i / z), each pair -6 dB/oct between its pole and zero,
   alternating to an average of -3 dB/oct. Fitted with a 20 Hz floor (below that LOW stays flat: no sub-audio rumble
   into the gate), the fit's worst deviation from a straight -3 dB/oct line 50 Hz - 15 kHz: 0.08 dB at 48 kHz. */
static const float NZ_POLE[NZ_SEC] = { 20.0f, 79.9f, 289.0f, 1144.1f, 5680.8f };
static const float NZ_ZERO[NZ_SEC] = { 43.0f, 150.5f, 566.4f, 2434.0f, 16883.6f };
typedef struct { uint32_t s; float x1[2][NZ_SEC], y1[2][NZ_SEC]; } noise_t;   /* [0 LOW, 1 HIGH] */
static noise_t nz[RP_TRACKS];
static float nz_p[NZ_SEC], nz_z[NZ_SEC];        /* the sections' coefficients at this sample rate */
static float nz_gain[3];                        /* LOW, FLAT, HIGH: to RP_NOISE_RMS */

typedef struct {
  int   gate, key_trig;
  int   stage;                 /* E_* */
  float level;                 /* the envelope's output */
  float t;                     /* seconds spent in SUS, or the phase 0..1 of DEC */
  float dec_from;              /* the level the decay started from */
  int   pulse_on;              /* the pulser's mode at the last tick (to fire when it is switched on) */
  float pulse_ph;
  float r_prev, r_next, r_out, r_ph;
  vd_noise rng;
  int   svs;                   /* the stage, -1 = before the first step */
  int   was_playing;
  int   fg_stage;              /* the function generator: E_* (E_SUS = held at the top, SUSTAINED only) */
  float fg, fg_t, fg_from;     /* its output, the phase 0..1 of its decay, the level the decay started from */
  float cv[C_N], cm[C_N];      /* cache: normalised value -> mapped value */
} mod_t;

static mod_t md[RP_TRACKS];
static float inv_sr = 1.0f / 48000.0f;

static void reset(mod_t *m, int track)
{
  uint32_t seed = m->rng.s;
  memset(m, 0, sizeof *m);
  m->rng.s = seed ? seed : 0x9E3779B9u * (uint32_t)(track + 1) + 0x7F4A7C15u;
  m->svs = -1;
  for (int i = 0; i < C_N; i++) m->cv[i] = -1.0f;
}

/* one sample of the colour filter: LOW runs the sections as written, HIGH with poles and zeros swapped (its inverse) */
static inline float nz_filter(noise_t *n, int high, float x)
{
  for (int i = 0; i < NZ_SEC; i++) {
    const float a = high ? nz_p[i] : nz_z[i], b = high ? nz_z[i] : nz_p[i];
    const float y = x - a * n->x1[high][i] + b * n->y1[high][i];
    n->x1[high][i] = x; n->y1[high][i] = y; x = y;
  }
  return x;
}

static void noise_seed(int t)
{
  memset(&nz[t], 0, sizeof nz[t]);
  nz[t].s = 0x2545F491u * (uint32_t)(t + 1) ^ 0xA511E9B3u;    /* not RANDOM's seed: the two must not move together */
}

void rp_mod_init(float sr)
{
  float s = sr > 1000.0f ? sr : 48000.0f;
  inv_sr = 1.0f / s;
  for (int t = 0; t < RP_TRACKS; t++) { md[t].rng.s = 0; reset(&md[t], t); }
  /* matched z: a corner at f Hz is the root e^(-2 pi f / sr) */
  for (int i = 0; i < NZ_SEC; i++) {
    nz_p[i] = vd_exp2(-9.0647202f * NZ_POLE[i] * inv_sr);
    nz_z[i] = vd_exp2(-9.0647202f * NZ_ZERO[i] * inv_sr);
  }
  /* each colour's RMS for unit white: the energy of its impulse response (0.5 s holds all of it: the slowest root
     lets go within ~10 ms), times the uniform generator's 1/3 */
  for (int high = 0; high < 2; high++) {
    noise_t n; memset(&n, 0, sizeof n);
    double e = 0.0;
    int len = (int)(0.5f * s);
    for (int k = 0; k < len; k++) { float y = nz_filter(&n, high, k == 0 ? 1.0f : 0.0f); e += (double)y * (double)y; }
    nz_gain[high ? 2 : 0] = RP_NOISE_RMS / vd_sqrt((float)(e / 3.0));
  }
  nz_gain[1] = RP_NOISE_RMS / 0.57735027f;
  for (int t = 0; t < RP_TRACKS; t++) noise_seed(t);
}

void rp_noise_render(int track, int color, float *out, int frames)
{
  if (track < 0 || track >= RP_TRACKS || frames <= 0) return;
  if (frames > RP_MAX_CHUNK) frames = RP_MAX_CHUNK;
  noise_t *n = &nz[track];
  vd_noise g = { n->s };
  color = color < 0 ? 0 : (color > 2 ? 2 : color);
  const float k = nz_gain[color];
  if (color == 1) for (int i = 0; i < frames; i++) out[i] = k * vd_noise_next(&g);
  else for (int i = 0; i < frames; i++) out[i] = k * nz_filter(n, color == 2, vd_noise_next(&g));
  n->s = g.s;
}

void rp_mod_reset(int track)
{
  if (track >= 0 && track < RP_TRACKS) reset(&md[track], track);
}

void rp_mod_gate(int track, int on, int retrig)
{
  if (track < 0 || track >= RP_TRACKS) return;
  mod_t *m = &md[track];
  m->gate = on ? 1 : 0;
  if (on && retrig) m->key_trig = 1;
}

static float cached(mod_t *m, int which, float v)
{
  if (v != m->cv[which]) {
    m->cv[which] = v;
    switch (which) {
      case C_ATK:   m->cm[which] = rp_map_atk_s(v); break;
      case C_SUS:   m->cm[which] = rp_map_sus_s(v); break;
      case C_DEC:   m->cm[which] = rp_map_dec_s(v); break;
      case C_PULSE: m->cm[which] = rp_map_pulse_hz(v); break;
      case C_FGA:
      case C_FGD:   m->cm[which] = rp_map_fg_s(v); break;
      default:      m->cm[which] = rp_map_rnd_hz(v); break;
    }
  }
  return m->cm[which];
}

/* the decay's shape over its phase 0..1: e^-x like, but landing on 0 exactly at 1 */
static float dec_shape(float ph) { return (vd_exp2(-6.0f * ph) - 0.015625f) * (1.0f / 0.984375f); }

void rp_mod_tick(int track, const float *p, float bpm, int frames, rp_mod_out *out)
{
  out->env = out->pulser = out->random = out->svs = 0.0f;
  out->pulse_fired = out->env_fired = 0; out->svs_stage = 0; out->fg = 0.0f;
  if (track < 0 || track >= RP_TRACKS || frames <= 0) return;
  mod_t *m = &md[track];
  float dt = (float)frames * inv_sr;
  int key = m->key_trig; m->key_trig = 0;

  /* ---- PULSER ---- */
  int pmode = rp_param_choice(RP_PULSE_MODE, p[RP_PULSE_MODE]);
  int fired = 0;
  int playing = ST.playing != 0;
  if (pmode == 0) m->pulse_ph = 0.0f;
  else {
    float hz;
    if (pmode == 1) hz = cached(m, C_PULSE, p[RP_PULSE_RATE]);
    else {
      if (!(bpm > 20.0f)) bpm = 20.0f;
      if (bpm > 400.0f) bpm = 400.0f;
      hz = bpm * (1.0f / 60.0f) / rp_map_pulse_div_beats(rp_map_pulse_div(p[RP_PULSE_RATE]));
    }
    if (!m->pulse_on || (pmode == 2 && playing && !m->was_playing)) m->pulse_ph = 1.0f;   /* switched on / PLAY: fire now */
    else m->pulse_ph += hz * dt;
    if (m->pulse_ph >= 1.0f) { m->pulse_ph -= (float)(int)m->pulse_ph; fired = 1; }
    out->pulser = 1.0f - m->pulse_ph;
  }
  m->pulse_on = pmode != 0;
  m->was_playing = playing;
  out->pulse_fired = fired;

  /* ---- ENVELOPE ---- */
  int tmode = rp_param_choice(RP_ENV_TRIG, p[RP_ENV_TRIG]);
  int emode = rp_param_choice(RP_ENV_MODE, p[RP_ENV_MODE]);
  if ((tmode != 1 && key) || (tmode != 0 && fired && m->gate)) { m->stage = E_ATK; out->env_fired = 1; }
  if (m->stage != E_IDLE) {
    float atk = cached(m, C_ATK, p[RP_ENV_ATK]), sus = cached(m, C_SUS, p[RP_ENV_SUS]), dec = cached(m, C_DEC, p[RP_ENV_DEC]);
    float rem = dt;
    for (int guard = 0; guard < 8 && rem > 0.0f; guard++) {
      if (m->stage == E_ATK) {
        float need = (1.0f - m->level) * atk;
        if (rem < need) { m->level += rem / atk; rem = 0.0f; }
        else { rem -= need; m->level = 1.0f; m->stage = E_SUS; m->t = 0.0f; }
      } else if (m->stage == E_SUS) {
        if (emode == 1) {
          if (m->gate) rem = 0.0f;
          else { m->stage = E_DEC; m->t = 0.0f; m->dec_from = m->level; }
        } else {
          float left = sus - m->t;
          if (rem < left) { m->t += rem; rem = 0.0f; }
          else { rem -= left > 0.0f ? left : 0.0f; m->stage = E_DEC; m->t = 0.0f; m->dec_from = m->level; }
        }
      } else if (m->stage == E_DEC) {
        float left = (1.0f - m->t) * dec;
        if (rem < left) { m->t += rem / dec; rem = 0.0f; m->level = m->dec_from * dec_shape(m->t); }
        else {
          rem -= left; m->level = 0.0f;
          if (emode == 2 && m->gate) { m->stage = E_ATK; out->env_fired = 1; }
          else { m->stage = E_IDLE; rem = 0.0f; }
        }
      } else rem = 0.0f;
    }
    if (m->level < 0.0f) m->level = 0.0f;
    if (m->level > 1.0f) m->level = 1.0f;
  }
  out->env = m->level;

  /* ---- FUNCTION GENERATOR (281-style, one channel): fired by what fires the envelope, not by its cycle ---- */
  {
    int fmode = rp_param_choice(RP_FG_MODE, p[RP_FG_MODE]);
    if ((tmode != 1 && key) || (tmode != 0 && fired && m->gate)) m->fg_stage = E_ATK;
    if (m->fg_stage != E_IDLE) {
      float atk = cached(m, C_FGA, p[RP_FG_ATK]), dec = cached(m, C_FGD, p[RP_FG_DEC]);
      float rem = dt;
      for (int guard = 0; guard < 8 && rem > 0.0f; guard++) {
        if (m->fg_stage == E_ATK) {
          float need = (1.0f - m->fg) * atk;
          if (rem < need) { m->fg += rem / atk; rem = 0.0f; }
          else {
            rem -= need; m->fg = 1.0f;
            if (fmode == 1 && m->gate) m->fg_stage = E_SUS;
            else { m->fg_stage = E_DEC; m->fg_t = 0.0f; m->fg_from = 1.0f; }
          }
        } else if (m->fg_stage == E_SUS) {
          if (fmode == 1 && m->gate) rem = 0.0f;
          else { m->fg_stage = E_DEC; m->fg_t = 0.0f; m->fg_from = m->fg; }
        } else if (m->fg_stage == E_DEC) {
          float left = (1.0f - m->fg_t) * dec;
          if (rem < left) { m->fg_t += rem / dec; rem = 0.0f; m->fg = m->fg_from * dec_shape(m->fg_t); }
          else {
            rem -= left; m->fg = 0.0f;
            if (fmode == 2 && m->gate) m->fg_stage = E_ATK;
            else { m->fg_stage = E_IDLE; rem = 0.0f; }
          }
        } else rem = 0.0f;
      }
      if (!(m->fg > 0.0f)) m->fg = 0.0f;
      if (m->fg > 1.0f) m->fg = 1.0f;
    }
    out->fg = m->fg;
  }

  /* ---- RANDOM ---- */
  int draw = key || out->env_fired;
  if (draw) m->r_ph = 0.0f;
  else {
    m->r_ph += cached(m, C_RND, p[RP_RND_RATE]) * dt;
    if (m->r_ph >= 1.0f) { m->r_ph -= (float)(int)m->r_ph; draw = 1; }
  }
  if (draw) { m->r_prev = m->r_out; m->r_next = vd_noise_next(&m->rng); }
  {
    float s = p[RP_RND_SMOOTH];
    float k = s > 0.001f ? m->r_ph / s : 1.0f;
    if (k > 1.0f) k = 1.0f;
    m->r_out = m->r_prev + (m->r_next - m->r_prev) * k;
  }
  out->random = m->r_out;

  /* ---- SEQUENTIAL VOLTAGE SOURCE ---- */
  int n = 3 + rp_param_choice(RP_SVS_STAGES, p[RP_SVS_STAGES]);
  if (rp_param_choice(RP_SVS_CLOCK, p[RP_SVS_CLOCK]) == 0 ? key : fired) m->svs++;
  if (m->svs >= n) m->svs = 0;
  out->svs_stage = m->svs < 0 ? 0 : m->svs;
  out->svs = p[RP_SVS_1 + out->svs_stage];
}
