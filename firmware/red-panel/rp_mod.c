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
 * rp_mod_tick() runs once per audio chunk (<= 32 frames), so time is counted in seconds per tick and stage changes
 * carry their remainder over: timings do not depend on the chunk size or the sample rate. The only transcendental
 * maths per tick is one vd_exp2 for the decay shape; the five rate / time mappings are cached per track.
 */
#include "rp_map.h"

enum { E_IDLE, E_ATK, E_SUS, E_DEC };
enum { C_ATK, C_SUS, C_DEC, C_PULSE, C_RND, C_N };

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

void rp_mod_init(float sr)
{
  inv_sr = 1.0f / (sr > 1000.0f ? sr : 48000.0f);
  for (int t = 0; t < RP_TRACKS; t++) { md[t].rng.s = 0; reset(&md[t], t); }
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
  out->pulse_fired = out->env_fired = 0; out->svs_stage = 0;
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
