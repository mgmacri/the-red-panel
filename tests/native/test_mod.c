/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native tests of rp_mod.c: envelope stage timings per mode (44.1k and 96k, fixed and ragged chunks), the pulser's
 * period FREE and SYNC, the random source's statistics and smoothness, the sequential voltage source's stepping.
 *   sh tests/native/run.sh tests/native/test_mod.c firmware/red-panel/rp_mod.c firmware/red-panel/rp_params.c \
 *      firmware/red-panel/rp_factory.c firmware/red-panel/rp_core.c tests/native/stub_seq_for_voice.c
 */
#include <stdio.h>
#include <math.h>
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
  /* out-of-range calls are ignored */
  rp_mod_out o; rp_mod_gate(-1, 1, 1); rp_mod_gate(99, 1, 1); rp_mod_reset(-3); rp_mod_tick(42, p, 120, 32, &o);
  printf(fails ? "FAIL test_mod (%d)\n" : "PASS test_mod\n", fails);
  return fails ? 1 : 0;
}
