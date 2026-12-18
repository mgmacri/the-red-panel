/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – native unit tests of rp_osc.c (the harmonic oscillator, mod oscillator, wavefolder, wood body).
 *   sh tests/native/run.sh tests/native/test_osc.c firmware/red-panel/rp_osc.c
 * Tests may use libm / stdio; the module may not. Prints PASS / FAIL lines, exits non-zero on any failure.
 */
#define _GNU_SOURCE   /* M_PI, clock_gettime under -std=c11 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "rp.h"

static int fails;
#define CHECK(cond, ...) do { if (cond) { printf("PASS  "); } else { printf("FAIL  "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

extern float rp_osc_life;   /* rp_osc.c: 0 = no drift / wander, for spectral measurements */
static double SR = 48000.0;
static uint32_t rs = 0xC0FFEE11u;
static double rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (double)(rs >> 8) / 16777216.0; }

static rp_osc_in base(double freq)
{
  rp_osc_in in; memset(&in, 0, sizeof in);
  in.freq = (float)freq; in.tilt = 0.5f; in.sym = 0.5f; in.wood_tone = 0.5f; in.mod_freq = 5.0f;
  return in;
}
static void setup(double sr) { SR = sr; rp_osc_init((float)sr); }

/* render n frames in chunks of `chunk` (0 = random 1..32) */
static void render(int track, const rp_osc_in *in, float *out, int n, int chunk)
{
  for (int i = 0; i < n;) {
    int c = chunk ? chunk : 1 + (int)(rnd() * 32.0); if (c > 32) c = 32; if (c > n - i) c = n - i;
    rp_osc_render(track, in, out + i, c); i += c;
  }
}

/* Hann-windowed single-bin DFT: amplitude of a sine at f, and its phase */
static double bin(const float *x, int n, double f, double *phase)
{
  double re = 0, im = 0, wsum = 0;
  for (int i = 0; i < n; i++) {
    double w = 0.5 - 0.5 * cos(2.0 * M_PI * (i + 0.5) / n), a = 2.0 * M_PI * f * i / SR;
    re += w * x[i] * cos(a); im -= w * x[i] * sin(a); wsum += w;
  }
  if (phase) *phase = atan2(im, re);
  return 2.0 * sqrt(re * re + im * im) / wsum;
}
static double rms(const float *x, int n) { double s = 0; for (int i = 0; i < n; i++) s += (double)x[i] * x[i]; return sqrt(s / n); }
static double peak(const float *x, int n) { double p = 0; for (int i = 0; i < n; i++) if (fabs(x[i]) > p) p = fabs(x[i]); return p; }
static double maxstep(const float *x, int n) { double p = 0; for (int i = 1; i < n; i++) if (fabs(x[i] - x[i - 1]) > p) p = fabs(x[i] - x[i - 1]); return p; }
static double db(double r) { return 20.0 * log10(r + 1e-30); }
static double cents(double f, double ref) { return 1200.0 * log2(f / ref); }

/* frequency from interpolated rising zero crossings (a clean sine) */
static double zc_freq(const float *x, int n)
{
  double first = -1, last = -1; int count = 0;
  for (int i = 1; i < n; i++)
    if (x[i - 1] < 0 && x[i] >= 0) { double t = i - 1 + (double)(-x[i - 1]) / (x[i] - x[i - 1]); if (first < 0) first = t; last = t; count++; }
  return count > 1 ? (count - 1) / (last - first) * SR : 0;
}
/* frequency of the component near f from the phase advance between two windows */
static double phase_freq(const float *x, int n, double f)
{
  int h = n / 2; double p0, p1;
  bin(x, h, f, &p0); bin(x + h, h, f, &p1);
  double adv = 2.0 * M_PI * f * h / SR, d = p1 - p0 - adv;
  d -= 2.0 * M_PI * floor(d / (2.0 * M_PI) + 0.5);
  return f + d * SR / (2.0 * M_PI * h);
}

/* spectrum of 32768 samples (Blackman-Harris): energy-weighted mean frequency, and the share of the energy that sits
   more than 5 bins away from every multiple of f0 (= not a harmonic = aliasing), counted below fmax only */
#define NFFT 32768
static double fre[NFFT], fim[NFFT];
static void spectrum(const float *x)
{
  for (int i = 0; i < NFFT; i++) {
    double t = 2.0 * M_PI * i / NFFT;
    fre[i] = x[i] * (0.35875 - 0.48829 * cos(t) + 0.14128 * cos(2 * t) - 0.01168 * cos(3 * t)); fim[i] = 0;
  }
  for (int i = 1, j = 0; i < NFFT; i++) {
    int b = NFFT >> 1;
    for (; j & b; b >>= 1) j ^= b;
    j ^= b;
    if (i < j) { double t = fre[i]; fre[i] = fre[j]; fre[j] = t; }
  }
  for (int len = 2; len <= NFFT; len <<= 1) {
    double ang = -2.0 * M_PI / len;
    for (int k = 0; k < len / 2; k++) {
      double wr = cos(ang * k), wi = sin(ang * k);
      for (int i = k; i < NFFT; i += len) {
        int b = i + len / 2;
        double xr = fre[b] * wr - fim[b] * wi, xi = fre[b] * wi + fim[b] * wr;
        fre[b] = fre[i] - xr; fim[b] = fim[i] - xi; fre[i] += xr; fim[i] += xi;
      }
    }
  }
  for (int b = 0; b < NFFT / 2; b++) fre[b] = fre[b] * fre[b] + fim[b] * fim[b];
}
static double centroid_hz(const float *x)
{
  spectrum(x);
  double num = 0, den = 0;
  for (int b = 6; b < NFFT / 2; b++) { num += b * SR / NFFT * fre[b]; den += fre[b]; }
  return num / den;
}
static double alias_db(const float *x, double f0, double fmax)
{
  spectrum(x);
  double et = 0, ea = 0;
  for (int b = 6; b < NFFT / 2; b++) {
    double fb = b * SR / NFFT, d = fabs(fb - floor(fb / f0 + 0.5) * f0) * NFFT / SR;
    et += fre[b];
    if (d > 5.0 && fb < fmax) ea += fre[b];
  }
  return 10.0 * log10(ea / et + 1e-14);
}

#define NBUF (96000 * 4)
static float buf[NBUF], buf2[NBUF];

/* ---------------------------------------------------------------------------------------------------------------------- */
static void test_pitch(void)
{
  static const double srs[3] = { 44100, 48000, 96000 }, fs[3] = { 110, 440, 1760 };
  double worst = 0;
  for (int a = 0; a < 3; a++)
    for (int b = 0; b < 3; b++)
      for (int tr = 0; tr < RP_TRACKS; tr += 7) {
        setup(srs[a]);
        rp_osc_in in = base(fs[b]); in.slider[0] = 1;
        int n = (int)(srs[a] * 3);
        render(tr, &in, buf, n, 0);
        double c = cents(zc_freq(buf + 1000, n - 1000), fs[b]);
        if (fabs(c) > fabs(worst)) worst = c;
      }
  CHECK(fabs(worst) < 3.0, "pitch 110/440/1760 Hz at 44.1k/48k/96k, drift included: worst %+.3f cents (< 3)", worst);
  /* the drift exists (tracks are not sterile) but two tracks differ by little */
  setup(48000);
  rp_osc_in in = base(440); in.slider[0] = 1;
  double lo = 1e9, hi = -1e9;
  for (int tr = 0; tr < RP_TRACKS; tr++) {
    render(tr, &in, buf, 48000 * 4, 32);
    for (int k = 0; k < 8; k++) { double c = cents(zc_freq(buf + k * 24000, 24000), 440); if (c < lo) lo = c; if (c > hi) hi = c; }
  }
  CHECK(hi - lo > 0.05 && lo > -2.0 && hi < 2.0, "analogue drift: half-second pitch spans %+.3f .. %+.3f cents over 8 tracks (alive, within +-2)", lo, hi);
}

static void test_purity(void)
{
  setup(48000);
  double worst = -200; int wk = 0;
  for (int h = 0; h < 8; h += 2) {                     /* H1, H3, H5, H7 alone */
    rp_osc_reset(0);
    rp_osc_in in = base(220); in.slider[h] = 1;
    render(0, &in, buf, 48000 * 2, 0);
    double ref = bin(buf + 24000, 48000, 220.0 * (h + 1), 0);
    for (int k = 1; k <= 16; k++) {
      if (k == h + 1) continue;
      double d = db(bin(buf + 24000, 48000, 220.0 * k, 0) / ref);
      if (d > worst) { worst = d; wk = k; }
    }
    if (h == 2) CHECK(ref > 0.8 && ref < 0.95, "only H3 up: amplitude at 3f = %.3f", ref);
  }
  CHECK(worst < -55.0, "single-harmonic purity: every other harmonic 1..16 below %.1f dB (worst at %d f; < -55)", worst, wk);
}

static double centroid_meas(const rp_osc_in *in)
{
  rp_osc_reset(0);
  render(0, in, buf, 48000, 32);
  double num = 0, den = 0;
  for (int k = 1; k <= 8; k++) { double a = bin(buf + 24000, 24000, in->freq * k, 0); num += k * a * a; den += a * a; }
  return num / den;
}
static void test_scan(void)
{
  setup(48000);
  int mono_l = 1, mono_m = 1; double prev_l = 0, prev_m = 0, first = 0, last = 0;
  for (int i = 0; i <= 14; i++) {
    rp_osc_in in = base(220);
    for (int k = 0; k < 8; k++) in.slider[k] = 1;
    in.center = i / 14.0f; in.width = 0.15f; in.mix = 1.0f;
    double cm = centroid_meas(&in);
    const float *L = rp_osc_harm(0);
    double num = 0, den = 0;
    for (int k = 0; k < 8; k++) { num += (k + 1) * L[k]; den += L[k]; if (L[k] < 0 || L[k] > 1) mono_l = 0; }
    double cl = num / den;
    if (i && cl <= prev_l) mono_l = 0;
    if (i && cm <= prev_m) mono_m = 0;
    prev_l = cl; prev_m = cm; if (!i) first = cm; last = cm;
  }
  CHECK(mono_l, "scan centre: centroid of rp_osc_harm() rises monotonically");
  CHECK(mono_m && first < 1.6 && last > 7.4, "scan centre: measured spectral centroid rises monotonically (%.2f -> %.2f harmonics)", first, last);

  /* width 0 on a harmonic = that harmonic alone; mix 0 = the sliders alone; tilt moves the centroid both ways */
  rp_osc_in in = base(220);
  for (int k = 0; k < 8; k++) in.slider[k] = 0.3f;
  in.center = 3.0f / 7.0f; in.width = 0; in.mix = 1;
  rp_osc_reset(0); render(0, &in, buf, 64, 32);
  const float *L = rp_osc_harm(0);
  int alone = L[3] > 0.999f; for (int k = 0; k < 8; k++) if (k != 3 && L[k] > 1e-6f) alone = 0;
  CHECK(alone, "scan width 0, mix 1, centre on H4: H4 alone (%.3f)", L[3]);
  in.mix = 0; rp_osc_reset(0); render(0, &in, buf, 64, 32);
  int same = 1; for (int k = 0; k < 8; k++) if (fabs(L[k] - 0.3f) > 1e-6) same = 0;
  CHECK(same, "scan mix 0: the sliders alone");
  in.mix = 0.5f; in.width = 1.0f; rp_osc_reset(0); render(0, &in, buf, 64, 32);
  same = 1; for (int k = 0; k < 8; k++) if (fabs(L[k] - 0.3f) > 1e-3) same = 0;
  CHECK(same, "scan width 1: the window is flat (sliders x 1)");
  for (int k = 0; k < 8; k++) in.slider[k] = 1;
  in.mix = 0; in.tilt = 0.5f; double c0 = centroid_meas(&in);
  in.tilt = 0.1f; double clo = centroid_meas(&in);
  in.tilt = 0.9f; double chi = centroid_meas(&in);
  CHECK(clo < c0 - 1.0 && chi > c0 + 1.0, "tilt: centroid %.2f (low) < %.2f (flat) < %.2f (high)", clo, c0, chi);
}

static void test_loudness(void)
{
  setup(48000);
  rp_osc_in in = base(110); in.slider[0] = 1;
  rp_osc_reset(0); render(0, &in, buf, 48000, 32);
  double r1 = rms(buf + 4800, 43200), p1 = peak(buf + 4800, 43200);
  for (int k = 0; k < 8; k++) in.slider[k] = 1;
  rp_osc_reset(0); render(0, &in, buf, 48000, 32);
  double r8 = rms(buf + 4800, 43200), p8 = peak(buf + 4800, 43200);
  CHECK(fabs(db(r8 / r1)) < 8.0 && p1 <= 1.0 && p8 <= 1.0, "loudness: 1 harmonic rms %.3f peak %.3f, 8 harmonics rms %.3f peak %.3f (%+.1f dB)", r1, p1, r8, p8, db(r8 / r1));
  /* random slider sets, with fold / wood: nominal peak */
  double pk = 0;
  for (int it = 0; it < 60; it++) {
    rp_osc_in r = base(55.0 * pow(2.0, rnd() * 5));
    for (int k = 0; k < 8; k++) r.slider[k] = rnd() < 0.3 ? 0 : (float)rnd();
    r.fold = (float)rnd(); r.sym = (float)rnd(); r.wood = it & 1 ? (float)rnd() : 0; r.wood_tone = (float)rnd(); r.mix = (float)(rnd() * 0.5);
    rp_osc_reset(1); render(1, &r, buf, 12000, 32);
    double p = peak(buf + 6000, 6000); if (p > pk) pk = p;
  }
  CHECK(pk <= 1.1, "steady-state peak over 60 random sounds (sliders, fold, sym, wood): %.3f (<= 1.1)", pk);
}

/* harmonic richness: how many harmonics are within 40 dB of the strongest one */
static double rich(const float *x, double f0)
{
  static double a[200]; double mx = 0; int n = 0;
  for (int k = 1; k < 200 && k * f0 < SR * 0.45; k++) { a[k] = bin(x, 12000, k * f0, 0); if (a[k] > mx) mx = a[k]; }
  for (int k = 1; k < 200 && k * f0 < SR * 0.45; k++) if (a[k] > mx * 0.01) n++;
  return n;
}
static void test_fold(void)
{
  setup(48000);
  rp_osc_life = 0;                                     /* spectra: without the drift smearing the lines */
  rp_osc_in in = base(110); in.slider[0] = 1;
  double prev = -1, pkmax = 0, rmin = 9, rmax = 0, thd0 = 0; int mono = 1;
  char line[256]; int o = 0;
  for (int i = 0; i <= 4; i++) {
    in.fold = i / 4.0f;
    rp_osc_reset(0); render(0, &in, buf, 48000 * 2, 32);
    const float *x = buf + 48000;
    double c = rich(x, 110), pk = peak(x, NFFT), rm = rms(x, NFFT);
    if (i == 0) { double e = 0; for (int k = 2; k < 40; k++) { double a = bin(x, NFFT, 110.0 * k, 0); e += a * a; } thd0 = db(sqrt(e) / bin(x, NFFT, 110, 0)); }
    if (i > 0 && c <= prev) mono = 0;
    prev = c; if (pk > pkmax) pkmax = pk; if (rm < rmin) rmin = rm; if (rm > rmax) rmax = rm;
    o += snprintf(line + o, sizeof line - (size_t)o, "%.0f ", c);
  }
  CHECK(thd0 < -90.0, "fold 0 is clean: harmonics 2..39 of a sine at %.1f dB", thd0);
  CHECK(mono && prev >= 20, "fold raises the harmonic richness monotonically: a 110 Hz sine has %sharmonics within 40 dB of the strongest at fold 0, 1/4 .. 1", line);
  CHECK(pkmax <= 1.05 && db(rmax / rmin) < 6.0, "fold sweep: peak <= %.3f, rms %.3f .. %.3f (%.1f dB apart)", pkmax, rmin, rmax, db(rmax / rmin));
  /* the same with a rich input: more fold = brighter, level in bounds */
  for (int k = 0; k < 8; k++) in.slider[k] = 1.0f / (k + 1);
  mono = 1; prev = -1; pkmax = 0; o = 0;
  for (int i = 0; i <= 4; i++) {
    in.fold = i / 4.0f;
    rp_osc_reset(0); render(0, &in, buf, 48000 * 2, 32);
    double c = rich(buf + 48000, 110), pk = peak(buf + 48000, NFFT);
    if (i > 0 && c <= prev) mono = 0;
    prev = c; if (pk > pkmax) pkmax = pk;
    o += snprintf(line + o, sizeof line - (size_t)o, "%.0f ", c);
  }
  CHECK(mono && pkmax <= 1.05, "fold on 8 harmonics (1/k): %sharmonics within 40 dB, peak %.3f", line, pkmax);
  /* "More FOLD never sounds duller", between the quarter points too: a 33-point sweep. A symmetric folder fed with a
     sparse spectrum cannot be perfectly monotonic (the harmonics of a folded sine are Bessel-like functions of the
     drive, and so ripple); what is required is that no setting is audibly duller than a lower one: the spectral
     centroid never more than 15 % and the energy above the 8th harmonic never more than 2.5 dB below the best seen at
     any lower setting, and both clearly higher at the end. (The 259 resistor-ratio zigzag this folder replaced fell by
     up to 37 % between two settings, e.g. a sine from 3.2 to 2.4 harmonics between FOLD 0.2 and 0.3.) */
  for (int v = 0; v < 2; v++) {
    in = base(110);
    for (int k = 0; k < 8; k++) in.slider[k] = v ? 1.0f / (k + 1) : (k == 0);
    double cmax = 0, amax = -999, cdrop = 0, adrop = 0, c0 = 0, a0 = 0, c1 = 0, a1 = 0, at_c = 0, at_a = 0;
    for (int i = 0; i <= 32; i++) {
      in.fold = i / 32.0f;
      rp_osc_reset(0); render(0, &in, buf, 36000, 32);
      double num = 0, tot = 0, hi = 0;
      for (int k = 1; k < 200 && k * 110.0 < SR * 0.45; k++) {
        double a = bin(buf + 24000, 12000, 110.0 * k, 0);
        num += k * a * a; tot += a * a; if (k > 8) hi += a * a;
      }
      double c = num / tot, a8 = 10.0 * log10(hi / tot + 1e-15);
      if (c > cmax) cmax = c;
      if (a8 > amax) amax = a8;
      if (1.0 - c / cmax > cdrop) { cdrop = 1.0 - c / cmax; at_c = in.fold; }
      if (amax - a8 > adrop) { adrop = amax - a8; at_a = in.fold; }
      if (i == 0) { c0 = c; a0 = a8; }
      c1 = c; a1 = a8;
    }
    CHECK(cdrop < 0.15 && adrop < 2.5 && c1 > 2.0 * c0 && a1 > a0 + 60.0,
          "fold sweep in 33 steps, %s: centroid %.2f -> %.2f harmonics, never more than %.0f %% below a lower setting "
          "(at %.2f; < 15 %%), energy above H8 %.0f -> %.1f dB, never more than %.1f dB below (at %.2f; < 2.5)",
          v ? "8 harmonics (1/k)" : "sine", c0, c1, 100.0 * cdrop, at_c, a0, a1, adrop, at_a);
  }
  /* symmetry brings even harmonics */
  in = base(110); in.slider[0] = 1;
  in.fold = 0.5f; in.sym = 0.5f; rp_osc_reset(0); render(0, &in, buf, 48000, 32);
  double e0 = bin(buf + 24000, 24000, 220, 0);
  in.sym = 0.9f; rp_osc_reset(0); render(0, &in, buf, 48000, 32);
  double e1 = bin(buf + 24000, 24000, 220, 0);
  CHECK(db(e0) < -60 && db(e1) > -30, "sym: 2nd harmonic %.1f dB centred, %.1f dB offset", db(e0), db(e1));

  /* driven hard at a high pitch: 3 kHz, fold = 1 (at 44.1k the aliases do not land on the harmonics; 48k: 3001 Hz) */
  static const double srs[2] = { 44100, 48000 };
  for (int a = 0; a < 2; a++)
    for (int v = 0; v < 3; v++) {
      setup(srs[a]);
      double f0 = a ? 3001 : 3000;
      in = base(f0); in.fold = 1; in.sym = v == 2 ? 0.85f : 0.5f;
      for (int k = 0; k < 8; k++) in.slider[k] = v ? 1.0f : (k == 0);
      rp_osc_reset(0); render(0, &in, buf, 88200, 32);
      const float *x = buf + 44100;
      double al = alias_db(x, f0, 15000), all = alias_db(x, f0, 1e9), pk = peak(x, NFFT);
      CHECK(pk <= 1.05 && al < -30.0 && all < -18.0, "%.0f Hz fold = 1 at %.0f Hz (%s): peak %.3f, alias energy %.1f dB below 15 kHz (< -30), %.1f dB in all (< -18)",
            f0, srs[a], v == 0 ? "sine" : v == 1 ? "8 harmonics" : "8 harmonics + sym", pk, al, all);
    }
  /* and at an ordinary pitch the full fold is clean where the ear is */
  setup(48000);
  in = base(331); in.fold = 1; for (int k = 0; k < 8; k++) in.slider[k] = 1.0f / (k + 1);
  rp_osc_reset(0); render(0, &in, buf, 96000, 32);
  double al = alias_db(buf + 48000, 331, 15000);
  CHECK(al < -50.0, "331 Hz, 8 harmonics (1/k), fold = 1: alias energy below 15 kHz %.1f dB (< -50)", al);
  /* FM at a high pitch: sidebands that would alias are held back */
  in = base(2003); in.slider[0] = 1; in.slider[1] = 0.5f; in.fm = 0.6f; in.mod_freq = 2 * 2003;
  rp_osc_reset(0); render(0, &in, buf, 96000, 32);
  al = alias_db(buf + 48000, 2003, 1e9);
  CHECK(al < -40.0, "FM (index 2.9, ratio 2) at 2 kHz: alias energy %.1f dB (< -40)", al);
  rp_osc_life = 1;
}

static void test_wood(void)
{
  setup(48000);
  int n = 48000;
  rp_osc_in in = base(110);
  for (int k = 0; k < 8; k++) in.slider[k] = 1.0f / (k + 1);
  in.fold = 0.4f;
  /* A: wood 0; B: wood 0 with another tone; C: wood up for a while, then 0 */
  in.wood = 0; in.wood_tone = 0.2f; rp_osc_reset(2); render(2, &in, buf, n, 32);
  in.wood_tone = 0.9f; rp_osc_reset(2); render(2, &in, buf2, n, 32);
  CHECK(memcmp(buf, buf2, sizeof(float) * (size_t)n) == 0, "wood = 0: bit-identical whatever the wood tone");
  rp_osc_reset(2);
  in.wood = 0.8f; render(2, &in, buf2, n / 2, 32);
  int differs = memcmp(buf, buf2, sizeof(float) * (size_t)(n / 2)) != 0;
  in.wood = 0; render(2, &in, buf2 + n / 2, n / 2, 32);
  int skip = 640;                                      /* the wood amount ramps out over the next segments */
  CHECK(differs && memcmp(buf + n / 2 + skip, buf2 + n / 2 + skip, sizeof(float) * (size_t)(n / 2 - skip)) == 0,
        "wood back to 0: bit-identical to the signal that never saw the wood (13 ms after the turn)");

  /* the body rings on after the oscillator stops, at its own (inharmonic) frequencies */
  static const double ratio[4] = { 1.0, 1.58, 2.76, 5.40 };
  for (int t = 0; t < 3; t++) {
    double tone = t * 0.5, f0 = 90.0 * pow(2.0, tone * 2.96);
    in = base(73); for (int k = 0; k < 8; k++) in.slider[k] = 1; in.fold = 0.6f; in.wood = 1; in.wood_tone = (float)tone;
    rp_osc_reset(0); render(0, &in, buf, 24000, 32);
    for (int k = 0; k < 8; k++) in.slider[k] = 0;
    render(0, &in, buf, 9600, 32);
    const float *tail = buf + 96; int tn = 2400;       /* 2 ms after the stop, 50 ms long */
    double best = 0, bf = 0;
    for (double f = 60; f < 6000; f *= 1.01) { double a = bin(tail, tn, f, 0); if (a > best) { best = a; bf = f; } }
    double near = 1e9; for (int m = 0; m < 4; m++) { double c = fabs(cents(bf, f0 * ratio[m])); if (c < near) near = c; }
    in.wood = 0; rp_osc_reset(1); for (int k = 0; k < 8; k++) in.slider[k] = 1;
    render(1, &in, buf2, 24000, 32);
    for (int k = 0; k < 8; k++) in.slider[k] = 0;
    render(1, &in, buf2, 9600, 32);
    double dry = bin(buf2 + 96, tn, bf, 0), wet = bin(tail, tn, bf, 0);
    CHECK(wet > 1e-3 && dry < wet * 0.1 && near < 120.0, "wood tone %.1f: the body rings on after the oscillator stops, strongest at %.0f Hz (%.4f, without wood %.5f) = a mode of the %.0f Hz body (%.0f cents off)",
          tone, bf, wet, dry, f0, near);
  }

  /* level: wood must not jump the loudness */
  double lo = 99, hi = -99;
  static const double fq[5] = { 55, 110, 220, 440, 1320 };
  for (int a = 0; a < 5; a++)
    for (int t = 0; t <= 4; t++)
      for (int v = 0; v < 2; v++) {
        in = base(fq[a]);
        for (int k = 0; k < 8; k++) in.slider[k] = v ? 1.0f / (k + 1) : (k == 0);
        in.fold = v ? 0.3f : 0; in.wood_tone = t / 4.0f;
        in.wood = 0; rp_osc_reset(0); render(0, &in, buf, 24000, 32); double r0 = rms(buf + 12000, 12000);
        in.wood = 1; rp_osc_reset(0); render(0, &in, buf, 24000, 32); double r1 = rms(buf + 12000, 12000);
        double d = db(r1 / r0); if (d < lo) lo = d; if (d > hi) hi = d;
        if (peak(buf + 12000, 12000) > 1.05) { lo = -99; }
      }
  CHECK(lo > -5.0 && hi < 5.0, "wood 0 -> 1 level change over 5 pitches x 5 tones x 2 sounds: %+.1f .. %+.1f dB (within +-5)", lo, hi);
  /* and it adds even harmonics to a pure sine */
  in = base(220); in.slider[0] = 1; in.wood = 1; in.wood_tone = 0.5f;
  rp_osc_reset(0); render(0, &in, buf, 48000, 32);
  double h2 = db(bin(buf + 24000, 24000, 440, 0) / bin(buf + 24000, 24000, 220, 0));
  CHECK(h2 > -40 && h2 < -6, "wood on a sine: 2nd harmonic at %.1f dB (warm, even)", h2);
}

static void test_fm(void)
{
  setup(48000);
  double worst = 0, side = 0, car_min = 9;
  for (int sh = 0; sh < 4; sh++)
    for (int ix = 1; ix <= 4; ix++) {
      rp_osc_in in = base(440); in.slider[0] = 1;
      in.mod_freq = 440 * 3.5f; in.mod_shape = sh / 3.0f; in.fm = ix * 0.25f;
      rp_osc_reset(0); render(0, &in, buf, 48000 * 3, 0);
      double car = bin(buf + 24000, 96000, 440, 0);
      if (car < 0.01) continue;                        /* a carrier null of this index: nothing to measure */
      if (car < car_min) car_min = car;
      double c = cents(phase_freq(buf + 24000, 96000, 440), 440);
      if (fabs(c) > fabs(worst)) worst = c;
      if (sh == 0 && ix == 2) side = bin(buf + 24000, 96000, 440 + 1540, 0);
    }
  CHECK(fabs(worst) < 3.0, "FM (4 shapes x 4 indices, ratio 3.5): the fundamental stays at 440 Hz, worst %+.3f cents", worst);
  CHECK(side > 0.2, "FM makes sidebands: f + fmod at %.3f", side);
  /* the mod oscillator as a source: runs (and is in range) while FM and AM are both 0 */
  rp_osc_in in = base(220); in.slider[0] = 1; in.mod_freq = 5; in.mod_shape = 0;
  rp_osc_reset(0);
  int zc = 0; double prev = 0, lo = 0, hi = 0;
  for (int i = 0; i < 48000 * 2 / 32; i++) {
    rp_osc_render(0, &in, buf, 32);
    double v = rp_osc_mod_value(0);
    if (prev < 0 && v >= 0) zc++;
    if (v < lo) lo = v;
    if (v > hi) hi = v;
    prev = v;
  }
  CHECK(zc >= 9 && zc <= 11 && lo > -1.001 && lo < -0.98 && hi < 1.001 && hi > 0.98, "mod value: 5 Hz LFO gives %d cycles in 2 s, range %.3f .. %.3f", zc, lo, hi);
  /* all four shapes stay in range at an audio rate too; AM = 1 is a ring modulator (no carrier left) */
  double mmax = 0;
  for (int sh = 0; sh <= 6; sh++) {
    in.mod_freq = 3001.7f; in.mod_shape = sh / 6.0f; in.am = 0.5f;
    for (int i = 0; i < 3000; i++) { rp_osc_render(0, &in, buf, 1 + i % 31); double v = fabs(rp_osc_mod_value(0)); if (v > mmax) mmax = v; }
  }
  CHECK(mmax <= 1.3 && mmax > 0.9, "mod oscillator shapes at 3 kHz: |value| <= %.3f", mmax);
  in = base(1000); in.slider[0] = 1; in.mod_freq = 150; in.am = 1; in.mod_shape = 0;
  rp_osc_reset(0); render(0, &in, buf, 48000, 32);
  double car = bin(buf + 24000, 24000, 1000, 0), sb = bin(buf + 24000, 24000, 1150, 0);
  CHECK(db(car / sb) < -40, "AM = 1: balanced, carrier %.1f dB below the sidebands (%.3f)", -db(car / sb), sb);
}

static rp_osc_in random_in(void)
{
  rp_osc_in in;
  in.freq = (float)(20.0 * pow(2.0, rnd() * 9.5)); in.mod_freq = (float)(0.05 * pow(2.0, rnd() * 18.5));
  for (int k = 0; k < 8; k++) in.slider[k] = (float)rnd();
  in.center = (float)rnd(); in.width = (float)rnd(); in.tilt = (float)rnd(); in.mix = (float)rnd();
  in.fold = (float)rnd(); in.sym = (float)rnd(); in.wood = (float)rnd(); in.wood_tone = (float)rnd();
  in.mod_shape = (float)rnd(); in.fm = (float)rnd(); in.am = (float)rnd();
  if (rnd() < 0.15) { in.fold = (float)(int)(rnd() * 2); in.wood = (float)(int)(rnd() * 2); in.fm = (float)(int)(rnd() * 2); in.am = (float)(int)(rnd() * 2); }
  return in;
}
static void test_torture(void)
{
  static const double srs[2] = { 48000, 44100 };
  for (int a = 0; a < 2; a++) {
    setup(srs[a]);
    long total = (long)(srs[a] * (a ? 4 : 20)), done = 0, bad = 0; double pk = 0;
    float out[32];
    while (done < total) {
      rp_osc_in in = random_in();
      if (rnd() < 0.002) { in.freq = (float)(rnd() < 0.5 ? 1e9 : -5.0); in.fold = 7.0f; in.fm = -3.0f; in.mod_freq = 1e12f; }   /* out of range */
      if (rnd() < 0.001) { in.freq = NAN; in.wood = NAN; in.slider[2] = NAN; in.center = INFINITY; }
      int c = 1 + (int)(rnd() * 32.0); if (c > 32) c = 32;
      int tr = (int)(rnd() * 8) & 7;
      rp_osc_render(tr, &in, out, c);
      for (int i = 0; i < c; i++) { if (!isfinite(out[i])) bad++; else if (fabs(out[i]) > pk) pk = fabs(out[i]); }
      float mv = rp_osc_mod_value(tr); if (!isfinite(mv) || fabsf(mv) > 1.5f) bad++;
      const float *L = rp_osc_harm(tr); for (int k = 0; k < 8; k++) if (!(L[k] >= 0 && L[k] <= 1)) bad++;
      done += c;
    }
    CHECK(bad == 0 && pk <= 1.2, "torture %.0f s at %.0f Hz, random input every chunk of 1..32 (+ NaN / out-of-range input): %ld bad values, peak %.3f (<= 1.2)",
          total / srs[a], srs[a], bad, pk);
  }
}

static void test_jumps(void)
{
  setup(48000);
  double worst[2] = { 0, 0 }, worst_abs[2] = { 0, 0 };
  for (int it = 0; it < 240; it++) {
    rp_osc_in a = random_in(), b = random_in();
    a.freq = b.freq = 110; a.mod_freq = b.mod_freq = 6.0f; a.fm *= 0.3f; b.fm *= 0.3f;
    int folds = it & 1;                                /* half of the pairs leave the folder out */
    if (!folds) a.fold = b.fold = 0;
    if (it % 5 == 0) { b.fold = (float)folds; a.fold = 0; b.wood = 1; a.wood = 0; for (int k = 0; k < 8; k++) { a.slider[k] = 0; b.slider[k] = 1; } }
    /* the yardstick: the largest step of either sound left alone (2 cycles of the mod oscillator) */
    rp_osc_reset(3); render(3, &b, buf, 18000, 32); double mb = maxstep(buf + 2000, 16000);
    rp_osc_reset(3); render(3, &a, buf, 18000, 32); double ma = maxstep(buf + 2000, 16000);
    int chunk = (it >> 1) % 2 ? 1 : 32;                /* the jump lands in one-frame chunks every other time */
    buf2[0] = buf[17999];
    render(3, &b, buf2 + 1, 1024, chunk);
    double mj = maxstep(buf2, 1025), r = mj / ((ma > mb ? ma : mb) + 0.03);
    if (r > worst[folds]) worst[folds] = r;
    if (mj > worst_abs[folds]) worst_abs[folds] = mj;
  }
  CHECK(worst[0] < 1.5, "parameter jumps at 110 Hz, folder out (120 random pairs, 1- and 32-frame chunks, incl. silence -> all up): largest step %.3f, at most %.2f x the steady-state step (< 1.5)",
        worst_abs[0], worst[0]);
  CHECK(worst[1] < 1.5, "parameter jumps at 110 Hz, folder in (120 random pairs, incl. silence -> fold 1): largest step %.3f, at most %.2f x the steady-state step (< 1.5)",
        worst_abs[1], worst[1]);
  /* a pure tone switched on / off and a level jump: the ramp, not a click */
  rp_osc_in in = base(110); in.slider[0] = 1;
  rp_osc_reset(0); render(0, &in, buf, 4800, 32);
  double steady = maxstep(buf, 4800);
  in.slider[0] = 0; buf2[0] = buf[4799]; render(0, &in, buf2 + 1, 200, 1);
  in.slider[0] = 1; render(0, &in, buf2 + 201, 200, 7);
  double mj = maxstep(buf2, 401);
  CHECK(mj < 0.06 && steady < 0.02, "sine on / off: largest step %.4f (steady %.4f)", mj, steady);
  /* frequency: glides within the chunk, the phase never jumps */
  in = base(220); in.slider[0] = 1; rp_osc_reset(0); render(0, &in, buf, 4800, 32);
  in.freq = 880; buf2[0] = buf[4799]; render(0, &in, buf2 + 1, 4800, 32);
  double s880 = maxstep(buf2 + 2400, 2400), sj = maxstep(buf2, 200);
  double f_end = zc_freq(buf2 + 100, 4700);
  CHECK(sj <= s880 * 1.02 && fabs(cents(f_end, 880)) < 3, "frequency jump 220 -> 880 Hz: no step beyond the 880 Hz slope (%.4f <= %.4f), lands on %.2f Hz", sj, s880, f_end);
}

static void test_silence(void)
{
  setup(48000);
  rp_osc_in in = base(110);
  in.fold = 0.7f; in.sym = 0.8f; in.wood = 1; in.fm = 0.5f; in.am = 0.5f; in.mod_freq = 300;
  rp_osc_reset(0); render(0, &in, buf, 4800, 32);
  double never = peak(buf, 4800);
  for (int k = 0; k < 8; k++) in.slider[k] = 1;
  render(0, &in, buf, 48000, 32);
  for (int k = 0; k < 8; k++) in.slider[k] = 0;
  render(0, &in, buf, 48000 * 4, 0);
  long den = 0; const float *t = buf + 48000 * 3;
  for (int i = 0; i < 48000 * 4; i++) if (buf[i] != 0 && fabsf(buf[i]) < 1.2e-38f) den++;
  double tail = peak(t, 48000);
  CHECK(never < 1e-9 && tail < 1e-9 && den == 0, "silence: sliders down -> output %.2e before, %.2e 3 s after a sound, %ld denormal samples", never, tail, den);
  /* and the time to render silence does not explode (denormals inside would show here) */
  in.wood = 1;
  struct timespec t0, t1; float out[32];
  clock_gettime(CLOCK_MONOTONIC, &t0);
  for (int i = 0; i < 20000; i++) rp_osc_render(0, &in, out, 32);
  clock_gettime(CLOCK_MONOTONIC, &t1);
  double ns = ((t1.tv_sec - t0.tv_sec) * 1e9 + (t1.tv_nsec - t0.tv_nsec)) / (20000.0 * 32);
  printf("      (silent voice with wood: %.1f ns / sample in this sanitizer build)\n", ns);
}

static double bench(const rp_osc_in *in, int voices)
{
  float out[32]; struct timespec t0, t1; volatile float sink = 0;
  int chunks = 12000;
  for (int v = 0; v < voices; v++) rp_osc_reset(v);
  clock_gettime(CLOCK_MONOTONIC, &t0);
  for (int i = 0; i < chunks; i++)
    for (int v = 0; v < voices; v++) { rp_osc_in x = *in; x.freq *= 1.0f + 0.07f * v; rp_osc_render(v, &x, out, 32); sink += out[5]; }
  clock_gettime(CLOCK_MONOTONIC, &t1);
  return ((t1.tv_sec - t0.tv_sec) * 1e9 + (t1.tv_nsec - t0.tv_nsec)) / ((double)chunks * 32 * voices);
}
static void test_bench(void)
{
  setup(48000);
  rp_osc_in in = base(220);
  for (int k = 0; k < 8; k++) in.slider[k] = 1.0f / (k + 1);
  double plain = bench(&in, 8);
  in.fold = 0.5f; in.sym = 0.6f; in.wood = 0.5f;
  double typical = bench(&in, 8);
  in.fm = 0.4f; in.am = 0.3f; in.mod_freq = 440; in.mod_shape = 0.8f; in.fold = 1.0f;
  double full = bench(&in, 8);
#if defined(__SANITIZE_ADDRESS__)
  const char *how = "ASan/UBSan build: 2-4x slower than a release build";
#else
  const char *how = "release build";
#endif
  printf("BENCH ns per sample per voice (8 voices, 48 kHz, %s):\n      harmonics only %.1f | + fold + wood %.1f | + FM + AM, fold = 1 %.1f   (budget at 48 kHz, 8 voices = 2604 ns per sample per voice)\n",
         how, plain, typical, full);
}

/* RP_SERIES (notes/acid-tuning.md): harmonics 9.. continue the sliders' series as 1/k, band-limited, and 0 is off */
static void test_series(void)
{
  static const float MOTM[8] = { 1.0f, 0.509f, 0.3925f, 0.2823f, 0.25f, 0.2074f, 0.1993f, 0.1824f };
  setup(48000);
  /* off: not one partial beyond the eighth */
  rp_osc_in in = base(110); for (int k = 0; k < 8; k++) in.slider[k] = MOTM[k];
  rp_osc_reset(0); render(0, &in, buf, 48000 * 2, 0);
  double a1 = bin(buf + 24000, 48000, 110, 0), worst_off = -200;
  for (int k = 9; k <= 40; k++) { double d = db(bin(buf + 24000, 48000, 110.0 * k, 0) / a1); if (d > worst_off) worst_off = d; }
  CHECK(worst_off < -80, "SERIES 0: partials 9..40 at most %.1f dB re H1  (< -80: off is the eight sliders only)", worst_off);
  /* on, at F#1: odd partials continue H7 as 7 / k, even ones H8 as 8 / k */
  const double f0 = 46.25;
  in = base(f0); for (int k = 0; k < 8; k++) in.slider[k] = MOTM[k]; in.series = 1.0f;
  rp_osc_reset(0); render(0, &in, buf, 48000 * 3, 0);
  /* short windows (0.2 s): the analogue pitch drift would smear partial 200 in a long one */
  double a7 = bin(buf + 48000, 9600, f0 * 7, 0), a8 = bin(buf + 48000, 9600, f0 * 8, 0), werr = 0; int wk = 0;
  for (int k = 9; k <= 200; k++) {
    double want = (k & 1) ? a7 * 7.0 / k : a8 * 8.0 / k, d = db(bin(buf + 48000, 9600, f0 * k, 0) / want);
    if (fabs(d) > fabs(werr)) { werr = d; wk = k; }
  }
  CHECK(fabs(werr) < 1.0, "SERIES 1 at F#1: partials 9..200 follow 1/k from H7 / H8 within %.2f dB (worst at %d; < 1)", werr, wk);
  /* TILT darker takes the extension down with it */
  in.tilt = 0.25f; rp_osc_reset(0); render(0, &in, buf, 48000 * 2, 0);
  double b7 = bin(buf + 24000, 48000, f0 * 7, 0), b21 = bin(buf + 24000, 48000, f0 * 21, 0);
  CHECK(db(b21 / b7) < db(7.0 / 21.0) - 3.0, "TILT 0.25 darkens the extension too: H21 re H7 %.1f dB  (< %.1f)", db(b21 / b7), db(7.0 / 21.0) - 3.0);
  /* band-limited: nothing between the partials (aliases) and nothing above 0.47 fs, low to high notes, glide included */
  double worst_al = -200, worst_top = -200, wf = 0;
  static const double FS[] = { 233, 520, 1100, 1700, 2400, 3300, 4700, 7000 };   /* the notes whose series can reach fs / 2 */
  for (int i = 0; i < 8; i++) {
    in = base(FS[i]); for (int k = 0; k < 8; k++) in.slider[k] = MOTM[k]; in.series = 1.0f;
    rp_osc_reset(0); render(0, &in, buf, NFFT + 24000, 0);
    double al = alias_db(buf + 24000, FS[i], 24000);
    double et = 0, eh = 0; for (int b = 6; b < NFFT / 2; b++) { et += fre[b]; if (b * SR / NFFT > 0.47 * SR) eh += fre[b]; }
    double top = 10 * log10(eh / et + 1e-14);
    if (al > worst_al) { worst_al = al; wf = FS[i]; }
    if (top > worst_top) worst_top = top;
  }
  CHECK(worst_al < -80, "SERIES 1, 233 Hz .. 7 kHz: energy off the harmonic lines %.1f dB (worst at %.0f Hz; < -80)", worst_al, wf);
  CHECK(worst_top < -80, "SERIES 1: energy above 0.47 fs %.1f dB  (< -80)", worst_top);
  /* loudness: random sliders and tilt with the series on stay inside the eight sliders' own peak bound */
  double pk = 0;
  for (int r = 0; r < 40; r++) {
    in = base(30.0 + 400.0 * rnd()); for (int k = 0; k < 8; k++) in.slider[k] = (float)rnd(); in.tilt = (float)rnd(); in.series = 1.0f;
    if (r < 4) for (int k = 0; k < 8; k++) in.slider[k] = 1.0f;
    rp_osc_reset(0); render(0, &in, buf, 24000, 0);
    double q = peak(buf + 12000, 12000); if (q > pk) pk = q;
  }
  CHECK(pk <= 1.1, "SERIES 1, 40 random sounds (4 with every slider up): steady-state peak %.3f  (<= 1.1)", pk);
  /* a glide through the table levels: no step in the output bigger than the waveform's own */
  in = base(40); for (int k = 0; k < 8; k++) in.slider[k] = MOTM[k]; in.series = 1.0f;
  rp_osc_reset(0); double ms = 0, ref_ms = 0;
  for (int i = 0; i < 96000; i += 32) {
    in.freq = (float)(40.0 * pow(2.0, 6.0 * i / 96000.0)); rp_osc_render(0, &in, buf + i, 32);
  }
  ms = maxstep(buf + 1000, 95000);
  in.freq = 2560; rp_osc_reset(0); render(0, &in, buf2, 9600, 32); ref_ms = maxstep(buf2 + 4800, 4800);
  CHECK(peak(buf, 96000) < 1.0 && ms < 1.5 * ref_ms + 0.05, "SERIES 1, a 6-octave glide: peak %.2f, largest step %.3f (static at the top %.3f)", peak(buf, 96000), ms, ref_ms);
}

/* notes/accent.md: every note's series reaches as high as its neighbours'. With whole-octave tables the top partial of
   F#1 / F#2 stopped at 11.6 kHz (0.24 fs) while C2 / C3 went on to 16.5 kHz, so with the gate open the notes of one
   line had different top ends ("two synths"). The half-octave tables guarantee a top of at least 0.40 fs / sqrt 2 =
   0.283 fs. The series continues H7 as 7 / k and H8 as 8 / k: the top is the highest partial still within 6 dB of
   that. Every semitone 30 Hz .. 2 kHz at both phone rates; then the cubic's error lines at the lowest notes. */
static double hamp(double f)   /* power of the line at f in fre[] (Blackman-Harris, +-3 bins) */
{
  int c = (int)(f * NFFT / SR + 0.5); double s = 0;
  for (int b = c - 3; b <= c + 3; b++) if (b > 0 && b < NFFT / 2) s += fre[b];
  return s;
}
static void test_series_top(void)
{
  float life = rp_osc_life; rp_osc_life = 0.0f;           /* no drift: partial 500 must stay inside its 3 bins */
  static const double SRS[2] = { 44100, 48000 };
  double worst_top = 1, wf = 0, wsr = 0, worst_al = -200, wfa = 0;
  for (int s = 0; s < 2; s++) {
    setup(SRS[s]);
    for (int m = 0; m <= 72; m++) {
      double f0 = 30.0 * pow(2.0, m / 12.0); if (f0 > 2000) break;
      int want = (int)(0.28 * SR / f0); if (want < 9) continue;   /* the eight sliders alone reach that high */
      rp_osc_in in = base(f0); for (int k = 0; k < 8; k++) in.slider[k] = 1.0f / (k + 1); in.series = 1.0f;
      rp_osc_reset(0); render(0, &in, buf, NFFT + 12000, 0);
      spectrum(buf + 12000);
      double h7 = hamp(7 * f0) * 49, h8 = hamp(8 * f0) * 64; int top = 8;     /* the series goes on as 7 / k, 8 / k */
      for (int k = 9; k * f0 < 0.5 * SR; k++) if (10 * log10(hamp(k * f0) * k * k / ((k & 1) ? h7 : h8)) > -6.0) top = k; else break;
      double r = top * f0 / SR;
      if (r < worst_top) { worst_top = r; wf = f0; wsr = SR; }
    }
  }
  CHECK(worst_top >= 0.28, "SERIES 1, every semitone 30 Hz .. 2 kHz at 44.1 / 48 kHz: the top partial reaches >= %.3f fs (worst %.0f Hz at %.0f Hz; >= 0.28)", worst_top, wf, wsr);
  setup(48000);
  static const double LOW[] = { 30, 33, 36.7, 41.2, 46.25 };
  for (int i = 0; i < 5; i++) {
    rp_osc_in in = base(LOW[i]); for (int k = 0; k < 8; k++) in.slider[k] = 1.0f / (k + 1); in.series = 1.0f;
    rp_osc_reset(0); render(0, &in, buf, NFFT + 12000, 0);
    double al = alias_db(buf + 12000, LOW[i], 24000); if (al > worst_al) { worst_al = al; wfa = LOW[i]; }
  }
  CHECK(worst_al < -80, "SERIES 1, 30 .. 46 Hz (500 partials in the table): energy off the harmonic lines %.1f dB (worst at %.1f Hz; < -80)", worst_al, wfa);
  rp_osc_life = life;
}

int main(int argc, char **argv)
{
  if (argc > 1 && !strcmp(argv[1], "bench")) { test_bench(); return 0; }
  test_pitch();
  test_purity();
  test_scan();
  test_loudness();
  test_fold();
  test_wood();
  test_fm();
  test_jumps();
  test_torture();
  test_silence();
  test_series();
  test_series_top();
  test_bench();
  printf(fails ? "\nFAIL (%d)\n" : "\nPASS (all)\n", fails);
  return fails ? 1 : 0;
}
