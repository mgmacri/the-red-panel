/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native tests of rp_mod.c: envelope stage timings per mode (44.1k and 96k, fixed and ragged chunks), the pulser's
 * period FREE and SYNC, the random source's statistics and smoothness, the sequential voltage source's stepping;
 * the function generator (times at both ends of its range, its three modes, retriggers without a jump, triggers per
 * RP_ENV_TRIG) and the noise (each colour's slope within +-1 dB of +-3 dB/oct from 50 Hz to 15 kHz at 44.1 / 48 / 96 kHz,
 * equal RMS, repeatable, independent between tracks).
 *   sh tests/native/run.sh tests/native/test_mod.c firmware/red-panel/rp_mod.c firmware/red-panel/rp_params.c \
 *      firmware/red-panel/rp_factory.c firmware/red-panel/rp_core.c tests/native/stub_seq_for_voice.c
 */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "rp_map.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int near(float a, float b, float rel) { return fabsf(a - b) <= rel * fabsf(b) + 1e-4f; }

static float p[RP_P_COUNT];
static float SR;
static uint32_t lcg = 1;
static int rnd(int n) { lcg = lcg * 1664525u + 1013904223u; return (int)((lcg >> 8) % (uint32_t)n); }

static void defaults(void) { for (int i = 0; i < RP_P_COUNT; i++) p[i] = RP_PARAM[i].def; }
static void start(float sr) { SR = sr; rp_mod_init(sr); defaults(); ST.playing = 0; }

/* one tick; returns the seconds it covered */
static float tick(int ragged, float bpm, rp_mod_out *o)
{
  int n = ragged ? 1 + rnd(32) : 32;
  rp_mod_tick(0, p, bpm, n, o);
  return (float)n / SR;
}

static void env_transient(float sr, int ragged)
{
  start(sr);
  p[RP_ENV_ATK] = rp_unmap_atk_s(0.1f); p[RP_ENV_SUS] = rp_unmap_sus_s(0.2f); p[RP_ENV_DEC] = rp_unmap_dec_s(0.3f);
  p[RP_ENV_MODE] = rp_param_from_choice(RP_ENV_MODE, 0);
  rp_mod_out o;
  rp_mod_gate(0, 1, 1);
  float t = 0, t_top = -1, t_fall = -1, t_end = -1, prev = 0; int fired = 0, mono = 1;
  for (int i = 0; t < 1.5f; i++) {
    float dt = tick(ragged, 120, &o);
    if (i == 0) { fired = o.env_fired; rp_mod_gate(0, 0, 0); }      /* a short trig: TRANSIENT must not care */
    t += dt;
    CHECK(o.env >= 0.0f && o.env <= 1.0f, "env out of range %g", o.env);
    if (t_top < 0 && o.env >= 0.9999f) t_top = t;
    if (t_top >= 0 && t_fall < 0 && o.env < 0.9999f) t_fall = t;
    if (t_fall >= 0 && t_end < 0 && o.env <= 0.0f) t_end = t;
    if (t_top < 0 && o.env < prev) mono = 0;
    if (t_fall >= 0 && o.env > prev) mono = 0;
    prev = o.env;
  }
  CHECK(fired, "env_fired on the trigger");
  CHECK(mono, "attack rises, decay falls");
  CHECK(near(t_top, 0.1f, 0.1f), "sr %g ragged %d: attack %g s, want 0.1", sr, ragged, t_top);
  CHECK(near(t_fall - t_top, 0.2f, 0.1f), "sr %g ragged %d: sustain %g s, want 0.2", sr, ragged, t_fall - t_top);
  CHECK(near(t_end - t_fall, 0.3f, 0.1f), "sr %g ragged %d: decay %g s, want 0.3", sr, ragged, t_end - t_fall);
}

static void env_sustained(float sr)
{
  start(sr);
  p[RP_ENV_ATK] = rp_unmap_atk_s(0.05f); p[RP_ENV_SUS] = rp_unmap_sus_s(0.1f); p[RP_ENV_DEC] = rp_unmap_dec_s(0.2f);
  p[RP_ENV_MODE] = rp_param_from_choice(RP_ENV_MODE, 1);
  rp_mod_out o;
  rp_mod_gate(0, 1, 1);
  float t = 0, t_end = -1;
  while (t < 0.8f) { t += tick(0, 120, &o); if (t > 0.06f) CHECK(o.env >= 0.9999f, "held at full while the gate is high (t %g env %g)", t, o.env); }
  rp_mod_gate(0, 0, 0);
  float t0 = t;
  while (t < 2.0f) { t += tick(0, 120, &o); if (t_end < 0 && o.env <= 0.0f) t_end = t; }
  CHECK(near(t_end - t0, 0.2f, 0.1f), "sr %g: SUSTAINED decay after the gate %g s, want 0.2", sr, t_end - t0);
  /* a trig shorter than the attack still gets the whole attack */
  rp_mod_gate(0, 1, 1); tick(0, 120, &o); rp_mod_gate(0, 0, 0);
  float top = 0; t = 0;
  while (t < 0.5f) { t += tick(0, 120, &o); if (o.env > top) top = o.env; }
  CHECK(top >= 0.99f, "a short trig reaches the top (%g)", top);
  CHECK(o.env <= 0.0f, "and has decayed afterwards");
  /* a legato gate (retrig = 0) does not fire */
  rp_mod_gate(0, 1, 0); tick(0, 120, &o);
  CHECK(!o.env_fired && o.env <= 0.0f, "gate without retrig does not fire the envelope");
}

static void env_cycling(float sr)
{
  start(sr);
  p[RP_ENV_ATK] = rp_unmap_atk_s(0.05f); p[RP_ENV_SUS] = 0.0f; p[RP_ENV_DEC] = rp_unmap_dec_s(0.15f);
  p[RP_ENV_MODE] = rp_param_from_choice(RP_ENV_MODE, 2);
  rp_mod_out o;
  rp_mod_gate(0, 1, 1);
  float t = 0; int fires = 0;
  while (t < 2.0f) { t += tick(1, 120, &o); fires += o.env_fired; }
  CHECK(fires >= 9 && fires <= 11, "sr %g: SELF-CYCLING fired %d times in 2 s, want 10 (period 0.2 s)", sr, fires);
  rp_mod_gate(0, 0, 0);
  fires = 0; t = 0;
  while (t < 1.0f) { t += tick(1, 120, &o); fires += o.env_fired; }
  CHECK(fires == 0 && o.env <= 0.0f, "the cycle ends with the gate (fires %d env %g)", fires, o.env);
}

static void env_retrigger_no_jump(void)
{
  start(48000);
  p[RP_ENV_ATK] = rp_unmap_atk_s(0.02f); p[RP_ENV_DEC] = rp_unmap_dec_s(0.5f);
  rp_mod_out o; float prev = 0, t = 0, maxstep = 0;
  rp_mod_gate(0, 1, 1);
  for (int i = 0; t < 1.0f; i++) {
    if (i == 150) rp_mod_gate(0, 1, 1);         /* in mid decay */
    t += tick(0, 120, &o);
    if (fabsf(o.env - prev) > maxstep) maxstep = fabsf(o.env - prev);
    prev = o.env;
  }
  CHECK(maxstep < 0.05f, "a retrigger continues from the current level (largest step %g)", maxstep);
}

static int count_pulses(float seconds, float bpm, float *worst_dev, float period)
{
  rp_mod_out o; float t = 0, last = -1; int n = 0;
  *worst_dev = 0;
  while (t < seconds) {
    float dt = tick(0, bpm, &o);
    if (o.pulse_fired) {
      n++;
      CHECK(o.pulser > 0.95f, "the ramp starts at 1 (%g)", o.pulser);
      if (last >= 0) { float d = fabsf((t - last) - period); if (d > *worst_dev) *worst_dev = d; }
      last = t;
    }
    CHECK(o.pulser >= 0.0f && o.pulser <= 1.0f, "pulser range %g", o.pulser);
    t += dt;
  }
  return n;
}

static void pulser(float sr)
{
  float dev; rp_mod_out o;
  start(sr);
  tick(0, 120, &o);
  CHECK(!o.pulse_fired && o.pulser == 0.0f, "OFF: silent");
  p[RP_PULSE_MODE] = rp_param_from_choice(RP_PULSE_MODE, 1); p[RP_PULSE_RATE] = rp_unmap_pulse_hz(2.0f);
  int n = count_pulses(10.0f, 120, &dev, 0.5f);
  CHECK(n == 20 || n == 21, "sr %g FREE 2 Hz: %d pulses in 10 s", sr, n);
  CHECK(dev < 0.5f * 0.02f + 64.0f / sr, "FREE period deviates by %g s", dev);
  /* the ramp falls between pulses */
  float prev = 2; int falls = 1;
  for (int i = 0; i < 200; i++) { tick(0, 120, &o); if (!o.pulse_fired && o.pulser > prev) falls = 0; prev = o.pulser; }
  CHECK(falls, "the pulser is a falling ramp");

  start(sr);
  p[RP_PULSE_MODE] = rp_param_from_choice(RP_PULSE_MODE, 2); p[RP_PULSE_RATE] = rp_unmap_pulse_div(5);   /* 1/8 */
  n = count_pulses(10.0f, 120, &dev, 0.25f);
  CHECK(n == 40 || n == 41, "sr %g SYNC 1/8 at 120: %d pulses in 10 s, want 40", sr, n);
  CHECK(dev < 64.0f / sr, "SYNC period deviates by %g s", dev);
  start(sr);
  p[RP_PULSE_MODE] = rp_param_from_choice(RP_PULSE_MODE, 2); p[RP_PULSE_RATE] = rp_unmap_pulse_div(6);   /* 1/8T */
  n = count_pulses(10.0f, 90, &dev, 1.0f / 4.5f);
  CHECK(n == 45 || n == 46, "sr %g SYNC 1/8T at 90: %d pulses in 10 s, want 45", sr, n);
  /* PLAY restarts a synced pulser */
  for (int i = 0; i < 7; i++) tick(0, 90, &o);
  ST.playing = 1; tick(0, 90, &o); ST.playing = 0;
  CHECK(o.pulse_fired, "SYNC: fires when the sequencer starts");

  /* what fires the envelope */
  start(sr);
  p[RP_PULSE_MODE] = rp_param_from_choice(RP_PULSE_MODE, 1); p[RP_PULSE_RATE] = rp_unmap_pulse_hz(4.0f);
  p[RP_ENV_TRIG] = rp_param_from_choice(RP_ENV_TRIG, 1);
  int ef = 0, pf = 0; float t = 0;
  rp_mod_gate(0, 1, 1); tick(0, 120, &o);
  while (t < 2.0f) { t += tick(0, 120, &o); ef += o.env_fired; pf += o.pulse_fired; if (o.env_fired) CHECK(o.pulse_fired, "env only on pulses"); }
  CHECK(ef == pf && pf >= 7, "ENV TRIG = PULSER: %d env fires for %d pulses", ef, pf);
  rp_mod_gate(0, 0, 0); ef = 0; pf = 0; t = 0;
  while (t < 1.0f) { t += tick(0, 120, &o); ef += o.env_fired; pf += o.pulse_fired; }
  CHECK(ef == 0 && pf >= 3, "the pulser fires the envelope only while the gate is high (%d fires, %d pulses)", ef, pf);
  rp_mod_gate(0, 1, 0);
  p[RP_ENV_TRIG] = rp_param_from_choice(RP_ENV_TRIG, 0);
  ef = 0; t = 0;
  while (t < 1.0f) { t += tick(0, 120, &o); ef += o.env_fired; }
  CHECK(ef == 0, "ENV TRIG = KEY: the pulser does not fire it (%d)", ef);
  p[RP_ENV_TRIG] = rp_param_from_choice(RP_ENV_TRIG, 2);
  rp_mod_gate(0, 1, 1); tick(0, 120, &o); ef = o.env_fired; t = 0;
  int kf = ef;
  while (t < 1.0f) { t += tick(0, 120, &o); ef += o.env_fired; }
  CHECK(kf == 1 && ef >= 4, "ENV TRIG = BOTH: key %d, total %d", kf, ef);
}

static void random_src(void)
{
  rp_mod_out o;
  start(48000);
  p[RP_RND_RATE] = rp_unmap_rnd_hz(50.0f); p[RP_RND_SMOOTH] = 0.0f;
  double sum = 0; float mn = 2, mx = -2, prev = 0, t = 0; int changes = 0, n = 0, hist[4] = { 0 };
  while (t < 60.0f) {
    t += tick(0, 120, &o);
    if (o.random != prev) {
      changes++; sum += o.random; n++; hist[(int)((o.random + 1.0f) * 1.9999f)]++;
      if (o.random < mn) mn = o.random;
      if (o.random > mx) mx = o.random;
    }
    CHECK(o.random >= -1.0f && o.random <= 1.0f, "random range %g", o.random);
    prev = o.random;
  }
  CHECK(changes > 2850 && changes < 3050, "stored random at 50 Hz: %d new values in 60 s", changes);
  CHECK(fabs(sum / n) < 0.06, "mean %g", sum / n);
  CHECK(mn < -0.95f && mx > 0.95f, "spread %g..%g", mn, mx);
  for (int i = 0; i < 4; i++) CHECK(hist[i] > n / 5 && hist[i] < n * 3 / 10, "quartile %d holds %d of %d", i, hist[i], n);

  /* fluctuating: no steps, but it moves */
  start(48000);
  p[RP_RND_RATE] = rp_unmap_rnd_hz(5.0f); p[RP_RND_SMOOTH] = 1.0f;
  float maxd = 0, lo = 2, hi = -2; t = 0; prev = 0;
  while (t < 30.0f) {
    t += tick(0, 120, &o);
    if (fabsf(o.random - prev) > maxd) maxd = fabsf(o.random - prev);
    if (o.random < lo) lo = o.random;
    if (o.random > hi) hi = o.random;
    prev = o.random;
  }
  CHECK(maxd < 2.0f * 5.0f * 32.0f / 48000.0f * 1.05f, "fluctuating random: largest step %g", maxd);
  CHECK(lo < -0.6f && hi > 0.6f, "fluctuating random covers %g..%g", lo, hi);
  /* half smooth: slides for half the period, then rests */
  start(48000);
  p[RP_RND_RATE] = rp_unmap_rnd_hz(5.0f); p[RP_RND_SMOOTH] = 0.5f;
  int rest = 0, move = 0; t = 0; prev = 0;
  while (t < 30.0f) { t += tick(0, 120, &o); if (o.random == prev) rest++; else move++; prev = o.random; }
  CHECK(near((float)rest, (float)move, 0.1f), "smooth 0.5: moving %d ticks, resting %d", move, rest);

  /* a note draws a new value at once */
  start(48000);
  p[RP_RND_RATE] = 0.0f; p[RP_RND_SMOOTH] = 0.0f;
  tick(0, 120, &o);
  int drew = 0; prev = o.random;
  for (int i = 0; i < 16; i++) {
    rp_mod_gate(0, 1, 1); tick(0, 120, &o);
    if (o.random != prev) drew++;
    prev = o.random;
    for (int k = 0; k < 5; k++) { tick(0, 120, &o); CHECK(o.random == prev, "stored between notes"); }
  }
  CHECK(drew >= 15, "a new value on every gate (%d of 16)", drew);
}

static void svs(void)
{
  rp_mod_out o;
  for (int stages = 3; stages <= 5; stages++) {
    start(48000);
    static const float V[5] = { 0.1f, 0.9f, 0.3f, 0.7f, 0.5f };
    for (int i = 0; i < 5; i++) p[RP_SVS_1 + i] = V[i];
    p[RP_SVS_STAGES] = rp_param_from_choice(RP_SVS_STAGES, stages - 3);
    p[RP_SVS_CLOCK] = rp_param_from_choice(RP_SVS_CLOCK, 0);
    tick(0, 120, &o);
    CHECK(o.svs == V[0], "before the first note: stage 1");
    CHECK(o.svs_stage == 0, "before the first note: svs_stage 0");
    for (int i = 0; i < 12; i++) {
      rp_mod_gate(0, 1, 1); tick(0, 120, &o);
      CHECK(o.svs == V[i % stages], "%d stages, note %d: got %g want %g", stages, i, o.svs, V[i % stages]);
      CHECK(o.svs_stage == i % stages, "%d stages, note %d: svs_stage %d", stages, i, o.svs_stage);
      rp_mod_gate(0, 0, 0); tick(0, 120, &o);
      CHECK(o.svs == V[i % stages], "holds between notes");
      rp_mod_gate(0, 1, 0); tick(0, 120, &o);
      CHECK(o.svs == V[i % stages], "a legato gate does not step");
    }
  }
  /* clocked by the pulser */
  start(48000);
  for (int i = 0; i < 5; i++) p[RP_SVS_1 + i] = 0.2f * (float)i;
  p[RP_SVS_CLOCK] = rp_param_from_choice(RP_SVS_CLOCK, 1);
  p[RP_PULSE_MODE] = rp_param_from_choice(RP_PULSE_MODE, 1); p[RP_PULSE_RATE] = rp_unmap_pulse_hz(10.0f);
  int stage = -1, ok = 1; float t = 0;
  while (t < 3.0f) {
    t += tick(0, 120, &o);
    if (o.pulse_fired) stage = (stage + 1) % 5;
    if (stage >= 0 && o.svs != 0.2f * (float)stage) ok = 0;
  }
  rp_mod_gate(0, 1, 1); tick(0, 120, &o);
  CHECK(ok && stage >= 0, "SVS follows the pulser");
}

/* ---- the function generator ------------------------------------------------------------------------------------ */
/* ticks of n frames until `seconds`; returns the first time (s) at which pred(fg) held, or -1 */
static float fg_tick(int n, rp_mod_out *o) { rp_mod_tick(0, p, 120, n, o); return (float)n / SR; }

static void fg_times(float sr)
{
  /* the ends of the range: 1 ms and 10 s, attack and decay, within 10 % (ticks of 1 frame for the short ones) */
  static const float T[2] = { 0.001f, 10.0f };
  for (int k = 0; k < 2; k++) {
    start(sr);
    p[RP_FG_ATK] = rp_unmap_fg_s(T[k]); p[RP_FG_DEC] = rp_unmap_fg_s(T[k]);
    CHECK(near(rp_map_fg_s(p[RP_FG_ATK]), T[k], 0.001f), "fg map %g s", T[k]);
    rp_mod_out o; int n = k ? 32 : 1;
    rp_mod_gate(0, 1, 1);
    /* the top is the tick where it stops rising (the decay may begin within the same tick) */
    float t = 0, t_top = -1, t_end = -1, prev = 0, tp = 0; int mono = 1;
    for (int guard = 0; t < 3.0f * T[k] && guard < 4000000; guard++) {
      tp = t; t += fg_tick(n, &o);
      if (guard == 0) rp_mod_gate(0, 0, 0);                         /* TRANSIENT: the gate's length does not matter */
      if (t_top < 0 && o.fg < prev) t_top = tp;
      if (t_top >= 0 && t_end < 0 && o.fg <= 0.0f) t_end = t;
      if (t_top >= 0 && o.fg > prev) mono = 0;
      CHECK(o.fg >= 0.0f && o.fg <= 1.0f, "fg out of range %g", o.fg);
      prev = o.fg;
    }
    CHECK(mono, "fg: attack rises, decay falls (%g s)", T[k]);
    CHECK(near(t_top, T[k], 0.1f), "sr %g: FG attack %g s, want %g", sr, t_top, T[k]);
    CHECK(near(t_end - t_top, T[k], 0.1f), "sr %g: FG decay %g s, want %g", sr, t_end - t_top, T[k]);
  }
  /* the attack is linear: half way at half the time; the decay's shape is the envelope's (-6 dB near 17 % of it) */
  start(sr);
  p[RP_FG_ATK] = rp_unmap_fg_s(0.1f); p[RP_FG_DEC] = rp_unmap_fg_s(1.0f);
  rp_mod_out o; float t = 0, at_half = -1, dec_half = -1;
  rp_mod_gate(0, 1, 1);
  while (t < 1.5f) {
    t += fg_tick(16, &o);
    if (at_half < 0 && o.fg >= 0.5f) at_half = t;
    if (t > 0.1001f && dec_half < 0 && o.fg <= 0.5f) dec_half = t - rp_map_fg_s(p[RP_FG_ATK]);
  }
  CHECK(near(at_half, 0.05f, 0.03f), "FG attack is linear: 50 %% at %g s, want 0.05", at_half);
  CHECK(dec_half > 0.12f && dec_half < 0.20f, "FG decay: 50 %% after %g s of a 1 s decay (exponential-looking)", dec_half);
}

static void fg_modes(void)
{
  rp_mod_out o;
  /* SUSTAINED holds at the top while the gate is high, then decays */
  start(48000);
  p[RP_FG_MODE] = rp_param_from_choice(RP_FG_MODE, 1); p[RP_FG_ATK] = rp_unmap_fg_s(0.01f); p[RP_FG_DEC] = rp_unmap_fg_s(0.05f);
  rp_mod_gate(0, 1, 1);
  float t = 0; int held = 1;
  while (t < 0.5f) { t += tick(0, 120, &o); if (t > 0.02f && o.fg < 0.9999f) held = 0; }
  CHECK(held, "FG SUSTAINED holds at the top while the gate is high");
  rp_mod_gate(0, 0, 0); t = 0;
  while (t < 0.06f) t += tick(0, 120, &o);
  CHECK(o.fg == 0.0f, "FG SUSTAINED decays after the gate (%g)", o.fg);
  /* TRANSIENT does not hold */
  start(48000);
  p[RP_FG_ATK] = rp_unmap_fg_s(0.01f); p[RP_FG_DEC] = rp_unmap_fg_s(0.05f);
  rp_mod_gate(0, 1, 1); t = 0;
  while (t < 0.1f) t += tick(0, 120, &o);
  CHECK(o.fg == 0.0f, "FG TRANSIENT ignores a held gate (%g)", o.fg);
  /* CYCLE: an LFO while the gate is high, its period attack + decay; it stops at the end of a cycle once released */
  start(48000);
  p[RP_FG_MODE] = rp_param_from_choice(RP_FG_MODE, 2); p[RP_FG_ATK] = rp_unmap_fg_s(0.04f); p[RP_FG_DEC] = rp_unmap_fg_s(0.06f);
  rp_mod_gate(0, 1, 1); t = 0;
  int tops = 0, rising = 1; float first = -1, last = -1, prev = 0;
  while (t < 1.0f) {
    t += tick(1, 120, &o);
    if (rising && o.fg < prev) { tops++; if (first < 0) first = t; last = t; rising = 0; }
    if (o.fg > prev) rising = 1;
    prev = o.fg;
  }
  CHECK(tops >= 9 && tops <= 11, "FG CYCLE: %d cycles in 1 s, want 10", tops);
  CHECK(tops > 1 && near((last - first) / (float)(tops - 1), 0.1f, 0.05f), "FG CYCLE period %g s, want 0.1", (last - first) / (float)(tops - 1));
  rp_mod_gate(0, 0, 0); t = 0;
  while (t < 0.2f) t += tick(0, 120, &o);
  CHECK(o.fg == 0.0f, "FG CYCLE stops with the gate (%g)", o.fg);
  /* a retrigger starts the attack from where it is: no jump, whatever the moment */
  start(48000);
  p[RP_FG_ATK] = rp_unmap_fg_s(0.002f); p[RP_FG_DEC] = rp_unmap_fg_s(0.08f);
  float worst = 0; prev = 0; t = 0;
  for (int i = 0; t < 2.0f; i++) {
    if (rnd(40) == 0) rp_mod_gate(0, 1, 1);
    float dt = tick(1, 120, &o);                                    /* ragged chunks */
    float slope = fabsf(o.fg - prev) / dt;                          /* per second */
    if (slope * 0.002f > worst) worst = slope * 0.002f;             /* the step over a 2 ms attack */
    prev = o.fg; t += dt;
  }
  CHECK(worst <= 1.05f, "FG retrigger: no faster than its attack (%.2f of full scale per attack time)", worst);
  /* triggers: RP_ENV_TRIG = PULSER fires it from the pulser (gate high), not from a note; KEY not from the pulser */
  start(48000);
  p[RP_FG_DEC] = rp_unmap_fg_s(0.005f);
  p[RP_ENV_TRIG] = rp_param_from_choice(RP_ENV_TRIG, 1);
  rp_mod_gate(0, 1, 1); tick(0, 120, &o);
  CHECK(o.fg == 0.0f, "E.TRIG PULSER: a note alone does not fire the FG");
  p[RP_PULSE_MODE] = rp_param_from_choice(RP_PULSE_MODE, 1); p[RP_PULSE_RATE] = rp_unmap_pulse_hz(10.0f);
  tick(0, 120, &o);
  CHECK(o.pulse_fired && o.fg > 0.0f, "E.TRIG PULSER: the pulser fires the FG");
  start(48000);
  p[RP_FG_DEC] = rp_unmap_fg_s(0.005f);
  p[RP_PULSE_MODE] = rp_param_from_choice(RP_PULSE_MODE, 1); p[RP_PULSE_RATE] = rp_unmap_pulse_hz(10.0f);
  rp_mod_gate(0, 1, 0);                                             /* gate high, no strike */
  tick(0, 120, &o);
  CHECK(o.pulse_fired && o.fg == 0.0f, "E.TRIG KEY: the pulser does not fire the FG");
}

/* ---- the noise -------------------------------------------------------------------------------------------------- */
static void fft(double *re, double *im, int n)                      /* in place, radix 2 */
{
  for (int i = 1, j = 0; i < n; i++) {
    int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b;
    if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
  }
  for (int len = 2; len <= n; len <<= 1) {
    double a = -6.283185307179586 / len, wr = cos(a), wi = sin(a);
    for (int i = 0; i < n; i += len) {
      double cr = 1, ci = 0;
      for (int k = 0; k < len / 2; k++) {
        double ur = re[i + k], ui = im[i + k], vr = re[i + k + len / 2] * cr - im[i + k + len / 2] * ci, vi = re[i + k + len / 2] * ci + im[i + k + len / 2] * cr;
        re[i + k] = ur + vr; im[i + k] = ui + vi; re[i + k + len / 2] = ur - vr; im[i + k + len / 2] = ui - vi;
        double t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t;
      }
    }
  }
}

#define NFFT 32768
static double psd[NFFT / 2], fre[NFFT], fim[NFFT];
static float nbuf[NFFT];

static void noise_block(int track, int color, float *out, int n)
{
  for (int i = 0; i < n; i += RP_MAX_CHUNK) rp_noise_render(track, color, out + i, n - i < RP_MAX_CHUNK ? n - i : RP_MAX_CHUNK);
}

static void noise_colours(float sr)
{
  static const char *const NAME[3] = { "LOW", "FLAT", "HIGH" };
  for (int c = 0; c < 3; c++) {
    rp_mod_init(sr);
    memset(psd, 0, sizeof psd);
    double e = 0; int segs = 24;
    noise_block(0, c, nbuf, 4096);                                  /* let the filter settle */
    for (int sgm = 0; sgm < segs; sgm++) {
      noise_block(0, c, nbuf, NFFT);
      for (int i = 0; i < NFFT; i++) {
        double w = 0.5 - 0.5 * cos(6.283185307179586 * i / NFFT);
        fre[i] = nbuf[i] * w; fim[i] = 0; e += (double)nbuf[i] * nbuf[i];
      }
      fft(fre, fim, NFFT);
      for (int k = 0; k < NFFT / 2; k++) psd[k] += fre[k] * fre[k] + fim[k] * fim[k];
    }
    float rms = (float)sqrt(e / ((double)segs * NFFT));
    CHECK(fabsf(20.0f * log10f(rms / RP_NOISE_RMS)) < 0.3f, "sr %g %s: RMS %.4f, want %.4f (equal for every colour)", sr, NAME[c], rms, RP_NOISE_RMS);
    /* third-octave bands 50 Hz .. 15 kHz: the density against a straight line of the colour's slope, offset removed */
    double dev[32]; int nb = 0; double mean = 0;
    for (double fc = 50.0; fc <= 15001.0; fc *= 1.2599210498948732) {
      int a = (int)(fc / 1.122462 * NFFT / sr), b = (int)(fc * 1.122462 * NFFT / sr);
      double s = 0; for (int k = a; k <= b; k++) s += psd[k];
      double d = 10.0 * log10(s / (b - a + 1)) - (c - 1) * 3.0103 * log2(fc / 1000.0);
      dev[nb++] = d; mean += d;
    }
    mean /= nb; double worst = 0;
    for (int i = 0; i < nb; i++) if (fabs(dev[i] - mean) > worst) worst = fabs(dev[i] - mean);
    printf("  noise %-4s at %5.0f Hz: RMS %.4f, worst deviation from %+d dB/oct over 50 Hz - 15 kHz: %.2f dB\n", NAME[c], sr, rms, (c - 1) * 3, worst);
    CHECK(worst <= 1.0, "sr %g %s: the slope deviates %.2f dB from %+d dB/oct (50 Hz - 15 kHz)", sr, NAME[c], worst, (c - 1) * 3);
  }
}

static void noise_tracks(void)
{
  /* repeatable from init; independent between tracks (cross-correlation ~ 0 at any small lag); finite */
  /* LOW's long memory leaves fewer independent samples per second: it gets the longer run (the bound is ~4 sigma) */
#define NX 262144
  static float a[NX], b[NX], a2[NX];
  for (int c = 0; c < 3; c++) {
    rp_mod_init(48000); noise_block(0, c, a, NX); noise_block(1, c, b, NX);
    rp_mod_init(48000); noise_block(0, c, a2, NX);
    CHECK(!memcmp(a, a2, sizeof a), "colour %d: the noise is not repeatable from init", c);
    double ea = 0, eb = 0; int fin = 1;
    for (int i = 0; i < NX; i++) { ea += (double)a[i] * a[i]; eb += (double)b[i] * b[i]; if (!isfinite(a[i]) || !isfinite(b[i])) fin = 0; }
    CHECK(fin, "colour %d: NaN / inf in the noise", c);
    double worst = 0;
    for (int lag = -64; lag <= 64; lag++) {
      double x = 0;
      for (int i = 64; i < NX - 64; i++) x += (double)a[i] * b[i + lag];
      x /= sqrt(ea * eb); if (fabs(x) > worst) worst = fabs(x);
    }
    CHECK(worst < (c ? 0.01 : 0.03), "colour %d: tracks 1 and 2 correlate (%.3f)", c, worst);
    printf("  noise colour %d: |cross-correlation| tracks 1-2, lags +-64: max %.4f\n", c, worst);
  }
  /* every track's noise differs from every other's */
  rp_mod_init(48000);
  static float tr[RP_TRACKS][256];
  for (int t = 0; t < RP_TRACKS; t++) noise_block(t, 1, tr[t], 256);
  int same = 0;
  for (int t = 0; t < RP_TRACKS; t++) for (int u = t + 1; u < RP_TRACKS; u++) if (!memcmp(tr[t], tr[u], sizeof tr[t])) same++;
  CHECK(!same, "%d pairs of tracks share their noise", same);
  /* out-of-range calls do nothing */
  rp_noise_render(-1, 1, a, 32); rp_noise_render(RP_TRACKS, 1, a, 32); rp_noise_render(0, 7, a, 0);
}

int main(void)
{
  RP_SR = 48000.0f; rp_core_init();
  for (int ragged = 0; ragged < 2; ragged++) { env_transient(44100, ragged); env_transient(96000, ragged); }
  env_sustained(44100); env_sustained(96000);
  env_cycling(44100); env_cycling(96000);
  env_retrigger_no_jump();
  pulser(44100); pulser(96000);
  random_src();
  svs();
  fg_times(44100); fg_times(96000);
  fg_modes();
  noise_colours(44100); noise_colours(48000); noise_colours(96000);
  noise_tracks();
  /* out-of-range calls are ignored */
  rp_mod_out o; rp_mod_gate(-1, 1, 1); rp_mod_gate(99, 1, 1); rp_mod_reset(-3); rp_mod_tick(42, p, 120, 32, &o);
  printf(fails ? "FAIL test_mod (%d)\n" : "PASS test_mod\n", fails);
  return fails ? 1 : 0;
}
