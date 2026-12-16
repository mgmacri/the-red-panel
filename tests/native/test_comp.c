/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – test_comp.c: the optical levelling amplifier levels like one.
 *   sh tests/native/run.sh tests/native/test_comp.c firmware/red-panel/rp_comp.c firmware/red-panel/rp_fx_params.c \
 *      firmware/red-panel/rp_core.c
 */
#include "rp.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void rp_factory_load(void) {}   /* rp_core.c wants it; the effects do not */

static int fails;
#define CHECK(cond, ...) do { if (cond) printf("PASS  "); else { printf("FAIL  "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static float SR = 44100.0f;
static double ph;               /* the test tone's phase, continuous across calls */

static void setfx(float peak, float gain, int limit, int on)
{
  RP.fx[RP_FX_COMP_PEAK] = peak; RP.fx[RP_FX_COMP_GAIN] = gain;
  RP.fx[RP_FX_COMP_MODE] = limit ? 1.0f : 0.0f; RP.fx[RP_FX_COMP_ON] = on ? 1.0f : 0.0f;
}
static double db(double x) { return 20.0 * log10(x + 1e-30); }

/* `seconds` of a sine at `dbfs` (peak) on both channels through the compressor; returns the output RMS of the last
   `meas` seconds in dBFS-peak terms (RMS * sqrt 2), so in = out reads 0 dB of gain */
static double tone(double freq, double dbfs, double seconds, double meas)
{
  int n = (int)(seconds * SR), m0 = n - (int)(meas * SR); double amp = pow(10.0, dbfs / 20.0), acc = 0;
  for (int i = 0; i < n; i += 32) {
    float l[32], r[32]; int c = n - i < 32 ? n - i : 32;
    for (int k = 0; k < c; k++) { l[k] = r[k] = (float)(amp * sin(ph)); ph += 2.0 * M_PI * freq / SR; }
    rp_comp_process(l, r, c);
    for (int k = 0; k < c; k++) if (i + k >= m0) acc += (double)l[k] * l[k];
  }
  return db(sqrt(2.0 * acc / (double)(n - m0)));
}

/* runs a tone and returns the time (s) at which the gain reduction first crosses `target` dB going `dir` (+1 up, -1 down),
   or -1 if it does not within `seconds` */
static double gr_cross(double freq, double dbfs, double seconds, double target, int dir)
{
  int n = (int)(seconds * SR); double amp = pow(10.0, dbfs / 20.0), t = -1.0;
  for (int i = 0; i < n; i += 8) {
    float l[8], r[8];
    for (int k = 0; k < 8; k++) { l[k] = r[k] = (float)(amp * sin(ph)); ph += 2.0 * M_PI * freq / SR; }
    rp_comp_process(l, r, 8);
    double g = rp_comp_gr_db();
    if (t < 0 && (dir > 0 ? g >= target : g <= target)) t = (double)(i + 8) / SR;
  }
  return t;
}

/* total harmonic distortion (ratio) of a 1 kHz tone of `dbfs` with the compressor not reducing, GAIN = gain */
static double thd(double dbfs, float gain, double *out_db)
{
  int n = (int)SR, skip = n / 2; double amp = pow(10.0, dbfs / 20.0);
  float *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
  rp_comp_init(SR); setfx(0.0f, gain, 0, 1);
  for (int i = 0; i < n; i++) l[i] = r[i] = (float)(amp * sin(2.0 * M_PI * 1000.0 * i / SR));
  for (int i = 0; i < n; i += 32) rp_comp_process(l + i, r + i, n - i < 32 ? n - i : 32);
  double s = 0, c = 0, tot = 0, mean = 0; int m = n - skip;
  for (int i = skip; i < n; i++) mean += l[i];
  mean /= m;
  for (int i = skip; i < n; i++) {
    double w = 2.0 * M_PI * 1000.0 * i / SR, v = l[i] - mean;
    s += v * sin(w); c += v * cos(w); tot += v * v;
  }
  double fund = 2.0 * (s * s + c * c) / ((double)m * m);   /* power of the fundamental */
  tot /= m;
  if (out_db) *out_db = db(sqrt(2.0 * tot));
  free(l); free(r);
  return sqrt(fmax(tot - fund, 0.0) / fund);
}

int main(void)
{
  RP_SR = SR; rp_core_init();

  /* ---- 1. PEAK REDUCTION = 0: no gain reduction at all, unity at the default GAIN ------------------------------- */
  {
    int ok = 1; float defgain = RP_FX_PARAM[RP_FX_COMP_GAIN].def;
    rp_comp_init(SR); setfx(0.0f, defgain, 0, 1);
    const double lv[5] = { -60, -40, -20, -12, -6 };
    printf("      PEAK 0, default GAIN: gain at");
    for (int k = 0; k < 5; k++) {
      double g = tone(1000.0, lv[k], 0.5, 0.25) - lv[k];
      printf("  %.0f dBFS %+.2f dB", lv[k], g);
      if (fabs(g) > 0.2 || rp_comp_gr_db() != 0.0f) ok = 0;
    }
    printf("\n");
    CHECK(ok, "PEAK = 0 -> unity (+-0.2 dB) and 0 dB on the meter");
    rp_comp_init(SR); setfx(0.0f, 0.5f, 0, 1);
    double g12 = tone(1000.0, -40.0, 0.5, 0.25) + 40.0;
    CHECK(fabs(g12 - 12.0) < 0.3, "GAIN at half = +12 dB of make-up (%.2f dB)", g12);
  }

  /* ---- 2. the static curve: about 3:1 in COMPRESS, much steeper in LIMIT, soft knee ------------------------------- */
  {
    double ratio[2];
    for (int lim = 0; lim < 2; lim++) {
      double out[7]; const double in[7] = { -50, -40, -30, -24, -18, -12, -6 };
      rp_comp_init(SR); setfx(1.0f, 0.0f, lim, 1);
      printf("      %s PEAK 100:", lim ? "LIMIT   " : "COMPRESS");
      for (int k = 0; k < 7; k++) { out[k] = tone(1000.0, in[k], 2.5, 0.25); printf("  %.0f -> %.1f", in[k], out[k]); }
      printf(" dBFS\n");
      ratio[lim] = (in[6] - in[3]) / (out[6] - out[3]);
      int monotone = 1, knee = 1;
      for (int k = 1; k < 7; k++) {
        double slope = (out[k] - out[k - 1]) / (in[k] - in[k - 1]);
        if (slope <= 0.0 || slope > 1.02) monotone = 0;
        if (k > 1 && slope > (out[k - 1] - out[k - 2]) / (in[k - 1] - in[k - 2]) + 0.03) knee = 0;
      }
      CHECK(monotone, "%s: output rises with input, never faster than 1:1", lim ? "LIMIT" : "COMPRESS");
      CHECK(knee, "%s: the curve only ever bends over (soft knee, no kink back)", lim ? "LIMIT" : "COMPRESS");
    }
    CHECK(ratio[0] >= 2.2 && ratio[0] <= 4.5, "COMPRESS ratio above the knee = %.2f : 1 (2.2 .. 4.5)", ratio[0]);
    CHECK(ratio[1] >= 8.0, "LIMIT ratio above the knee = %.1f : 1 (>= 8)", ratio[1]);
  }

  /* ---- 3. attack ---------------------------------------------------------------------------------------------------- */
  double att[2];
  for (int lim = 0; lim < 2; lim++) {
    rp_comp_init(SR); setfx(0.8f, 0.0f, lim, 1);
    tone(1000.0, -70.0, 0.2, 0.1);
    tone(1000.0, -6.0, 1.0, 0.1);
    double fin = rp_comp_gr_db();
    rp_comp_init(SR); setfx(0.8f, 0.0f, lim, 1);
    tone(1000.0, -70.0, 0.2, 0.1);
    att[lim] = gr_cross(1000.0, -6.0, 0.5, 0.632 * fin, +1);
    printf("      %s: -70 -> -6 dBFS step: settles at %.1f dB of reduction, 63 %% of it after %.1f ms\n",
           lim ? "LIMIT   " : "COMPRESS", fin, 1000.0 * att[lim]);
  }
  CHECK(att[0] >= 0.005 && att[0] <= 0.020, "attack in COMPRESS 5 .. 20 ms (%.1f ms)", 1000.0 * att[0]);
  CHECK(att[1] >= 0.003 && att[1] <= 0.020, "attack in LIMIT 3 .. 20 ms (%.1f ms)", 1000.0 * att[1]);
  {
    /* a step into the compressor must not ring: after the overshoot of the detector the reduction settles from below */
    rp_comp_init(SR); setfx(0.8f, 0.0f, 1, 1);
    tone(1000.0, -70.0, 0.2, 0.1);
    double mx = 0; int n = (int)(1.0 * SR); double amp = pow(10.0, -6.0 / 20.0);
    for (int i = 0; i < n; i += 8) {
      float l[8], r[8];
      for (int k = 0; k < 8; k++) { l[k] = r[k] = (float)(amp * sin(ph)); ph += 2.0 * M_PI * 1000.0 / SR; }
      rp_comp_process(l, r, 8);
      if (rp_comp_gr_db() > mx) mx = rp_comp_gr_db();
    }
    double fin = rp_comp_gr_db();
    CHECK(mx < fin * 1.10 + 0.2, "LIMIT step response is well damped (peak %.2f dB vs settled %.2f dB)", mx, fin);
  }

  /* ---- 4. the two-stage release ----------------------------------------------------------------------------------- */
  {
    rp_comp_init(SR); setfx(0.8f, 0.0f, 0, 1);
    tone(1000.0, -6.0, 1.0, 0.1);
    double g0 = rp_comp_gr_db();
    double t50 = gr_cross(1000.0, -70.0, 10.0, 0.5 * g0, -1);
    rp_comp_init(SR); setfx(0.8f, 0.0f, 0, 1);
    tone(1000.0, -6.0, 1.0, 0.1);
    double t90 = gr_cross(1000.0, -70.0, 20.0, 0.1 * g0, -1);
    rp_comp_init(SR); setfx(0.8f, 0.0f, 0, 1);
    tone(1000.0, -6.0, 1.0, 0.1);
    double t99 = gr_cross(1000.0, -70.0, 30.0, 0.01 * g0, -1);
    printf("      after 1 s at %.1f dB of reduction: half back in %.0f ms, 90 %% in %.2f s, 99 %% in %.2f s\n", g0, 1000.0 * t50, t90, t99);
    CHECK(t50 >= 0.040 && t50 <= 0.150, "release: 50 %% recovery in 40 .. 150 ms (%.0f ms)", 1000.0 * t50);
    CHECK(t90 > 0.8, "release: full (90 %%) recovery takes > 0.8 s (%.2f s)", t90);
    CHECK(t99 > 0 && t99 < 30.0, "release: and it does come all the way back (99 %% in %.1f s)", t99);
  }

  /* ---- 5. programme dependence: the longer (and harder) it worked, the slower it lets go ------------------------- */
  {
    const double dur[4] = { 0.1, 0.5, 3.0, 10.0 }; double t90[4], left[4];
    for (int k = 0; k < 4; k++) {
      rp_comp_init(SR); setfx(0.8f, 0.0f, 0, 1);
      tone(1000.0, -6.0, dur[k], 0.05);
      double g0 = rp_comp_gr_db();
      t90[k] = gr_cross(1000.0, -70.0, 30.0, 0.1 * g0, -1);
      rp_comp_init(SR); setfx(0.8f, 0.0f, 0, 1);
      tone(1000.0, -6.0, dur[k], 0.05);
      tone(1000.0, -70.0, 0.5, 0.1);
      left[k] = rp_comp_gr_db() / g0;
      printf("      %4.1f s of compression (%.1f dB): 90 %% recovered after %.2f s; %.0f %% of the reduction left after 0.5 s\n",
             dur[k], g0, t90[k], 100.0 * left[k]);
    }
    CHECK(t90[2] > 3.0 * t90[0] && left[2] > left[0] + 0.1, "3 s of compression recovers much slower than 100 ms");
    CHECK(t90[3] > t90[2] && t90[2] > t90[1] && t90[1] > t90[0], "recovery time grows with the time spent compressing");
    /* harder: same duration, more reduction -> slower */
    rp_comp_init(SR); setfx(0.5f, 0.0f, 0, 1); tone(1000.0, -6.0, 5.0, 0.05); double ga = rp_comp_gr_db();
    double ta = gr_cross(1000.0, -70.0, 30.0, 0.1 * ga, -1);
    rp_comp_init(SR); setfx(1.0f, 0.0f, 0, 1); tone(1000.0, -6.0, 5.0, 0.05); double gb = rp_comp_gr_db();
    double tb = gr_cross(1000.0, -70.0, 30.0, 0.1 * gb, -1);
    printf("      5 s at %.1f dB: 90 %% back in %.2f s;  5 s at %.1f dB: 90 %% back in %.2f s\n", ga, ta, gb, tb);
    CHECK(tb > 1.15 * ta, "harder compression recovers slower");
  }

  /* ---- 6. bypass: click-free both ways ------------------------------------------------------------------------------ */
  {
    int n = (int)(3.0 * SR); double step = 0, ref = 0; int exact = 1;
    float *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r), *d = malloc((size_t)n * sizeof *d);
    for (int i = 0; i < n; i++)
      d[i] = l[i] = r[i] = (float)(0.5 * sin(2.0 * M_PI * 110.0 * i / SR) + 0.2 * sin(2.0 * M_PI * 733.0 * i / SR));
    rp_comp_init(SR); setfx(0.9f, 0.4f, 0, 1);              /* heavy reduction and +9.6 dB of make-up: wet != dry */
    for (int i = 0; i < n; i += 32) {
      int on = ((i / 32) / 150) % 2 == 0;                    /* toggles every 109 ms */
      RP.fx[RP_FX_COMP_ON] = on ? 1.0f : 0.0f;
      rp_comp_process(l + i, r + i, n - i < 32 ? n - i : 32);
    }
    for (int i = 1; i < n; i++) { step = fmax(step, fabs(l[i] - l[i - 1])); ref = fmax(ref, fabs(d[i] - d[i - 1])); }
    /* reference: the steepest the processed signal gets by itself, with the compressor simply left on */
    for (int i = 0; i < n; i++) l[i] = r[i] = d[i];
    rp_comp_init(SR); setfx(0.9f, 0.4f, 0, 1);
    for (int i = 0; i < n; i += 32) rp_comp_process(l + i, r + i, n - i < 32 ? n - i : 32);
    for (int i = 1; i < n; i++) ref = fmax(ref, fabs(l[i] - l[i - 1]));
    printf("      toggling ON every 109 ms: largest sample step %.4f, the signal's own (dry or compressed) %.4f\n", step, ref);
    CHECK(step <= ref + 0.01, "bypass toggling adds no step > 0.01");
    /* and once bypassed the signal is untouched, bit for bit */
    for (int i = 0; i < n; i++) l[i] = r[i] = d[i];
    RP.fx[RP_FX_COMP_ON] = 0.0f;
    for (int i = 0; i < n; i += 32) rp_comp_process(l + i, r + i, n - i < 32 ? n - i : 32);
    for (int i = n / 2; i < n; i++) if (l[i] != d[i] || r[i] != d[i]) exact = 0;
    CHECK(exact && rp_comp_gr_db() == 0.0f, "bypassed = bit-exact, meter at 0");
    free(l); free(r); free(d);
  }

  /* ---- 7. stereo link ------------------------------------------------------------------------------------------------- */
  {
    int n = (int)(2.0 * SR); double worst = 0;
    float *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    /* the same programme at half level on the right: the right output must be exactly half the left */
    for (int i = 0; i < n; i++) { l[i] = (float)(0.1 * sin(2.0 * M_PI * 440.0 * i / SR) * (1.0 + 0.9 * sin(2.0 * M_PI * 3.0 * i / SR)));
    r[i] = 0.5f * l[i]; }
    rp_comp_init(SR); setfx(1.0f, 0.0f, 0, 1);
    for (int i = 0; i < n; i += 32) rp_comp_process(l + i, r + i, n - i < 32 ? n - i : 32);
    for (int i = n / 4; i < n; i++) if (fabs(l[i]) > 0.005) worst = fmax(worst, fabs(r[i] / l[i] / 0.5 - 1.0));
    double gr1 = rp_comp_gr_db();
    CHECK(worst < 0.01 && gr1 > 3.0, "stereo link: the same gain on L and R (worst deviation %.3f %%, %.1f dB of reduction)",
        100.0 * worst, gr1);
    /* a loud left pulls a quiet right down by the same amount */
    double accq = 0, accl = 0, refq = 0, refl = 0; int m = 0;
    rp_comp_init(SR); setfx(1.0f, 0.0f, 0, 1);
    for (int i = 0; i < n; i += 32) {
      float a[32], b[32];
      for (int k = 0; k < 32; k++) { a[k] = (float)(0.5 * sin(2.0 * M_PI * 300.0 * (i + k) / SR));
      b[k] = (float)(0.002 * sin(2.0 * M_PI * 1700.0 * (i + k) / SR)); }
      float a0[32], b0[32]; for (int k = 0; k < 32; k++) { a0[k] = a[k]; b0[k] = b[k]; }
      rp_comp_process(a, b, 32);
      if (i > n / 2) for (int k = 0; k < 32; k++) { accl += (double)a[k] * a[k]; accq += (double)b[k] * b[k];
      refl += (double)a0[k] * a0[k]; refq += (double)b0[k] * b0[k]; m++; }
    }
    double gl = 10.0 * log10(accl / refl), gq = 10.0 * log10(accq / refq);
    printf("      loud left / quiet right: left %.2f dB, right %.2f dB\n", gl, gq);
    CHECK(fabs(gl - gq) < 0.3 && gl < -6.0, "stereo link: a loud left ducks the quiet right by the same amount");
    free(l); free(r);
  }

  /* ---- 8. the valve stage: clean when quiet, warm when pushed -------------------------------------------------------- */
  {
    double o1, o2, o3;
    double quiet = thd(-30.0, 0.0f, &o1), mid = thd(-12.0, 0.0f, &o2), hot = thd(-12.0, 0.5f, &o3);
    printf("      THD at 1 kHz: %.3f %% at %.0f dBFS out, %.3f %% at %.0f dBFS, %.2f %% at %.1f dBFS (make-up +12 dB)\n",
           100.0 * quiet, o1, 100.0 * mid, o2, 100.0 * hot, o3);
    CHECK(quiet < 0.001, "transparent at low level (THD %.4f %% < 0.1 %%)", 100.0 * quiet);
    CHECK(hot > 0.003 && hot < 0.05, "adds warmth when pushed (THD %.2f %%: 0.3 .. 5 %%)", 100.0 * hot);
    CHECK(hot > mid && mid > quiet, "distortion grows with level");
  }

  /* ---- 9. abuse: no NaN, bounded, recovers ---------------------------------------------------------------------------- */
  {
    int n = (int)(8.0 * SR), bad = 0; double pk = 0;
    vd_noise ns = { 7u };
    rp_comp_init(SR);
    for (int i = 0; i < n; i += 32) {
      float l[32], r[32]; double t = (double)i / SR;
      if ((i / 32) % 97 == 0) setfx(0.5f + 0.5f * vd_noise_next(&ns), 0.5f + 0.5f * vd_noise_next(&ns), vd_noise_next(&ns) > 0,
          vd_noise_next(&ns) > -0.5f);
      for (int k = 0; k < 32; k++) {
        float v = t < 2.0 ? 100.0f * vd_noise_next(&ns) : t < 3.0 ? 0.0f : t < 4.0 ? 50.0f : t < 5.0 ? 1e-30f : vd_noise_next(&ns);
        l[k] = v; r[k] = -v * 0.5f;
      }
      int on_now = RP.fx[RP_FX_COMP_ON] >= 0.5f;
      rp_comp_process(l, r, 32);
      for (int k = 0; k < 32; k++) {
        if (!isfinite(l[k]) || !isfinite(r[k])) bad = 1;
      }
      (void)on_now;
      if (!isfinite(rp_comp_gr_db()) || rp_comp_gr_db() < 0.0f) bad = 1;
    }
    CHECK(!bad, "no NaN / infinity, meter never negative, under +40 dBFS noise, DC, silence and random knob flips");
    rp_comp_init(SR); setfx(0.3f, 1.0f, 0, 1);
    for (int i = 0; i < n; i += 32) {
      float l[32], r[32];
      for (int k = 0; k < 32; k++) { l[k] = 100.0f * vd_noise_next(&ns); r[k] = 100.0f * vd_noise_next(&ns); }
      rp_comp_process(l, r, 32);
      for (int k = 0; k < 32; k++) pk = fmax(pk, fmax(fabs(l[k]), fabs(r[k])));
    }
    CHECK(pk < 4.0, "+40 dBFS noise in, GAIN at +24 dB: the valve stage bounds the output (peak %.2f)", pk);
    rp_comp_init(SR); setfx(1.0f, 0.0f, 0, 1);
    tone(1000.0, 0.0, 2.0, 0.1); tone(1000.0, -200.0, 40.0, 0.1);
    CHECK(rp_comp_gr_db() == 0.0f, "after 40 s of silence the meter is back at exactly 0");
    clock_t c0 = clock(); tone(1000.0, -200.0, 5.0, 0.1); clock_t c1 = clock(); tone(1000.0, -10.0, 5.0, 0.1); clock_t c2 = clock();
    CHECK((double)(c1 - c0) < 2.0 * (double)(c2 - c1) + 0.02 * CLOCKS_PER_SEC, "no denormal slowdown in silence");
  }

  /* ---- 10. the same at 96 kHz, and whatever the chunk size ------------------------------------------------------------ */
  {
    double g[2], a[2], t50[2];
    const float rates[2] = { 44100.0f, 96000.0f };
    for (int k = 0; k < 2; k++) {
      SR = rates[k];
      rp_comp_init(SR); setfx(0.8f, 0.0f, 0, 1);
      tone(1000.0, -70.0, 0.2, 0.1); tone(1000.0, -6.0, 1.0, 0.1); g[k] = rp_comp_gr_db();
      t50[k] = gr_cross(1000.0, -70.0, 5.0, 0.5 * g[k], -1);
      rp_comp_init(SR); setfx(0.8f, 0.0f, 0, 1);
      tone(1000.0, -70.0, 0.2, 0.1); a[k] = gr_cross(1000.0, -6.0, 0.5, 0.632 * g[k], +1);
      printf("      %5.0f Hz: %.2f dB of reduction, attack %.1f ms, half release %.0f ms\n", SR, g[k], 1000.0 * a[k], 1000.0 * t50[k]);
    }
    SR = 44100.0f;
    CHECK(fabs(g[1] - g[0]) < 0.3 && fabs(a[1] / a[0] - 1.0) < 0.15 && fabs(t50[1] / t50[0] - 1.0) < 0.15,
        "same curve and timing at 96 kHz");

    int n = (int)(1.0 * SR); double worst = 0;
    float *x = malloc((size_t)n * sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    float *l2 = malloc((size_t)n * sizeof *l2), *r2 = malloc((size_t)n * sizeof *r2);
    vd_noise ns = { 3u };
    for (int i = 0; i < n; i++) x[i] = 0.6f * vd_noise_next(&ns) * (float)(0.5 + 0.5 * sin(2.0 * M_PI * 2.0 * i / SR));
    const int chunks[4] = { 32, 1, 13, 256 };
    for (int c = 0; c < 4; c++) {
      float *a = c ? l2 : l, *b = c ? r2 : r;
      for (int i = 0; i < n; i++) { a[i] = x[i]; b[i] = -x[i]; }
      rp_comp_init(SR); setfx(0.8f, 0.3f, 0, 1);
      for (int i = 0; i < n; i += chunks[c]) rp_comp_process(a + i, b + i, n - i < chunks[c] ? n - i : chunks[c]);
      if (c) for (int i = 0; i < n; i++) { worst = fmax(worst, fabs(l[i] - l2[i])); worst = fmax(worst, fabs(r[i] - r2[i])); }
    }
    CHECK(worst == 0.0, "chunk sizes 1 / 13 / 32 / 256 give the same output (max difference %g)", worst);
    free(x); free(l); free(r); free(l2); free(r2);
  }

  /* ---- 11. low-frequency behaviour: a bass note is levelled, not chewed ------------------------------------------------ */
  {
    rp_comp_init(SR); setfx(0.8f, 0.0f, 0, 1);
    int n = (int)(2.0 * SR), skip = n / 2, m = n - skip; double amp = pow(10.0, -6.0 / 20.0);
    float *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    for (int i = 0; i < n; i++) l[i] = r[i] = (float)(amp * sin(2.0 * M_PI * 60.0 * i / SR));
    for (int i = 0; i < n; i += 32) rp_comp_process(l + i, r + i, n - i < 32 ? n - i : 32);
    double s = 0, c = 0, tot = 0;
    for (int i = skip; i < n; i++) { double w = 2.0 * M_PI * 60.0 * i / SR; s += l[i] * sin(w); c += l[i] * cos(w);
    tot += (double)l[i] * l[i]; }
    double fund = 2.0 * (s * s + c * c) / ((double)m * m), d = sqrt(fmax(tot / m - fund, 0.0) / fund);
    printf("      60 Hz at -6 dBFS with %.1f dB of reduction: THD %.2f %%\n", rp_comp_gr_db(), 100.0 * d);
    CHECK(d < 0.03, "a 60 Hz tone under ~12 dB of reduction keeps its shape (THD %.2f %% < 3 %%)", 100.0 * d);
    free(l); free(r);
  }

  /* ---- 12. cost ---------------------------------------------------------------------------------------------------------- */
  {
    int n = (int)(30.0 * SR);
    float *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    vd_noise ns = { 1u };
    for (int i = 0; i < n; i++) { l[i] = 0.5f * vd_noise_next(&ns); r[i] = 0.5f * vd_noise_next(&ns); }
    rp_comp_init(SR); setfx(0.6f, 0.2f, 0, 1);
    clock_t c0 = clock();
    for (int i = 0; i + 32 <= n; i += 32) rp_comp_process(l + i, r + i, 32);
    clock_t c1 = clock();
    double ns_per = 1e9 * (double)(c1 - c0) / CLOCKS_PER_SEC / (double)n;
    printf("BENCH comp @ %5.0f Hz: %.1f ns / stereo sample = %.2f %% of one core in real time (this build)\n", SR, ns_per,
        ns_per * SR / 1e7);
    free(l); free(r);
  }

  /* ---- 13. the parameter table --------------------------------------------------------------------------------------------- */
  {
    int ok = 1; char buf[32];
    for (int i = 0; i < RP_FX_COUNT; i++) {
      const rp_param_desc *d = &RP_FX_PARAM[i];
      if (!d->id || !d->name || !d->abbr || strlen(d->abbr) > 7 || d->def < 0.0f || d->def > 1.0f) ok = 0;
      for (const char *c = d->id; c && *c; c++) if (!((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '_')) ok = 0;
      if (d->steps && !d->choices) ok = 0;
      for (float v = -0.1f; v <= 1.11f; v += 0.05f) { rp_fx_format(i, v, buf); if (strlen(buf) > 11 || !buf[0]) ok = 0; }
      rp_fx_format(i, d->def, buf);
      printf("      %-13s %-15s %-7s default %.2f = %s\n", d->id, d->name, d->abbr, d->def, buf);
    }
    CHECK(ok, "RP_FX_PARAM: ids, abbreviations <= 7, defaults in range, formats <= 11 characters");
    rp_fx_format(RP_FX_SPRING_DECAY, 0.0f, buf); int f1 = !strcmp(buf, "0.5 s");
    rp_fx_format(RP_FX_SPRING_DECAY, 1.0f, buf); int f2 = !strcmp(buf, "6.0 s");
    rp_fx_format(RP_FX_COMP_GAIN, 0.25f, buf);   int f3 = !strcmp(buf, "+6.0 dB");
    rp_fx_format(RP_FX_COMP_MODE, 0.0f, buf);    int f4 = !strcmp(buf, "COMPRESS");
    rp_fx_format(RP_FX_COMP_MODE, 1.0f, buf);    int f5 = !strcmp(buf, "LIMIT");
    rp_fx_format(RP_FX_COMP_ON, 1.0f, buf);      int f6 = !strcmp(buf, "ON");
    rp_fx_format(RP_FX_COMP_GAIN, 0.0f, buf);    int f7 = !strcmp(buf, "0.0 dB");
    CHECK(f1 && f2 && f3 && f4 && f5 && f6 && f7, "rp_fx_format: \"0.5 s\" \"6.0 s\" \"+6.0 dB\" \"0.0 dB\" \"COMPRESS\" \"LIMIT\" \"ON\"");
  }

  printf(fails ? "FAIL test_comp: %d check(s) failed\n" : "PASS test_comp\n", fails);
  return fails ? 1 : 0;
}
