/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_lpg.c: the low pass gate with its slow vactrol (inspired by the Buchla 292).
 *
 * WHAT IT MODELS
 *   A vactrol is an LED shining on a CdS photoresistor (LDR). The LED is instant; the LDR is not: it lights up within
 *   a millisecond or two, but lets go slowly – quickly at first, then ever slower as it gets darker – and the longer
 *   and harder it was lit, the longer it holds on ("light history"). In the 292 that one resistance sets the cutoff
 *   AND (through a divider) the level of a Sallen-Key-like 2-pole stage, so brightness and loudness fall together,
 *   brightness first. That is the "bongo".
 *
 * HOW (all of it is in notes/lpg.md, with the numbers)
 *   1. The vactrol is one state x (the LDR's carrier density, 0 = dark, 1 = fully lit) with
 *        attack:   x chases the control voltage with a ~1 ms one-pole; a strike is a charge q poured in within ~0.5 ms;
 *                  a share of a rise in cv (0.15, a slow cell 0.30: DECAY 0.46 .. 0.50) arrives only with a 50..60 ms
 *                  creep (deep traps filling: the measured reference jumps most of the way in < 12 ms, then creeps)
 *        release:  dx/dt = -(x - cv) * (C + (1 - C) * x) / T * (1 - B * m)
 *                  -> (1 - C) * x^2 is bimolecular recombination = a hyperbolic, power-law fall 1 / (1 + t / T):
 *                     fast at first; C * x is the trap-limited exponential end. The time constant grows from T
 *                     (bright) to T / C = 17 T (dark): a fast initial drop and a long, soft tail.
 *        memory:   m (slow traps) fills in ~250 ms while lit, empties in ~1.5 s, and slows the release up to 2.5x.
 *        acid range (LOWPASS, RESO 0.6 .. 0.7, out again by 0.9; the measured reference, notes/acid-tuning.md s. 9):
 *                  22 % of the light sits in a fast pool f that lets go with 10 ms (the fast first part of a release,
 *                  which rules in the dark); in dim light (cv < ~0.1) the creep grows to 45 % and slows as cv^4 (the
 *                  cell's slow turn-on: a gate's swell); the feedback is AC-coupled (resonance gone below ~70 Hz).
 *   2. x maps through power laws (the LDR's R ~ light^-p) to cutoff and level, one table pair per mode, built at init:
 *        cutoff ~ x^3 + a little x (sub-audio .. > 20 kHz), level ~ x^2 / (x^2 + a^2) with a = 0.03 (LOWPASS: only
 *        to close for good), 0.45 (COMBO) and 1 (GATE, whose cutoff stays above 10 kHz). LOWPASS above RESO 0.72 fades
 *        COMBO's level law in (full at RESO 0.9): a Q-20 filter closing through the fundamental would otherwise end
 *        every note in a +26 dB boom, and no strike / accent could change the level (notes/acid.md, measured); up to
 *        RESO 0.72 (Q ~4.8 as the scorer fits it) the level stays flat, as the measured reference's does
 *        (notes/acid-tuning.md). Between RESO 0.6 and 0.7 LOWPASS's linear cutoff term falls from 1500 to 1000 Hz x,
 *        so a gate in the acid range closes through the bass at the reference's pace.
 *   3. The gate is a zero-delay-feedback (TPT) state variable 2-pole whose damping runs from 2 (two real poles, the
 *      gentle slope of the unity-gain stage) down to 0.05 (the feedback mod, just short of self-oscillation). The part
 *      of the damping that the feedback removes is soft-saturated by the band-pass level, as the feedback amplifier
 *      would: loud ringing damps itself, quiet ringing sings. A soft knee above full scale keeps the output within +-2.
 *      LOWPASS adds one 1-pole at 2.5 x the cutoff: the reference's skirt falls ~-16.6 dB/oct from 2 to 8 x the
 *      cutoff where a bare 2-pole gives -13 (notes/acid-tuning.md).
 *   4. The 2-pole, the knee and the skirt run at FOUR times the sample rate between half-band interpolators and
 *      decimators (notes/accent.md): run at the sample rate, the saturating loop folded its products back between the
 *      harmonics whenever the cutoff was high (-52 dB on MOTM ACID's bright notes, up to -10 dB at RESO 1), the sound
 *      the owner called "digital". The vactrol, the tables and the level stay at the sample rate.
 *
 * Per sample and voice: no vd_* call, four divisions (one per oversampled step), up to five table lookups (LOWPASS),
 * the half-bands (2 x 22 + 4 x 3 multiply-adds up and down). Per chunk: at most two vd_exp2 (and a vd_coef when DECAY
 * moves). About 4 x the single-rate filter's cost: notes/accent.md has the numbers.
 */
#include "rp.h"

/* ---- the vactrol's constants (seconds, sample-rate independent) ---- */
#define X_MAX      1.5f      /* the LED saturates: cv + strike never light it harder than this */
#define T_CV       0.0004f   /* the chunk-rate cv is smoothed with this before it reaches the LED (no staircase) */
#define T_RESO     0.0020f   /* ... and the damping with this */
#define T_ATTACK   0.0010f   /* cv -> x turn-on */
#define CREEP_K0   0.15f     /* the slow part of the turn-on: this share of a rise in cv arrives only ... */
#define CREEP_K1   0.30f     /* ... (this share for a slow cell: DECAY above CREEP_D0 + CREEP_DW; smoothstep between) ... */
#define CREEP_D0   0.46f
#define CREEP_DW   0.04f
#define T_CREEP0   0.050f    /* ... with this time constant (deep traps filling: the "creep" of a slow vactrol) ... */
#define T_CREEP1   0.060f    /* ... this one for the slow cell */
#define T_STRIKE   0.0005f   /* a strike's charge pours in with this time constant (90 % in ~1.2 ms) */
#define T_REL0     0.0016f   /* T at decay = 0 */
#define T_REL_OCT  6.00f     /* octaves of T across the decay knob: T = T_REL0 * 2^(T_REL_OCT * decay) */
#define REL_C      0.06f     /* share of plain exponential decay: the dark time constant is T / C */
/* the acid range only (LOWPASS, scaled by the RESO blend wa; notes/acid-tuning.md section 9): */
#define FAST_PHI   0.22f     /* this share of the light sits in a fast pool (shallow centres) that lets go with ... */
#define T_FAST     0.010f    /* ... this time constant: the first, fast part of a release, which dominates in the dark */
#define CREEP_XL   0.10f     /* below this light the turn-on slows down (dim light fills the traps slowly): the creep ... */
#define CREEP_KD   0.45f     /* ... takes this share of a rise, and its rate falls as (cv / CREEP_XL)^4 */
#define MEM_B      0.60f     /* a full memory slows the release by 1 / (1 - B) = 2.5x */
#define T_MEM_UP   0.250f    /* the slow traps fill ... */
#define T_MEM_DOWN 1.500f    /* ... and empty */
/* ---- the gate's constants ---- */
#define F_LAW      60000.0f  /* cutoff = F_LAW * x^3 ... */
#define F_FLOOR    40000.0f  /* ... in series with the LDR's "on" resistance: 24 kHz at x = 1 */
#define F_GATE_LO  10000.0f  /* GATE mode: the cutoff only moves from here ... */
#define F_GATE_HI  15000.0f  /* ... by this much */
#define COMBO_A    0.45f     /* COMBO: level = x^2 / (x^2 + a^2), normalised: the divider against the LDR */
#define COMBO_F1   5000.0f   /* ... + F1 * x: near closed the cutoff falls gently, so a note's fundamental fades softly (by the */
#define LP_F1      1500.0f   /*     level law in COMBO) instead of being chopped off by the 12 dB slope */
#define LP_XK      0.08f     /* ... whose linear term fades out below this light (the bass closes at the x^3 law's pace) */
#define LP_F1_ACID 1000.0f   /* LOWPASS in the acid range (RESO LP_AC_R0 .. LP_AC_R1, smoothstep): a smaller linear term, so the */
#define LP_AC_R0   0.60f     /*     closing keeps its pace down through the bass and the gate can shut on the fundamental (the */
#define LP_AC_R1   0.70f     /*     measured reference: notes/acid-tuning.md). RESO <= 0.6: as before */
#define GATE_A     1.00f     /* GATE: nearly a square-law VCA */
#define LP_A       0.03f     /* LOWPASS: the level only gives way below x = 0.03 (cutoff < 50 Hz) so that closed = silent */
#define LP_RES_R0  0.72f     /* LOWPASS at high resonance (the acid range, notes/acid.md): above this RESO ...          */
#define LP_RES_R1  0.90f     /* ... the level follows the light again, up to a knee of LP_RES_A at this RESO and above: */
#define LP_RES_A   0.45f     /*     level = x^2 (1 + a^2) / (x^2 + a^2) – COMBO's law, LOWPASS's cutoff. RESO <= 0.6: as before */
#define K_OCT      -5.321928f /* damping = 2 * 2^(K_OCT * reso): 2 (Q 0.5) .. 0.05 (Q 20) at reso = 1 */
#define SAT_C      0.25f     /* feedback saturation: at |bp| = 2 half the resonance is gone */
#define T_XFADE    0.005f    /* a mode change crossfades for this long */
#define SKIRT_C    2.5f      /* LOWPASS: a 1-pole at this multiple of the cutoff steepens the skirt (notes/acid-tuning.md) */
#define RES_AC_F   70.0f     /* acid range: the feedback is AC-coupled, so the resonance fades out as the cutoff falls below this */
/* ---- 4x oversampling of the filter (notes/accent.md): the 2-pole's saturating feedback, the output knee and the skirt run
   at four times the sample rate, between two cascaded half-band interpolators and decimators. At 48 kHz without it, a
   cutoff above ~8 kHz folded the loop's products back as inharmonic lines (-52 dB re the harmonics at RESO 0.70, up to
   -20 dB at RESO 1); 2x still left -46 dB at RESO 1 and full drive. Stage A (1x <-> 2x): an 87-tap Parks-McClellan
   half-band, passband 0 .. 0.4535 fs (20 kHz at 44.1 kHz, +-0.003 dB), stopband from 0.5465 fs (-71 dB). It is that
   long because of the phone rate: with a passband edge at 0.417 fs (31 taps, -49 dB) a 44.1 kHz input's top octave
   (18.4 .. 20 kHz) left an image at 24 .. 26 kHz that the loop's saturation mixed back down between the harmonics
   (-46 dB, a full-scale 2 kHz saw). Stage B (2x <-> 4x): 11 taps, passband 0 .. 0.5 fs (-0.03 dB), stopband from
   1.5 fs (-50 dB). Every other tap of a half-band is 0 and the centre is 1/2, so only the K taps of one side are
   stored. DC gain 0.9997 (-0.002 dB). Latency 45.5 samples (0.95 ms at 48 kHz): the gate is the voice's last stage,
   so every voice is late by the same amount. */
#define OS         4
#define HA_K       22
static const float HA_C[HA_K] = {
  0.317851513f, -0.104734298f, 0.061402973f, -0.042355983f, 0.031438278f, -0.024249704f,
  0.019104707f, -0.015217918f, 0.012177151f, -0.009742201f, 0.007765748f, -0.006148503f,
  0.004822937f, -0.003737273f, 0.002853699f, -0.002139671f, 0.001570265f, -0.001121545f,
  0.000775482f, -0.000513119f, 0.000320926f, -0.000256710f };
#define HB_K       3
static const float HB_C[HB_K] = { 0.30066208f, -0.06367015f, 0.01300807f };

#define TN 512               /* table intervals over x = 0 .. X_MAX */
static float tab_g[3][TN + 2];   /* tan(pi * fc / sr) per mode */
static float tab_a[3][TN + 2];   /* level per mode */
static float tab_s[2][TN + 2];   /* LOWPASS's skirt pole: G = g / (1 + g) at SKIRT_C x the cutoff ([1]: the acid law) */
static float tab_ga[TN + 2];     /* LOWPASS's tan(pi fc / sr) with the acid law's linear term */
static float tab_h[TN + 2];      /* acid law: the share of the resonance kept, fc^2 / (fc^2 + RES_AC_F^2) */

typedef struct {
  float x, q, m;             /* vactrol: carrier density, strike charge still to pour in, memory */
  float f;                   /* the fast pool (acid range): light that lets go with T_FAST */
  float cv;                  /* the control voltage, smoothed */
  float cr;                  /* the creep: follows cv up slowly, down at once */
  float sk;                  /* the skirt pole's state */
  float ic1, ic2, bp;        /* the 2-pole's two integrators, the last band-pass sample (for the saturation) */
  float k;                   /* damping in force (smoothed) */
  float k_target, reso_in;   /* cached per-chunk maths */
  float wa;                  /* LOWPASS: how far the acid cutoff law is in (by RESO) */
  float wn;                  /* ... and the reference-matched cell (fast pool, dim creep, AC feedback): wa, out again by RESO 0.9 */
  float ra, ra_t;            /* LOWPASS at high RESO: the level law's knee squared, smoothed / its target (0 = off) */
  float kr, decay_in, creep, k_creep;
  float xf;                  /* mode crossfade 1 -> 0 */
  int   mode, old_mode;
  float glow;
  /* the half-bands' histories, each written twice (at i and at i + its length): a window never wraps */
  float ua[4 * HA_K], da[2 * (4 * HA_K - 1)], ub[4 * HB_K], db[2 * (4 * HB_K - 1)];
  int   iua, ida, iub, idb;
} lpg;

static lpg L[RP_TRACKS];
static float sr_lpg, k_fast, k_cv, k_reso, ka_cv, ka_strike, k_mem_up, k_mem_down, xf_step, kr0;

/* init-only tan(x) for 0 <= x < pi/2 from the series of sin and cos (vd_sin is too coarse for a filter table) */
static float tan_init(float x)
{
  float x2 = x * x, s = x, c = 1.0f, ts = x, tc = 1.0f;
  for (int n = 1; n < 12; n++) {
    tc *= -x2 / (float)((2 * n - 1) * (2 * n)); c += tc;
    ts *= -x2 / (float)((2 * n) * (2 * n + 1)); s += ts;
  }
  return c > 1e-6f ? s / c : 1e6f;
}

/* The top of the cutoff laws (notes/accent.md). They were fitted and accepted through the filter run at 48 kHz, where the
   bilinear map makes a 2-pole with its cutoff near the top of the band nearly flat below it (an analog one at 18 kHz
   is -2.5 dB at 14 kHz; the 48 kHz one -0.6 dB). The oversampled filter is close to analog, so an open gate came out
   darker (606 SNARE's centroid -16 %, LOWPASS open -1.2 dB at 14.5 kHz). Above TOP_F0 the cutoff therefore moves to
   the 48 kHz filter's analog equivalent, FIT_SR / pi tan(pi f / FIT_SR), fully by TOP_F1: an open gate is as bright
   as the one the sounds were tuned with, at every sample rate. Below TOP_F0 (every resonant peak MOTM ACID and the
   acid sounds use) nothing changes: the peak sits where it did. */
#define FIT_SR  48000.0f    /* the rate the cutoff laws were fitted at */
#define TOP_F0  12000.0f
#define TOP_F1  20000.0f
static float top_law(float f)
{
  if (f <= TOP_F0) return f;
  float fw = f < 0.45f * FIT_SR ? f : 0.45f * FIT_SR;
  float eq = FIT_SR / VD_PI * tan_init(VD_PI * fw / FIT_SR);
  float u = (f - TOP_F0) * (1.0f / (TOP_F1 - TOP_F0)); u = u > 1.0f ? 1.0f : u; u = u * u * (3.0f - 2.0f * u);
  return f + (eq - f) * u;
}

void rp_lpg_init(float sr)
{
  if (!(sr >= 8000.0f)) sr = 48000.0f;
  k_cv       = 1.0f - vd_coef(T_CV, sr);
  k_reso     = 1.0f - vd_coef(T_RESO, sr);
  sr_lpg     = sr;
  ka_cv      = 1.0f - vd_coef(T_ATTACK, sr);
  ka_strike  = 1.0f - vd_coef(T_STRIKE, sr);
  k_mem_up   = 1.0f - vd_coef(T_MEM_UP, sr);
  k_mem_down = 1.0f - vd_coef(T_MEM_DOWN, sr);
  xf_step    = 1.0f / (T_XFADE * sr);
  kr0        = 1.0f / (T_REL0 * sr);
  k_fast     = 1.0f - vd_coef(T_FAST, sr);
  const float so = (float)OS * sr;                 /* the filter runs at OS x the rate: its tan() tables are for OS sr */
  float fmax = 0.92f * sr;                         /* ~44 kHz: past the audio band (the decimators take everything above 20 kHz away) */
  for (int i = 0; i <= TN + 1; i++) {
    float x = (float)i * (X_MAX / (float)TN), x2 = x * x;
    float raw = F_LAW * x2 * x, ser = raw * F_FLOOR / (raw + F_FLOOR), f = ser + LP_F1 * x, fc = ser + COMBO_F1 * x;
    float fg = F_GATE_LO + F_GATE_HI * (x < 1.0f ? x : 1.0f);
    const float f_law = f;                         /* the skirt is placed from the law itself */
    f = top_law(f); fc = top_law(fc); fg = top_law(fg);
    if (f > fmax) f = fmax;
    if (fg > fmax) fg = fmax;
    if (fc > fmax) fc = fmax;
    tab_g[0][i] = tan_init(VD_PI * f / so);
    const float fa_law = ser + LP_F1_ACID * x * x2 / (x2 + LP_XK * LP_XK + 1e-12f);
    float fa = top_law(fa_law); if (fa > fmax) fa = fmax;
    tab_ga[i] = tan_init(VD_PI * fa / so);
    tab_h[i] = fa * fa / (fa * fa + RES_AC_F * RES_AC_F);
    for (int j = 0; j < 2; j++) {
      float fs_ = top_law(SKIRT_C * (j ? fa_law : f_law)); if (fs_ > fmax) fs_ = fmax;
      float gs = tan_init(VD_PI * fs_ / so); tab_s[j][i] = gs / (1.0f + gs);
    }
    tab_g[1][i] = tan_init(VD_PI * fc / so);
    tab_g[2][i] = tan_init(VD_PI * fg / so);
    tab_a[0][i] = x2 * (1.0f + LP_A * LP_A) / (x2 + LP_A * LP_A);
    tab_a[1][i] = x2 * (1.0f + COMBO_A * COMBO_A) / (x2 + COMBO_A * COMBO_A);
    tab_a[2][i] = x2 * (1.0f + GATE_A * GATE_A) / (x2 + GATE_A * GATE_A);
    for (int k = 0; k < 3; k++) if (tab_a[k][i] > 1.0f) tab_a[k][i] = 1.0f;   /* lit harder than "open": not louder, only longer */
  }
  for (int t = 0; t < RP_TRACKS; t++) rp_lpg_reset(t);
}

void rp_lpg_reset(int track)
{
  if (track < 0 || track >= RP_TRACKS) return;
  lpg *l = &L[track];
  memset(l, 0, sizeof *l);
  l->k = l->k_target = 2.0f;
  l->reso_in = 0.0f;
  l->decay_in = -1.0f;                             /* forces the first chunk to compute kr */
  l->mode = l->old_mode = -1;                      /* first render adopts the mode without a crossfade */
}

float rp_lpg_glow(int track)
{
  return (track < 0 || track >= RP_TRACKS) ? 0.0f : L[track].glow;
}

/* a half-band interpolator (K taps a side): x in, two samples out (the input K samples ago, then half a sample later) */
static inline void hb_up(float *buf, int *at, int K, const float *c, float x, float *out)
{
  int i = *at; buf[i] = buf[i + 2 * K] = x; *at = i + 1 < 2 * K ? i + 1 : 0;
  const float *w = buf + *at;                      /* w[0] oldest .. w[2K - 1] newest */
  float m = 0.0f;
  for (int t = 0; t < K; t++) m += c[t] * (w[K - 1 - t] + w[K + t]);
  out[0] = w[K - 1]; out[1] = 2.0f * m;
}
/* ... and its decimator: two samples in, one out */
static inline float hb_down(float *buf, int *at, int K, const float *c, float x0, float x1)
{
  const int N = 4 * K - 1;
  int i = *at; buf[i] = buf[i + N] = x0; i = i + 1 < N ? i + 1 : 0; buf[i] = buf[i + N] = x1; *at = i = i + 1 < N ? i + 1 : 0;
  const float *w = buf + i;                        /* w[0] oldest .. w[N - 1] newest */
  float y = 0.5f * w[2 * K - 1];
  for (int t = 0; t < K; t++) y += c[t] * (w[2 * K - 2 - 2 * t] + w[2 * K + 2 * t]);
  return y;
}

/* The firmware is built with -ffast-math, which may drop "x != x" style tests: look at the bits instead. */
static inline int finite_f(float v) { union { float f; uint32_t u; } b; b.f = v; return (b.u & 0x7F800000u) != 0x7F800000u; }
static inline float sane(float v, float lo, float hi) { return !finite_f(v) || v < lo ? lo : (v > hi ? hi : v); }   /* NaN, inf -> lo */

void rp_lpg_render(int track, const rp_lpg_in *in, float *io, int frames)
{
  if (track < 0 || track >= RP_TRACKS || frames <= 0) return;
  lpg *l = &L[track];
  int mode = in->mode < 0 ? 0 : (in->mode > 2 ? 2 : in->mode);
  float cv_t = sane(in->cv, 0.0f, X_MAX), decay = sane(in->decay, 0.0f, 1.0f), reso = sane(in->reso, 0.0f, 1.0f);

  if (decay != l->decay_in) {
    l->decay_in = decay; l->kr = kr0 * vd_exp2(-T_REL_OCT * decay);
    float u = (decay - CREEP_D0) * (1.0f / CREEP_DW);
    u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
    u = u * u * (3.0f - 2.0f * u);
    l->creep = CREEP_K0 + (CREEP_K1 - CREEP_K0) * u;                 /* a slower cell creeps more, and more slowly */
    l->k_creep = 1.0f - vd_coef(T_CREEP0 + (T_CREEP1 - T_CREEP0) * u, sr_lpg);
  }
  if (reso != l->reso_in) {
    l->reso_in = reso; l->k_target = 2.0f * vd_exp2(reso * K_OCT);
    float u = (reso - LP_RES_R0) * (1.0f / (LP_RES_R1 - LP_RES_R0));
    u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
    u = u * u * (3.0f - 2.0f * u) * LP_RES_A;      /* smoothstep: the knee fades in without a corner */
    l->ra_t = u * u;
    float un = u * (1.0f / LP_RES_A);              /* 0 .. 1 over RESO 0.72 .. 0.9 */
    u = (reso - LP_AC_R0) * (1.0f / (LP_AC_R1 - LP_AC_R0));
    u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
    l->wa = u * u * (3.0f - 2.0f * u);
    l->wn = l->wa * (1.0f - un);
  }
  if (mode != l->mode) {
    if (l->mode >= 0) { l->old_mode = l->mode; l->xf = 1.0f; }
    l->mode = mode;
  }
  if (in->strike > 0.0f) l->q += sane(in->strike, 0.0f, X_MAX);
  if (l->q > X_MAX) l->q = X_MAX;

  float sk = l->sk;
  const float wa = mode == 0 ? l->wa : 0.0f, wn = mode == 0 ? l->wn : 0.0f;
  const int sk_new = mode == 0, sk_old = (l->old_mode < 0 ? mode : l->old_mode) == 0;
  float f = l->f;
  float x = l->x, q = l->q, m = l->m, cv = l->cv, cr = l->cr, k = l->k, ic1 = l->ic1, ic2 = l->ic2, bp = l->bp, xf = l->xf;
  float k_creep = l->k_creep, creep = l->creep;
  int iua = l->iua, ida = l->ida, iub = l->iub, idb = l->idb;
  if (wn > 0.0f) {                                 /* acid range, dim light: a larger, slower creep (per chunk, by the target) */
    float c2 = cv_t * cv_t, c4 = c2 * c2, xl2 = CREEP_XL * CREEP_XL, u = wn * xl2 * xl2 / (c4 + xl2 * xl2);
    k_creep *= 1.0f - u;
    creep += (CREEP_KD - creep) * u;
  }
  const float phw = FAST_PHI * wn;                 /* the fast pool's share */
  const float k_t = l->k_target, kr = l->kr, ra_t = mode == 0 ? l->ra_t : 0.0f;
  float ra = l->ra;
  const float *tg = tab_g[mode], *ta = tab_a[mode];
  const float *og = tab_g[l->old_mode < 0 ? mode : l->old_mode], *oa = tab_a[l->old_mode < 0 ? mode : l->old_mode];

  for (int i = 0; i < frames; i++) {
    /* --- the vactrol --- */
    cv += (cv_t - cv) * k_cv; k += (k_t - k) * k_reso;
    float dq = q * ka_strike; q -= dq; x += dq;
    if (cv < cr) cr = cv; else cr += (cv - cr) * k_creep;
    float cva = cv - creep * (cv - cr);          /* where the fast part of the cell is heading */
    float d = x - cv;
    if (phw > 0.0f || f > 0.0f) {                /* the fast pool takes its share of the light, and gives it back in T_FAST */
      float ft = phw * cva;
      if (f < ft) f += (ft - f) * ka_cv; else f += (phw * cv - f) * k_fast;
      cva -= ft; d = x - cv * (1.0f - phw);
    }
    if (x < cva) x += (cva - x) * ka_cv;
    else if (d >= 0.0f) {
      float hold = 1.0f - 4.0f * q;                /* the LED is still flashing: the LDR cannot let go yet */
      if (hold > 0.0f) x -= d * (REL_C + (1.0f - REL_C) * x) * kr * (1.0f - MEM_B * m) * hold;
    }
    if (x > X_MAX) x = X_MAX;
    float xm = x < 1.0f ? x : 1.0f;
    m += (xm - m) * (xm > m ? k_mem_up : k_mem_down);

    /* --- conductance -> cutoff and level --- */
    float xe = x + f; if (xe > X_MAX) xe = X_MAX;   /* the light the LDR sees: both pools */
    float fi = xe * ((float)TN / X_MAX);
    int   n = (int)fi; float fr = fi - (float)n;
    float g = tg[n] + (tg[n + 1] - tg[n]) * fr, a = ta[n] + (ta[n + 1] - ta[n]) * fr;
    if (wa > 0.0f) g += (tab_ga[n] + (tab_ga[n + 1] - tab_ga[n]) * fr - g) * wa;
    if (xf > 0.0f) {                               /* a mode change: slide from the old curves */
      float g0 = og[n] + (og[n + 1] - og[n]) * fr, a0 = oa[n] + (oa[n + 1] - oa[n]) * fr;
      g += (g0 - g) * xf; a += (a0 - a) * xf;
      xf -= xf_step;
    }
    if (ra_t > 0.0f || ra > 1e-9f) {               /* LOWPASS, high RESO: the level follows the light (smoothed like k) */
      ra += (ra_t - ra) * k_reso;
      float x2 = xe * xe, al = x2 * (1.0f + ra) / (x2 + ra + 1e-30f);
      if (al < a) a = al;
    }

    /* --- the 2-pole (TPT), feedback saturated by the band-pass level, at four times the rate --- */
    float kk = k;                                  /* acid range: the AC-coupled feedback lets the resonance go in the bass */
    if (wn > 0.0f) kk += (2.0f - k) * (1.0f - (tab_h[n] + (tab_h[n + 1] - tab_h[n]) * fr)) * wn;
    const float wsk = xf > 0.0f ? (sk_new ? 1.0f - xf : 0.0f) + (sk_old ? xf : 0.0f) : (float)sk_new;
    float G = 0.0f;
    if (wsk > 0.0f) {
      G = tab_s[0][n] + (tab_s[0][n + 1] - tab_s[0][n]) * fr;
      if (wa > 0.0f) G += (tab_s[1][n] + (tab_s[1][n + 1] - tab_s[1][n]) * fr - G) * wa;
    }
    /* up 4x: stage A, then stage B on each of its two samples */
    float u2[2], u4[4], v4[4];
    hb_up(l->ua, &iua, HA_K, HA_C, io[i], u2);
    hb_up(l->ub, &iub, HB_K, HB_C, u2[0], u4); hb_up(l->ub, &iub, HB_K, HB_C, u2[1], u4 + 2);
    for (int h = 0; h < OS; h++) {
      float e1 = 1.0f + bp * bp * SAT_C;
      float a1 = e1 / (e1 * (1.0f + g * (g + 2.0f)) - g * (2.0f - kk));   /* = 1 / (1 + g (g + k_eff)) */
      float a2 = g * a1;
      float v3 = u4[h] - ic2;
      float v1 = a1 * ic1 + a2 * v3;
      float v2 = ic2 + g * v1;
      ic1 = 2.0f * v1 - ic1 + 1e-20f;              /* the tiny bias keeps the idle states off denormals */
      ic2 = 2.0f * v2 - ic2 + 1e-20f;
      bp = v1;
      if (v2 > 1.0f) v2 = 2.0f - 1.0f / v2;        /* the output stage's soft knee: untouched below 1, never beyond 2 */
      else if (v2 < -1.0f) v2 = -2.0f - 1.0f / v2;
      /* LOWPASS's skirt: one more pole at SKIRT_C x the cutoff (crossfaded with the mode; idle, it tracks its input) */
      if (wsk > 0.0f) {
        float vv = (v2 - sk) * G; float y = vv + sk; sk = y + vv;
        v2 += (y - v2) * wsk;
        v2 = v2 > 2.0f ? 2.0f : (v2 < -2.0f ? -2.0f : v2);   /* near Nyquist the bilinear pole can overshoot a little */
      } else sk = v2;
      v4[h] = v2;
    }
    /* down 4x: stage B on each pair, then stage A */
    float d0 = hb_down(l->db, &idb, HB_K, HB_C, v4[0], v4[1]), d1 = hb_down(l->db, &idb, HB_K, HB_C, v4[2], v4[3]);
    float y = hb_down(l->da, &ida, HA_K, HA_C, d0, d1);
    y = y > 2.0f ? 2.0f : (y < -2.0f ? -2.0f : y); /* the decimator's own ripple may poke past the knee's +-2 by ~2 % */
    io[i] = y * a;
  }
  if (!finite_f(sk)) sk = 0.0f;
  l->sk = sk;

  /* once per chunk: flush what decays towards denormals, and stop anything that went wrong from sticking */
  if (q < 1e-6f) { x += q; q = 0.0f; }
  if (cv_t <= 0.0f && cv < 1e-7f) { cv = 0.0f; if (x < 1e-6f) x = 0.0f; }
  if (cr < 1e-7f) cr = 0.0f;
  if (m < 1e-7f) m = 0.0f;
  if (xf < 0.0f) xf = 0.0f;
  if (!finite_f(ic1) || !finite_f(ic2) || !finite_f(bp)) ic1 = ic2 = bp = 0.0f;              /* inf / NaN input */
  if (!finite_f(x) || !finite_f(m) || !finite_f(q) || !finite_f(cv) || !finite_f(cr)) x = m = q = cv = cr = 0.0f;
  if (ra < 1e-9f && ra_t <= 0.0f) ra = 0.0f;
  if (!finite_f(f) || f < 1e-7f) f = 0.0f;
  l->iua = iua; l->ida = ida; l->iub = iub; l->idb = idb;
  { float hs = 0.0f;                               /* inf / NaN input: start the half-bands afresh */
    for (int t = 0; t < 4 * HA_K; t++) hs += l->ua[t];
    for (int t = 0; t < 2 * (4 * HA_K - 1); t++) hs += l->da[t];
    for (int t = 0; t < 4 * HB_K; t++) hs += l->ub[t];
    for (int t = 0; t < 2 * (4 * HB_K - 1); t++) hs += l->db[t];
    if (!finite_f(hs)) { memset(l->ua, 0, sizeof l->ua); memset(l->da, 0, sizeof l->da); memset(l->ub, 0, sizeof l->ub); memset(l->db, 0, sizeof l->db); } }
  l->f = f;  l->x = x; l->q = q; l->m = m; l->cv = cv; l->cr = cr; l->k = k; l->ic1 = ic1; l->ic2 = ic2; l->bp = bp; l->xf = xf; l->ra = ra;
  l->glow = x + f < 1.0f ? x + f : 1.0f;
}
