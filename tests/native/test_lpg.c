/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – test_lpg.c: native tests of the vactrol low pass gate (rp_lpg.c).
 *   sh tests/native/run.sh tests/native/test_lpg.c firmware/red-panel/rp_lpg.c
 * Tests what matters musically: silence when closed, the fast strike, how long it rings per DECAY setting, brightness
 * falling before loudness, the tail slowing down, the vactrol's memory, the three modes, resonance, and robustness. */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#include "rp.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

float RP_SR = 48000.0f;   /* normally rp_core.c's */

static int fails;
#define CHECK(c, ...) do { if (c) printf("  ok    "); else { printf("  FAIL  "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

/* ---------- signal helpers ---------- */
static uint32_t rs = 0x1234567u;
static float frand(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (float)(int32_t)rs * (1.0f / 2147483648.0f); }
static double sph;
static float saw(double f, double sr) { sph += f / sr; if (sph >= 1) sph -= 1; return (float)(2 * sph - 1); }

#define MAXN (96000 * 12)
static float sig[MAXN];

/* render n samples of track 0: a saw (f0 > 0) or white noise (f0 == 0), scaled by amp. The control follows fn(). */
typedef void (*ctl_fn)(int n, double sr, rp_lpg_in *in);
static int g_mode; static float g_decay, g_reso, g_cv, g_hold_s, g_strike;
static void ctl_strike(int n, double sr, rp_lpg_in *in)
{ in->mode = g_mode; in->decay = g_decay; in->reso = g_reso; in->cv = g_cv; in->strike = n == 0 ? g_strike : 0; (void)sr; }
static void ctl_hold(int n, double sr, rp_lpg_in *in)     /* cv = 1 for g_hold_s, then 0 */
{ in->mode = g_mode; in->decay = g_decay; in->reso = g_reso; in->cv = n < (int)(g_hold_s * sr) ? 1.0f : 0.0f; in->strike = 0; }

static void render(double sr, int n, double f0, float amp, ctl_fn fn, int chunk)
{
  sph = 0;
  for (int p = 0; p < n; p += chunk) {
    int c = n - p < chunk ? n - p : chunk;
    rp_lpg_in in; fn(p, sr, &in);
    for (int i = 0; i < c; i++) sig[p + i] = amp * (f0 > 0 ? saw(f0, sr) : frand());
    rp_lpg_render(0, &in, sig + p, c);
  }
}
static void fresh(double sr) { RP_SR = (float)sr; rp_lpg_init((float)sr); rs = 0x1234567u; }

/* RMS envelope in windows of w samples; returns the number of windows */
static double env[MAXN / 16];
static int envelope(int n, int w) { int ne = 0; for (int p = 0; p + w <= n; p += w) { double a = 0; for (int i = 0; i < w; i++) a += (double)sig[p + i] * sig[p + i]; env[ne++] = sqrt(a / w); } return ne; }
static double db(double v) { return 20.0 * log10(v + 1e-30); }
/* first time (s) after the peak at which the envelope is `down` dB under it; -1 = never */
static double t_down(int ne, int w, double sr, double down)
{
  int ip = 0; for (int i = 1; i < ne; i++) if (env[i] > env[ip]) ip = i;
  for (int i = ip; i < ne; i++) if (db(env[i] / env[ip]) < -down) return (i + 0.5) * w / sr;
  return -1;
}

/* ---------- spectrum ---------- */
#define FN 1024
static void fft(double *re, double *im, int n)
{
  for (int i = 1, j = 0; i < n; i++) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
  for (int len = 2; len <= n; len <<= 1) {
    double a = -2 * M_PI / len;
    for (int i = 0; i < n; i += len) for (int k = 0; k < len / 2; k++) {
      double wr = cos(a * k), wi = sin(a * k), xr = re[i + k + len / 2] * wr - im[i + k + len / 2] * wi, xi = re[i + k + len / 2] * wi + im[i + k + len / 2] * wr;
      re[i + k + len / 2] = re[i + k] - xr; im[i + k + len / 2] = im[i + k] - xi; re[i + k] += xr; im[i + k] += xi;
    }
  }
}
static double mag[FN / 2];
static void spectrum(int at, int add)    /* |X| of FN samples from `at` (Hann); add = accumulate power into mag */
{
  static double re[FN], im[FN];
  for (int i = 0; i < FN; i++) { re[i] = sig[at + i] * (0.5 - 0.5 * cos(2 * M_PI * i / FN)); im[i] = 0; }
  fft(re, im, FN);
  for (int i = 0; i < FN / 2; i++) { double p = re[i] * re[i] + im[i] * im[i]; mag[i] = add ? mag[i] + p : p; }
}
static double centroid(int at, double sr)   /* Hz, amplitude-weighted */
{
  spectrum(at, 0);
  double a = 0, b = 0; for (int i = 1; i < FN / 2; i++) { double m = sqrt(mag[i]); a += m * i; b += m; }
  return b > 0 ? a / b * sr / FN : 0;
}

/* ---------- the tests ---------- */
static double t60_of(double sr, int mode, float decay, double f0)
{
  fresh(sr); g_mode = mode; g_decay = decay; g_reso = 0; g_cv = 0; g_strike = 1;
  int n = (int)(sr * 8), w = (int)(sr / f0 + 0.5);
  render(sr, n, f0, 1.0f, ctl_strike, 32);
  return t_down(envelope(n, w), w, sr, 60);
}

static void test_closed(void)
{
  printf("closed is silent\n");
  static const char *nm[3] = { "LOWPASS", "COMBO", "GATE" };
  for (int mode = 0; mode < 3; mode++) {
    double sr = 48000; fresh(sr); g_mode = mode; g_decay = 0.5f; g_reso = 0.3f; g_cv = 0; g_strike = 0;
    render(sr, 48000, 110, 1.0f, ctl_strike, 32);
    int ne = envelope(48000, 4800); double never = db(env[ne - 1] / 0.577);
    g_strike = 1; fresh(sr); render(sr, 48000 * 4, 110, 1.0f, ctl_strike, 32);
    ne = envelope(48000 * 4, 4800); double after = db(env[ne - 1] / 0.577);
    CHECK(never <= -70 && after <= -70, "%-7s never opened %.0f dB, 4 s after a strike (decay 0.5) %.0f dB  (<= -70)", nm[mode], never, after);
  }
  /* the slowest setting, a held note: closed 12 s after the release */
  double sr = 48000; fresh(sr); g_mode = 1; g_decay = 1.0f; g_reso = 0; g_hold_s = 0.5f;
  render(sr, 48000 * 12, 110, 1.0f, ctl_hold, 32);
  int ne = envelope(48000 * 12, 4800);
  CHECK(db(env[ne - 1] / 0.577) <= -70, "COMBO   decay 1.0, 11.5 s after a held note: %.0f dB  (<= -70)", db(env[ne - 1] / 0.577));
}

static void test_attack(void)
{
  printf("the strike is fast\n");
  for (int src = 0; src < 2; src++) for (int k = 0; k < 2; k++) {
    double sr = 48000; fresh(sr); g_mode = 1; g_decay = 0.7f; g_reso = 0; g_cv = 0; g_strike = 1; g_hold_s = 1;
    int n = 48000, w = 12;                                        /* 0.25 ms windows, smoothed over 1 ms below */
    render(sr, n, src ? 0 : 2000, 1.0f, k ? ctl_hold : ctl_strike, 32);
    int ne = envelope(n, w);
    for (int i = 0; i + 3 < ne; i++) env[i] = sqrt((env[i] * env[i] + env[i + 1] * env[i + 1] + env[i + 2] * env[i + 2] + env[i + 3] * env[i + 3]) / 4);
    ne -= 3;
    int ip = 0; for (int i = 1; i < ne; i++) if (env[i] > env[ip]) ip = i;
    double ref = env[ip];
    if (k) { ref = 0; for (int i = 80; i < 400; i++) ref += env[i] * env[i] / 320; ref = sqrt(ref); }   /* held: the level it settles at (20..100 ms) */
    double t90 = -1; for (int i = 0; i < ne; i++) if (env[i] >= 0.9 * ref) { t90 = (i + 2) * w / sr * 1000; break; }
    double t70 = -1; for (int i = 0; i < ne; i++) if (env[i] >= 0.7 * ref) { t70 = (i + 2) * w / sr * 1000; break; }
    if (!k) CHECK(t90 >= 0 && t90 <= 5.0, "%s, strike: 90 %% of the peak after %.2f ms  (<= 5)", src ? "noise" : "2 kHz saw", t90);
    /* a cv step: the fast part of the cell at once, the slow cell's creep (DECAY 0.7) after it (notes/acid-tuning.md) */
    else CHECK(t70 >= 0 && t70 <= 5.0 && t90 <= 12.0, "%s, cv step: 70 %% of the level after %.2f ms (<= 5), 90 %% after %.2f ms (<= 12)",
               src ? "noise" : "2 kHz saw", t70, t90);
  }
}

static void test_t60(void)
{
  printf("ring time against DECAY (COMBO, 220 Hz saw, strike 1.0, 48 kHz)\n");
  double prev = 0, t[5]; int mono = 1;
  for (int i = 0; i < 5; i++) { t[i] = t60_of(48000, 1, i * 0.25f, 220); if (t[i] <= prev) mono = 0; prev = t[i]; printf("        decay %.2f  T60 %7.1f ms\n", i * 0.25, t[i] * 1000); }
  CHECK(mono, "T60 rises with decay");
  CHECK(t[0] >= 0.025 && t[0] <= 0.060, "decay 0.0: %.0f ms  (tight, 25..60)", t[0] * 1000);
  CHECK(t[2] >= 0.250 && t[2] <= 0.400, "decay 0.5: %.0f ms  (classic, 250..400)", t[2] * 1000);
  CHECK(t[4] >= 1.5 && t[4] <= 2.5, "decay 1.0: %.2f s  (slow, 1.5..2.5)", t[4]);
  for (int mode = 0; mode < 3; mode += 2) {
    double a = t60_of(48000, mode, 0, 220), b = t60_of(48000, mode, 0.5f, 220), c = t60_of(48000, mode, 1, 220);
    CHECK(a < b && b < c && a > 0, "%s: T60 %.0f / %.0f / %.0f ms at decay 0 / 0.5 / 1", mode ? "GATE   " : "LOWPASS", a * 1000, b * 1000, c * 1000);
  }
  printf("        by pitch (COMBO, decay 0.5): 55 Hz %.0f ms, 110 Hz %.0f ms, 440 Hz %.0f ms, 1760 Hz %.0f ms\n",
         t60_of(48000, 1, .5f, 55) * 1000, t60_of(48000, 1, .5f, 110) * 1000, t60_of(48000, 1, .5f, 440) * 1000, t60_of(48000, 1, .5f, 1760) * 1000);
}

static void test_bongo(void)
{
  printf("the bongo: brightness falls before loudness, and the tail slows down (COMBO, decay 0.8)\n");
  double sr = 48000, f0 = 220; fresh(sr); g_mode = 1; g_decay = 0.8f; g_reso = 0; g_cv = 0; g_strike = 1;
  int n = 48000 * 6, w = (int)(sr / f0 + 0.5);
  render(sr, n, f0, 1.0f, ctl_strike, 32);
  int ne = envelope(n, w);
  double t6 = t_down(ne, w, sr, 6), t10 = t_down(ne, w, sr, 10), t20 = t_down(ne, w, sr, 20), t40 = t_down(ne, w, sr, 40), t50 = t_down(ne, w, sr, 50);
  /* the centroid every 20 ms from 10 ms to the -40 dB point */
  double c0 = centroid((int)(0.010 * sr), sr), prev = c0, thalf = -1; int falls = 1, frames = 0;
  for (double t = 0.030; t < t40; t += 0.020, frames++) {
    double c = centroid((int)(t * sr), sr);
    if (c > prev * 1.02) falls = 0;
    prev = c;
  }
  /* the half-brightness time on a 2 ms grid (the 20 ms grid above is too coarse for it: during the oversampling work a
     2 % change of the first centroid moved it from 70 to 90 ms; on this grid the old filter 58 ms, now 52, notes/accent.md) */
  for (double t = 0.012; t < t40 && thalf < 0; t += 0.002) if (centroid((int)(t * sr), sr) < 0.5 * c0) thalf = t;
  CHECK(falls && prev < 0.25 * c0, "the centroid falls all through the tail: %.0f Hz at 10 ms -> %.0f Hz at -40 dB (%d frames)", c0, prev, frames);
  CHECK(thalf > 0 && thalf < t6, "the centroid has halved after %.0f ms, the level (-6 dB) only after %.0f ms", thalf * 1000, t6 * 1000);
  double tau_a = (t20 - t10) / log(pow(10, 0.5)), tau_b = (t50 - t40) / log(pow(10, 0.5));
  CHECK(tau_b > 1.25 * tau_a, "not one exponential: time constant %.0f ms from -10 to -20 dB, %.0f ms from -40 to -50 dB", tau_a * 1000, tau_b * 1000);
}

static void test_memory(void)
{
  printf("memory: lit longer, lets go slower\n");
  double sr = 48000; int w = 218, n = 48000 * 6; double t[3];
  for (int k = 0; k < 3; k++) {
    fresh(sr); g_mode = 1; g_decay = 0.5f; g_reso = 0; g_cv = 0; g_strike = 1; g_hold_s = k == 1 ? 0.02f : 0.5f;
    render(sr, n, 220, 1.0f, k ? ctl_hold : ctl_strike, 32);
    int ne = envelope(n, w), i0 = k ? (int)(g_hold_s * sr / w) : 0; double ref = k ? env[i0 - 1] : 0;
    if (!k) { for (int i = 0; i < ne; i++) if (env[i] > ref) { ref = env[i]; i0 = i; } }
    t[k] = -1; for (int i = i0; i < ne; i++) if (db(env[i] / ref) < -40) { t[k] = (i - i0) * w / sr; break; }
  }
  CHECK(t[2] > 1.3 * t[0] && t[2] > 1.3 * t[1] && t[0] > 0, "time to -40 dB: bare strike %.0f ms, 20 ms gate %.0f ms, 500 ms gate %.0f ms", t[0] * 1000, t[1] * 1000, t[2] * 1000);
}

static void test_modes(void)
{
  printf("the three modes (220 Hz saw, decay 1.0)\n");
  double sr = 48000, c[3][2], lv[3][2];
  for (int mode = 0; mode < 3; mode++) {
    fresh(sr); g_mode = mode; g_decay = 1.0f; g_reso = 0; g_cv = 0; g_strike = 1;
    render(sr, 48000 * 2, 220, 1.0f, ctl_strike, 32);
    int a = (int)(0.02 * sr), b = (int)(0.60 * sr);
    c[mode][0] = centroid(a, sr); c[mode][1] = centroid(b, sr);
    for (int k = 0; k < 2; k++) { double s = 0; int at = k ? b : a; for (int i = 0; i < FN; i++) s += (double)sig[at + i] * sig[at + i]; lv[mode][k] = db(sqrt(s / FN)); }
    printf("        mode %d: centroid %5.0f -> %5.0f Hz, level %.1f -> %.1f dB (20 ms -> 600 ms)\n", mode, c[mode][0], c[mode][1], lv[mode][0], lv[mode][1]);
  }
  double r_lp = c[0][0] / c[0][1], r_gate = c[2][0] / c[2][1];
  CHECK(r_gate < 1.75 && r_lp > 4 * r_gate, "GATE keeps its brightness (x%.2f), LOWPASS does not (x%.1f)", r_gate, r_lp);
  CHECK(lv[2][0] - lv[2][1] > 15, "GATE is a VCA: the level falls %.0f dB in that time", lv[2][0] - lv[2][1]);
  CHECK(lv[0][0] - lv[0][1] < lv[1][0] - lv[1][1], "LOWPASS loses less level (%.1f dB) than COMBO (%.1f dB)", lv[0][0] - lv[0][1], lv[1][0] - lv[1][1]);
  /* fully open: flat to the top */
  fresh(sr); g_mode = 0; g_cv = 1.0f; g_strike = 0; g_reso = 0;
  render(sr, 48000, 0, 0.5f, ctl_strike, 32);
  for (int i = 0; i < FN / 2; i++) mag[i] = 0;
  for (int at = 24000; at + FN <= 48000; at += FN / 2) spectrum(at, 1);
  double lo = 0, hi = 0; for (int i = 4; i < 24; i++) lo += mag[i]; for (int i = 300; i < 320; i++) hi += mag[i];   /* ~0.6 kHz, ~14.5 kHz */
  CHECK(10 * log10(hi / lo) > -3.0, "LOWPASS open (cv 1): 14.5 kHz is %.1f dB re. 0.6 kHz  (> -3: cutoff > 20 kHz)", 10 * log10(hi / lo));
  /* a mode switch while it sounds does not click */
  fresh(sr); double worst = 0; float last = 0; sph = 0;
  for (int p = 0; p < 48000; p += 32) {
    rp_lpg_in in = { (p / 4800) % 3, 0.35f, 0, 0.5f, 0.2f };
    for (int i = 0; i < 32; i++) sig[p + i] = (float)sin(2 * M_PI * 110.0 * (p + i) / sr);
    rp_lpg_render(0, &in, sig + p, 32);
    for (int i = 0; i < 32; i++) { if (p > 480 && fabs(sig[p + i] - last) > worst) worst = fabs(sig[p + i] - last); last = sig[p + i]; }
  }
  CHECK(worst < 0.03, "switching the mode under a 110 Hz sine: largest sample step %.4f  (a sine at full level steps 0.0144)", worst);
}

static void test_reso(void)
{
  printf("resonance\n");
  double sr = 48000, pk[3], lo[3]; int pb[3];
  for (int k = 0; k < 3; k++) {
    fresh(sr); g_mode = 0; g_decay = 0.5f; g_reso = k * 0.5f; g_cv = 0.4f; g_strike = 0;   /* cutoff = 4104 Hz */
    render(sr, 48000 * 2, 0, 0.1f, ctl_strike, 32);
    for (int i = 0; i < FN / 2; i++) mag[i] = 0;
    for (int at = 24000; at + FN <= 96000; at += FN / 2) spectrum(at, 1);
    pb[k] = 1; for (int i = 2; i < FN / 2; i++) if (mag[i] > mag[pb[k]]) pb[k] = i;
    lo[k] = 0; for (int i = 4; i < 14; i++) lo[k] += mag[i] / 10;
    pk[k] = 0; for (int i = 86; i <= 90; i++) pk[k] += mag[i] / 5;                        /* around 4100 Hz */
  }
  double p0 = 10 * log10(pk[0] / lo[0]), p1 = 10 * log10(pk[1] / lo[1]), p2 = 10 * log10(pk[2] / lo[2]);
  CHECK(p0 < 0 && p1 > p0 + 6 && p2 > p1 + 6, "the peak at the cutoff re. the passband: reso 0 %.1f dB, 0.5 %+.1f dB, 1.0 %+.1f dB", p0, p1, p2);
  CHECK(fabs(pb[2] * sr / FN - 4104) < 4104 * 0.1, "reso 1.0: the loudest bin is at %.0f Hz (cutoff 4104 Hz)", pb[2] * sr / FN);
  static const double srs[3] = { 44100, 48000, 96000 };
  for (int s = 0; s < 3; s++) for (int mode = 0; mode < 3; mode++) {
    fresh(srs[s]); double worst = 0; int bad = 0, n = (int)(srs[s] * 10);
    for (int p = 0; p < n; p += 32) {
      float buf[32]; double t = p / srs[s];
      rp_lpg_in in = { mode, (float)(0.5 + 0.5 * sin(t * 1.7)) * 1.2f, (p % 9600) == 0 ? 1.5f : 0, 0.5f, 1.0f };
      for (int i = 0; i < 32; i++) buf[i] = frand();
      rp_lpg_render(0, &in, buf, 32);
      for (int i = 0; i < 32; i++) { if (!isfinite(buf[i])) bad = 1; else if (fabs(buf[i]) > worst) worst = fabs(buf[i]); }
    }
    CHECK(!bad && worst <= 2.0, "reso 1.0, full-scale white noise, 10 s, %.0f Hz, mode %d: peak %.2f  (bounded, <= 2)", srs[s], mode, worst);
  }
  /* reso 1 does not sing on its own: a strike with no input stays silent, and a ring after a click dies */
  fresh(sr); g_mode = 0; g_decay = 1; g_reso = 1; g_cv = 0.3f; g_strike = 0; double e = 0;
  for (int p = 0; p < 96000; p += 32) { float buf[32] = { 0 }; rp_lpg_in in; ctl_strike(1, sr, &in); if (p == 960) buf[0] = 1; rp_lpg_render(0, &in, buf, 32); if (p >= 96000 - 4800) for (int i = 0; i < 32; i++) e += (double)buf[i] * buf[i]; }
  CHECK(db(sqrt(e / 4800)) < -90, "reso 1.0: 2 s after a click the ring is at %.0f dB  (no self-oscillation)", db(sqrt(e / 4800)));
}

static void test_rates(void)
{
  printf("the same timing at every sample rate\n");
  double a = t60_of(44100, 1, 0.5f, 220), b = t60_of(48000, 1, 0.5f, 220), c = t60_of(96000, 1, 0.5f, 220);
  CHECK(fabs(a / c - 1) < 0.1 && fabs(b / c - 1) < 0.1, "T60 at decay 0.5: 44.1k %.1f ms, 48k %.1f ms, 96k %.1f ms  (within 10 %%)", a * 1000, b * 1000, c * 1000);
  a = t60_of(44100, 1, 0.0f, 220); c = t60_of(96000, 1, 0.0f, 220);
  CHECK(fabs(a - c) < 0.006, "T60 at decay 0.0: 44.1k %.1f ms, 96k %.1f ms  (within one 4.5 ms window)", a * 1000, c * 1000);
  a = t60_of(44100, 0, 1.0f, 220); c = t60_of(96000, 0, 1.0f, 220);
  CHECK(fabs(a / c - 1) < 0.1, "LOWPASS T60 at decay 1.0: 44.1k %.0f ms, 96k %.0f ms", a * 1000, c * 1000);
}

static float keep[3][22400];
static void ctl_steps(int n, double sr, rp_lpg_in *in)    /* everything changes only on multiples of 224 = lcm(7, 32) */
{ int k = n / 2240; in->mode = 1; in->decay = 0.4f; in->reso = 0.6f; in->cv = (k & 1) ? 0.35f : 0.05f; in->strike = (n % 4480) == 0 ? 0.8f : 0; (void)sr; }
static void test_chunks(void)
{
  printf("the chunk size does not matter\n");
  static const int cs[3] = { 1, 7, 32 }; double sr = 48000, peak = 0, d = 0;
  for (int k = 0; k < 3; k++) {       /* a strike alone, nothing ramps: the same to rounding */
    fresh(sr); g_mode = 1; g_decay = 0.5f; g_reso = 0; g_cv = 0; g_strike = 1;
    render(sr, 22400, 220, 1.0f, ctl_strike, cs[k]);
    for (int i = 0; i < 22400; i++) keep[k][i] = sig[i];
  }
  for (int i = 0; i < 22400; i++) { if (fabs(keep[2][i]) > peak) peak = fabs(keep[2][i]); for (int k = 0; k < 2; k++) if (fabs(keep[k][i] - keep[2][i]) > d) d = fabs(keep[k][i] - keep[2][i]); }
  CHECK(d < 1e-4 * peak, "strike only: largest difference between chunks of 1, 7 and 32 = %.2g of the peak", d / peak);
  double e[3] = { 0, 0, 0 }, de = 0;
  for (int k = 0; k < 3; k++) {       /* cv steps + resonance: the smoothing of cv and damping runs per sample, not per chunk */
    fresh(sr);
    render(sr, 22400, 220, 1.0f, ctl_steps, cs[k]);
    for (int i = 0; i < 22400; i++) { keep[k][i] = sig[i]; e[k] += (double)sig[i] * sig[i]; }
  }
  for (int k = 0; k < 2; k++) { double s = 0; for (int i = 0; i < 22400; i++) s += (double)(keep[k][i] - keep[2][i]) * (keep[k][i] - keep[2][i]); if (s / e[2] > de) de = s / e[2]; }
  CHECK(10 * log10(de + 1e-30) < -80, "cv steps + strikes + reso: the difference is %.0f dB under the signal", 10 * log10(de + 1e-30));
}

static void test_torture(void)
{
  printf("torture\n");
  static const double srs[3] = { 44100, 48000, 96000 }; int bad = 0; double worst = 0; long total = 0;
  for (int s = 0; s < 3; s++) {
    fresh(srs[s]);
    for (int it = 0; it < 60000; it++) {
      int t = (int)(rs % RP_TRACKS), c = 1 + (int)((rs >> 8) % 32); float buf[32];
      rp_lpg_in in = { (int)((rs >> 16) % 5) - 1, frand() * 2.5f, (rs & 0x70) == 0 ? frand() * 3 : 0, frand() * 1.5f, frand() * 1.5f };
      if ((it % 5000) == 4999) { in.cv = NAN; in.decay = NAN; in.reso = INFINITY; in.strike = INFINITY; }
      if ((it % 7000) == 6999) rp_lpg_reset(t);
      int kind = (it / 1500) % 4;
      for (int i = 0; i < c; i++) buf[i] = kind == 0 ? frand() : kind == 1 ? (i & 1 ? 1.0f : -1.0f) : kind == 2 ? 0.0f : frand() * 1e-30f;
      (void)frand();
      rp_lpg_render(t, &in, buf, c);
      for (int i = 0; i < c; i++) { if (!isfinite(buf[i])) bad++; else if (fabs(buf[i]) > worst) worst = fabs(buf[i]); }
      float g = rp_lpg_glow(t); if (!(g >= 0 && g <= 1)) bad++;
      total += c;
    }
  }
  CHECK(bad == 0 && worst <= 2.0, "%ld samples of random parameters (out of range, NaN, inf), sizes 1..32, 8 tracks: %d bad, peak %.2f", total, bad, worst);
  /* silence in, tails out: no denormals left behind (they would show as a slow benchmark, here we look at the values) */
  fresh(48000); g_mode = 1; g_decay = 0; g_reso = 0.9f; g_cv = 0; g_strike = 1; int den = 0;
  for (int p = 0; p < 480000; p += 32) { float buf[32] = { 0 }; rp_lpg_in in; ctl_strike(p, 48000, &in); rp_lpg_render(0, &in, buf, 32); for (int i = 0; i < 32; i++) if (buf[i] != 0 && fabs(buf[i]) < 1.2e-38) den++; }
  CHECK(den == 0 && rp_lpg_glow(0) == 0, "10 s of silence after a strike: %d denormal outputs, glow %.3g", den, rp_lpg_glow(0));
  CHECK(rp_lpg_glow(-1) == 0 && rp_lpg_glow(99) == 0, "a track out of range is ignored");
  { float b[4] = { 0 }; rp_lpg_in in = { 1, 1, 1, 0.5f, 0 }; rp_lpg_render(-1, &in, b, 4); rp_lpg_render(8, &in, b, 4); rp_lpg_render(0, &in, b, 0); rp_lpg_reset(-3); }
  /* glow follows the lamp */
  fresh(48000); float b[32] = { 0 }; rp_lpg_in in = { 1, 0, 1.0f, 0.5f, 0 }; float gmax = 0;
  for (int p = 0; p < 480; p += 32) { rp_lpg_render(3, &in, b, 32); in.strike = 0; if (rp_lpg_glow(3) > gmax) gmax = rp_lpg_glow(3); }
  for (int p = 0; p < 48000; p += 32) rp_lpg_render(3, &in, b, 32);
  CHECK(gmax > 0.8f && rp_lpg_glow(3) < 0.02f && rp_lpg_glow(2) == 0, "glow: %.2f just after a strike, %.3f a second later, other tracks dark", gmax, rp_lpg_glow(3));
}

static void bench(void)
{
  printf("benchmark (this build has ASan + UBSan on: see notes/lpg.md for the plain -O2 number)\n");
  fresh(48000); int n = 48000 * 20; double acc = 0; sph = 0;
  for (int i = 0; i < 32 * 1024; i++) sig[i] = saw(110, 48000);
  struct timespec a, b; clock_gettime(CLOCK_MONOTONIC, &a);
  for (int p = 0; p < n; p += 32) {
    float buf[32]; rp_lpg_in in = { 1, 0.1f, (p % 12000) == 0 ? 1.0f : 0, 0.6f, 0.4f };
    for (int i = 0; i < 32; i++) buf[i] = sig[(p + i) & 32767];
    rp_lpg_render((p >> 5) & 7, &in, buf, 32);
    acc += buf[31];
  }
  clock_gettime(CLOCK_MONOTONIC, &b);
  double ns = ((b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec)) / n;
  printf("        %.1f ns per sample per voice = %.2f %% of one core for 8 voices at 48 kHz  (checksum %.3f)\n", ns, ns * 8 * 48000 / 1e9 * 100, acc);
}

/* ---------- MOTM ACID's setting (LOWPASS, RESO 0.70: the measured reference, notes/acid-tuning.md) ---------- */
static float g_cvf;
static void ctl_cvfix(int n, double sr, rp_lpg_in *in)    /* a fixed cv, no strike */
{ in->mode = 0; in->decay = 0.66f; in->reso = 0.70f; in->cv = g_cvf; in->strike = 0; (void)n; (void)sr; }
static double bin1(int at, int n, double f, double sr)   /* Hann single-bin amplitude */
{
  double re = 0, im = 0, ws = 0;
  for (int i = 0; i < n; i++) { double w = 0.5 - 0.5 * cos(2 * M_PI * (i + 0.5) / n), a = 2 * M_PI * f * i / sr; re += w * sig[at + i] * cos(a); im -= w * sig[at + i] * sin(a); ws += w; }
  return 2 * sqrt(re * re + im * im) / ws;
}
static void test_motm(void)
{
  printf("MOTM ACID: LOWPASS at RESO 0.70\n");
  const double sr = 48000;
  /* the resonance: quiet white noise (the feedback saturation stays out of it), the peak over the passband */
  double worst_lo = 1e9, worst_hi = -1e9;
  static const float CV[] = { 0.25f, 0.33f, 0.42f };
  for (int c = 0; c < 3; c++) {
    fresh(sr); g_cvf = CV[c];
    int n = 48000 * 3; render(sr, n, 0, 0.05f, ctl_cvfix, 32);
    for (int f = 0; f < 120; f++) spectrum(24000 + f * 900, f > 0);
    int ip = 2; for (int i = 2; i < FN / 2; i++) if (mag[i] > mag[ip]) ip = i;
    double pass = 0; int np = 0; for (int i = 2; i < ip / 4 && i < FN / 2; i++) { pass += mag[i]; np++; }
    double boost = 10 * log10(mag[ip] / (pass / (np ? np : 1)));
    printf("        cv %.2f: peak at %5.0f Hz, +%.1f dB over the passband\n", CV[c], ip * sr / FN, boost);
    if (boost < worst_lo) worst_lo = boost;
    if (boost > worst_hi) worst_hi = boost;
  }
  CHECK(worst_lo >= 11.0 && worst_hi <= 18.0, "resonant peak +%.1f .. +%.1f dB  (the reference: Q 4.8, +13.5 dB; 11 .. 18)", worst_lo, worst_hi);
  /* never sings by itself: excite, then silence */
  fresh(sr); g_cvf = 0.42f; render(sr, 48000, 0, 0.5f, ctl_cvfix, 32);
  { rp_lpg_in in; ctl_cvfix(0, sr, &in); for (int p = 0; p < 96000; p += 32) { for (int i = 0; i < 32; i++) sig[p + i] = 0; rp_lpg_render(0, &in, sig + p, 32); } }
  double tail = 0; for (int i = 48000; i < 96000; i++) tail = fmax(tail, fabs(sig[i]));
  CHECK(tail < 1e-4, "no self-oscillation: 1 s after the input stops the output peaks at %.1e", tail);
  /* the skirt: the roll-off from 2 to 8 x the cutoff, on a 1/k series (the scorer's measure) */
  fresh(sr); g_cvf = 0.25f; { int n = 48000 * 2; render(sr, n, 50, 0.3f, ctl_cvfix, 32); }
  {
    double fpk = 0, apk = 0; for (int k = 2; k < 200; k++) { double a = bin1(48000, 48000, 50.0 * k, sr) * k; if (a > apk) { apk = a; fpk = 50.0 * k; } }
    double lo = bin1(48000, 48000, 2 * fpk, sr) * (2 * fpk / 50), hi = bin1(48000, 48000, 8 * fpk, sr) * (8 * fpk / 50);
    double slope = 20 * log10(hi / lo) / 2.0;
    CHECK(slope <= -14.5 && slope >= -19.5, "roll-off 2..8 x the cutoff (%.0f Hz): %.1f dB/oct (the reference -16.6; a bare 2-pole -13)", fpk, slope);
  }
  /* loudness does not follow the gate: a 46 Hz saw's fundamental while the cutoff sits 3 .. 7 octaves above it */
  double h1lo = 1e9, h1hi = -1e9;
  for (int c = 0; c < 6; c++) {
    fresh(sr); g_cvf = 0.12f + 0.1f * c;
    render(sr, 48000, 46.25, 0.3f, ctl_cvfix, 32);
    double h = 20 * log10(bin1(24000, 19200, 46.25, sr));
    if (h < h1lo) h1lo = h;
    if (h > h1hi) h1hi = h;
  }
  CHECK(h1hi - h1lo <= 2.0, "the fundamental at cv 0.12 .. 0.62 (cutoff ~0.25 .. 15 kHz) stays within %.2f dB  (the reference +-0.75; <= 2)", h1hi - h1lo);
  /* the release from a gate: the cutoff (through the lamp) falls fast, then ~ -24 oct/s */
  fresh(sr); g_mode = 0; g_decay = 0.66f; g_reso = 0.70f; g_hold_s = 0.15f;
  {
    double x0 = 0, x20 = 0, x120 = 0;
    rp_lpg_in in;
    for (int p = 0; p < 48000; p += 32) {
      ctl_hold(p, sr, &in); in.cv = in.cv > 0 ? 0.3f : 0.0f;      /* ~2 kHz, as the probe in motm.py */
      for (int i = 0; i < 32; i++) sig[p + i] = 0;
      rp_lpg_render(0, &in, sig + p, 32);
      double t = (p + 32) / sr - 0.15;
      float x = rp_lpg_glow(0);
      if (t <= 0) x0 = x;
      if (t <= 0.020) x20 = x;
      if (t <= 0.120) x120 = x;
    }
    /* the lamp -> cutoff law of LOWPASS at RESO 0.70 (rp_lpg.c: 60 kHz x^3 in series with 40 kHz, + 1 kHz x faded out
       below x = 0.08); the glow is the light the LDR sees (both pools) */
#define FC_OF(x) (60000.0 * (x) * (x) * (x) * 40000.0 / (60000.0 * (x) * (x) * (x) + 40000.0) + 1000.0 * (x) * (x) * (x) / ((x) * (x) + 0.0064))
    double o20 = log2(FC_OF(x20) / FC_OF(x0)), o120 = log2(FC_OF(x120) / FC_OF(x0)), rate = (o120 - o20) / 0.1;
    CHECK(o20 <= -1.0 && o20 >= -1.8, "release from 2 kHz: %.2f oct in 20 ms (the reference -1.3; -1.0 .. -1.8)", o20);
    CHECK(rate <= -22 && rate >= -27, "... then %.1f oct/s from 20 to 120 ms (the reference -24.4; -22 .. -27, unchanged by the dark pass)", rate);
  }
}

/* MOTM ACID's gate edge (notes/acid-tuning.md s. 9): a bare gate (the ENV's 4.6 ms ramp from GATE LEVEL to the sweep,
   no strike) must not click more than the struck onset it replaced (a 17 ms ramp + the reduced strike). The measure is
   the energy of the second difference (~ the spectrum above a few kHz) over the first 30 ms, on a 46 Hz sine. */
static double edge_hf(float ramp_s, float strike)
{
  const double sr = 48000; fresh(sr);
  double ph = 0, prev = 0, prev2 = 0, e = 0;
  for (int p = 0; p < 48000; p += 32) {
    float t = (float)(p - 24000) / (float)sr, u = t < 0 ? 0 : (t > ramp_s ? 1 : t / ramp_s);
    rp_lpg_in in = { 0, 0.024f + 0.40f * u, p == 24000 ? strike : 0.0f, 0.66f, 0.70f };
    float b[32];
    for (int i = 0; i < 32; i++) { b[i] = (float)(0.3 * sin(2 * M_PI * ph)); ph += 45.43 / sr; }
    rp_lpg_render(0, &in, b, 32);
    for (int i = 0; i < 32; i++) {
      double d2 = b[i] - 2 * prev + prev2; prev2 = prev; prev = b[i];
      if (p + i >= 24000 && p + i < 24000 + 1440) e += d2 * d2;
    }
  }
  return 10 * log10(e + 1e-30);
}
static void test_motm_edge(void)
{
  printf("MOTM ACID: the bare gate's edge\n");
  double bare = edge_hf(0.0046f, 0.0f), struck = edge_hf(0.017f, 0.005f / 0.017f * 0.8f);
  CHECK(bare <= struck + 1.0, "no added click: HF energy of the edge %.1f dB, the old struck onset %.1f dB", bare, struck);
}

/* ---------- notes/accent.md: the whole parameter space, held to bounds ----------
   A band-limited saw (1/k to 20 kHz, the oscillator's own top) through every mode, RESO 0 .. 1, cv 0.15 .. 1.2 (the
   cutoff from ~1 kHz to past Nyquist), two levels (MOTM's 0.45 and full scale), 32 Hz .. 2 kHz, at 44.1 and 48 kHz.
   f0 sits on an odd FFT bin, so the steady output repeats every N samples and anything the filter folds back lands
   between the harmonic lines. Measured: the energy off the lines (+-4 bins, Blackman-Harris: -92 dB side lobes) re the
   energy on them, 20 Hz .. 20 kHz; and the output's peak and crest factor.
   Bounds and why (the single-rate filter before notes/accent.md -> now):
   - off-line energy <= -60 dB everywhere (-9.5 -> -66 dB; worst: a full-scale 2 kHz saw, RESO 1). The old filter folded
     its loop's products back at up to -9.5 dB, and at -52 dB on MOTM ACID's bright notes, which the owner heard as
     "digital"; the same filter run at 192 kHz measures -78 dB or lower, so -60 leaves only the knee's own
     (analog-like) products of a full-scale input.
   - at MOTM's own level (0.45) and RESO <= 0.85, <= -80 dB (-19.6 -> -89 dB): the reference recording's own floor
     between harmonics is -15 .. -20 dB (tape and codec noise), so -80 is far under anything audible there.
   - peak <= 2 (the module's contract) and crest <= 16 dB (12.2 -> 12.4 dB): a resonant ring is a sine riding on the
     saw; the 2-pole at Q 4.8 adds ~14 dB on one harmonic, and the knee rounds the rest. */
#define AN 16384
static double are[AN], aim[AN];
static float ain[AN];
static void alias_case(double sr, int m, int mode, float reso, float cv, float amp, double *inh, double *pk, double *crest)
{
  /* ain[] holds one N-sample period of the saw at level 1; loop it */
  fresh(sr);
  rp_lpg_in in = { mode, cv, 0.0f, 0.66f, reso };
  int settle = (int)(0.4 * sr), n = settle + AN; float b[32];
  for (int p = 0; p < n; p += 32) {
    for (int i = 0; i < 32; i++) b[i] = amp * ain[(p + i) % AN];
    rp_lpg_render(0, &in, b, 32);
    for (int i = 0; i < 32; i++) if (p + i >= settle && p + i < n) sig[p + i - settle] = b[i];
  }
  double mx = 0, ss = 0;
  for (int i = 0; i < AN; i++) {
    double t = 2 * M_PI * i / AN;
    are[i] = sig[i] * (0.35875 - 0.48829 * cos(t) + 0.14128 * cos(2 * t) - 0.01168 * cos(3 * t)); aim[i] = 0;
    if (fabs(sig[i]) > mx) mx = fabs(sig[i]);
    ss += (double)sig[i] * sig[i];
  }
  fft(are, aim, AN);
  double eh = 0, eo = 0;
  for (int k = 1; k < AN / 2; k++) {
    double f = k * sr / AN; if (f < 20 || f > 20000) continue;
    int d = k % m; if (d > m / 2) d = m - d;
    double p = are[k] * are[k] + aim[k] * aim[k];
    if (d <= 4) eh += p; else eo += p;
  }
  *inh = 10 * log10(eo / (eh + 1e-30) + 1e-30); *pk = mx; *crest = db(mx / sqrt(ss / AN + 1e-30));
}
static void test_alias_sweep(void)
{
  printf("the parameter space (notes/accent.md): aliasing, peak, crest\n");
  static const double SRS[2] = { 44100, 48000 }, F0[4] = { 32, 131, 523, 2000 };
  static const float RESO[5] = { 0, 0.5f, 0.7f, 0.85f, 1 }, CV[6] = { 0.15f, 0.3f, 0.45f, 0.6f, 0.8f, 1.2f }, AMP[2] = { 0.45f, 1 };
  double w_all = -300, w_motm = -300, w_pk = 0, w_cr = 0; char at_all[96] = "", at_motm[96] = "", at_cr[96] = ""; int cases = 0;
  for (int s = 0; s < 2; s++) for (int f = 0; f < 4; f++) {
    const double sr = SRS[s]; int m = (int)(F0[f] * AN / sr + 0.5) | 1; const double f0 = m * sr / AN;
    for (int i = 0; i < AN; i++) ain[i] = 0;
    for (int k = 1; k * f0 < 20000; k++) {
      double a = 2 / M_PI / k;
      for (int i = 0; i < AN; i++) ain[i] += (float)(a * sin(2 * M_PI * (double)((long)k * m * i % AN) / AN));
    }
    for (int mo = 0; mo < 3; mo++) for (int r = 0; r < 5; r++) for (int c = 0; c < 6; c++) for (int a = 0; a < 2; a++) {
      double inh, pk, cr; alias_case(sr, m, mo, RESO[r], CV[c], AMP[a], &inh, &pk, &cr); cases++;
      char where[96]; snprintf(where, sizeof where, "%.1f kHz, mode %d, reso %.2f, cv %.2f, level %.2f, %.0f Hz", sr / 1000, mo, RESO[r], CV[c], AMP[a], f0);
      if (inh > w_all) { w_all = inh; snprintf(at_all, sizeof at_all, "%s", where); }
      if (AMP[a] < 0.5f && RESO[r] <= 0.85f && inh > w_motm) { w_motm = inh; snprintf(at_motm, sizeof at_motm, "%s", where); }
      if (pk > w_pk) w_pk = pk;
      if (cr > w_cr) { w_cr = cr; snprintf(at_cr, sizeof at_cr, "%s", where); }
    }
  }
  CHECK(w_all <= -60, "%d cases: energy between the harmonics <= %.1f dB  (<= -60; worst at %s)", cases, w_all, at_all);
  CHECK(w_motm <= -80, "level 0.45, RESO <= 0.85: <= %.1f dB  (<= -80; worst at %s)", w_motm, at_motm);
  CHECK(w_pk <= 2.0 && w_cr <= 16.0, "peak <= %.2f (<= 2), crest <= %.1f dB (<= 16; worst at %s)", w_pk, w_cr, at_cr);
}

/* a new step velocity moves the sweep amount (cv) at a block edge: the output must glide like a hand on the knob, not
   jump. A 91 Hz saw (F#2, MOTM's bright run) in LOWPASS at RESO 0.70: cv 0.40 -> 0.45 (velocity 71 -> 80 of route 72),
   0.30 -> 0.60 (a large jump) and back down. Measured per cycle: the level, and the energy of the second difference
   (the top end, where a click would show). Bounds: the level never changes by more than 1.5 dB from one cycle to the
   next (the reference's bright run: <= 1.2 dB, notes/accent.md); no cycle during the change has more top-end energy
   than the brighter of the two settled states + 1 dB (a click or a ring-up overshoot would). */
static void test_cv_step(void)
{
  printf("a sweep amount change mid-note\n");
  static const float FROM[4] = { 0.40f, 0.30f, 0.45f, 0.60f }, TO[4] = { 0.45f, 0.60f, 0.40f, 0.30f };
  static const double SRS[2] = { 44100, 48000 };
  double w_lvl = 0, w_hf = -99;
  for (int s = 0; s < 2; s++) for (int c = 0; c < 4; c++) {
    const double sr = SRS[s]; fresh(sr); sph = 0;
    int n = (int)(1.2 * sr), at = (int)(0.5 * sr) / 32 * 32, per = (int)(sr / 91.06 + 0.5);
    for (int p = 0; p < n; p += 32) {
      rp_lpg_in in = { 0, p < at ? FROM[c] : TO[c], 0.0f, 0.66f, 0.70f };
      for (int i = 0; i < 32; i++) sig[p + i] = 0.45f * saw(91.06, sr);
      rp_lpg_render(0, &in, sig + p, 32);
    }
    /* per cycle (aligned so the change sits inside a cycle, not on its edge) */
    double lv[160], hf[160]; int nc = 0;
    for (int p = at - 10 * per - per / 3; p + per < n && nc < 160; p += per, nc++) {
      double e = 0, h = 0;
      for (int i = 0; i < per; i++) { double d2 = sig[p + i] - 2.0 * sig[p + i - 1] + sig[p + i - 2]; e += (double)sig[p + i] * sig[p + i]; h += d2 * d2; }
      lv[nc] = db(sqrt(e / per)); hf[nc] = 10 * log10(h / per + 1e-30);
    }
    double settled = fmax(hf[5], hf[nc - 2]);           /* 5 cycles before the change, and ~0.6 s after it */
    for (int i = 1; i < nc; i++) { if (fabs(lv[i] - lv[i - 1]) > w_lvl) w_lvl = fabs(lv[i] - lv[i - 1]); }
    for (int i = 8; i < 40; i++) if (hf[i] - settled > w_hf) w_hf = hf[i] - settled;
  }
  CHECK(w_lvl <= 1.5 && w_hf <= 1.0, "cv 0.40 <-> 0.45 and 0.30 <-> 0.60, 44.1 / 48 kHz: cycle-to-cycle level %.2f dB (<= 1.5), top end during the change %+.2f dB re the brighter settled state (<= +1)", w_lvl, w_hf);
}

int main(int argc, char **argv)
{
  if (argc > 1) { bench(); return 0; }
  test_closed(); test_attack(); test_t60(); test_bongo(); test_memory(); test_modes(); test_reso(); test_rates(); test_chunks(); test_torture(); test_motm(); test_motm_edge(); test_alias_sweep(); test_cv_step();
  bench();
  if (fails) { printf("FAIL %d check(s)\n", fails); return 1; }
  printf("PASS\n"); return 0;
}
