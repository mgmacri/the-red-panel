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
 *        attack:   x chases the control voltage with a ~1 ms one-pole; a strike is a charge q poured in within ~0.5 ms
 *        release:  dx/dt = -(x - cv) * (C + (1 - C) * x) / T * (1 - B * m)
 *                  -> (1 - C) * x^2 is bimolecular recombination = a hyperbolic, power-law fall 1 / (1 + t / T):
 *                     fast at first; C * x is the trap-limited exponential end. The time constant grows from T
 *                     (bright) to T / C = 17 T (dark): a fast initial drop and a long, soft tail.
 *        memory:   m (slow traps) fills in ~250 ms while lit, empties in ~1.5 s, and slows the release up to 2.5x.
 *   2. x maps through power laws (the LDR's R ~ light^-p) to cutoff and level, one table pair per mode, built at init:
 *        cutoff ~ x^3 + a little x (sub-audio .. > 20 kHz), level ~ x^2 / (x^2 + a^2) with a = 0.03 (LOWPASS: only
 *        to close for good), 0.45 (COMBO) and 1 (GATE, whose cutoff stays above 10 kHz). LOWPASS above RESO 0.6 fades
 *        COMBO's level law in (full at RESO 0.9): a Q-20 filter closing through the fundamental would otherwise end
 *        every note in a +26 dB boom, and no strike / accent could change the level (notes/acid.md, measured).
 *   3. The gate is a zero-delay-feedback (TPT) state variable 2-pole whose damping runs from 2 (two real poles, the
 *      gentle slope of the unity-gain stage) down to 0.05 (the feedback mod, just short of self-oscillation). The part
 *      of the damping that the feedback removes is soft-saturated by the band-pass level, as the feedback amplifier
 *      would: loud ringing damps itself, quiet ringing sings. A soft knee above full scale keeps the output within +-2.
 *
 * Per sample and voice: no vd_* call, one division, two table lookups. Per chunk: at most two vd_exp2.
 */
#include "rp.h"

/* ---- the vactrol's constants (seconds, sample-rate independent) ---- */
#define X_MAX      1.5f      /* the LED saturates: cv + strike never light it harder than this */
#define T_CV       0.0004f   /* the chunk-rate cv is smoothed with this before it reaches the LED (no staircase) */
#define T_RESO     0.0020f   /* ... and the damping with this */
#define T_ATTACK   0.0010f   /* cv -> x turn-on */
#define T_STRIKE   0.0005f   /* a strike's charge pours in with this time constant (90 % in ~1.2 ms) */
#define T_REL0     0.0016f   /* T at decay = 0 */
#define T_REL_OCT  6.00f     /* octaves of T across the decay knob: T = T_REL0 * 2^(T_REL_OCT * decay) */
#define REL_C      0.06f     /* share of plain exponential decay: the dark time constant is T / C */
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
#define GATE_A     1.00f     /* GATE: nearly a square-law VCA */
#define LP_A       0.03f     /* LOWPASS: the level only gives way below x = 0.03 (cutoff < 50 Hz) so that closed = silent */
#define LP_RES_R0  0.60f     /* LOWPASS at high resonance (the acid range, notes/acid.md): above this RESO ...          */
#define LP_RES_R1  0.90f     /* ... the level follows the light again, up to a knee of LP_RES_A at this RESO and above: */
#define LP_RES_A   0.45f     /*     level = x^2 (1 + a^2) / (x^2 + a^2) – COMBO's law, LOWPASS's cutoff. RESO <= 0.6: as before */
#define K_OCT      -5.321928f /* damping = 2 * 2^(K_OCT * reso): 2 (Q 0.5) .. 0.05 (Q 20) at reso = 1 */
#define SAT_C      0.25f     /* feedback saturation: at |bp| = 2 half the resonance is gone */
#define T_XFADE    0.005f    /* a mode change crossfades for this long */

#define TN 512               /* table intervals over x = 0 .. X_MAX */
static float tab_g[3][TN + 2];   /* tan(pi * fc / sr) per mode */
static float tab_a[3][TN + 2];   /* level per mode */

typedef struct {
  float x, q, m;             /* vactrol: carrier density, strike charge still to pour in, memory */
  float cv;                  /* the control voltage, smoothed */
  float ic1, ic2, bp;        /* the 2-pole's two integrators, the last band-pass sample (for the saturation) */
  float k;                   /* damping in force (smoothed) */
  float k_target, reso_in;   /* cached per-chunk maths */
  float ra, ra_t;            /* LOWPASS at high RESO: the level law's knee squared, smoothed / its target (0 = off) */
  float kr, decay_in;
  float xf;                  /* mode crossfade 1 -> 0 */
  int   mode, old_mode;
  float glow;
} lpg;

static lpg L[RP_TRACKS];
static float k_cv, k_reso, ka_cv, ka_strike, k_mem_up, k_mem_down, xf_step, kr0;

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

void rp_lpg_init(float sr)
{
  if (!(sr >= 8000.0f)) sr = 48000.0f;
  k_cv       = 1.0f - vd_coef(T_CV, sr);
  k_reso     = 1.0f - vd_coef(T_RESO, sr);
  ka_cv      = 1.0f - vd_coef(T_ATTACK, sr);
  ka_strike  = 1.0f - vd_coef(T_STRIKE, sr);
  k_mem_up   = 1.0f - vd_coef(T_MEM_UP, sr);
  k_mem_down = 1.0f - vd_coef(T_MEM_DOWN, sr);
  xf_step    = 1.0f / (T_XFADE * sr);
  kr0        = 1.0f / (T_REL0 * sr);
  float fmax = 0.46f * sr;                         /* keep tan() tame; above ~20 kHz it does not matter */
  for (int i = 0; i <= TN + 1; i++) {
    float x = (float)i * (X_MAX / (float)TN), x2 = x * x;
    float raw = F_LAW * x2 * x, ser = raw * F_FLOOR / (raw + F_FLOOR), f = ser + LP_F1 * x, fc = ser + COMBO_F1 * x;
    float fg = F_GATE_LO + F_GATE_HI * (x < 1.0f ? x : 1.0f);
    if (f > fmax) f = fmax;
    if (fg > fmax) fg = fmax;
    if (fc > fmax) fc = fmax;
    tab_g[0][i] = tan_init(VD_PI * f / sr);
    tab_g[1][i] = tan_init(VD_PI * fc / sr);
    tab_g[2][i] = tan_init(VD_PI * fg / sr);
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

/* The firmware is built with -ffast-math, which may drop "x != x" style tests: look at the bits instead. */
static inline int finite_f(float v) { union { float f; uint32_t u; } b; b.f = v; return (b.u & 0x7F800000u) != 0x7F800000u; }
static inline float sane(float v, float lo, float hi) { return !finite_f(v) || v < lo ? lo : (v > hi ? hi : v); }   /* NaN, inf -> lo */

void rp_lpg_render(int track, const rp_lpg_in *in, float *io, int frames)
{
  if (track < 0 || track >= RP_TRACKS || frames <= 0) return;
  lpg *l = &L[track];
  int mode = in->mode < 0 ? 0 : (in->mode > 2 ? 2 : in->mode);
  float cv_t = sane(in->cv, 0.0f, X_MAX), decay = sane(in->decay, 0.0f, 1.0f), reso = sane(in->reso, 0.0f, 1.0f);

  if (decay != l->decay_in) { l->decay_in = decay; l->kr = kr0 * vd_exp2(-T_REL_OCT * decay); }
  if (reso != l->reso_in) {
    l->reso_in = reso; l->k_target = 2.0f * vd_exp2(reso * K_OCT);
    float u = (reso - LP_RES_R0) * (1.0f / (LP_RES_R1 - LP_RES_R0));
    u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
    u = u * u * (3.0f - 2.0f * u) * LP_RES_A;      /* smoothstep: the knee fades in without a corner */
    l->ra_t = u * u;
  }
  if (mode != l->mode) {
    if (l->mode >= 0) { l->old_mode = l->mode; l->xf = 1.0f; }
    l->mode = mode;
  }
  if (in->strike > 0.0f) l->q += sane(in->strike, 0.0f, X_MAX);
  if (l->q > X_MAX) l->q = X_MAX;

  float x = l->x, q = l->q, m = l->m, cv = l->cv, k = l->k, ic1 = l->ic1, ic2 = l->ic2, bp = l->bp, xf = l->xf;
  const float k_t = l->k_target, kr = l->kr, ra_t = mode == 0 ? l->ra_t : 0.0f;
  float ra = l->ra;
  const float *tg = tab_g[mode], *ta = tab_a[mode];
  const float *og = tab_g[l->old_mode < 0 ? mode : l->old_mode], *oa = tab_a[l->old_mode < 0 ? mode : l->old_mode];

  for (int i = 0; i < frames; i++) {
    /* --- the vactrol --- */
    cv += (cv_t - cv) * k_cv; k += (k_t - k) * k_reso;
    float dq = q * ka_strike; q -= dq; x += dq;
    float d = x - cv;
    if (d < 0.0f) x -= d * ka_cv;
    else {
      float hold = 1.0f - 4.0f * q;                /* the LED is still flashing: the LDR cannot let go yet */
      if (hold > 0.0f) x -= d * (REL_C + (1.0f - REL_C) * x) * kr * (1.0f - MEM_B * m) * hold;
    }
    if (x > X_MAX) x = X_MAX;
    float xm = x < 1.0f ? x : 1.0f;
    m += (xm - m) * (xm > m ? k_mem_up : k_mem_down);

    /* --- conductance -> cutoff and level --- */
    float fi = x * ((float)TN / X_MAX);
    int   n = (int)fi; float fr = fi - (float)n;
    float g = tg[n] + (tg[n + 1] - tg[n]) * fr, a = ta[n] + (ta[n + 1] - ta[n]) * fr;
    if (xf > 0.0f) {                               /* a mode change: slide from the old curves */
      float g0 = og[n] + (og[n + 1] - og[n]) * fr, a0 = oa[n] + (oa[n + 1] - oa[n]) * fr;
      g += (g0 - g) * xf; a += (a0 - a) * xf;
      xf -= xf_step;
    }
    if (ra_t > 0.0f || ra > 1e-9f) {               /* LOWPASS, high RESO: the level follows the light (smoothed like k) */
      ra += (ra_t - ra) * k_reso;
      float x2 = x * x, al = x2 * (1.0f + ra) / (x2 + ra + 1e-30f);
      if (al < a) a = al;
    }

    /* --- the 2-pole (TPT), feedback saturated by the band-pass level --- */
    float e1 = 1.0f + bp * bp * SAT_C;
    float a1 = e1 / (e1 * (1.0f + g * (g + 2.0f)) - g * (2.0f - k));   /* = 1 / (1 + g (g + k_eff)) */
    float a2 = g * a1;
    float v3 = io[i] - ic2;
    float v1 = a1 * ic1 + a2 * v3;
    float v2 = ic2 + g * v1;
    ic1 = 2.0f * v1 - ic1 + 1e-20f;                /* the tiny bias keeps the idle states off denormals */
    ic2 = 2.0f * v2 - ic2 + 1e-20f;
    bp = v1;
    if (v2 > 1.0f) v2 = 2.0f - 1.0f / v2;          /* the output stage's soft knee: untouched below 1, never beyond 2 */
    else if (v2 < -1.0f) v2 = -2.0f - 1.0f / v2;
    io[i] = v2 * a;
  }

  /* once per chunk: flush what decays towards denormals, and stop anything that went wrong from sticking */
  if (q < 1e-6f) { x += q; q = 0.0f; }
  if (cv_t <= 0.0f && cv < 1e-7f) { cv = 0.0f; if (x < 1e-6f) x = 0.0f; }
  if (m < 1e-7f) m = 0.0f;
  if (xf < 0.0f) xf = 0.0f;
  if (!finite_f(ic1) || !finite_f(ic2) || !finite_f(bp)) ic1 = ic2 = bp = 0.0f;              /* inf / NaN input */
  if (!finite_f(x) || !finite_f(m) || !finite_f(q) || !finite_f(cv)) x = m = q = cv = 0.0f;
  if (ra < 1e-9f && ra_t <= 0.0f) ra = 0.0f;
  l->x = x; l->q = q; l->m = m; l->cv = cv; l->k = k; l->ic1 = ic1; l->ic2 = ic2; l->bp = bp; l->xf = xf; l->ra = ra;
  l->glow = x < 1.0f ? x : 1.0f;
}
