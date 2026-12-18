/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_osc.c: the harmonic oscillator, the modulation oscillator, the wavefolder and the wood body.
 *
 * WHAT IT MODELS (one independent instance per track; inspirations: Verbos Harmonic Oscillator, Buchla 148 / 208 / 259)
 *
 *   mod osc ──┬─ FM (phase modulation by the INTEGRAL of the mod wave = true through-zero linear FM, drift-free)
 *             └─ AM (balanced / ring modulation crossfade)
 *   8 phase-locked sine harmonics from ONE master phase ── AM ── wavefolder ── DC block ── wood body ── safety clip
 *
 * HOW
 *   Sine      A 4096-point table built at init from a Taylor series in double (no libm), linearly interpolated
 *             (error ~3e-7). vd_sin is a parabola and would put -60 dB of harmonics on every partial.
 *   Additive  The eight partials are NOT eight oscillators: sum a_k sin(k th) is evaluated with Clenshaw's recurrence
 *             from one sin and one cos lookup (b_k = a_k + 2 cos(th) b_k+1 - b_k+2, sum = b_1 sin(th)). That is
 *             ~3 flops per harmonic and the partials cannot drift apart, whatever FM does to the master phase.
 *             Partials fade out between 0.40 and 0.47 fs (FM sidebands counted in by Carson's rule), so nothing aliases or clicks.
 *   Scan      A cos^2 window of half-width 1..8 harmonics on `center`, a 6 dB / harmonic tilt, and `mix` going
 *             sliders -> sliders x window -> window.
 *   Loudness  Amplitudes are divided by max(1, 0.6 sum + 0.4 rss): a compromise between peak and power normalising
 *             found numerically – the peak stays <= ~1 for any slider set and 8 partials are ~6 dB below one in
 *             RMS (and a lot brighter, so about as loud).
 *   FM        The phase offset is index x Q(phi), Q = the analytic integral of the mod wave (sine -> -cos,
 *             triangle -> parabolic sine, saw -> parabola, square -> triangle). A real integrator would drift; this
 *             cannot, has no DC, and leaves the pitch exactly where it was at any index. All partials move together
 *             (harmonic k gets k x the offset) as when the core of an analogue harmonic oscillator is modulated.
 *   Folder    259-style: the direct path plus folding cells, i.e. a piecewise-linear transfer curve g(v), v = drive x
 *             input + offset. g is v up to |v| = 1, then a trapezoid: flat shoulders of width 1.5 at +-1 joined by
 *             slopes of 2 (period 5). It is NOT the 259's resistor-ratio zigzag, whose folds grow taller one after the
 *             other: there a tone gets duller every time its peak crosses a new fold (a sine's spectral centroid fell
 *             from 3.2 to 2.4 harmonics between FOLD 0.2 and 0.3, and so on four times over the knob). Equal shoulders
 *             make "more FOLD never duller" hold to within ~0.5 harmonic (notes/osc.md). Only the NONLINEAR part
 *             N = g - v (zero below the threshold) is antialiased: the oscillator is evaluated a second time half a
 *             sample earlier, N runs at 2x with first-order antiderivative antialiasing (closed form, periodic; in
 *             double: the difference of antiderivatives cancels badly in float) and an 11-tap half-band brings it
 *             back. The direct path gets the matching 3.25-sample delay (2 + a Thiran allpass), so FOLD = 0 is clean;
 *             once folding, the direct path goes through the same 2-point means and half-band, so that the two cancel
 *             exactly on the shoulders. The drive is held back where the folded spectrum would not fit under ~0.5 fs
 *             (a very high note cannot have "many folds" below Nyquist). The output is divided by the exact peak of
 *             the transfer curve over the input range (+ 30 % headroom once folding).
 *   Wood      Four modal resonators with bar / box ratios (1 : 1.58 : 2.76 : 5.40), a fixed "body" like a marimba
 *             bar over its box, tuned by WOOD TONE from a 90 Hz log to a 700 Hz block, plus an asymmetric soft
 *             saturation (softer on the positive side -> even harmonics). `wood` crossfades it in; at 0 the stage
 *             is skipped and the signal is bit-identical.
 *   Series    (RP_SERIES, appended; 0 = off and bit-identical.) Harmonics 9..N continue the series the sliders define:
 *             the odd ones from H7's amplitude, the even ones from H8's, each falling as 1/k (a sawtooth's law: with the
 *             sliders on 1/k the whole tone is one 1/k series). Still a sum of sines: shared tables of one period each,
 *             sum_k sin(k th) / k over odd / even k in 9..N_l, built at init for N_l = 16 * 2^((l-1)/2) = 11, 16, 23, 32,
 *             45 .. 362, 512 (nested: each holds the last plus the next HALF octave of partials), read at the master phase with
 *             a 4-point cubic. The voice reads the largest set whose top partial stays below 0.40 fs and fades in the
 *             next one between 0.47 and 0.40 fs (the same band-limit as the eight), so nothing reaches Nyquist and a glide
 *             crossfades. Half-octave sets keep the top of the series at 0.28 .. 0.47 fs for every pitch (13.6 .. 22.6 kHz
 *             at 48 kHz); octave sets let it fall to 0.20 fs, so F#1 and F#2 stopped at 11.6 kHz while C2 and C3 went to
 *             16.5 kHz: a bright gate made neighbouring notes sound like two instruments (notes/accent.md). TILT continues too
 *             (darker: the extension is taken down by the tilt step of four more harmonics; brighter: it keeps 1/k).
 *   Life      Per track, from its own deterministic PRNG: a pitch drift of at most +-1.5 cents and harmonic levels
 *             that sag by at most 0.5 dB, both wandering with a ~0.6 s time constant.
 *
 * CONTROL RATE. The input is latched every SEG = 32 samples of the voice's own clock, NOT per chunk (the sequencer may
 * cut a chunk down to one frame exactly where parameter locks jump). Every gain (8 harmonic levels incl. the loudness
 * normalisation, FM index, AM, the 4 mod shape weights, fold drive, offset, the folder's make-up gain, wood amount) runs
 * a per-sample linear ramp over those 32 samples to the segment's end value, which goes half of the way to the target,
 * or less while the folder is in: there the parameters may move the folder's input by at most FOLD_SLEW units per
 * second (silence -> full fold takes ~8 ms). The folder's make-up gain is not ramped towards its own target but follows
 * the drive and offset in force. All per-segment maths (levels, window, tilt, fades, folder peak, body coefficients)
 * happens at the latch; the per-sample loops only add and multiply. The frequency alone follows the caller's chunk:
 * it glides to `in->freq` within the call, linear in the phase increment.
 */
#include "rp.h"

/* ---- the sine table ------------------------------------------------------------------------------------------------ */
#define TBL_N     4096
#define TBL_SHIFT 20                                   /* 32 - 12 */
#define TBL_FRAC  (1.0f / 1048576.0f)
static float tbl[TBL_N + TBL_N / 4 + 2];               /* 5/4 turns: cos = the same table a quarter on, no wrap needed */

static inline float tsin(uint32_t ph)
{
  uint32_t i = ph >> TBL_SHIFT;
  float f = (float)(ph & 0xFFFFFu) * TBL_FRAC, a = tbl[i];
  return a + (tbl[i + 1] - a) * f;
}
static inline float tcos(uint32_t ph)
{
  uint32_t i = (ph >> TBL_SHIFT) + TBL_N / 4;
  float f = (float)(ph & 0xFFFFFu) * TBL_FRAC, a = tbl[i];
  return a + (tbl[i + 1] - a) * f;
}
static inline uint32_t turns_u32(float t)              /* 0 <= t < 1 turns -> 32-bit phase */
{
  if (!(t > 0.0f)) return 0;
  if (t > 0.99999f) t = 0.99999f;
  return (uint32_t)(t * 4294967296.0f);
}

static double taylor_sin(double x)                     /* 0 .. pi/2, error < 1e-13 */
{
  double x2 = x * x, term = x, sum = x;
  for (int n = 1; n <= 11; n++) { term *= -x2 / (double)((2 * n) * (2 * n + 1)); sum += term; }
  return sum;
}

/* ---- constants ----------------------------------------------------------------------------------------------------- */
#define SEG        RP_MAX_CHUNK /* the control period: latch + ramp length, in samples */
#define NYQ_LO     0.40f       /* a partial starts fading here (x fs) ... */
#define NYQ_HI     0.47f       /* ... and is gone here */
#define NORM_SUM   0.6f        /* loudness: divide by max(1, NORM_SUM * sum + (1 - NORM_SUM) * rss) */
#define OUT_LEVEL  0.9f        /* one full harmonic peaks here; the worst slider set then peaks at ~1.08 */
#define FM_MAX     8.0f        /* FM index (peak deviation / mod frequency) at fm = 1; the knob is squared */
#define DRIFT_MAX  0.00087f    /* 1.5 cents */
#define WANDER_MAX 0.06f       /* a harmonic sags by up to 0.5 dB */
#define FOLD_D0    0.9f        /* folder drive at fold = 0: the hottest slider set (1.08) stays under the first threshold */
#define FOLD_DMAX  12.0f       /* fold = 1: a full-level sine crosses ~9 corners per quarter cycle (see notes/osc.md) */
#define FOLD_P     1.5f        /* the folder's shoulders: width of the flat top at +-1, in units of the input */
#define FOLD_S     2.0f        /* the slope between two shoulders (the linear zone has slope 1) */
#define FOLD_H     (FOLD_P + 2.0f / FOLD_S)   /* half a period of the folds beyond the linear zone: 2.5 */
#define FOLD_HEAD  0.30f       /* once driven, the shoulders sit at 1 / (1 + FOLD_HEAD) = 0.77 of full scale */
#define FOLD_SYM   0.35f       /* offset per unit of extra drive at full SYM */
#define FOLD_SLEW  2000.0f     /* parameter changes may move the folder's input by at most this many units per second */
#define FOLD_BW    0.5f        /* the folded spectrum (Carson-style estimate) may reach this x fs, see fold_limit() */
#define LIN_AP     (-0.11111111f) /* first-order Thiran allpass, 1.25 samples: (1 - 1.25) / (1 + 1.25) */
#define HB1        0.305638f   /* half-band decimator, taps at +-1, +-3, +-5 (centre 0.5): -30 dB from 0.66 fs up */
#define HB3        (-0.075665f)
#define HB5        0.020027f
#define WOOD_F_LO  90.0f
#define WOOD_OCT   2.96f       /* 90 Hz .. 700 Hz */
#define WOOD_DRIVE 1.6f
#define WOOD_DRY   0.55f       /* how much of the direct signal excites the saturator beside the body */
#define WOOD_COMP  1.15f       /* make-up so that WOOD does not move the level (measured, see notes/osc.md) */
#define NMODE      4
static const float MODE_RATIO[NMODE] = { 1.0f, 1.58f, 2.76f, 5.40f };   /* box plate mode + free bar partials */
static const float MODE_Q[NMODE]     = { 16.0f, 20.0f, 14.0f, 10.0f };  /* wood is lossy, the more the higher */
static const float MODE_GAIN[NMODE]  = { 1.4f, 0.9f, 1.0f, 0.7f };
/* the series extension (RP_SERIES): XT_LV nested tables of XT_N samples, odd / even partials 9 .. XT_TOP[level], half an
   octave apart (11, 16, 23 .. 512 = 16 * 2^((l-1)/2), rounded): the top of the series never sits more than half an
   octave under the fade */
#define XT_N       4096      /* not 2048: the 362 / 512-partial sets get >= 8 samples per cycle, so the cubic's error
                                lines stay under -80 dB below 40 Hz (2048: -65 dB at 30 Hz, notes/accent.md) */
#define XT_SHIFT   20                                  /* 32 - 12 */
#define XT_LV      12
static const int XT_TOP[XT_LV] = { 11, 16, 23, 32, 45, 64, 91, 128, 181, 256, 362, 512 };
#define XT_K0      9                                   /* the first partial beyond the sliders */
#define XT_PK      2.0f      /* the extension's share of the loudness normaliser: every slider up peaks ~1.05 (test_osc) */
static float xt[XT_LV][2][XT_N + 3];                   /* [level][0 odd, 1 even][1 + i]: one period, wrapped by one / two samples */
static float xt_s2[XT_LV][2];                          /* sum 1/k^2 of each table (its power) */


/* ---- state --------------------------------------------------------------------------------------------------------- */
/* everything that ramps: value in force, target, step per sample */
enum { R_A, R_PMI = R_A + RP_HARM, R_AM, R_MW, R_DRIVE = R_MW + 4, R_OFF, R_FG, R_WOOD, R_X, R_N = R_X + 2 * XT_LV };

typedef struct {
  uint32_t ph, inc;                      /* the master phase and its increment (2^32 = one turn) */
  uint32_t mph, minc;                    /* the modulation oscillator */
  float cur[R_N], tgt[R_N], end[R_N], step[R_N];   /* in force, where the knobs are, where this segment's ramp ends */
  int32_t rem;                           /* samples left in the running segment, 0 = latch */
  uint8_t fresh;                         /* 1 = snap every ramp at the next latch */
  uint8_t mod_on, am_on, fold_on, wood_on, top;   /* what this segment needs; top = highest sounding harmonic + 1 */
  uint16_t xt_on;                        /* bit l: series table level l sounds in this segment */
  float mod_last, pm_last;               /* the mod oscillator's last sample and last phase offset (turns) */
  double fx1, fF1;                       /* ADAA: the last folder input and its antiderivative */
  float fnh[5], fnf[3], fdl[3], fdo[3];  /* half-band history (half / full samples), the linear path's and the offset's delay */
  float fap;                             /* the linear path's fractional delay (allpass output) */
  int32_t fquiet;                        /* frames since the cells last put out anything */
  float pk_drive, pk_off, pk_fg;         /* cache: pk_fg = 1 / peak of the folder at this drive / offset */
  float dc_x1, dc_y1;
  float tone_s, tone_c;                  /* smoothed wood tone, the tone the coefficients are for */
  float bx1, bx2, by1[NMODE], by2[NMODE], bb0[NMODE], ba1[NMODE], ba2[NMODE];
  float wdc_x1, wdc_y1;
  uint32_t rng;
  float life[RP_HARM + 1], life_t[RP_HARM + 1];   /* [0..7] harmonic sag 0..1, [8] pitch drift -1..1 */
  int32_t life_n[RP_HARM + 1];
} osc_t;

static osc_t  osc[RP_TRACKS];
static float  harm[RP_TRACKS][RP_HARM];
static float  sr_, inv_sr, dc_r;

/* The amount of analogue life, 1 = as designed. Not in rp.h: the unit tests set it to 0 to measure spectra without the
   drift smearing the lines (declare it `extern float rp_osc_life;`). The audio flow reads it at each latch. */
float rp_osc_life = 1.0f;

static inline float fin(float v, float lo, float hi) { return !(v >= lo) ? lo : (v > hi ? hi : v); }   /* NaN -> lo */
static inline float rnd01(uint32_t *s)
{
  uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; *s = x;
  return (float)(x >> 8) * (1.0f / 16777216.0f);
}
static inline float flush(float v) { return (v < 1e-15f && v > -1e-15f) ? 0.0f : v; }

/* ---- init / reset -------------------------------------------------------------------------------------------------- */
void rp_osc_reset(int track)
{
  if (track < 0 || track >= RP_TRACKS) return;
  osc_t *s = &osc[track];
  memset(s, 0, sizeof *s);
  s->fresh = 1; s->tone_c = -1.0f; s->fquiet = 1000;
  s->cur[R_MW] = s->tgt[R_MW] = s->end[R_MW] = 1.0f;
  s->cur[R_DRIVE] = s->tgt[R_DRIVE] = s->end[R_DRIVE] = s->pk_drive = FOLD_D0;
  s->cur[R_FG] = s->tgt[R_FG] = s->end[R_FG] = s->pk_fg = 1.0f / FOLD_D0;
  s->rng = (0x9E3779B9u * (uint32_t)(track + 1)) ^ 0x5bd1e995u;
  for (int i = 0; i <= RP_HARM; i++) {                 /* start somewhere in the wander, each track somewhere else */
    float r = rnd01(&s->rng);
    s->life[i] = s->life_t[i] = i < RP_HARM ? r : 2.0f * r - 1.0f;
    s->life_n[i] = (int32_t)((0.2f + rnd01(&s->rng)) * sr_);
  }
  for (int k = 0; k < RP_HARM; k++) harm[track][k] = 0.0f;
}

void rp_osc_init(float sr)
{
  if (!(sr >= 8000.0f)) sr = 48000.0f;
  sr_ = sr; inv_sr = 1.0f / sr;
  dc_r = 1.0f - 6.2831853f * 8.0f / sr;                /* DC blocker corner ~8 Hz */

  const double half_pi = 1.5707963267948966;
  for (int i = 0; i < TBL_N + TBL_N / 4 + 2; i++) {
    int q = i & (TBL_N - 1), quad = q / (TBL_N / 4), r = q & (TBL_N / 4 - 1);
    double x = (double)r * (half_pi / (double)(TBL_N / 4));
    double v = (quad & 1) ? taylor_sin(half_pi - x) : taylor_sin(x);
    tbl[i] = (float)(quad >= 2 ? -v : v);
  }

  /* the series tables: nested, so each level is the last one plus the next octave of partials (exact sines from tbl) */
  {
    int k = XT_K0;
    for (int l = 0; l < XT_LV; l++) {
      for (int par = 0; par < 2; par++) {
        for (int i = 0; i < XT_N; i++) xt[l][par][1 + i] = l ? xt[l - 1][par][1 + i] : 0.0f;
        xt_s2[l][par] = l ? xt_s2[l - 1][par] : 0.0f;
      }
      for (; k <= XT_TOP[l]; k++) {
        const int par = (k & 1) ? 0 : 1;
        const float a = 1.0f / (float)k;
        float *t = xt[l][par] + 1;
        for (int i = 0; i < XT_N; i++) t[i] += a * tbl[((uint32_t)k * (uint32_t)i * (TBL_N / XT_N)) & (TBL_N - 1)];
        xt_s2[l][par] += a * a;
      }
      for (int par = 0; par < 2; par++) {
        float *t = xt[l][par];
        t[0] = t[XT_N]; t[XT_N + 1] = t[1]; t[XT_N + 2] = t[2];
      }
    }
  }

  for (int t = 0; t < RP_TRACKS; t++) rp_osc_reset(t);
}

float rp_osc_mod_value(int track) { return (track < 0 || track >= RP_TRACKS) ? 0.0f : osc[track].mod_last; }
const float *rp_osc_harm(int track) { return harm[(track < 0 || track >= RP_TRACKS) ? 0 : track]; }

/* ---- the modulation oscillator ------------------------------------------------------------------------------------- */
static inline float blep(float t, float dt)
{
  if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
  if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
  return 0.0f;
}

/* m = the wave (-1..1, saw and square band-limited), q = its integral over the phase (zero mean), which is the phase
   offset of the principal per unit of FM index, in turns. Only the shapes with a weight are computed. */
static inline void mod_sample(uint32_t mph, float dt, const float *w, float *m, float *q)
{
  float p = (float)(mph >> 8) * (1.0f / 16777216.0f), mm = 0.0f, qq = 0.0f;
  if (w[0] != 0.0f) { mm += w[0] * tsin(mph); qq -= w[0] * 0.15915494f * tcos(mph); }
  if (w[1] != 0.0f) {
    float tri = p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
    float y = p - 0.25f; if (y >= 0.5f) y -= 1.0f;
    mm += w[1] * tri; qq += w[1] * (y - 2.0f * y * vd_absf(y));
  }
  if (w[2] != 0.0f) { mm += w[2] * (2.0f * p - 1.0f - blep(p, dt)); qq += w[2] * (p * p - p + 0.16666667f); }
  if (w[3] != 0.0f) {
    float p2 = p + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;
    mm += w[3] * ((p < 0.5f ? 1.0f : -1.0f) + blep(p, dt) - blep(p2, dt));
    qq += w[3] * ((p < 0.5f ? p : 1.0f - p) - 0.25f);
  }
  *m = mm; *q = qq;
}

/* ---- the folder ---------------------------------------------------------------------------------------------------- */
/* The transfer curve g(v): odd; v itself up to |v| = 1; beyond, a trapezoid wave in u = |v| - 1 with period 2H that
   starts on its +1 shoulder: +1 for P, down with slope S to -1, -1 for P, up with slope S to +1, ... The direct path
   carries v; the folder proper is the NONLINEAR part N(v) = g(v) - v, which is 0 below the threshold. */
static inline double fold_m(double u)                  /* u >= 0 -> u mod 2H */
{
  const double p2 = 2.0 * (double)FOLD_H;
  return u - p2 * (double)(int32_t)(u * (1.0 / p2));
}
static inline float fold_trap(float m)                 /* the trapezoid at m in [0, 2H) */
{
  if (m < FOLD_P) return 1.0f;
  if (m < FOLD_H) return 1.0f - FOLD_S * (m - FOLD_P);
  if (m < FOLD_H + FOLD_P) return -1.0f;
  return -1.0f + FOLD_S * (m - FOLD_H - FOLD_P);
}
static inline float fold_g(float v)                    /* the whole curve (for the peak) */
{
  const float a = vd_absf(v);
  if (a <= 1.0f) return v;
  const float y = fold_trap((float)fold_m((double)a - 1.0));
  return v < 0.0f ? -y : y;
}
static inline float fold_n(float v)                    /* the nonlinear part (odd) */
{
  const float a = vd_absf(v);
  if (a <= 1.0f) return 0.0f;
  const float n = fold_trap((float)fold_m((double)a - 1.0)) - a;
  return v < 0.0f ? -n : n;
}
static inline double fold_F(double v)                  /* its antiderivative (even, 0 below the threshold) */
{
  const double a = v < 0.0 ? -v : v;
  if (a <= 1.0) return 0.0;
  /* the trapezoid has no mean over a period, so its integral is periodic: I(m), piecewise quadratic */
  const double m = fold_m(a - 1.0), P = (double)FOLD_P, H = (double)FOLD_H, S = (double)FOLD_S;
  double I;
  if (m < P) I = m;
  else if (m < H) { const double t = m - P; I = P + t - 0.5 * S * t * t; }
  else if (m < H + P) I = P - (m - H);
  else { const double t = m - H - P; I = -t + 0.5 * S * t * t; }
  return 0.5 + I - 0.5 * a * a;                        /* int_0^a g - a^2 / 2 */
}
/* one step of first-order ADAA: the mean of fold_n along the straight line from the last input to x */
static inline float adaa(double *x1, double *F1, double x)
{
  float n = 0.0f;
  if (x > 1.0 || x < -1.0 || *x1 > 1.0 || *x1 < -1.0) {              /* below the threshold there is nothing to fold */
    const double F = fold_F(x), dx = x - *x1;
    n = (dx > 1e-5 || dx < -1e-5) ? (float)((F - *F1) / dx) : fold_n((float)(0.5 * (x + *x1)));
    *F1 = F;
  } else *F1 = 0.0;
  *x1 = x;
  return n;
}
/* the exact peak of g(drive * x + off) - g(off) for x in -1..1: a piecewise-linear curve peaks at an end or at a corner */
static float fold_peak(float drive, float off)
{
  const float lo = off - drive, hi = off + drive, g0 = fold_g(off);
  float pk = vd_absf(fold_g(hi) - g0), v = vd_absf(fold_g(lo) - g0);
  if (v > pk) pk = v;
  const float far = vd_absf(lo) > vd_absf(hi) ? vd_absf(lo) : vd_absf(hi);
  static const float CORNER[4] = { 0.0f, FOLD_P, FOLD_H, FOLD_H + FOLD_P };
  for (float base = 1.0f; base <= far; base += 2.0f * FOLD_H)          /* a few periods at most: drive <= 12 */
    for (int j = 0; j < 4; j++)
      for (int sg = -1; sg <= 1; sg += 2) {
        const float t = (float)sg * (base + CORNER[j]);
        if (t > lo && t < hi) { v = vd_absf(fold_g(t) - g0); if (v > pk) pk = v; }
      }
  /* Headroom, faded in over the first eighth of a unit of drive (where a full-level input first reaches a shoulder), so
     that fold = 0 stays exactly unity: (1) the band-limited corners of the shoulders ring a few % over the curve, and the
     safety clip at the end must never bend them (it would alias); (2) a folded tone is near square (crest ~1.3, a sine
     is 1.41, a 1/k spectrum ~2), so at full scale it would be ~4 dB louder than the same tone unfolded and drive the wood
     body into the clip. At 0.77 a folded sine is within 1.1 dB of the clean one. */
  pk *= 1.0f + FOLD_HEAD * fin((drive - 1.0f) * 8.0f, 0.0f, 1.0f);
  return pk < FOLD_D0 ? FOLD_D0 : pk;
}
/* The folds repeat every 2H units of drive, so a folded tone is roughly a phase modulation of index
   (pi / H) x (drive - 1): its spectrum reaches ~(index + 1) x the input's top frequency. With the folder at 2x and the
   ADAA, what lies below ~FOLD_BW fs is dealt with; this is the drive at which the estimate gets there. */
static inline float fold_limit(float f_top)
{
  float room = FOLD_BW * sr_ / (f_top > 20.0f ? f_top : 20.0f) - 1.0f;
  return room > 0.0f ? 1.0f + room * (FOLD_H / 3.14159265f) : FOLD_D0;
}

/* 1 / the peak, cached: during a sweep it is recomputed once per segment, at rest never */
static float fold_gain(osc_t *s, float drive, float off)
{
  if (drive != s->pk_drive || off != s->pk_off) { s->pk_fg = 1.0f / fold_peak(drive, off); s->pk_drive = drive; s->pk_off = off; }
  return s->pk_fg;
}

/* ---- the wood body's coefficients ---------------------------------------------------------------------------------- */
static void wood_coefs(osc_t *s)
{
  float f0 = WOOD_F_LO * vd_exp2(s->tone_s * WOOD_OCT);
  for (int m = 0; m < NMODE; m++) {
    float f = f0 * MODE_RATIO[m]; if (f > 0.4f * sr_) f = 0.4f * sr_;
    float r = 1.0f - 3.14159265f * f * inv_sr / MODE_Q[m];          /* pole radius for a bandwidth of f / Q */
    if (r < 0.5f) r = 0.5f;
    s->ba1[m] = 2.0f * r * tcos(turns_u32(f * inv_sr));
    s->ba2[m] = r * r;
    s->bb0[m] = 0.5f * (1.0f - r * r) * MODE_GAIN[m];              /* (1 - z^-2) numerator: peak gain = MODE_GAIN */
  }
  s->tone_c = s->tone_s;
}

/* ---- the latch: once per segment, the input becomes targets -------------------------------------------------------- */
static void latch(osc_t *s, int track, const rp_osc_in *in)
{
  float *T = s->tgt;
  const float life = fin(rp_osc_life, 0.0f, 1.0f);

  /* analogue life: a slow wander towards random targets that are redrawn every 0.2 .. 1.2 s */
  {
    float k = (float)SEG * inv_sr * (1.0f / 0.6f);
    for (int i = 0; i <= RP_HARM; i++) {
      if ((s->life_n[i] -= SEG) <= 0) {
        float r = rnd01(&s->rng);
        s->life_t[i] = i < RP_HARM ? r : 2.0f * r - 1.0f;
        s->life_n[i] = (int32_t)((0.2f + rnd01(&s->rng)) * sr_);
      }
      s->life[i] += (s->life_t[i] - s->life[i]) * k;
    }
  }

  const float f = fin(in->freq, 0.0f, 0.49f * sr_), fmod = fin(in->mod_freq, 0.0f, 0.45f * sr_);

  /* FM index: squared knob; held back so that the fundamental's own sidebands (Carson's rule) stay below the fade */
  {
    const float fm = fin(in->fm, 0.0f, 1.0f), room = NYQ_LO * sr_ - f - fmod;   /* Carson: f + (index + 1) fmod */
    float pmi = FM_MAX * fm * fm;
    if (pmi * fmod > room) pmi = room > 0.0f ? room / fmod : 0.0f;
    T[R_PMI] = pmi;
  }
  T[R_AM] = fin(in->am, 0.0f, 1.0f);
  {
    float sh = fin(in->mod_shape, 0.0f, 1.0f) * 3.0f;
    int seg = (int)sh; if (seg > 2) seg = 2;
    for (int j = 0; j < 4; j++) T[R_MW + j] = 0.0f;
    T[R_MW + seg] = 1.0f - (sh - (float)seg); T[R_MW + seg + 1] = sh - (float)seg;
  }

  /* the harmonic levels: sliders, scan window, tilt -> amplitudes */
  float kw = 1.0f;                                     /* amplitude-weighted mean harmonic number (for the folder) */
  {
    const float c = fin(in->center, 0.0f, 1.0f) * (float)(RP_HARM - 1);
    const float width = fin(in->width, 0.0f, 1.0f), mix = fin(in->mix, 0.0f, 1.0f);
    const float hw = 1.0f / (1.0f + (float)(RP_HARM - 1) * width), flat = width * width * width * width;
    const float tilt = 2.0f * fin(in->tilt, 0.0f, 1.0f) - 1.0f;
    const float tr = vd_absf(tilt) > 1e-4f ? vd_exp2(-vd_absf(tilt)) : 1.0f;       /* 6 dB per harmonic at full tilt */
    const float feff = (f + T[R_PMI] * fmod) * inv_sr, fside = T[R_PMI] > 0.0f ? fmod * inv_sr : 0.0f;
    float tg[RP_HARM], g = 1.0f, sum = 0.0f, sq = 0.0f, ksum = 0.0f;
    for (int k = 0; k < RP_HARM; k++) { tg[tilt > 0.0f ? RP_HARM - 1 - k : k] = g; g *= tr; }
    for (int k = 0; k < RP_HARM; k++) {
      float d = vd_absf((float)k - c) * hw, w = 0.0f;
      if (d < 1.0f) { w = tcos(turns_u32(0.25f * d)); w *= w; }
      w += (1.0f - w) * flat;                          /* width = 1: every harmonic, wherever the centre is */
      const float sl = fin(in->slider[k], 0.0f, 1.0f);
      float L = mix < 0.5f ? sl * (1.0f + (w - 1.0f) * 2.0f * mix) : w * (sl + (1.0f - sl) * (2.0f * mix - 1.0f));
      L = fin(L * tg[k], 0.0f, 1.0f);
      harm[track][k] = L;
      float nyq = (NYQ_HI - (float)(k + 1) * feff - fside) * (1.0f / (NYQ_HI - NYQ_LO));   /* k f + (k index + 1) fmod */
      nyq = nyq < 0.0f ? 0.0f : (nyq > 1.0f ? 1.0f : nyq); nyq = nyq * nyq * (3.0f - 2.0f * nyq);
      float a = L * (0.2f + 0.8f * L) * (1.0f - life * WANDER_MAX * s->life[k]) * nyq;   /* audio taper, sag, fade */
      if (a < 1e-6f) a = 0.0f;                         /* -120 dB is off: the loop can stop below it */
      T[R_A + k] = a; sum += a; sq += a * a; ksum += (float)(k + 1) * a;
    }
    /* the series beyond the 8th: 1/k on from H7 (odd) and H8 (even); the largest table whose top partial is below
       NYQ_LO, the next one faded in between NYQ_HI and NYQ_LO */
    for (int i = 0; i < 2 * XT_LV; i++) T[R_X + i] = 0.0f;
    const float ser = fin(in->series, 0.0f, 1.0f);
    if (ser > 0.0f) {
      const float tf = tilt < 0.0f ? tr * tr * tr * tr : 1.0f;      /* darker: four more tilt steps */
      const float ao = 7.0f * T[R_A + 6] * ser * tf, ae = 8.0f * T[R_A + 7] * ser * tf;
      int j = -1;
      for (int l = 0; l < XT_LV; l++) if ((float)XT_TOP[l] * feff + fside <= NYQ_LO) j = l;
      float w = 0.0f;
      if (j + 1 < XT_LV) {
        w = (NYQ_HI - (float)XT_TOP[j + 1] * feff - fside) * (1.0f / (NYQ_HI - NYQ_LO));
        w = w < 0.0f ? 0.0f : (w > 1.0f ? 1.0f : w); w = w * w * (3.0f - 2.0f * w);
      }
      float s2o = 0.0f, s2e = 0.0f;
      if (j >= 0) {
        T[R_X + 2 * j] = ao * (1.0f - w); T[R_X + 2 * j + 1] = ae * (1.0f - w);
        s2o += (1.0f - w) * xt_s2[j][0]; s2e += (1.0f - w) * xt_s2[j][1];
      }
      if (w > 0.0f) {
        T[R_X + 2 * (j + 1)] = ao * w; T[R_X + 2 * (j + 1) + 1] = ae * w;
        s2o += w * xt_s2[j + 1][0]; s2e += w * xt_s2[j + 1][1];
      }
      if (j >= 0 || w > 0.0f) { sum += XT_PK * 0.5f * (ao + ae); sq += ao * ao * s2o + ae * ae * s2e; }
    }
    float n = NORM_SUM * sum + (1.0f - NORM_SUM) * vd_sqrt(sq);
    n = OUT_LEVEL / (n < 1.0f ? 1.0f : n);
    for (int k = 0; k < RP_HARM; k++) T[R_A + k] *= n;
    for (int i = 0; i < 2 * XT_LV; i++) T[R_X + i] *= n;
    if (sum > 0.0f) kw = ksum / sum;
  }

  /* the folder: drive, offset, and the gain that brings the curve's peak back to 1 */
  {
    const float fold = fin(in->fold, 0.0f, 1.0f), sym = 2.0f * fin(in->sym, 0.0f, 1.0f) - 1.0f;
    const float f_top = kw * (f + T[R_PMI] * fmod) + (T[R_AM] > 0.0f || T[R_PMI] > 0.0f ? fmod : 0.0f);
    float drive = FOLD_D0 + (FOLD_DMAX - FOLD_D0) * fold, lim = fold_limit(f_top);
    if (drive > lim) drive = lim;
    if (drive < FOLD_D0) drive = FOLD_D0;
    T[R_DRIVE] = drive; T[R_OFF] = sym * FOLD_SYM * (drive - FOLD_D0);
    /* T[R_FG] is not a target of its own: it follows the drive and offset in force, see below */
  }

  /* the wood: amount, and the body's tuning (moves in ~4 ms) */
  {
    const float tone = fin(in->wood_tone, 0.0f, 1.0f);
    T[R_WOOD] = fin(in->wood, 0.0f, 1.0f);
    if (s->fresh || (T[R_WOOD] == 0.0f && s->cur[R_WOOD] == 0.0f)) s->tone_s = tone;
    else { s->tone_s += (tone - s->tone_s) * 0.15f; if (vd_absf(tone - s->tone_s) < 1e-4f) s->tone_s = tone; }
  }

  /* Each segment goes half of the way that is left (a jump is through in ~3 ms: no click, and a folder that is thrown
     from silence to full is swept, not slammed); the last thousandth is taken in one go, so that ramps END. The targets
     T stay where the knobs are; E is where this segment's ramp ends. */
  float *E = s->end;
  if (s->fresh) {
    for (int i = 0; i < R_N; i++) s->cur[i] = T[i];
    s->cur[R_FG] = fold_gain(s, T[R_DRIVE], T[R_OFF]);
    const float n0 = fold_n(T[R_OFF]);                 /* the decimator starts settled on the offset: no thump */
    for (int i = 0; i < 5; i++) s->fnh[i] = n0;
    for (int i = 0; i < 3; i++) s->fnf[i] = n0;
    for (int i = 0; i < 3; i++) s->fdo[i] = T[R_OFF];
    s->fx1 = (double)T[R_OFF]; s->fF1 = fold_F(s->fx1);
    s->fresh = 0;
  }
  float alpha = 0.5f;
  {
    /* Into the folder, a parameter move is a signal: drive x level + offset sweeping several units in 32 samples is
       a fast transient, and the folder turns it into a burst of edges (a click) even though every ramp is smooth.
       So while the folder is in, the WHOLE parameter vector is slewed proportionally (all arrive together) such that
       the parameters alone move the folder's input by at most FOLD_SLEW units per second. A small move still goes
       half way per segment; silence -> full fold takes ~8 ms (99 % in 10 ms) instead of ~3. */
    const float *C = s->cur;
    if (T[R_DRIVE] > FOLD_D0 || C[R_DRIVE] > FOLD_D0) {
      const float dm = T[R_DRIVE] > C[R_DRIVE] ? T[R_DRIVE] : C[R_DRIVE];
      float dx = vd_absf(T[R_OFF] - C[R_OFF]), at = 0.0f, ac = 0.0f, kt = 0.0f, kc = 0.0f;
      for (int k = 0; k < RP_HARM; k++) {
        dx += vd_absf(T[R_DRIVE] * T[R_A + k] - C[R_DRIVE] * C[R_A + k]);
        at += T[R_A + k]; ac += C[R_A + k]; kt += (float)(k + 1) * T[R_A + k]; kc += (float)(k + 1) * C[R_A + k];
      }
      /* AM swings the input by up to 2 x the level; FM shifts every partial k by k x 2 pi x (index x Q), |Q| <= 1/4 */
      dx += dm * ((at > ac ? at : ac) * 2.0f * vd_absf(T[R_AM] - C[R_AM]) + (kt > kc ? kt : kc) * 1.6f * vd_absf(T[R_PMI] - C[R_PMI]));
      const float lim = FOLD_SLEW * (float)SEG * inv_sr;
      if (alpha * dx > lim) alpha = lim / dx;
    }
  }
  for (int i = 0; i < R_N; i++) {
    const float d = T[i] - s->cur[i];
    E[i] = (d > 1e-3f || d < -1e-3f) ? s->cur[i] + alpha * d : T[i];
  }
  /* The make-up gain of the folder is a function of the drive and offset IN FORCE, never a ramp of its own towards
     the final value: 1 / peak is far from linear in the drive, and a gain that ran ahead of the drive (or, as it once
     did, froze half way) would double the level during a sweep. Exact at every segment boundary, linear between. */
  E[R_FG] = fold_gain(s, E[R_DRIVE], E[R_OFF]);
  for (int i = 0; i < R_N; i++) s->step[i] = (E[i] - s->cur[i]) * (1.0f / (float)SEG);

  /* what this segment needs */
  float *C = s->cur;
  s->mod_on = C[R_PMI] != 0.0f || E[R_PMI] != 0.0f || C[R_AM] != 0.0f || E[R_AM] != 0.0f;
  s->am_on = C[R_AM] != 0.0f || E[R_AM] != 0.0f;
  if (!s->mod_on)                                      /* nobody hears the shape now: no need to ramp it */
    for (int j = 0; j < 4; j++) { C[R_MW + j] = E[R_MW + j] = T[R_MW + j]; s->step[R_MW + j] = 0.0f; }
  s->top = 0;
  for (int k = 0; k < RP_HARM; k++) if (C[R_A + k] != 0.0f || E[R_A + k] != 0.0f) s->top = (uint8_t)(k + 1);
  s->xt_on = 0;
  for (int l = 0; l < XT_LV; l++)
    if (C[R_X + 2 * l] != 0.0f || E[R_X + 2 * l] != 0.0f || C[R_X + 2 * l + 1] != 0.0f || E[R_X + 2 * l + 1] != 0.0f)
      s->xt_on |= (uint16_t)(1u << l);
  s->fold_on = !(C[R_DRIVE] == FOLD_D0 && E[R_DRIVE] == FOLD_D0 && C[R_OFF] == 0.0f && E[R_OFF] == 0.0f && s->fquiet >= 8);
  s->wood_on = C[R_WOOD] != 0.0f || E[R_WOOD] != 0.0f;
  if (s->wood_on) { if (s->tone_s != s->tone_c) wood_coefs(s); }
  else if (s->bx1 != 0.0f || s->by1[0] != 0.0f || s->wdc_y1 != 0.0f || s->wdc_x1 != 0.0f) {   /* out of the path: forget the ringing */
    s->bx1 = s->bx2 = s->wdc_x1 = s->wdc_y1 = 0.0f;
    for (int m = 0; m < NMODE; m++) s->by1[m] = s->by2[m] = 0.0f;
  }
  s->rem = SEG;
}

/* ---- the sample loops: n <= SEG samples inside one segment --------------------------------------------------------- */
static inline float clenshaw(const float *a, int top, uint32_t th)
{
  const float c2 = 2.0f * tcos(th);
  float b1 = 0.0f, b2 = 0.0f;
  for (int k = top - 1; k >= 0; k--) { const float b = a[k] + c2 * b1 - b2; b2 = b1; b1 = b; }
  return b1 * tsin(th);
}

/* the series extension at phase th: the active table levels, a 4-point cubic (Catmull-Rom) each, odd and even */
static inline float xt_cubic(const float *t, uint32_t th)
{
  const uint32_t i = th >> XT_SHIFT;                 /* t[i + 1] is sample i */
  const float f = (float)(th & ((1u << XT_SHIFT) - 1u)) * (1.0f / (float)(1u << XT_SHIFT));
  const float p0 = t[i], p1 = t[i + 1], p2 = t[i + 2], p3 = t[i + 3];
  return p1 + 0.5f * f * (p2 - p0 + f * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3 + f * (3.0f * (p1 - p2) + p3 - p0)));
}
static inline float xt_at(unsigned on, const float *g, uint32_t th)
{
  float y = 0.0f;
  for (int l = 0; l < XT_LV; l++)
    if ((on >> l) & 1u) y += g[2 * l] * xt_cubic(xt[l][0], th) + g[2 * l + 1] * xt_cubic(xt[l][1], th);
  return y;
}

static void block(osc_t *s, float *out, int n, uint32_t dinc, uint32_t dminc)
{
  float mbuf[SEG], pbuf[SEG], xh[SEG];                 /* mod wave, phase offset, the signal half a sample earlier */
  float *C = s->cur;
  const float *D = s->step;
  const float m_prev = s->mod_last, p_prev = s->pm_last;
  const int fold_on = s->fold_on;

  /* -- the modulation oscillator (only its last sample while neither FM nor AM uses it) -- */
  if (s->mod_on) {
    float w[4] = { C[R_MW], C[R_MW + 1], C[R_MW + 2], C[R_MW + 3] }, pmi = C[R_PMI], q;
    uint32_t mph = s->mph, minc = s->minc;
    for (int i = 0; i < n; i++) {
      minc += dminc; mph += minc;
      for (int j = 0; j < 4; j++) w[j] += D[R_MW + j];
      pmi += D[R_PMI];
      mod_sample(mph, (float)(minc >> 8) * (1.0f / 16777216.0f), w, &mbuf[i], &q);
      pbuf[i] = pmi * q;
    }
    s->mph = mph; s->minc = minc; C[R_PMI] = pmi;
    for (int j = 0; j < 4; j++) C[R_MW + j] = w[j];
    s->mod_last = mbuf[n - 1]; s->pm_last = pbuf[n - 1];
  } else {
    float q;
    const uint32_t un = (uint32_t)n;
    s->mph += s->minc * un + dminc * (un * (un + 1u) / 2u);
    s->minc += dminc * un;
    mod_sample(s->mph, (float)(s->minc >> 8) * (1.0f / 16777216.0f), &C[R_MW], &s->mod_last, &q);
    s->pm_last = 0.0f;
  }

  /* -- the eight harmonics, up to the highest one that sounds; a second time between the samples for the folder -- */
  {
    const int top = s->top;
    uint32_t ph = s->ph, inc = s->inc;
    if (top == 0) {
      const uint32_t un = (uint32_t)n;
      ph += inc * un + dinc * (un * (un + 1u) / 2u); inc += dinc * un;
      for (int i = 0; i < n; i++) out[i] = xh[i] = 0.0f;
    } else {
      float a[RP_HARM], pp = p_prev;
      for (int k = 0; k < RP_HARM; k++) a[k] = C[R_A + k];
      const unsigned xon = s->xt_on;
      if (!xon) {
        for (int i = 0; i < n; i++) {
          inc += dinc;
          for (int k = 0; k < top; k++) a[k] += D[R_A + k];
          const float p = s->mod_on ? pbuf[i] : 0.0f;
          if (fold_on) xh[i] = clenshaw(a, top, ph + (inc >> 1) + (uint32_t)(int64_t)(0.5f * (pp + p) * 4294967296.0f));
          ph += inc; pp = p;
          out[i] = clenshaw(a, top, ph + (uint32_t)(int64_t)(p * 4294967296.0f));
        }
      } else {
        float g[2 * XT_LV];
        int j0 = 0, j1 = 2 * XT_LV;                      /* only the levels that sound ramp (the others hold 0) */
        while (!((xon >> (j0 >> 1)) & 1u)) j0 += 2;
        while (!((xon >> ((j1 >> 1) - 1)) & 1u)) j1 -= 2;
        for (int j = 0; j < 2 * XT_LV; j++) g[j] = C[R_X + j];
        for (int i = 0; i < n; i++) {
          inc += dinc;
          for (int k = 0; k < top; k++) a[k] += D[R_A + k];
          for (int j = j0; j < j1; j++) g[j] += D[R_X + j];
          const float p = s->mod_on ? pbuf[i] : 0.0f;
          if (fold_on) {
            const uint32_t th = ph + (inc >> 1) + (uint32_t)(int64_t)(0.5f * (pp + p) * 4294967296.0f);
            xh[i] = clenshaw(a, top, th) + xt_at(xon, g, th);
          }
          ph += inc; pp = p;
          const uint32_t th = ph + (uint32_t)(int64_t)(p * 4294967296.0f);
          out[i] = clenshaw(a, top, th) + xt_at(xon, g, th);
        }
        for (int j = 0; j < 2 * XT_LV; j++) C[R_X + j] = g[j];
      }
      for (int k = 0; k < top; k++) C[R_A + k] = a[k];
    }
    s->ph = ph; s->inc = inc;
  }

  /* -- AM: crossfade to the ring-modulated signal -- */
  if (s->am_on) {
    float am = C[R_AM], mp = m_prev;
    for (int i = 0; i < n; i++) {
      am += D[R_AM];
      out[i] *= 1.0f - am + am * mbuf[i];
      if (fold_on) { xh[i] *= 1.0f - am + am * 0.5f * (mp + mbuf[i]); mp = mbuf[i]; }
    }
    C[R_AM] = am;
  }

  /* -- the wavefolder: linear path delayed by 3.25 samples + the cells at 2x through ADAA and the half-band -- */
  {
    /* On a shoulder the direct path and the cells must cancel EXACTLY (g is flat there), else whatever is left over
       rides on the flat tops, overshoots, and the safety clip below folds it back as aliasing.
       Timing: the cells leave the decimator 3.25 samples late (ADAA puts each 2x output half way between its two
       inputs); the direct path is delayed 2 samples + 1.25 in a first-order Thiran allpass (unity gain: fold = 0 stays
       transparent in level; the delay is exact to 0.001 samples at 1 kHz, 0.08 at 10 kHz).
       Band: above ~10 kHz the cells are also smoothed by the ADAA (a 2-point mean at 2x) and the half-band. So once the
       folder is engaged (c: 0 at FOLD_D0, 1 an eighth of a unit of drive later) the direct path takes the same road:
       its 2-point means go into the same half-band and the plain delayed copy is faded out. That costs fold > 0 at
       most 2 dB at 20 kHz, where the folder adds far more than it takes. */
    float d0 = s->fdl[0], d1 = s->fdl[1], d2 = s->fdl[2], ap = s->fap;
    if (!fold_on) {                                    /* clean, and nothing left in the decimator: only the delay */
      for (int i = 0; i < n; i++) {
        const float lin = out[i] * FOLD_D0;
        ap = LIN_AP * (d1 - ap) + d2;
        out[i] = ap * (1.0f / FOLD_D0); d2 = d1; d1 = d0; d0 = lin;
      }
      s->fx1 = (double)d0; s->fF1 = fold_F(s->fx1);
      s->fdo[0] = s->fdo[1] = s->fdo[2] = 0.0f;
    } else {
      float drive = C[R_DRIVE], off = C[R_OFF], fg = C[R_FG];
      float h0 = s->fnh[0], h1 = s->fnh[1], h2 = s->fnh[2], h3 = s->fnh[3], h4 = s->fnh[4];
      float f0 = s->fnf[0], f1 = s->fnf[1], f2 = s->fnf[2];
      float o0 = s->fdo[0], o1 = s->fdo[1], o2 = s->fdo[2];
      double x1 = s->fx1, F1 = s->fF1;
      int32_t quiet = s->fquiet;
      for (int i = 0; i < n; i++) {
        drive += D[R_DRIVE]; off += D[R_OFF]; fg += D[R_FG];
        const float lin = out[i] * drive, linh = xh[i] * drive, c = fin((drive - FOLD_D0) * 8.0f, 0.0f, 1.0f);
        const float nh = adaa(&x1, &F1, (double)(linh + off)) + c * 0.5f * (d0 + linh);
        const float nf = adaa(&x1, &F1, (double)(lin + off)) + c * 0.5f * (linh + lin);
        /* decimate: output n = full[n-3] / 2 + taps on half[n], half[n-1] .. half[n-5] */
        const float y = 0.5f * f2 + HB1 * (h1 + h2) + HB3 * (h0 + h3) + HB5 * (nh + h4);
        h4 = h3; h3 = h2; h2 = h1; h1 = h0; h0 = nh;
        f2 = f1; f1 = f0; f0 = nf;
        /* minus what the offset alone puts out: silence in = silence out, and no thump when SYM moves. o2 is where the
           offset was when what leaves the decimator went in (a delay line, not an extrapolation: exact when ramps turn) */
        ap = LIN_AP * (d1 - ap) + d2;
        out[i] = fg * ((1.0f - c) * ap + y - ((o2 > 1.0f || o2 < -1.0f) ? fold_n(o2) : 0.0f));
        d2 = d1; d1 = d0; d0 = lin;
        o2 = o1; o1 = o0; o0 = off;
        quiet = (nh == 0.0f && nf == 0.0f) ? quiet + 1 : 0;
      }
      s->fnh[0] = h0; s->fnh[1] = h1; s->fnh[2] = h2; s->fnh[3] = h3; s->fnh[4] = h4;
      s->fnf[0] = f0; s->fnf[1] = f1; s->fnf[2] = f2;
      s->fdo[0] = o0; s->fdo[1] = o1; s->fdo[2] = o2;
      s->fx1 = x1; s->fF1 = F1; s->fquiet = quiet > 1000 ? 1000 : quiet;
      C[R_DRIVE] = drive; C[R_OFF] = off; C[R_FG] = fg;
    }
    s->fdl[0] = d0; s->fdl[1] = d1; s->fdl[2] = d2; s->fap = flush(ap);
  }

  /* -- DC blocker (the folder's offset, the ring modulator at mod = carrier) -- */
  {
    float x1 = s->dc_x1, y1 = s->dc_y1;
    for (int i = 0; i < n; i++) { const float x = out[i]; y1 = x - x1 + dc_r * y1; x1 = x; out[i] = y1; }
    s->dc_x1 = x1; s->dc_y1 = flush(y1);
  }

  /* -- the wood body: resonators + saturation, crossfaded in -- */
  if (s->wood_on) {
    float w = C[R_WOOD], x1 = s->bx1, x2 = s->bx2, dcx = s->wdc_x1, dcy = s->wdc_y1;
    float y1[NMODE], y2[NMODE];
    for (int m = 0; m < NMODE; m++) { y1[m] = s->by1[m]; y2[m] = s->by2[m]; }
    for (int i = 0; i < n; i++) {
      const float x = out[i], e = x - x2;
      float body = 0.0f;
      for (int m = 0; m < NMODE; m++) {
        const float y = s->bb0[m] * e + s->ba1[m] * y1[m] - s->ba2[m] * y2[m] + 1e-18f;
        y2[m] = y1[m]; y1[m] = y; body += y;
      }
      x2 = x1; x1 = x;
      float u = WOOD_DRIVE * (WOOD_DRY * x + body);
      u = u >= 0.0f ? u / (1.0f + 0.45f * u) : u / (1.0f - u);      /* soft, and softer upwards: even harmonics */
      dcy = u - dcx + dc_r * dcy; dcx = u;                          /* ... and the DC they bring goes again */
      w += D[R_WOOD];
      out[i] = x + w * (WOOD_COMP * dcy - x);
    }
    for (int m = 0; m < NMODE; m++) { s->by1[m] = flush(y1[m]); s->by2[m] = flush(y2[m]); }
    s->bx1 = x1; s->bx2 = x2; s->wdc_x1 = dcx; s->wdc_y1 = flush(dcy);
    C[R_WOOD] = w;
  }

  /* -- safety: exactly linear up to +-1, then bending towards +-1.15 (parameter jumps, DC transients) -- */
  for (int i = 0; i < n; i++) {
    const float x = out[i];
    if (x > 1.0f) { const float d = x - 1.0f; out[i] = 1.0f + d / (1.0f + d * 6.6666667f); }
    else if (x < -1.0f) { const float d = -1.0f - x; out[i] = -1.0f - d / (1.0f + d * 6.6666667f); }
  }
}

/* ---- render -------------------------------------------------------------------------------------------------------- */
void rp_osc_render(int track, const rp_osc_in *in, float *out, int frames)
{
  if (track < 0 || track >= RP_TRACKS || frames <= 0) return;
  osc_t *s = &osc[track];
  const int fresh = s->fresh;
  if (s->rem <= 0) latch(s, track, in);                /* first, so that the drift below is this segment's */

  /* the frequencies glide to their targets within this call, linear in the phase increment */
  const float f = fin(in->freq, 0.0f, 0.49f * sr_) * (1.0f + fin(rp_osc_life, 0.0f, 1.0f) * DRIFT_MAX * s->life[RP_HARM]);
  const uint32_t inc_t = (uint32_t)(vd_minf(f * inv_sr, 0.4999f) * 4294967296.0f);
  const uint32_t minc_t = (uint32_t)(fin(in->mod_freq, 0.0f, 0.45f * sr_) * inv_sr * 4294967296.0f);
  if (fresh) { s->inc = inc_t; s->minc = minc_t; }
  const uint32_t dinc = (uint32_t)(int32_t)(((int64_t)inc_t - (int64_t)s->inc) / frames);
  const uint32_t dminc = (uint32_t)(int32_t)(((int64_t)minc_t - (int64_t)s->minc) / frames);

  while (frames > 0) {
    if (s->rem <= 0) latch(s, track, in);
    const int n = frames < s->rem ? frames : s->rem;
    block(s, out, n, dinc, dminc);
    out += n; frames -= n;
    if ((s->rem -= n) <= 0) for (int i = 0; i < R_N; i++) s->cur[i] = s->end[i];   /* the ramps land exactly */
  }
  s->inc = inc_t; s->minc = minc_t;
}
