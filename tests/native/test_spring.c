/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – test_spring.c: the spring reverb behaves like a spring tank.
 *   sh tests/native/run.sh tests/native/test_spring.c firmware/red-panel/rp_spring.c firmware/red-panel/rp_fx_params.c \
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

static void setfx(float mix, float decay, float tone, float drip)
{
  RP.fx[RP_FX_SPRING_MIX] = mix; RP.fx[RP_FX_SPRING_DECAY] = decay;
  RP.fx[RP_FX_SPRING_TONE] = tone; RP.fx[RP_FX_SPRING_DRIP] = drip;
}

/* runs `n` frames of `in` (0 = silence) through a fresh spring in chunks of `chunk`; l / r start at zero */
static void run(float sr, const float *in, int n, int chunk, float *l, float *r, int fresh)
{
  static float zero[256];
  if (fresh) rp_spring_init(sr);
  for (int i = 0; i < n; i++) l[i] = r[i] = 0.0f;
  for (int i = 0; i < n; i += chunk) {
    int c = n - i < chunk ? n - i : chunk;
    rp_spring_process(in ? in + i : zero, l + i, r + i, c);
  }
}

static float *impulse(int n, float amp) { float *x = calloc((size_t)n, sizeof *x); x[0] = amp; return x; }

/* RT60 from the Schroeder integral: the -5 .. -25 dB slope, extrapolated to 60 dB */
static double rt60(const float *y, int n, float sr)
{
  double *e = malloc((size_t)n * sizeof *e), acc = 0;
  for (int i = n - 1; i >= 0; i--) { acc += (double)y[i] * y[i]; e[i] = acc; }
  int t5 = -1, t25 = -1;
  for (int i = 0; i < n; i++) {
    double db = 10.0 * log10(e[i] / e[0] + 1e-300);
    if (t5 < 0 && db <= -5.0) t5 = i;
    if (t25 < 0 && db <= -25.0) { t25 = i; break; }
  }
  free(e);
  if (t5 < 0 || t25 < 0) return -1.0;
  return 3.0 * (double)(t25 - t5) / sr;
}

static double rms(const float *y, int a, int b) { double s = 0; for (int i = a; i < b; i++) s += (double)y[i] * y[i];
return sqrt(s / (double)(b - a)); }
static double peak(const float *y, int a, int b) { double p = 0; for (int i = a; i < b; i++) if (fabs(y[i]) > p) p = fabs(y[i]); return p; }

/* energy centroid (seconds) of the band around f in y[0..n): two passes of a constant-Q bandpass */
static double band_centroid(const float *y, int n, float sr, double f, double q)
{
  double w = 2.0 * M_PI * f / sr, al = sin(w) / (2.0 * q), a0 = 1.0 + al;
  double b0 = al / a0, b2 = -al / a0, a1 = -2.0 * cos(w) / a0, a2 = (1.0 - al) / a0;
  double z[2][2] = { { 0, 0 }, { 0, 0 } }, num = 0, den = 0;
  for (int i = 0; i < n; i++) {
    double x = y[i];
    for (int s = 0; s < 2; s++) {
      double o = b0 * x + z[s][0];
      z[s][0] = -a1 * o + z[s][1];
      z[s][1] = b2 * x - a2 * o;
      x = o;
    }
    num += x * x * (double)i; den += x * x;
  }
  return den > 0 ? num / den / sr : 0.0;
}

int main(void)
{
  const float SR = 44100.0f;
  RP_SR = SR; rp_core_init();

  /* ---- 1. the impulse response decays; RT60 follows the DECAY knob and its label --------------------------------- */
  {
    const float knob[5] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
    double prev = 0; int mono = 1, label = 1, decays = 1;
    for (int k = 0; k < 5; k++) {
      double want = 0.5 * pow(12.0, knob[k]);
      int n = (int)((want * 2.0 + 1.0) * SR);
      float *x = impulse(n, 0.25f), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
      setfx(1.0f, knob[k], 0.5f, 0.4f);
      run(SR, x, n, 32, l, r, 1);
      double t = rt60(l, n, SR), tr = rt60(r, n, SR);
      char buf[16]; rp_fx_format(RP_FX_SPRING_DECAY, knob[k], buf);
      double early = rms(l, 0, n / 8), late = rms(l, n - n / 8, n);
      printf("      DECAY %.2f  label %-6s  RT60 L %.2f s  R %.2f s  (%+.0f %%)   late/early %.1f dB\n",
             knob[k], buf, t, tr, 100.0 * (t / want - 1.0), 20.0 * log10(late / early + 1e-30));
      if (t <= prev) mono = 0;
      if (t < 0.65 * want || t > 1.35 * want || tr < 0.65 * want || tr > 1.35 * want) label = 0;
      if (late > early * 0.01) decays = 0;
      prev = t; free(x); free(l); free(r);
    }
    CHECK(decays, "impulse response decays (the last eighth is > 40 dB under the first)");
    CHECK(mono, "RT60 rises monotonically with DECAY");
    CHECK(label, "RT60 within +-35 %% of the labelled time at mid TONE (both channels)");
  }

  /* ---- 2. TONE: bright keeps more highs than dark ------------------------------------------------------------------ */
  {
    int n = (int)(3.0f * SR); double hi[2];
    float *x = impulse(n, 0.25f), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    for (int k = 0; k < 2; k++) {
      setfx(1.0f, 0.55f, k ? 1.0f : 0.0f, 0.4f);
      run(SR, x, n, 32, l, r, 1);
      double e = 0, d = 0;
      for (int i = 1; i < n; i++) { e += (double)l[i] * l[i]; d += (double)(l[i] - l[i - 1]) * (l[i] - l[i - 1]); }
      hi[k] = d / e;                                   /* a spectral-centroid proxy */
    }
    printf("      brightness (diff energy / energy): dark %.4f  bright %.4f\n", hi[0], hi[1]);
    CHECK(hi[1] > 1.5 * hi[0], "TONE: bright is brighter than dark");
    free(x); free(l); free(r);
  }

  /* ---- 3. the chirp: in the first arrivals (before any second round trip) higher bands come later = dispersion ---- */
  {
    const double band[6] = { 1000, 1500, 2000, 2500, 3000, 3300 };
    const float rates[3] = { 44100.0f, 48000.0f, 96000.0f };
    const float set[3][3] = { { 0.5f, 0.55f, 0.4f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f } };   /* tone, decay, drip */
    for (int k = 0; k < 5; k++) {
      float sr = k < 3 ? SR : rates[k - 2]; const float *st = set[k < 3 ? k : 0];
      int n = (int)(0.2f * sr), win = (int)(0.030f * sr);
      float *x = impulse(n, 0.25f), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
      setfx(1.0f, st[1], st[0], st[2]);
      run(sr, x, n, 32, l, r, 1);
      double c[6]; int rising = 1;
      printf("      %5.0f Hz TONE %.1f DECAY %.2f DRIP %.1f: band centroid in the first 30 ms:", sr, st[0], st[1], st[2]);
      for (int b = 0; b < 6; b++) {
        c[b] = band_centroid(l, win, sr, band[b], 3.0);
        printf(" %.1f", 1000.0 * c[b]);
        if (b && c[b] <= c[b - 1]) rising = 0;
      }
      printf(" ms\n");
      CHECK(rising, "chirp: 1 / 1.5 / 2 / 2.5 / 3 / 3.3 kHz arrive progressively later");
      CHECK(c[5] - c[0] > 0.005 && c[5] - c[0] < 0.016, "chirp: 3.3 kHz lags 1 kHz by 5 .. 16 ms in the first arrival (%.1f ms)",
          1000.0 * (c[5] - c[0]));
      free(x); free(l); free(r);
    }
  }

  /* ---- 4. stereo: L and R are decorrelated ------------------------------------------------------------------------ */
  {
    int n = (int)(4.0f * SR);
    float *x = calloc((size_t)n, sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    vd_noise ns = { 12345u };
    for (int i = 0; i < n; i++) x[i] = 0.25f * vd_noise_next(&ns);
    setfx(1.0f, 0.55f, 0.5f, 0.4f);
    run(SR, x, n, 32, l, r, 1);
    double sll = 0, srr = 0, slr = 0;
    for (int i = n / 4; i < n; i++) { sll += (double)l[i] * l[i]; srr += (double)r[i] * r[i]; slr += (double)l[i] * r[i]; }
    double corr = slr / sqrt(sll * srr);
    double wet = sqrt(sll / (double)(n - n / 4)), dry = rms(x, n / 4, n);
    printf("      noise in: corr(L,R) = %+.3f   level L/R %.2f dB   wet/dry at MIX 1 = %+.1f dB\n",
           corr, 10.0 * log10(sll / srr), 20.0 * log10(wet / dry));
    CHECK(fabs(corr) < 0.6, "L and R decorrelated (|corr| = %.3f < 0.6)", fabs(corr));
    CHECK(fabs(10.0 * log10(sll / srr)) < 3.0, "L and R equally loud (within 3 dB)");
    free(x); free(l); free(r);
  }

  /* ---- 5. MIX = 0 adds exactly nothing ---------------------------------------------------------------------------- */
  {
    int n = (int)(1.0f * SR), same = 1;
    float *x = calloc((size_t)n, sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    vd_noise ns = { 777u };
    for (int i = 0; i < n; i++) x[i] = vd_noise_next(&ns);
    setfx(0.0f, 1.0f, 1.0f, 1.0f);
    rp_spring_init(SR);
    for (int i = 0; i < n; i++) { l[i] = 0.3f * x[(i + 7) % n]; r[i] = -0.2f * x[(i + 99) % n]; }
    for (int i = 0; i < n; i += 32) rp_spring_process(x + i, l + i, r + i, n - i < 32 ? n - i : 32);
    for (int i = 0; i < n; i++) if (l[i] != 0.3f * x[(i + 7) % n] || r[i] != -0.2f * x[(i + 99) % n]) same = 0;
    CHECK(same, "MIX = 0 leaves l / r bit-exact");
    /* and turning MIX down mid-flight gets there without a step, and then to exactly nothing */
    setfx(1.0f, 0.55f, 0.5f, 0.4f);
    run(SR, x, n, 32, l, r, 1);
    RP.fx[RP_FX_SPRING_MIX] = 0.0f;
    double before = 0, step = 0, last = l[n - 1]; int silent = 1;
    for (int i = n / 2; i < n; i++) before = fmax(before, fabs(l[i] - l[i - 1]));
    for (int i = 0; i < n; i += 32) {
      float ol[32] = { 0 }, orr[32] = { 0 };
      rp_spring_process(x + i, ol, orr, 32 > n - i ? n - i : 32);
      for (int k = 0; k < 32 && i + k < n; k++) {
        if (fabs(ol[k] - last) > step) step = fabs(ol[k] - last);
        last = ol[k];
        if (i > (int)(0.05f * SR) && (ol[k] != 0.0f || orr[k] != 0.0f)) silent = 0;
      }
    }
    CHECK(step <= before * 1.05, "MIX 1 -> 0: fades, no step larger than the signal's own (%.3f vs %.3f)", step, before);
    CHECK(silent, "MIX 1 -> 0: exactly nothing 50 ms later");
    free(x); free(l); free(r);
  }

  /* ---- 6. stable and bounded at max everything, full-scale input, 30 s ---------------------------------------------- */
  {
    int n = (int)(30.0f * SR); int nan = 0;
    float *x = calloc((size_t)n, sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    vd_noise ns = { 4242u };
    for (int i = 0; i < n; i++) {
      float t = (float)i / SR;                     /* square bursts, full-scale noise, a full-scale sine sweep, DC */
      if (t < 5.0f) x[i] = ((i / 441) & 1) ? 1.0f : -1.0f;
      else if (t < 10.0f) x[i] = vd_noise_next(&ns);
      else if (t < 20.0f) x[i] = (float)sin(2.0 * M_PI * (40.0 + 300.0 * (t - 10.0)) * (t - 10.0));
      else if (t < 25.0f) x[i] = 1.0f;
      else x[i] = 4.0f * vd_noise_next(&ns);       /* and well over full scale */
    }
    setfx(1.0f, 1.0f, 1.0f, 1.0f);
    run(SR, x, n, 32, l, r, 1);
    for (int i = 0; i < n; i++) if (!isfinite(l[i]) || !isfinite(r[i])) nan = 1;
    double p = fmax(peak(l, 0, n), peak(r, 0, n));
    CHECK(!nan, "no NaN / infinity in 30 s of abuse at max everything");
    CHECK(p < 4.0, "bounded: |out| = %.2f < 4", p);
    free(x); free(l); free(r);
  }

  /* ---- 7. silence in: the tail dies below -100 dB and stays there (no hum, no DC, no denormal crawl) ------------- */
  {
    int n = (int)(40.0f * SR);
    float *x = calloc((size_t)n, sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    vd_noise ns = { 99u };
    for (int i = 0; i < (int)SR; i++) x[i] = vd_noise_next(&ns);
    setfx(1.0f, 1.0f, 1.0f, 1.0f);
    run(SR, x, n, 32, l, r, 1);
    double tail = fmax(peak(l, n - (int)(15.0f * SR), n), peak(r, n - (int)(15.0f * SR), n));
    printf("      max DECAY, 24 s after a 1 s full-scale burst: peak over the next 15 s = %.1f dB\n", 20.0 * log10(tail + 1e-30));
    CHECK(tail < 1e-5, "silence in -> below -100 dB and stays");
    /* speed with nothing going on must be the speed with signal: no denormals */
    clock_t c0 = clock(); run(SR, 0, (int)(5.0f * SR), 32, l, r, 0); clock_t c1 = clock();
    setfx(1.0f, 1.0f, 1.0f, 1.0f);
    clock_t c2 = clock(); run(SR, x, (int)(5.0f * SR), 32, l, r, 1); clock_t c3 = clock();
    double quiet = (double)(c1 - c0), busy = (double)(c3 - c2);
    printf("      5 s of dead silence %.0f ms, 5 s with signal %.0f ms\n", quiet * 1000.0 / CLOCKS_PER_SEC, busy * 1000.0 / CLOCKS_PER_SEC);
    CHECK(quiet < 2.0 * busy + 0.02 * CLOCKS_PER_SEC, "no denormal slowdown in silence");
    free(x); free(l); free(r);
  }

  /* ---- 8. the same spring at every sample rate ----------------------------------------------------------------------- */
  {
    const float rates[4] = { 44100.0f, 48000.0f, 88200.0f, 96000.0f }; double t[4], lev[4]; int ok = 1;
    for (int k = 0; k < 4; k++) {
      int n = (int)(5.0f * rates[k]);
      float *x = calloc((size_t)n, sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
      /* the same continuous-time click at every rate: a 0.5 ms raised cosine */
      int w = (int)(0.0005f * rates[k]);
      for (int i = 0; i < w; i++) x[i] = 0.2f * 0.5f * (1.0f - (float)cos(2.0 * M_PI * (i + 0.5) / w));
      setfx(1.0f, 0.55f, 0.5f, 0.4f);
      run(rates[k], x, n, 32, l, r, 1);
      t[k] = rt60(l, n, rates[k]); lev[k] = 20.0 * log10(rms(l, 0, n));
      printf("      %5.0f Hz: RT60 %.2f s   level %.1f dB\n", rates[k], t[k], lev[k]);
      if (fabs(t[k] / t[0] - 1.0) > 0.15) ok = 0;
      free(x); free(l); free(r);
    }
    CHECK(ok, "RT60 at 48k / 88.2k / 96k within 15 %% of 44.1k");
    CHECK(fabs(lev[3] - lev[0]) < 1.5 && fabs(lev[2] - lev[0]) < 1.5 && fabs(lev[1] - lev[0]) < 1.5,
        "wet level within 1.5 dB across sample rates");
  }

  /* ---- 9. chunk-size independence ------------------------------------------------------------------------------------ */
  {
    int n = (int)(1.5f * SR); double worst = 0;
    float *x = calloc((size_t)n, sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    float *l2 = malloc((size_t)n * sizeof *l2), *r2 = malloc((size_t)n * sizeof *r2);
    vd_noise ns = { 31337u };
    for (int i = 0; i < n / 3; i++) x[i] = 0.5f * vd_noise_next(&ns);
    setfx(0.8f, 0.6f, 0.6f, 0.7f);
    run(SR, x, n, 32, l, r, 1);
    const int chunks[5] = { 1, 7, 13, 32, 256 };
    for (int c = 0; c < 5; c++) {
      run(SR, x, n, chunks[c], l2, r2, 1);
      for (int i = 0; i < n; i++) { worst = fmax(worst, fabs(l[i] - l2[i])); worst = fmax(worst, fabs(r[i] - r2[i])); }
    }
    CHECK(worst == 0.0, "chunk sizes 1 / 7 / 13 / 32 / 256 give the same output (max difference %g)", worst);
    free(x); free(l); free(r); free(l2); free(r2);
  }

  /* ---- 10. knobs move without clicks ----------------------------------------------------------------------------------- */
  {
    int n = (int)(4.0f * SR); double step = 0;
    float *x = calloc((size_t)n, sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
    for (int i = 0; i < n; i++) x[i] = 0.3f * (float)sin(2.0 * M_PI * 220.0 * i / SR);
    rp_spring_init(SR); setfx(0.7f, 0.5f, 0.5f, 0.5f);
    for (int i = 0; i < n; i++) l[i] = r[i] = 0.0f;
    vd_noise ns = { 5u };
    for (int i = 0; i + 32 <= n; i += 32) {
      if ((i / 32) % 40 == 39)                         /* every 29 ms all four knobs jump somewhere else */
        setfx(0.5f + 0.5f * vd_noise_next(&ns), 0.5f + 0.5f * vd_noise_next(&ns), 0.5f + 0.5f * vd_noise_next(&ns),
            0.5f + 0.5f * vd_noise_next(&ns));
      rp_spring_process(x + i, l + i, r + i, 32);
    }
    /* a 220 Hz sine through a band-limited tank: anything steeper than this between two samples is a click */
    for (int i = 1; i < n - 64; i++) step = fmax(step, fabs(l[i] - l[i - 1]));
    printf("      knobs jumping every 29 ms under a 220 Hz tone: largest sample step %.4f (peak %.2f)\n", step, peak(l, 0, n));
    CHECK(step < 0.08, "parameter jumps are smoothed (no click)");
    free(x); free(l); free(r);
  }

  /* ---- 11. cost -------------------------------------------------------------------------------------------------------- */
  {
    const float rates[2] = { 44100.0f, 96000.0f };
    for (int k = 0; k < 2; k++) {
      int n = (int)(20.0f * rates[k]);
      float *x = calloc((size_t)n, sizeof *x), *l = malloc((size_t)n * sizeof *l), *r = malloc((size_t)n * sizeof *r);
      vd_noise ns = { 1u };
      for (int i = 0; i < n; i++) x[i] = 0.3f * vd_noise_next(&ns);
      setfx(0.5f, 0.55f, 0.5f, 0.4f);
      clock_t c0 = clock(); run(rates[k], x, n, 32, l, r, 1); clock_t c1 = clock();
      double ns_per = 1e9 * (double)(c1 - c0) / CLOCKS_PER_SEC / (double)n;
      printf("BENCH spring @ %5.0f Hz: %.1f ns / sample = %.2f %% of one core in real time (this build)\n",
             rates[k], ns_per, ns_per * rates[k] / 1e7);
      free(x); free(l); free(r);
    }
  }

  printf(fails ? "FAIL test_spring: %d check(s) failed\n" : "PASS test_spring\n", fails);
  return fails ? 1 : 0;
}
