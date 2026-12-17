/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native tests of rp_voice.c, rp_params.c and rp_factory.c (with rp_mod.c and rp_keys.c linked in for the torture):
 * mapping round trips and format strings, the matrix, locks, strike / velocity, portamento, pan law, idle voices,
 * click-free all_off, the factory sounds and patterns (A01 the MOTM loop, song mode on; the removed demo groove from
 * its fixture file tests/fixtures/possum-strut.rpf), and 30 s of random events with no NaN; the appended noise and
 * function generator (bit-identical when unused, the noise's level law and VCA, FG -> PITCH sample-accurate to a
 * 226 -> 46 Hz kick sweep, FG -> LPG, ST.fg, a cycling FG keeps its voice awake only while the gate is up).
 *   with the stubs (exact expectations):
 *     sh tests/native/run.sh tests/native/test_voice.c firmware/red-panel/rp_voice.c firmware/red-panel/rp_mod.c \
 *        firmware/red-panel/rp_keys.c firmware/red-panel/rp_params.c firmware/red-panel/rp_factory.c \
 *        firmware/red-panel/rp_core.c tests/native/stub_osc_for_voice.c tests/native/stub_lpg_for_voice.c \
 *        tests/native/stub_seq_for_voice.c tests/fixtures/rp_fixture.c
 *   with the real oscillator and gate (the expectations that read the stubs' records are skipped):
 *     sh tests/native/run.sh tests/native/test_voice.c -DREAL_DSP firmware/red-panel/rp_voice.c firmware/red-panel/rp_mod.c \
 *        firmware/red-panel/rp_keys.c firmware/red-panel/rp_params.c firmware/red-panel/rp_factory.c \
 *        firmware/red-panel/rp_core.c firmware/red-panel/rp_osc.c firmware/red-panel/rp_lpg.c \
 *        firmware/red-panel/rp_fx_params.c firmware/red-panel/rp_edit.c tests/fixtures/rp_fixture.c
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "rp_map.h"
#include "../fixtures/rp_fixture.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int near(float a, float b, float rel) { return fabsf(a - b) <= rel * fabsf(b) + 1e-4f; }

#ifndef REAL_DSP
extern rp_osc_in stub_osc_in[RP_TRACKS];
extern int stub_osc_calls[RP_TRACKS], stub_osc_resets[RP_TRACKS], stub_osc_dc;
extern float stub_osc_bad;
extern rp_lpg_in stub_lpg_in[RP_TRACKS];
extern int stub_lpg_calls[RP_TRACKS], stub_lpg_strikes[RP_TRACKS];
extern float stub_lpg_last_strike[RP_TRACKS], stub_lpg_cv_max[RP_TRACKS];
#endif

static float SR = 48000.0f;
static float L[RP_MAX_CHUNK], R[RP_MAX_CHUNK], S[RP_MAX_CHUNK];
static float peak, maxstep, lastl;
static int bad;
static uint32_t lcg = 99;
static int rnd(int n) { lcg = lcg * 1664525u + 1013904223u; return (int)((lcg >> 8) % (uint32_t)n); }
static float frnd(void) { return (float)rnd(10001) / 10000.0f; }

static void chunk(int n, float bpm)
{
  memset(L, 0, sizeof L); memset(R, 0, sizeof R); memset(S, 0, sizeof S);
  rp_voice_render(L, R, S, n, bpm);
  for (int i = 0; i < n; i++) {
    if (!isfinite(L[i]) || !isfinite(R[i]) || !isfinite(S[i])) bad++;
    float a = fabsf(L[i]) > fabsf(R[i]) ? fabsf(L[i]) : fabsf(R[i]);
    if (a > peak) peak = a;
    if (fabsf(L[i] - lastl) > maxstep) maxstep = fabsf(L[i] - lastl);
    lastl = L[i];
  }
}
static void render(float seconds) { int n = (int)(seconds * SR / 32.0f + 0.5f); for (int i = 0; i < n; i++) chunk(32, 120); }

static rp_sound *snd(int t) { return &RP.pat[0].sound[t]; }
/* every track: the INIT sound with an empty matrix */
static void start(float sr)
{
  SR = sr; RP_SR = sr;
  rp_core_init(); rp_voice_init(sr); rp_keys_init(sr);
  for (int t = 0; t < RP_TRACKS; t++) {
    rp_sound *s = snd(t);
    memset(s, 0, sizeof *s);
    for (int i = 0; i < RP_P_COUNT; i++) s->p[i] = RP_PARAM[i].def;
    s->preset_v[1] = 85; s->preset_v[2] = 170; s->preset_v[3] = 255;
  }
#ifndef REAL_DSP
  memset(stub_osc_calls, 0, sizeof stub_osc_calls); memset(stub_lpg_calls, 0, sizeof stub_lpg_calls);
  memset(stub_lpg_strikes, 0, sizeof stub_lpg_strikes); memset(stub_lpg_cv_max, 0, sizeof stub_lpg_cv_max);
  stub_osc_dc = 0; stub_osc_bad = 0;
#endif
  peak = maxstep = lastl = 0; bad = 0;
}
static void route(int t, int s, int d, int amt, int on)
{
  snd(t)->mtx_amt[s][d] = (int8_t)amt;
  if (on) snd(t)->mtx_on[s] |= (uint8_t)(1u << d); else snd(t)->mtx_on[s] &= (uint8_t)~(1u << d);
}

/* ---- rp_params.c ---------------------------------------------------------------------------------------------------- */
static float fnum(const char *s) { float v = 0; sscanf(s, "%f", &v); return v; }
static void fmt_is(int p, float v, const char *want)
{
  char b[32]; memset(b, 'x', sizeof b);
  rp_param_format(p, v, b);
  CHECK(!strcmp(b, want), "format %s at %g: \"%s\", want \"%s\"", RP_PARAM[p].id, v, b, want);
}
static void params(void)
{
  int daw = 0;
  for (int i = 0; i < RP_P_COUNT; i++) {
    const rp_param_desc *d = &RP_PARAM[i];
    CHECK(d->id && d->name && d->abbr && d->id[0] && d->name[0] && d->abbr[0], "param %d is described", i);
    if (!d->id || !d->abbr) continue;
    for (const char *c = d->id; *c; c++) CHECK((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '_', "id %s", d->id);
    for (int k = 0; k < i; k++) CHECK(strcmp(d->id, RP_PARAM[k].id), "id %s twice", d->id);
    CHECK(strlen(d->abbr) <= 7, "abbr %s too long", d->abbr);
    CHECK(d->def >= 0.0f && d->def <= 1.0f, "%s default", d->id);
    CHECK(d->group < RP_G_COUNT, "%s group", d->id);
    CHECK(!d->choices || d->steps >= 2, "%s: choices need steps", d->id);
    if (d->choices) for (int k = 0; k < d->steps; k++) CHECK(d->choices[k] && strlen(d->choices[k]) <= 11, "%s choice %d", d->id, k);
    if (d->bipolar) CHECK(d->def == 0.5f, "%s: bipolar default is the centre", d->id);
    daw += d->daw;
    /* every value prints, within 11 characters */
    float mr[RP_P_COUNT];
    for (int k = 0; k < RP_P_COUNT; k++) mr[k] = RP_PARAM[k].def;
    for (int var = 0; var < 4; var++) {
      mr[RP_MOD_RANGE] = (float)(var & 1); mr[RP_PULSE_MODE] = (var & 2) ? 1.0f : 0.5f;
      for (int k = 0; k <= 200; k++) {
        char b[64]; memset(b, 0, sizeof b);
        mr[i] = (float)k / 200.0f;
        if (i == RP_MOD_RANGE || i == RP_PULSE_MODE) { if (var) break; }
        rp_param_format_snd(i, mr, b);
        CHECK(b[0] && strlen(b) <= 11, "%s at %g prints \"%s\"", d->id, mr[i], b);
        if (!var) { rp_param_format(i, mr[i], b); CHECK(b[0] && strlen(b) <= 11, "%s at %g prints \"%s\"", d->id, mr[i], b); }
      }
      mr[i] = d->def;
    }
  }
  /* about 12 performable ones, plus SERIES and the noise / FG depths (notes/noise-fg.md) – and they must fit the host's
     list with the mixer (4 per track: level and pan are in it already), the select, the effects and the tempo */
  CHECK(daw >= 10 && daw <= 20, "%d parameters for the DAW (want 12 .. 20)", daw);
  CHECK(RP_TRACKS * (daw - 2) + RP_TRACKS * 4 + 1 + RP_FX_COUNT + 1 <= VIBE_MAX_PARAMS, "%d per track do not fit the host's list", daw);
  for (int i = 0; i < RP_G_COUNT; i++) CHECK(RP_GROUP_NAME[i] && RP_GROUP_NAME[i][0], "group name %d", i);
  for (int i = 0; i < RP_SRC_COUNT; i++) CHECK(RP_SRC_NAME[i] && RP_SRC_NAME[i][0] && strlen(RP_SRC_NAME[i]) <= 7, "source name %d", i);
  for (int i = 0; i < RP_DST_COUNT; i++) CHECK(RP_DST_NAME[i] && RP_DST_NAME[i][0] && strlen(RP_DST_NAME[i]) <= 7, "destination name %d", i);
  CHECK(!strcmp(RP_SRC_NAME[RP_SRC_PRESSURE], "PRESS") && !strcmp(RP_DST_NAME[RP_DST_MODRATE], "M.RATE"), "names as in rp.h");

  /* ranges */
  CHECK(near(rp_map_atk_s(0), 0.001f, 0.01f) && near(rp_map_atk_s(1), 2.0f, 0.01f), "attack 1 ms..2 s");
  CHECK(rp_map_sus_s(0) == 0.0f && near(rp_map_sus_s(1), 4.0f, 0.01f), "sustain 0..4 s");
  CHECK(near(rp_map_dec_s(0), 0.005f, 0.01f) && near(rp_map_dec_s(1), 10.0f, 0.01f), "decay 5 ms..10 s");
  CHECK(near(rp_map_lfo_hz(0), 0.05f, 0.01f) && near(rp_map_lfo_hz(1), 50.0f, 0.01f), "LFO 0.05..50 Hz");
  CHECK(near(rp_map_pulse_hz(0), 0.1f, 0.01f) && near(rp_map_pulse_hz(1), 40.0f, 0.01f), "pulser 0.1..40 Hz");
  CHECK(near(rp_map_rnd_hz(0), 0.05f, 0.01f) && near(rp_map_rnd_hz(1), 50.0f, 0.01f), "random 0.05..50 Hz");
  CHECK(rp_map_porta_s(0) == 0.0f && near(rp_map_porta_s(1), 2.0f, 0.01f), "portamento 0..2 s");
  CHECK(rp_map_ratio(0) == 0.25f && rp_map_ratio(1) == 16.0f && rp_map_ratio(0.5f) == 2.0f, "ratio 0.25..16");
  CHECK(rp_map_tune_st(0) == -24.0f && rp_map_tune_st(0.5f) == 0.0f && rp_map_tune_st(1) == 24.0f, "tune +-24");
  CHECK(rp_map_fine_st(0) == -1.0f && rp_map_fine_st(0.5f) == 0.0f && rp_map_fine_st(1) == 1.0f, "fine +-100 ct");
  CHECK(rp_map_level(0) == 0.0f && rp_map_level(1) == 1.0f, "level 0..1");
  CHECK(rp_map_pulse_div(0) == 0 && rp_map_pulse_div(1) == RP_PULSE_DIVS - 1, "divisions");
  CHECK(rp_map_pulse_div_beats(0) == 4.0f && rp_map_pulse_div_beats(RP_PULSE_DIVS - 1) == 0.125f, "1/1 .. 1/32");
  CHECK(near(rp_map_pulse_div_beats(6), 1.0f / 3.0f, 1e-4f) && !strcmp(rp_map_pulse_div_name(6), "1/8T"), "1/8T");
  /* round trips, monotonic */
  struct { float (*map)(float); float (*unmap)(float); const char *n; } M[] = {
    { rp_map_fine_st, rp_unmap_fine_st, "fine" }, { rp_map_lfo_hz, rp_unmap_lfo_hz, "lfo" }, { rp_map_atk_s, rp_unmap_atk_s, "atk" },
    { rp_map_sus_s, rp_unmap_sus_s, "sus" }, { rp_map_dec_s, rp_unmap_dec_s, "dec" }, { rp_map_pulse_hz, rp_unmap_pulse_hz, "pulse" },
    { rp_map_rnd_hz, rp_unmap_rnd_hz, "rnd" }, { rp_map_porta_s, rp_unmap_porta_s, "porta" }, { rp_map_level, rp_unmap_level, "level" },
    { rp_map_fg_s, rp_unmap_fg_s, "fg time" }, { rp_map_fg_pitch_st, rp_unmap_fg_pitch_st, "fg pitch" }, { rp_map_noise, rp_unmap_noise, "noise" },
  };
  for (unsigned m = 0; m < sizeof M / sizeof M[0]; m++) {
    float prev = -1e9f;
    for (int k = 0; k <= 1000; k++) {
      float v = (float)k / 1000.0f, x = M[m].map(v), back = M[m].unmap(x);
      CHECK(fabsf(back - v) < 0.004f, "%s: %g -> %g -> %g", M[m].n, v, x, back);
      CHECK(x >= prev, "%s is monotonic at %g", M[m].n, v);
      prev = x;
    }
    CHECK(isfinite(M[m].map(-3.0f)) && isfinite(M[m].map(7.0f)) && M[m].map(-3.0f) == M[m].map(0.0f) && M[m].map(7.0f) == M[m].map(1.0f), "%s clamps", M[m].n);
  }
  for (int st = -24; st <= 24; st++) CHECK(rp_map_tune_st(rp_unmap_tune_st((float)st)) == (float)st, "tune %d", st);
  { static const float RT[] = { 0.25f, 0.5f, 0.75f, 1, 1.5f, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 16 };
    for (unsigned k = 0; k < sizeof RT / sizeof RT[0]; k++) CHECK(rp_map_ratio(rp_unmap_ratio(RT[k])) == RT[k], "ratio %g snaps", RT[k]);
    CHECK(near(rp_map_ratio(rp_unmap_ratio(1.26f)), 1.26f, 0.01f) && near(rp_map_ratio(rp_unmap_ratio(3.4f)), 3.4f, 0.01f), "free ratios in between");
    CHECK(rp_map_ratio(rp_unmap_ratio(2.0f) + 0.004f) == 2.0f && rp_map_ratio(rp_unmap_ratio(2.0f) + 0.02f) > 2.05f, "the detent has a width");
    float prev = 0; for (int k = 0; k <= 2000; k++) { float x = rp_map_ratio((float)k / 2000.0f); CHECK(x >= prev, "ratio monotonic"); prev = x; } }
  for (int i = 0; i < RP_PULSE_DIVS; i++) CHECK(rp_map_pulse_div(rp_unmap_pulse_div(i)) == i, "division %d", i);
  for (int i = 0; i < RP_P_COUNT; i++) if (RP_PARAM[i].steps)
    for (int c = 0; c < RP_PARAM[i].steps; c++) CHECK(rp_param_choice(i, rp_param_from_choice(i, c)) == c, "%s choice %d", RP_PARAM[i].id, c);

  /* the strings */
  fmt_is(RP_TUNE, rp_unmap_tune_st(7), "+7 st"); fmt_is(RP_TUNE, 0.5f, "0 st"); fmt_is(RP_TUNE, 0.0f, "-24 st");
  fmt_is(RP_FINE, 0.5f, "0 ct"); fmt_is(RP_FINE, 1.0f, "+100 ct"); fmt_is(RP_FINE, 0.25f, "-50 ct");
  fmt_is(RP_LPG_MODE, 0.5f, "COMBO"); fmt_is(RP_LPG_MODE, 0.0f, "LOWPASS"); fmt_is(RP_LPG_MODE, 1.0f, "GATE");
  fmt_is(RP_ENV_MODE, 0.0f, "TRANSIENT"); fmt_is(RP_ENV_TRIG, 1.0f, "BOTH"); fmt_is(RP_PULSE_MODE, 0.5f, "FREE");
  fmt_is(RP_SVS_STAGES, 1.0f, "5"); fmt_is(RP_MOD_RANGE, 1.0f, "HIGH"); fmt_is(RP_SVS_CLOCK, 1.0f, "PULSER");
  fmt_is(RP_FOLD, 0.5f, "50 %"); fmt_is(RP_H1, 1.0f, "100 %"); fmt_is(RP_SCAN_CENTER, 0.0f, "H 1.0"); fmt_is(RP_SCAN_CENTER, 1.0f, "H 8.0");
  fmt_is(RP_PAN, 0.5f, "C"); fmt_is(RP_PAN, 0.0f, "L 100"); fmt_is(RP_PAN, 0.75f, "R 50");
  fmt_is(RP_SCAN_TILT, 0.5f, "0"); fmt_is(RP_SCAN_TILT, 1.0f, "+100"); fmt_is(RP_SYM, 0.25f, "-50");
  fmt_is(RP_PORTA, 0.0f, "OFF"); fmt_is(RP_ENV_SUS, 0.0f, "0 ms"); fmt_is(RP_ENV_ATK, 0.0f, "1.0 ms"); fmt_is(RP_ENV_DEC, 1.0f, "10.00 s");
  fmt_is(RP_LEVEL, 1.0f, "0.0 dB"); fmt_is(RP_LEVEL, 0.0f, "OFF");
  /* the appended ones */
  CHECK(near(rp_map_fg_s(0), 0.001f, 0.01f) && near(rp_map_fg_s(1), 10.0f, 0.01f), "FG times 1 ms..10 s");
  CHECK(rp_map_fg_pitch_st(0.5f) == 0.0f && rp_map_fg_pitch_st(1) == 48.0f && rp_map_fg_pitch_st(0) == -48.0f, "FG -> PITCH +-48 st, 0 at the centre");
  CHECK(rp_map_fg_pitch_st(0.5f + 1.0f / 254.0f) < 0.1f, "FG -> PITCH is fine near zero (one lock step: %g st)", rp_map_fg_pitch_st(0.5f + 1.0f / 254.0f));
  CHECK(rp_map_noise(0) == 0.0f && rp_map_noise(1) == 1.0f && near(rp_map_noise(0.5f), 0.25f, 1e-5f), "noise: square law");
  fmt_is(RP_NOISE, 0.0f, "OFF"); fmt_is(RP_NOISE, 1.0f, "0.0 dB"); fmt_is(RP_NOISE, 0.5f, "-12.0 dB");
  fmt_is(RP_NOISE_COLOR, 0.0f, "LOW"); fmt_is(RP_NOISE_COLOR, 0.5f, "FLAT"); fmt_is(RP_NOISE_COLOR, 1.0f, "HIGH");
  fmt_is(RP_FG_MODE, 0.0f, "TRANSIENT"); fmt_is(RP_FG_MODE, 0.5f, "SUSTAINED"); fmt_is(RP_FG_MODE, 1.0f, "CYCLE");
  fmt_is(RP_FG_ATK, 0.0f, "1.0 ms"); fmt_is(RP_FG_DEC, 1.0f, "10.00 s"); fmt_is(RP_FG_DEC, 0.5f, "100 ms");
  fmt_is(RP_FG_PITCH, 0.5f, "0.00 st"); fmt_is(RP_FG_PITCH, 1.0f, "+48.0 st"); fmt_is(RP_FG_PITCH, 0.0f, "-48.0 st");
  fmt_is(RP_FG_PITCH, rp_unmap_fg_pitch_st(27.5f), "+27.5 st"); fmt_is(RP_FG_PITCH, rp_unmap_fg_pitch_st(-3.0f), "-3.00 st");
  fmt_is(RP_FG_LPG, 0.5f, "0"); fmt_is(RP_FG_LPG, 1.0f, "+100"); fmt_is(RP_FG_LPG, 0.25f, "-50"); fmt_is(RP_FG_NOISE, 1.0f, "100 %");
  CHECK(RP_PARAM[RP_NOISE].def == 0.0f && RP_PARAM[RP_FG_NOISE].def == 0.0f && RP_PARAM[RP_FG_PITCH].def == 0.5f && RP_PARAM[RP_FG_LPG].def == 0.5f,
        "the noise and the FG's depths are off by default"); fmt_is(RP_MOD_RATE, 1.0f, "50.0 Hz"); fmt_is(RP_RND_RATE, 0.0f, "0.05 Hz");
  { char b[32]; float v;
    rp_param_format(RP_ENV_DEC, rp_unmap_dec_s(0.25f), b); v = fnum(b);
    CHECK(near(v, 250.0f, 0.01f) && strstr(b, " ms"), "250 ms prints as \"%s\"", b);
    rp_param_format(RP_ENV_DEC, rp_unmap_dec_s(1.2f), b); v = fnum(b);
    CHECK(near(v, 1.2f, 0.01f) && strstr(b, " s") && !strstr(b, "ms"), "1.2 s prints as \"%s\"", b);
    rp_param_format(RP_PULSE_RATE, rp_unmap_pulse_hz(8.0f), b); v = fnum(b);
    CHECK(near(v, 8.0f, 0.01f) && strstr(b, " Hz"), "8 Hz prints as \"%s\"", b);
    rp_param_format(RP_LEVEL, rp_unmap_level(0.5f), b); v = fnum(b);
    CHECK(near(v, -6.0f, 0.03f) && strstr(b, " dB"), "half gain prints as \"%s\"", b);
    float p[RP_P_COUNT];
    for (int i = 0; i < RP_P_COUNT; i++) p[i] = RP_PARAM[i].def;
    p[RP_MOD_RANGE] = 1.0f; p[RP_MOD_RATE] = rp_unmap_ratio(2.0f);
    rp_param_format_snd(RP_MOD_RATE, p, b); CHECK(!strcmp(b, "1:2.00"), "ratio prints as \"%s\"", b);
    p[RP_MOD_RATE] = 1.0f; rp_param_format_snd(RP_MOD_RATE, p, b); CHECK(!strcmp(b, "1:16.0"), "ratio prints as \"%s\"", b);
    p[RP_MOD_RANGE] = 0.0f; p[RP_MOD_RATE] = rp_unmap_lfo_hz(2.5f);
    rp_param_format_snd(RP_MOD_RATE, p, b); CHECK(near(fnum(b), 2.5f, 0.01f) && strstr(b, " Hz"), "LFO prints as \"%s\"", b);
    p[RP_PULSE_MODE] = 1.0f; p[RP_PULSE_RATE] = rp_unmap_pulse_div(7);
    rp_param_format_snd(RP_PULSE_RATE, p, b); CHECK(!strcmp(b, "1/16"), "division prints as \"%s\"", b);
    rp_param_format(-1, 0.5f, b); CHECK(!b[0], "a wrong parameter prints nothing");
    rp_param_format(RP_P_COUNT, 0.5f, b); CHECK(!b[0], "a wrong parameter prints nothing"); }
}

#ifndef REAL_DSP
/* ---- the matrix ----------------------------------------------------------------------------------------------------- */
static void matrix(void)
{
  start(48000);
  snd(0)->p[RP_LPG_LEVEL] = 0.5f;               /* an open gate keeps the voice rendering */
  snd(0)->p[RP_MOD_RANGE] = 0.0f;               /* LFO: a mod frequency that does not hang on the pitch */
  rp_voice_note_on(0, 60, 1.0f, 0, 0);
  render(0.2f);
  rp_osc_in base = stub_osc_in[0]; float cv0 = stub_lpg_in[0].cv;
  CHECK(near(base.freq, 261.63f, 0.002f), "note 60 is middle C (%g Hz)", base.freq);
  CHECK(near(base.fold, RP_PARAM[RP_FOLD].def, 1e-4f) && near(cv0, 0.5f, 1e-4f), "no routes: the parameters as they are");
  rp_voice_pressure(0, 1.0f);
  for (int d = 0; d < RP_DST_COUNT; d++) route(0, RP_SRC_PRESSURE, d, 100, 0);
  render(0.3f);
  CHECK(near(ST.src[0][RP_SRC_PRESSURE], 1.0f, 0.001f), "pressure arrives, smoothed (%g)", ST.src[0][RP_SRC_PRESSURE]);
  CHECK(!memcmp(&base, &stub_osc_in[0], sizeof base) && stub_lpg_in[0].cv == cv0, "routes that are OFF do nothing, whatever their amount");

  /* one at a time, at the documented depth */
  route(0, RP_SRC_PRESSURE, RP_DST_PITCH, 100, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].freq, base.freq * 4.0f, 0.003f), "PITCH +100 = +24 semitones (%g Hz)", stub_osc_in[0].freq);
  route(0, RP_SRC_PRESSURE, RP_DST_PITCH, -50, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].freq, base.freq * 0.5f, 0.003f), "PITCH -50 = -12 semitones (%g Hz)", stub_osc_in[0].freq);
  route(0, RP_SRC_PRESSURE, RP_DST_PITCH, 100, 0);
  route(0, RP_SRC_PRESSURE, RP_DST_SCAN, 50, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].center, base.center + 0.5f, 1e-3f), "SCAN +50 = +0.5 (%g)", stub_osc_in[0].center);
  route(0, RP_SRC_PRESSURE, RP_DST_SCAN, 100, 1); render(0.05f);
  CHECK(stub_osc_in[0].center == 1.0f, "destinations are clamped to 0..1");
  route(0, RP_SRC_PRESSURE, RP_DST_SCAN, 100, 0);
  route(0, RP_SRC_PRESSURE, RP_DST_WIDTH, -30, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].width, base.width - 0.3f, 1e-3f), "WIDTH -30 = -0.3 (%g)", stub_osc_in[0].width);
  route(0, RP_SRC_PRESSURE, RP_DST_WIDTH, 0, 0);
  route(0, RP_SRC_PRESSURE, RP_DST_FOLD, 50, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].fold, base.fold + 0.5f, 1e-3f), "FOLD +50 = +0.5 (%g)", stub_osc_in[0].fold);
  route(0, RP_SRC_PRESSURE, RP_DST_FOLD, 0, 0);
  route(0, RP_SRC_PRESSURE, RP_DST_FM, 25, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].fm, base.fm + 0.25f, 1e-3f), "FM +25 = +0.25 (%g)", stub_osc_in[0].fm);
  route(0, RP_SRC_PRESSURE, RP_DST_FM, 0, 0);
  route(0, RP_SRC_PRESSURE, RP_DST_LPG, 40, 1); render(0.05f);
  CHECK(near(stub_lpg_in[0].cv, cv0 + 0.4f, 1e-3f), "LPG +40 = +0.4 (%g)", stub_lpg_in[0].cv);
  route(0, RP_SRC_PRESSURE, RP_DST_LPG, 100, 1); render(0.05f);
  CHECK(near(stub_lpg_in[0].cv, 1.5f, 1e-3f), "the gate's control may pass 1, up to 1.5 (%g)", stub_lpg_in[0].cv);
  route(0, RP_SRC_PRESSURE, RP_DST_LPG, 0, 0);
  route(0, RP_SRC_PRESSURE, RP_DST_MODRATE, 100, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].mod_freq, base.mod_freq * 16.0f, 0.003f), "MODRATE +100 = +4 octaves (%g from %g)", stub_osc_in[0].mod_freq, base.mod_freq);
  route(0, RP_SRC_PRESSURE, RP_DST_MODRATE, -25, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].mod_freq, base.mod_freq * 0.5f, 0.003f), "MODRATE -25 = -1 octave");
  route(0, RP_SRC_PRESSURE, RP_DST_MODRATE, 0, 0);
  route(0, RP_SRC_PRESSURE, RP_DST_PAN, 50, 1); render(0.1f);
  stub_osc_dc = 1; render(0.1f);
  CHECK(fabsf(L[31]) < 1e-3f && R[31] > 0.1f, "PAN +50 from the centre = hard right (%g %g)", L[31], R[31]);
  stub_osc_dc = 0;
  route(0, RP_SRC_PRESSURE, RP_DST_PAN, 0, 0);

  /* two sources add up on one destination */
  snd(0)->p[RP_SVS_1] = 1.0f;
  route(0, RP_SRC_PRESSURE, RP_DST_FOLD, 20, 1); route(0, RP_SRC_SVS, RP_DST_FOLD, 30, 1); render(0.05f);
  CHECK(near(stub_osc_in[0].fold, base.fold + 0.5f, 1e-3f), "routes add up (%g)", stub_osc_in[0].fold);
  route(0, RP_SRC_PRESSURE, RP_DST_FOLD, 0, 0); route(0, RP_SRC_SVS, RP_DST_FOLD, 0, 0);

  /* the other sources */
  route(0, RP_SRC_KEY, RP_DST_FOLD, 100, 1);
  rp_voice_note_on(0, 84, 1.0f, 0, 0); render(0.05f);
  CHECK(near(ST.src[0][RP_SRC_KEY], 0.5f, 1e-3f) && near(stub_osc_in[0].fold, base.fold + 0.5f, 1e-3f), "KEY: +2 octaves = 0.5 (%g)", ST.src[0][RP_SRC_KEY]);
  CHECK(near(stub_osc_in[0].freq, base.freq * 4.0f, 0.003f), "and the note still tracks 1 V/oct");
  rp_voice_note_on(0, 12, 1.0f, 0, 0); render(0.05f);
  CHECK(ST.src[0][RP_SRC_KEY] == -1.0f, "KEY bottoms out at -1");
  route(0, RP_SRC_KEY, RP_DST_FOLD, 0, 0);
  rp_voice_note_on(0, 60, 1.0f, 0, 0);
  route(0, RP_SRC_PRESET, RP_DST_FOLD, 60, 1);
  RP.keys.preset = 3; render(0.3f);
  CHECK(near(ST.src[0][RP_SRC_PRESET], 1.0f, 2e-3f) && near(stub_osc_in[0].fold, base.fold + 0.6f, 2e-3f), "PRESET 4 = 255 = 1.0 (%g)", ST.src[0][RP_SRC_PRESET]);
  RP.keys.preset = 1; chunk(32, 120);
  CHECK(ST.src[0][RP_SRC_PRESET] < 0.999f && ST.src[0][RP_SRC_PRESET] > 0.5f, "the preset voltage slews (%g)", ST.src[0][RP_SRC_PRESET]);
  render(0.3f);
  CHECK(near(ST.src[0][RP_SRC_PRESET], 85.0f / 255.0f, 3e-3f), "PRESET 2 = 85 / 255 (%g)", ST.src[0][RP_SRC_PRESET]);
  rp_voice_preset(0, 2); render(0.3f);
  CHECK(near(ST.src[0][RP_SRC_PRESET], 170.0f / 255.0f, 3e-3f), "rp_voice_preset overrides the keyboard's choice (%g)", ST.src[0][RP_SRC_PRESET]);
  CHECK(ST.src[1][RP_SRC_PRESET] < 1e-3f || near(ST.src[1][RP_SRC_PRESET], 85.0f / 255.0f, 3e-3f), "on its track only");
  RP.keys.preset = 0; render(0.3f);
  CHECK(ST.src[0][RP_SRC_PRESET] < 3e-3f, "a new preset key takes over again (%g)", ST.src[0][RP_SRC_PRESET]);
  route(0, RP_SRC_PRESET, RP_DST_FOLD, 0, 0);

  /* MOD is the mod oscillator, bipolar */
  snd(0)->p[RP_MOD_RATE] = rp_unmap_lfo_hz(20.0f);
  route(0, RP_SRC_MOD, RP_DST_FOLD, 30, 1);
  float lo = 9, hi = -9, flo = 9, fhi = -9;
  for (int i = 0; i < 400; i++) {
    chunk(32, 120);
    if (ST.src[0][RP_SRC_MOD] < lo) lo = ST.src[0][RP_SRC_MOD];
    if (ST.src[0][RP_SRC_MOD] > hi) hi = ST.src[0][RP_SRC_MOD];
    if (stub_osc_in[0].fold < flo) flo = stub_osc_in[0].fold;
    if (stub_osc_in[0].fold > fhi) fhi = stub_osc_in[0].fold;
  }
  CHECK(lo < -0.95f && hi > 0.95f, "MOD swings -1..+1 (%g..%g)", lo, hi);
  CHECK(flo == 0.0f && near(fhi, base.fold + 0.3f, 0.02f), "MOD -> FOLD at 30 (%g..%g)", flo, fhi);
  CHECK(near(stub_osc_in[0].mod_freq, 20.0f, 0.01f), "LOW range: the mod frequency is the LFO rate (%g)", stub_osc_in[0].mod_freq);
  snd(0)->p[RP_MOD_RANGE] = 1.0f; snd(0)->p[RP_MOD_RATE] = rp_unmap_ratio(3.0f); render(0.02f);
  CHECK(near(stub_osc_in[0].mod_freq, 3.0f * stub_osc_in[0].freq, 1e-3f), "HIGH range: a ratio to the pitch");

  /* the envelope reaches the gate through the router only */
  start(48000);
  snd(0)->p[RP_ENV_SUS] = rp_unmap_sus_s(0.1f);
  rp_voice_note_on(0, 60, 1.0f, 0, 0); render(0.05f);
  CHECK(ST.src[0][RP_SRC_ENV] > 0.99f && stub_lpg_cv_max[0] == 0.0f, "ENV -> LPG off: the envelope runs (%g) but the control stays shut", ST.src[0][RP_SRC_ENV]);
  render(1.0f);
  route(0, RP_SRC_ENV, RP_DST_LPG, 100, 1);
  rp_voice_note_on(0, 60, 1.0f, 0, 0); render(0.05f);
  CHECK(near(stub_lpg_cv_max[0], 1.0f, 0.01f), "ENV -> LPG on at +100: the control follows the envelope to 1 (%g)", stub_lpg_cv_max[0]);
  /* tune, fine and bend */
  start(48000);
  snd(0)->p[RP_LPG_LEVEL] = 1.0f;
  snd(0)->p[RP_TUNE] = rp_unmap_tune_st(-12); rp_voice_note_on(0, 69, 1.0f, 0, 0); render(0.02f);
  CHECK(near(stub_osc_in[0].freq, 220.0f, 0.002f), "TUNE -12 (%g)", stub_osc_in[0].freq);
  snd(0)->p[RP_FINE] = 1.0f; rp_voice_bend(0, 1.0f); render(0.02f);
  CHECK(near(stub_osc_in[0].freq, 220.0f * powf(2.0f, 2.0f / 12.0f), 0.002f), "FINE +100 ct and a semitone of bend (%g)", stub_osc_in[0].freq);
}

/* ---- locks ---------------------------------------------------------------------------------------------------------- */
static void locks(void)
{
  start(48000);
  snd(2)->p[RP_LPG_LEVEL] = 0.6f;
  float lk[RP_P_COUNT];
  for (int i = 0; i < RP_P_COUNT; i++) lk[i] = -1.0f;
  lk[RP_FOLD] = 0.9f; lk[RP_LPG_DECAY] = 0.0f; lk[RP_TUNE] = rp_unmap_tune_st(12);
  rp_voice_note_on(2, 60, 1.0f, lk, 0);
  lk[RP_FOLD] = 0.1f;                           /* the voice has its own copy */
  render(0.3f);
  CHECK(near(stub_osc_in[2].fold, 0.9f, 1e-5f) && stub_lpg_in[2].decay == 0.0f, "locks override the sound (fold %g decay %g)", stub_osc_in[2].fold, stub_lpg_in[2].decay);
  CHECK(near(stub_osc_in[2].freq, 523.25f, 0.002f), "a lock on TUNE (%g)", stub_osc_in[2].freq);
  CHECK(near(stub_osc_in[2].wood, RP_PARAM[RP_WOOD].def, 1e-5f), "what is not locked stays");
  rp_voice_note_off(2, 60); render(0.3f);
  CHECK(near(stub_osc_in[2].fold, 0.9f, 1e-5f), "locks hold after the note-off");
  for (int i = 0; i < RP_P_COUNT; i++) lk[i] = -1.0f;
  lk[RP_WOOD] = 1.0f;
  rp_voice_set_locks(2, lk); render(0.05f);
  CHECK(stub_osc_in[2].wood == 1.0f && near(stub_osc_in[2].fold, RP_PARAM[RP_FOLD].def, 1e-5f), "a trigless trig replaces the locks");
  CHECK(stub_lpg_strikes[2] == 1, "and does not strike");
  rp_voice_note_on(2, 60, 1.0f, 0, 0); render(0.05f);
  CHECK(near(stub_osc_in[2].wood, RP_PARAM[RP_WOOD].def, 1e-5f) && near(stub_lpg_in[2].decay, RP_PARAM[RP_LPG_DECAY].def, 1e-5f), "the next note releases them");
  rp_voice_set_locks(2, lk); rp_voice_set_locks(2, 0); render(0.05f);
  CHECK(near(stub_osc_in[2].wood, RP_PARAM[RP_WOOD].def, 1e-5f), "set_locks(0) releases them");
  lk[RP_WOOD] = 7.0f; lk[RP_FOLD] = NAN; rp_voice_set_locks(2, lk); render(0.05f);
  CHECK(stub_osc_in[2].wood == 1.0f && isfinite(stub_osc_in[2].fold), "out-of-range locks are clamped, NaN ignored");
}

/* ---- strike, velocity, slide ---------------------------------------------------------------------------------------- */
static void strike(void)
{
  start(48000);
  rp_voice_note_on(0, 60, 1.0f, 0, 0);
  chunk(32, 120);
  CHECK(near(stub_lpg_in[0].strike, 1.0f, 1e-5f), "a note strikes the gate (%g)", stub_lpg_in[0].strike);
  chunk(32, 120);
  CHECK(stub_lpg_in[0].strike == 0.0f && stub_lpg_strikes[0] == 1, "once");
  CHECK(ST.gate[0] == 1 && ST.note[0] == 60, "ST.gate / ST.note");
  rp_voice_note_on(0, 62, 0.5f, 0, 1); render(0.01f);
  CHECK(stub_lpg_strikes[0] == 1, "a slide does not strike");
  rp_voice_note_off(0, 60); chunk(32, 120);
  CHECK(ST.gate[0] == 1, "a note-off for another note is ignored");
  rp_voice_note_off(0, 62); chunk(32, 120);
  CHECK(ST.gate[0] == 0, "note-off");
  rp_voice_note_on(0, 64, 0.5f, 0, 1); render(0.01f);
  CHECK(stub_lpg_strikes[0] == 2, "a slide into silence strikes after all");
  CHECK(near(stub_lpg_last_strike[0], 1.0f - 0.6f * 0.5f, 1e-4f), "velocity 0.5 through LPG VEL 0.6 (%g)", stub_lpg_last_strike[0]);
  rp_voice_note_off(0, -1); chunk(32, 120);
  CHECK(ST.gate[0] == 0, "note-off of whatever plays");
  snd(0)->p[RP_LPG_VEL] = 1.0f; rp_voice_note_on(0, 60, 0.25f, 0, 0); render(0.01f);
  CHECK(near(stub_lpg_last_strike[0], 0.25f, 1e-4f), "LPG VEL 1: the strike is the velocity (%g)", stub_lpg_last_strike[0]);
  snd(0)->p[RP_LPG_VEL] = 0.0f; rp_voice_note_on(0, 60, 0.25f, 0, 0); render(0.01f);
  CHECK(near(stub_lpg_last_strike[0], 1.0f, 1e-4f), "LPG VEL 0: always full");
  /* velocity also scales the ENV -> LPG route */
  start(48000);
  snd(0)->p[RP_LPG_VEL] = 1.0f; snd(0)->p[RP_ENV_SUS] = rp_unmap_sus_s(0.2f);
  route(0, RP_SRC_ENV, RP_DST_LPG, 100, 1);
  rp_voice_note_on(0, 60, 0.5f, 0, 0); render(0.1f);
  CHECK(near(stub_lpg_in[0].cv, 0.5f, 0.01f), "velocity scales the envelope's way to the gate (%g)", stub_lpg_in[0].cv);
  /* a slow attack through the router softens the strike; without the route the strike is all there is */
  start(48000);
  snd(0)->p[RP_ENV_ATK] = rp_unmap_atk_s(0.5f);
  rp_voice_note_on(0, 60, 1.0f, 0, 0); render(0.01f);
  CHECK(near(stub_lpg_last_strike[0], 1.0f, 1e-4f), "slow attack, no route: full strike");
  route(0, RP_SRC_ENV, RP_DST_LPG, 100, 1);
  rp_voice_note_on(0, 60, 1.0f, 0, 0); render(0.01f);
  CHECK(stub_lpg_last_strike[0] < 0.02f, "slow attack through ENV -> LPG: a swell, not a ping (%g)", stub_lpg_last_strike[0]);
  /* the pulser strikes by itself when it fires the envelope */
  start(48000);
  snd(1)->p[RP_PULSE_MODE] = rp_param_from_choice(RP_PULSE_MODE, 1); snd(1)->p[RP_PULSE_RATE] = rp_unmap_pulse_hz(5.0f);
  snd(1)->p[RP_ENV_TRIG] = rp_param_from_choice(RP_ENV_TRIG, 1);
  render(1.0f);
  CHECK(stub_lpg_strikes[1] == 0 && stub_osc_calls[1] == 0, "ENV TRIG = PULSER: nothing without a key (the voice even stays idle)");
  rp_voice_note_on(1, 60, 1.0f, 0, 0);
  render(2.0f);
  CHECK(stub_lpg_strikes[1] >= 10 && stub_lpg_strikes[1] <= 12, "ENV TRIG = PULSER at 5 Hz: %d strikes in 2 s of a held key", stub_lpg_strikes[1]);
  rp_voice_note_off(1, 60); int st = stub_lpg_strikes[1];
  render(1.0f);
  CHECK(stub_lpg_strikes[1] == st, "and it stops with the key");
  CHECK(stub_lpg_strikes[0] == 0, "the other tracks stay quiet");
}

/* ---- portamento ----------------------------------------------------------------------------------------------------- */
static float glide_time(float frac)   /* seconds until the pitch has covered `frac` of an octave up from C3 */
{
  float f0 = 130.81f, t = 0;
  for (int i = 0; i < 100000; i++) {
    chunk(32, 120); t += 32.0f / SR;
    if (log2f(stub_osc_in[0].freq / f0) >= frac) return t;
  }
  return -1;
}
static void porta(float sr)
{
  start(sr);
  snd(0)->p[RP_LPG_LEVEL] = 1.0f;
  rp_voice_note_on(0, 48, 1.0f, 0, 0); chunk(32, 120);
  CHECK(near(stub_osc_in[0].freq, 130.81f, 0.002f), "the first note does not glide (%g)", stub_osc_in[0].freq);
  rp_voice_note_on(0, 60, 1.0f, 0, 0); chunk(32, 120);
  CHECK(near(stub_osc_in[0].freq, 261.63f, 0.002f), "no portamento: the pitch jumps");
  snd(0)->p[RP_PORTA] = rp_unmap_porta_s(0.3f);
  rp_voice_note_on(0, 48, 1.0f, 0, 0); render(3.0f);
  rp_voice_note_on(0, 60, 1.0f, 0, 0);
  float t = glide_time(0.95f);
  CHECK(near(t, 0.3f, 0.12f), "sr %g: portamento 0.3 s covers 95 %% in %g s", sr, t);
  render(1.0f);
  CHECK(near(stub_osc_in[0].freq, 261.63f, 0.002f), "and arrives");
  /* exponential: half the way takes ln 2 / 3 of the time */
  rp_voice_note_on(0, 48, 1.0f, 0, 0); render(3.0f);
  rp_voice_note_on(0, 60, 1.0f, 0, 0);
  t = glide_time(0.5f);
  CHECK(near(t, 0.3f * 0.231f, 0.15f), "half way in %g s", t);
  /* a slide glides even with portamento off */
  snd(0)->p[RP_PORTA] = 0.0f;
  rp_voice_note_on(0, 48, 1.0f, 0, 0); render(0.5f);
  rp_voice_note_on(0, 60, 1.0f, 0, 1);
  t = glide_time(0.95f);
  CHECK(near(t, 0.06f, 0.15f), "sr %g: a slide takes %g s (60 ms)", sr, t);
}

/* ---- level, pan, send ----------------------------------------------------------------------------------------------- */
static void mixer(void)
{
  start(48000);
  stub_osc_dc = 1;
  snd(3)->p[RP_LPG_LEVEL] = 1.0f; snd(3)->p[RP_LEVEL] = 1.0f; snd(3)->p[RP_SEND] = 0.5f;
  for (int k = 0; k <= 20; k++) {
    float pan = (float)k / 20.0f;
    snd(3)->p[RP_PAN] = pan; render(0.2f);
    float l = L[31], r = R[31];
    CHECK(near(l * l + r * r, 1.0f, 0.01f), "equal power at pan %g: %g", pan, l * l + r * r);
    CHECK(near(l, cosf(pan * 1.5707963f), 0.01f) && near(r, sinf(pan * 1.5707963f), 0.01f), "pan %g: %g / %g", pan, l, r);
    CHECK(near(S[31], 0.5f, 0.005f), "the send does not pan");
  }
  snd(3)->p[RP_PAN] = 0.5f; render(0.2f);
  CHECK(near(L[31], R[31], 1e-4f) && near(L[31], 0.7071f, 0.005f), "centre: -3 dB each side (%g)", L[31]);
  snd(3)->p[RP_LEVEL] = 0.5f; render(0.2f);
  CHECK(near(L[31], 0.7071f * 0.25f, 0.01f) && near(S[31], 0.125f, 0.01f), "level 0.5 = a quarter (square law), the send follows the fader");
  /* a level jump is smoothed */
  maxstep = 0; lastl = L[31];
  snd(3)->p[RP_LEVEL] = 1.0f; snd(3)->p[RP_PAN] = 0.0f; render(0.2f);
  CHECK(maxstep < 0.01f && near(L[31], 1.0f, 0.005f), "a jump of level / pan ramps (largest step %g)", maxstep);
  /* ADDS into the buses */
  for (int i = 0; i < 32; i++) { L[i] = 10; R[i] = 20; S[i] = 30; }
  rp_voice_render(L, R, S, 32, 120);
  CHECK(near(L[5], 11.0f, 0.005f) && near(R[5], 20.0f, 1e-3f) && near(S[5], 30.5f, 0.005f), "render adds to what is there");
  /* any chunk size up to 32 */
  for (int n = 1; n <= 32; n++) { chunk(n, 120); CHECK(near(L[n - 1], 1.0f, 0.005f), "chunk of %d", n); if (n < 32) CHECK(L[n] == 0.0f, "writes only its frames"); }
  CHECK(rp_voice_frames() > 0, "the sample clock runs");
  uint32_t f0 = rp_voice_frames(); chunk(17, 120);
  CHECK(rp_voice_frames() - f0 == 17u, "by the frames rendered");
}

/* ---- idle ------------------------------------------------------------------------------------------------------------ */
static void idle(void)
{
  start(48000);
  render(1.0f);
  for (int t = 0; t < RP_TRACKS; t++) CHECK(stub_osc_calls[t] == 0 && stub_lpg_calls[t] == 0, "track %d: untouched voices are never rendered", t);
  CHECK(peak == 0.0f, "and silent");
  route(4, RP_SRC_ENV, RP_DST_LPG, 100, 1);
  rp_voice_note_on(4, 60, 1.0f, 0, 0);
  chunk(32, 120);
  CHECK(stub_osc_calls[4] == 1 && stub_lpg_in[4].strike > 0.0f, "a note wakes its voice in the same chunk");
  CHECK(fabsf(L[31]) + fabsf(L[30]) > 1e-3f, "and it sounds at once (no fade-in on the strike)");
  render(0.05f); rp_voice_note_off(4, 60);
  int c0 = stub_osc_calls[4];
  render(1.0f);
  int c1 = stub_osc_calls[4];
  render(1.0f);
  CHECK(c1 > c0 && c1 - c0 < (int)(0.6f * 48000.0f / 32.0f), "it rings out, then goes idle (%d chunks after the note-off)", c1 - c0);
  CHECK(stub_osc_calls[4] == c1 && stub_lpg_calls[4] == c1, "idle: no more oscillator / gate calls");
  CHECK(ST.glow[4] == 0.0f, "ST.glow is dark");
  for (int t = 0; t < RP_TRACKS; t++) if (t != 4) CHECK(stub_osc_calls[t] == 0, "the other tracks never ran");
  /* a held gate that makes no sound idles too (TRANSIENT envelope long over) */
  rp_voice_note_on(4, 60, 1.0f, 0, 0); render(2.0f);
  c0 = stub_osc_calls[4]; render(0.5f);
  CHECK(stub_osc_calls[4] == c0 && ST.gate[4] == 1, "a silent voice idles even with its key down");
  /* an open gate (drone) never idles */
  snd(5)->p[RP_LPG_LEVEL] = 0.3f; render(1.0f);
  CHECK(stub_osc_calls[5] == 1500, "a drone keeps running (%d)", stub_osc_calls[5]);
  snd(5)->p[RP_LPG_LEVEL] = 0.0f; render(1.0f);
  c0 = stub_osc_calls[5]; render(0.5f);
  CHECK(stub_osc_calls[5] == c0, "and idles once its gate is shut");
  /* an LFO patched to the gate can open it by itself: the voice must not sleep through that */
  snd(6)->p[RP_MOD_RANGE] = 0.0f; snd(6)->p[RP_MOD_RATE] = rp_unmap_lfo_hz(2.0f);
  route(6, RP_SRC_MOD, RP_DST_LPG, 80, 1);
  peak = 0; render(2.0f);
  CHECK(stub_osc_calls[6] == 3000 && stub_lpg_cv_max[6] > 0.75f, "MOD -> LPG keeps the voice awake (%d calls, cv up to %g)", stub_osc_calls[6], stub_lpg_cv_max[6]);
  CHECK(ST.harm[6][0] == snd(6)->p[RP_H1] && ST.harm[6][3] == snd(6)->p[RP_H4], "ST.harm is filled from the oscillator");
}

/* ---- all_off, and a module that blows up ----------------------------------------------------------------------------- */
static void all_off(void)
{
  start(48000);
  stub_osc_dc = 1;                              /* DC through the gate: any jump of the gain is a click we can see */
  for (int t = 0; t < RP_TRACKS; t++) {
    snd(t)->p[RP_ENV_MODE] = rp_param_from_choice(RP_ENV_MODE, 1); snd(t)->p[RP_ENV_DEC] = rp_unmap_dec_s(0.1f);
    snd(t)->p[RP_PAN] = 0.0f;
    route(t, RP_SRC_ENV, RP_DST_LPG, 100, 1);
    rp_voice_note_on(t, 60 + t, 1.0f, 0, 0);
  }
  render(0.3f);
  float before = L[31];
  maxstep = 0; lastl = before;
  rp_voice_all_off(-1);
  render(1.0f);
  CHECK(before > 1.0f, "eight voices were sounding (%g)", before);
  CHECK(maxstep < before * 0.02f, "all_off releases without a click (largest step %g of %g)", maxstep, before);
  CHECK(fabsf(L[31]) < 1e-5f, "to silence (%g)", L[31]);
  for (int t = 0; t < RP_TRACKS; t++) CHECK(ST.gate[t] == 0, "gates low");
  /* one track */
  for (int t = 0; t < 2; t++) rp_voice_note_on(t, 60, 1.0f, 0, 0);
  render(0.1f); rp_voice_all_off(1); render(0.5f);
  CHECK(ST.gate[0] == 1 && ST.gate[1] == 0 && near(L[31], rp_map_level(RP_PARAM[RP_LEVEL].def), 0.01f), "all_off of one track");
  rp_voice_all_off(-1); render(0.5f);

  /* NaN / runaway from a module never reaches the mix */
  bad = 0; peak = 0;
  rp_voice_note_on(0, 60, 1.0f, 0, 0);
  stub_osc_bad = NAN; render(0.05f);
  CHECK(!bad && stub_osc_resets[0] > 0, "a NaN from the oscillator is dropped and the voice reset");
  stub_osc_bad = INFINITY; render(0.05f);
  stub_osc_bad = 1.0e12f; render(0.05f);
  CHECK(!bad && peak < 2.0f, "so is a runaway (peak %g)", peak);
  stub_osc_bad = 0; render(0.2f);
  CHECK(!bad && fabsf(L[31]) > 0.1f, "and the voice recovers");
  /* junk arguments */
  rp_voice_note_on(-1, 60, 1, 0, 0); rp_voice_note_on(8, 60, 1, 0, 0); rp_voice_note_off(77, 1); rp_voice_set_locks(9, 0);
  rp_voice_pressure(-2, 1); rp_voice_bend(8, 1); rp_voice_preset(12, 1); rp_voice_all_off(55);
  rp_voice_note_on(0, 999, NAN, 0, 0); rp_voice_pressure(0, NAN); rp_voice_bend(0, INFINITY); rp_voice_bend(0, 1e9f);
  rp_voice_render(L, R, S, 0, 120); rp_voice_render(L, R, S, -5, 120);
  bad = 0; chunk(32, NAN); chunk(32, 0); chunk(32, -1e9f);
  CHECK(!bad && ST.note[0] == 127, "junk arguments are survived");
}
#endif /* !REAL_DSP */

/* ---- rp_factory.c ---------------------------------------------------------------------------------------------------- */
static void factory(void)
{
  RP_SR = 48000.0f; rp_core_init();
  int n = rp_factory_sound_count();
  CHECK(n >= 16, "%d factory sounds (want >= 16)", n);
  for (int i = 0; i < n; i++) {
    rp_sound s; memset(&s, 0xAA, sizeof s);
    rp_factory_sound(i, &s);
    const char *nm = rp_factory_sound_name(i);
    CHECK(nm && nm[0] && strlen(nm) <= 11 && !strcmp(nm, s.name), "sound %d is called \"%s\" / \"%s\"", i, nm, s.name);
    for (int k = 0; k < i; k++) CHECK(strcmp(nm, rp_factory_sound_name(k)), "the name %s twice", nm);
    for (int p = 0; p < RP_P_COUNT; p++) {
      CHECK(s.p[p] >= 0.0f && s.p[p] <= 1.0f, "%s: %s = %g", nm, RP_PARAM[p].id, s.p[p]);
      if (RP_PARAM[p].steps) CHECK(fabsf(rp_param_from_choice(p, rp_param_choice(p, s.p[p])) - s.p[p]) < 1e-3f, "%s: %s sits on a step (%g)", nm, RP_PARAM[p].id, s.p[p]);
    }
    /* MOTM ACID's ENV -> LPG amount is its sweep knob (a gate depth, notes/acid-tuning.md): patched, mid-way */
    int env_min = !strcmp(nm, "MOTM ACID") ? 20 : 50;
    CHECK((s.mtx_on[RP_SRC_ENV] >> RP_DST_LPG) & 1 && s.mtx_amt[RP_SRC_ENV][RP_DST_LPG] >= env_min, "%s: ENV -> LPG is patched", nm);
    int routes = 0;
    for (int a = 0; a < RP_SRC_COUNT; a++) for (int d = 0; d < RP_DST_COUNT; d++) {
      CHECK(s.mtx_amt[a][d] >= -100 && s.mtx_amt[a][d] <= 100, "%s: amount", nm);
      routes += (s.mtx_on[a] >> d) & 1;
    }
    CHECK(routes >= 2 && routes <= 7, "%s has %d routes", nm, routes);
    CHECK(s.p[RP_LEVEL] >= 0.4f, "%s is audible", nm);
    float hs = 0; for (int h = 0; h < RP_HARM; h++) hs += s.p[RP_H1 + h];
    CHECK(hs >= 0.9f || (hs >= 0.5f && s.p[RP_NOISE] >= 0.5f), "%s has harmonics (or harmonics + noise)", nm);
  }
  CHECK(rp_factory_sound_name(-1)[0] == 0 && rp_factory_sound_name(n)[0] == 0, "names out of range are empty");
  { rp_sound a, b; rp_factory_sound(-4, &a); rp_factory_sound(0, &b); CHECK(!memcmp(&a, &b, sizeof a), "a wrong index gives sound 0"); }
  static rp_sound kit[RP_TRACKS];
  rp_factory_kit(kit);
  for (int t = 0; t < RP_TRACKS; t++) for (int k = 0; k < t; k++) CHECK(strcmp(kit[t].name, kit[k].name) && memcmp(kit[t].p, kit[k].p, sizeof kit[t].p), "kit %d and %d differ", t, k);
  for (int t = 0; t < 3; t++) CHECK(rp_param_choice(RP_ENV_MODE, kit[t].p[RP_ENV_MODE]) == 0 && rp_map_dec_s(kit[t].p[RP_ENV_DEC]) < 0.1f, "kit %d is percussive", t);

  /* the project after load */
  CHECK(near(RP.bpm, 108.0f, 0.1f) && RP.bpm >= 30.0f && RP.bpm <= 300.0f, "bpm %g", RP.bpm);
  CHECK(RP.keys.arp_octaves >= 1 && RP.keys.arp_octaves <= 4 && RP.keys.arp_gate >= 5 && RP.keys.arp_gate <= 100 && RP.keys.arp_rate <= 7 &&
        RP.keys.arp_mode < RP_ARP_MODES && RP.keys.preset < 4 && !RP.keys.arp_on && !RP.keys.hold, "keys config");
  for (int i = 0; i < RP_FX_COUNT; i++) CHECK(RP.fx[i] >= 0.0f && RP.fx[i] <= 1.0f, "fx %d valid", i);
  CHECK(!RP.mute && !RP.solo && RP.song_mode && RP.song_len >= 1 && RP.song_len <= RP_SONG_ROWS, "mixer / song state (song mode on: PLAY plays the song)");
  for (int r = 0; r < RP.song_len; r++)
    CHECK(RP.song[r].pattern < RP_PATTERNS && RP.song[r].repeats >= 1 && RP.song[r].repeats <= 64 && RP.pat[RP.song[r].pattern].used,
          "song row %d is valid", r);
  for (int i = 0; i < RP_PATTERNS; i++) {
    const rp_pattern *p = &RP.pat[i];
    CHECK(p->length >= 1 && p->length <= 64 && p->swing >= 50 && p->swing <= 80 && p->scale <= 6 && p->bpm >= 30.0f && p->bpm <= 300.0f, "pattern %d header", i);
    if (i == 0) CHECK(p->used && p->name[0], "A01 is in use and named");
    for (int t = 0; t < RP_TRACKS; t++) {
      const rp_track_seq *q = &p->seq[t];
      CHECK(q->length >= 1 && q->length <= 64 && q->scale <= 6, "pattern %d track %d length / scale", i, t);
      CHECK(p->sound[t].name[0], "pattern %d track %d has a sound", i, t);
      for (int k = 0; k < RP_P_COUNT; k++) CHECK(p->sound[t].p[k] >= 0.0f && p->sound[t].p[k] <= 1.0f, "pattern %d track %d param %d", i, t, k);
      for (int l = 0; l < RP_LOCK_LANES; l++) {
        CHECK(q->lock_param[l] == 0xFF || q->lock_param[l] < RP_P_COUNT, "pattern %d track %d lane %d", i, t, l);
        for (int k = 0; k < l; k++) CHECK(q->lock_param[l] == 0xFF || q->lock_param[l] != q->lock_param[k], "one lane per parameter");
        if (q->lock_param[l] == 0xFF) for (int s = 0; s < RP_STEPS; s++) CHECK(!q->lock_val[l][s], "a free lane is empty");
      }
      for (int s = 0; s < RP_STEPS; s++) {
        const rp_step *x = &q->step[s];
        if (!x->flags) continue;
        CHECK(x->note <= 127 && x->vel >= 1 && x->vel <= 127 && x->len >= 1 && x->micro >= -23 && x->micro <= 23 && x->cond < RP_C_COUNT && x->retrig <= 8,
              "pattern %d track %d step %d is valid", i, t, s);
      }
    }
  }
  /* A01, where a fresh project opens: the MOTM loop on track 1, a sound on every track and no trigs on the others */
  {
    const rp_pattern *a = &RP.pat[0];
    CHECK(!strcmp(a->sound[0].name, "MOTM ACID") && (a->seq[0].step[0].flags & RP_ST_TRIG), "A01: MOTM ACID on track 1, a note on the one");
    for (int t = 0; t < RP_TRACKS; t++) {
      CHECK(a->sound[t].name[0] && a->sound[t].p[RP_LEVEL] >= 0.4f, "A01 track %d has an audible sound", t);
      for (int k = 0; k < t; k++) CHECK(strcmp(a->sound[t].name, a->sound[k].name), "A01 tracks %d and %d: one sound twice", k, t);
      if (t) for (int s = 0; s < RP_STEPS; s++) CHECK(!(a->seq[t].step[s].flags & RP_ST_TRIG) || a->seq[t].step[s].cond == RP_C_FILL, "A01 track %d: drums only on FILL", t);
    }
  }
  /* the removed demo groove (test data now): still a groove in D dorian on the kit */
  static rp_pattern dm;
  rp_fixture_need(FIX_POSSUM, &dm);
  const rp_pattern *d = &dm;
  static const int DORIAN[12] = { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 };      /* D E F G A B C, as pitch classes from C */
  int tracks = 0, total = 0, lk = 0, conds = 0, micro = 0, scan = 0, dec = 0;
  for (int t = 0; t < RP_TRACKS; t++) {
    int trigs = 0;
    for (int s = 0; s < RP_STEPS; s++) {
      const rp_step *x = &d->seq[t].step[s];
      if (!(x->flags & RP_ST_TRIG)) continue;
      CHECK(s < d->length, "demo trigs lie inside the pattern");
      CHECK(DORIAN[x->note % 12], "demo track %d step %d: note %d is in D dorian", t, s, x->note);
      trigs++; conds += x->cond != RP_C_NONE; micro += x->micro != 0;
    }
    tracks += trigs > 0; total += trigs;
    for (int l = 0; l < RP_LOCK_LANES; l++) for (int s = 0; s < RP_STEPS; s++) if (d->seq[t].lock_val[l][s]) {
      lk++;
      CHECK(d->seq[t].step[s].flags & (RP_ST_TRIG | RP_ST_LOCK), "a lock sits on a trig");
      scan += d->seq[t].lock_param[l] == RP_SCAN_CENTER; dec += d->seq[t].lock_param[l] == RP_LPG_DECAY;
    }
  }
  CHECK(d->used && d->name[0], "the demo is marked used and has a name");
  CHECK(tracks >= 5, "the demo plays on %d tracks (want >= 5)", tracks);
  CHECK(total >= 24 && lk >= 4 && scan && dec && conds >= 3 && micro >= 3, "the demo has %d trigs, %d locks, %d conditions, %d micro-timed steps", total, lk, conds, micro);
  CHECK(d->seq[0].step[0].flags & RP_ST_TRIG, "something plays on the one");
  for (int t = 0; t < RP_TRACKS; t++) CHECK(!strcmp(d->sound[t].name, kit[t].name), "the demo uses the kit");
}

/* ---- "it plays at once" + 30 s of everything, at once ---------------------------------------------------------------- */
static void plays_at_once(void)
{
  SR = 48000; RP_SR = SR; rp_core_init(); rp_voice_init(SR); rp_keys_init(SR);
  peak = 0; bad = 0;
  for (int t = 0; t < RP_TRACKS; t++) {
    float before = peak; peak = 0;
    rp_cmd c = { RP_CMD_NOTE_ON, (uint8_t)t, 62, 0, 0.9f };
    rp_keys_cmd(&c);
    float first = 0;
    for (int i = 0; i < 1500; i++) { int n = rp_keys_run(32, 108); chunk(n, 108); if (i == 30) first = peak; }
    CHECK(peak > 0.02f, "fresh project (A01) track %d (%s): a key makes sound with no setup (peak %g)", t, rp_snd(t)->name, peak);
    if (t < 7) CHECK(first > 0.005f, "track %d speaks within 20 ms (%g)", t, first);
    c.type = RP_CMD_NOTE_OFF; rp_keys_cmd(&c);
    for (int i = 0; i < 3000; i++) chunk(32, 108);
    if (before > peak) peak = before;
  }
  CHECK(!bad, "no NaN");
}

static void torture(float sr, float seconds)
{
  SR = sr; RP_SR = sr; rp_core_init(); rp_voice_init(sr); rp_keys_init(sr);
  peak = 0; bad = 0;
  static float lk[RP_P_COUNT];
  float bpm = 120; long frames = 0, total = (long)(seconds * sr);
  int nsounds = rp_factory_sound_count();
  while (frames < total) {
    int r = rnd(1000), t = rnd(RP_TRACKS);
    rp_cmd c = { 0, (uint8_t)t, (uint8_t)rnd(128), 0, frnd() };
    if (r < 60) { c.type = RP_CMD_NOTE_ON; rp_keys_cmd(&c); }
    else if (r < 110) { c.type = RP_CMD_NOTE_OFF; rp_keys_cmd(&c); }
    else if (r < 150) {
      for (int i = 0; i < RP_P_COUNT; i++) lk[i] = rnd(4) ? -1.0f : (rnd(20) ? frnd() : (float)(rnd(5) - 2));
      rp_voice_note_on(t, rnd(140) - 6, frnd() * 1.2f, rnd(3) ? lk : 0, rnd(4) == 0);
    }
    else if (r < 180) rp_voice_note_off(t, rnd(3) ? -1 : rnd(128));
    else if (r < 200) rp_voice_set_locks(t, rnd(2) ? lk : 0);
    else if (r < 230) rp_voice_pressure(t, frnd() * 1.5f - 0.2f);
    else if (r < 250) rp_voice_bend(t, frnd() * 60.0f - 30.0f);
    else if (r < 260) rp_voice_preset(t, rnd(6) - 1);
    else if (r < 264) rp_voice_all_off(rnd(2) ? -1 : t);
    else if (r < 268) { c.type = RP_CMD_ALL_OFF; c.track = (uint8_t)(rnd(2) ? 0xFF : t); rp_keys_cmd(&c); }
    else if (r < 272) { c.type = RP_CMD_KEYS_RESET; rp_keys_cmd(&c); }
    else if (r < 290) rp_factory_sound(rnd(nsounds), rp_snd(t));
    else if (r < 330) rp_snd(t)->p[rnd(RP_P_COUNT)] = rnd(8) ? frnd() : (float)(rnd(2));
    else if (r < 334) rp_snd(t)->p[rnd(RP_P_COUNT)] = rnd(2) ? -3.0f : (rnd(2) ? 9.0f : NAN);          /* a corrupt project */
    else if (r < 350) { int s = rnd(RP_SRC_COUNT); rp_snd(t)->mtx_on[s] = (uint8_t)rnd(256); rp_snd(t)->mtx_amt[s][rnd(RP_DST_COUNT)] = (int8_t)(rnd(201) - 100); }
    else if (r < 356) { RP.keys.arp_on = (uint8_t)rnd(2); RP.keys.hold = (uint8_t)rnd(2); RP.keys.legato = (uint8_t)rnd(2); }
    else if (r < 362) { RP.keys.arp_mode = (uint8_t)rnd(RP_ARP_MODES); RP.keys.arp_octaves = (uint8_t)(1 + rnd(4)); RP.keys.arp_rate = (uint8_t)rnd(8); RP.keys.arp_gate = (uint8_t)(5 + rnd(96)); }
    else if (r < 366) RP.keys.preset = (uint8_t)rnd(4);
    else if (r < 370) bpm = 30.0f + frnd() * 270.0f;
    else if (r < 372) ST.playing = rnd(2);
    else if (r < 374) ST.pattern = rnd(2) ? 0 : rnd(RP_PATTERNS);
    int n = rp_keys_run(1 + rnd(32), bpm);
    if (rnd(4) == 0 && n > 1) n = 1 + rnd(n);
    chunk(n, bpm);
    frames += n;
    for (int k = 0; k < RP_TRACKS; k++) {
      if (!isfinite(ST.glow[k]) || ST.glow[k] < 0.0f || ST.glow[k] > 1.0f) bad++;
      for (int s = 0; s < RP_SRC_COUNT; s++) if (!isfinite(ST.src[k][s]) || fabsf(ST.src[k][s]) > 1.0f) bad++;
      for (int h = 0; h < RP_HARM; h++) if (!isfinite(ST.harm[k][h])) bad++;
    }
  }
  CHECK(!bad, "sr %g: %d bad values in %g s of random events", sr, bad, seconds);
  CHECK(peak > 0.05f && peak < 16.0f, "sr %g: the mix stays bounded (peak %g)", sr, peak);
  /* and it can still be silenced */
  for (int t = 0; t < RP_TRACKS; t++) rp_factory_sound(t, rp_snd(t));
  RP.keys.hold = 0; RP.keys.arp_on = 0;
  { rp_cmd c = { RP_CMD_ALL_OFF, 0xFF, 0, 0, 0 }; rp_keys_cmd(&c); }
  rp_voice_all_off(-1);
  for (int i = 0; i < (int)(40.0f * sr / 32.0f); i++) { rp_keys_run(32, bpm); if (i == (int)(39.0f * sr / 32.0f)) peak = 0; chunk(32, bpm); }
  CHECK(peak < 1e-3f, "sr %g: silent 40 s after ALL OFF with the factory kit (peak %g)", sr, peak);
}

#ifndef REAL_DSP
/* ---- the noise and the function generator (appended; notes/noise-fg.md) ------------------------------------------- */
#define NFG_N (48000 / 32)
static float nfg_l[NFG_N * 32];
/* one second of a struck note on track 2 from init, L into nfg_l; `setup` shapes the sound */
static void nfg_render(void (*setup)(rp_sound *), int note)
{
  start(48000);
  rp_factory_sound(3, snd(2));                                      /* LOG BASS: strike, matrix, wood – a real patch */
  setup(snd(2));
  rp_voice_note_on(2, note, 0.9f, 0, 0);
  for (int c = 0; c < NFG_N; c++) {
    if (c == NFG_N / 4) rp_voice_note_off(2, note);
    chunk(32, 120); memcpy(nfg_l + 32 * c, L, sizeof L);
  }
}
static void set_none(rp_sound *s) { (void)s; }
static void set_unused(rp_sound *s)                                 /* everything moved but the four that act */
{
  s->p[RP_NOISE_COLOR] = 0.0f; s->p[RP_FG_ATK] = 0.3f; s->p[RP_FG_DEC] = 0.2f; s->p[RP_FG_MODE] = 1.0f; s->p[RP_FG_NOISE] = 1.0f;
}
static void set_open(rp_sound *s) { memset(s->mtx_on, 0, sizeof s->mtx_on); s->p[RP_LPG_LEVEL] = 1.0f; s->p[RP_LPG_MODE] = 1.0f; s->p[RP_PAN] = 0.0f; }
static void set_n1(rp_sound *s) { set_open(s); s->p[RP_NOISE] = 1.0f; }
static void set_nhalf(rp_sound *s) { set_open(s); s->p[RP_NOISE] = 0.5f; }
static void set_vca(rp_sound *s)
{
  set_open(s); s->p[RP_NOISE] = 1.0f; s->p[RP_FG_NOISE] = 1.0f; s->p[RP_FG_ATK] = 0.0f; s->p[RP_FG_DEC] = rp_unmap_fg_s(0.05f);
}
static void set_vca_half(rp_sound *s) { set_vca(s); s->p[RP_FG_NOISE] = 0.5f; }
static float seg_rms(const float *a, const float *b, int from, int to)
{
  double e = 0; for (int i = from; i < to; i++) { double d = (double)a[i] - (b ? b[i] : 0.0f); e += d * d; }
  return (float)sqrt(e / (to - from));
}

static void noise_fg(void)
{
  static float ref[NFG_N * 32], x[NFG_N * 32];
  /* 1. nothing changes while the noise is off and the depths are at the centre, whatever the rest of them says */
  nfg_render(set_none, 48); memcpy(ref, nfg_l, sizeof ref);
  nfg_render(set_unused, 48);
  CHECK(!memcmp(ref, nfg_l, sizeof ref), "NOISE 0 and the FG depths at 0: the voice must be bit-identical");
  /* 2. the noise's level: a square law on RP_NOISE_RMS, through an open gate (difference to the same note without it) */
  nfg_render(set_open, 48); memcpy(ref, nfg_l, sizeof ref);
  nfg_render(set_n1, 48); memcpy(x, nfg_l, sizeof x);
  rp_sound lb; rp_factory_sound(3, &lb);
  float g = rp_map_level(lb.p[RP_LEVEL]);                           /* the sound's level; PAN hard left: the left gain is it */
  float r1 = seg_rms(x, ref, 4800, 24000);
  CHECK(near(r1, RP_NOISE_RMS * g, 0.05f), "NOISE 1: RMS %.4f, want %.4f", r1, RP_NOISE_RMS * g);
  nfg_render(set_nhalf, 48);
  float rh = seg_rms(nfg_l, ref, 4800, 24000);
  CHECK(near(20.0f * log10f(r1 / rh), 12.04f, 0.03f), "NOISE 0.5 is %.2f dB under 1, want 12.0 (square law)", 20.0f * log10f(r1 / rh));
  /* 3. the FG as the noise's VCA: a 50 ms burst, then nothing (FG_NOISE 1) or half (0.5); never a jump */
  nfg_render(set_vca, 48);
  float early = seg_rms(nfg_l, ref, 0, 480), late = seg_rms(nfg_l, ref, 4800, 24000);
  CHECK(early > 0.5f * RP_NOISE_RMS * g && late == 0.0f, "FG -> NOISE 1: a burst (%.4f in the first 10 ms), then silence (%g)", early, late);
  float jump = 0; for (int i = 1; i < 4800; i++) { float d = fabsf((nfg_l[i] - ref[i]) - (nfg_l[i - 1] - ref[i - 1])); if (d > jump) jump = d; }
  CHECK(jump < 8.0f * RP_NOISE_RMS * g, "the burst does not click (largest step %.3f)", jump);
  nfg_render(set_vca_half, 48);
  late = seg_rms(nfg_l, ref, 4800, 24000);
  CHECK(near(late, 0.5f * RP_NOISE_RMS * g, 0.06f), "FG -> NOISE 0.5: half the noise stays after the FG (%.4f, want %.4f)", late, 0.5f * RP_NOISE_RMS * g);

  /* 4. FG -> PITCH: a 226 -> 46 Hz kick sweep (note 30 + 27.5 st), every chunk's frequency against the FG's own curve */
  start(48000);
  rp_sound *s = snd(1);
  route(1, RP_SRC_ENV, RP_DST_LPG, 50, 1);
  s->p[RP_FG_PITCH] = rp_unmap_fg_pitch_st(27.5f); s->p[RP_FG_ATK] = 0.0f; s->p[RP_FG_DEC] = rp_unmap_fg_s(0.2f);
  float depth = rp_map_fg_pitch_st(s->p[RP_FG_PITCH]);
  CHECK(fabsf(depth - 27.5f) < 0.01f, "FG -> PITCH depth %g st", depth);
  rp_voice_note_on(1, 30, 1.0f, 0, 0);
  float t = 0, worst = 0, f_top = 0; int n = 0;
  for (int c = 0; c < 600; c++) {
    chunk(32, 120); t += 32.0f / 48000.0f;
    float fg = ST.fg[1], st = 12.0f * log2f(stub_osc_in[1].freq / 440.0f) + 69.0f;
    CHECK(fabsf(st - (30.0f + fg * 27.5f)) < 0.01f, "chunk %d: the pitch is the FG's (%.3f st, want %.3f)", c, st, 30.0f + fg * 27.5f);
    if (stub_osc_in[1].freq > f_top) f_top = stub_osc_in[1].freq;
    float ta = rp_map_fg_s(0.0f);                                    /* the 1 ms attack, then the decay's curve */
    if (t > ta + 0.0005f && t < ta + 0.2f) {
      float ph = (t - ta) / 0.2f, want = (exp2f(-6.0f * ph) - 0.015625f) / 0.984375f;
      if (fabsf(fg - want) * 27.5f > worst) worst = fabsf(fg - want) * 27.5f;
      n++;
    }
  }
  printf("  FG -> PITCH sweep: top %.1f Hz, worst %.3f st from the curve over %d chunks\n", f_top, worst, n);
  /* the chunk ends straddle the 1 ms top: the highest target is ~0.2 st under it (the phase glides between targets) */
  CHECK(f_top > 222.0f && f_top < 227.0f, "the sweep starts at %.1f Hz, want ~226", f_top);
  CHECK(worst < 0.05f, "the sweep follows its curve within %.3f st", worst);
  CHECK(near(stub_osc_in[1].freq, 46.25f, 0.002f) || !stub_osc_calls[1], "and lands on the note (%.2f Hz)", stub_osc_in[1].freq);
  /* 5. FG -> LPG adds to the gate's control (velocity through LPG VEL, as ENV -> LPG); negative closes it */
  start(48000);
  s = snd(3); s->p[RP_FG_LPG] = 0.75f; s->p[RP_FG_DEC] = rp_unmap_fg_s(0.3f); s->p[RP_LPG_VEL] = 1.0f;
  rp_voice_note_on(3, 60, 1.0f, 0, 0); render(0.02f);
  CHECK(near(stub_lpg_cv_max[3], 0.5f, 0.02f), "FG -> LPG +50 opens the gate to %.3f, want 0.5", stub_lpg_cv_max[3]);
  start(48000);
  s = snd(3); s->p[RP_FG_LPG] = 0.25f; s->p[RP_FG_DEC] = rp_unmap_fg_s(0.3f); s->p[RP_LPG_LEVEL] = 0.8f;
  rp_voice_note_on(3, 60, 1.0f, 0, 0); chunk(32, 120); chunk(32, 120);
  CHECK(near(stub_lpg_in[3].cv, 0.8f - 0.5f * ST.fg[3], 0.01f) && ST.fg[3] > 0.9f, "FG -> LPG -50 closes it (cv %.3f, fg %.3f)", stub_lpg_in[3].cv, ST.fg[3]);
  /* 6. a cycling FG into the gate plays the voice while the gate is up, and lets it idle after */
  start(48000);
  s = snd(4); s->p[RP_FG_LPG] = 1.0f; s->p[RP_FG_MODE] = 1.0f; s->p[RP_FG_ATK] = rp_unmap_fg_s(0.05f); s->p[RP_FG_DEC] = rp_unmap_fg_s(0.05f);
  rp_voice_note_on(4, 60, 1.0f, 0, 0); render(1.0f);
  int c0 = stub_osc_calls[4]; render(1.0f);
  CHECK(stub_osc_calls[4] - c0 == 1500, "FG CYCLE -> LPG keeps the voice running while held (%d)", stub_osc_calls[4] - c0);
  rp_voice_note_off(4, 60); render(1.5f);
  c0 = stub_osc_calls[4]; render(0.5f);
  CHECK(stub_osc_calls[4] == c0, "and it idles after the release");
}
#endif

int main(void)
{
  params();
  factory();
#ifndef REAL_DSP
  matrix();
  locks();
  strike();
  porta(44100); porta(96000);
  mixer();
  idle();
  all_off();
  noise_fg();
#endif
  plays_at_once();
  torture(44100, 20.0f);
  torture(96000, 10.0f);
  printf(fails ? "FAIL test_voice (%d)\n" : "PASS test_voice\n", fails);
  return fails ? 1 : 0;
}
