/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_spring.c: the spring reverb (a three-spring tank in the Buchla Music Easel / 200-series tradition).
 *
 * WHAT IT MODELS
 *   A helical spring is a dispersive waveguide: below a transition frequency (a few kHz) high frequencies travel
 *   slower than low ones, so every echo of a click comes back as a rising "chirp" – the drip / boing of a spring tank –
 *   and each further round trip stretches the chirp more. Above the transition frequency very little gets through.
 *   (Parametric spring reverberation: Välimäki, Parker, Abel 2010; Parker & Bilbao 2009. The structure below is ours.)
 *
 * HOW
 *   mono send -> pre-drive (soft saturation: the input transducer) -+-> LOW BAND, at a reduced internal rate fi ~ 7.4 kHz
 *                                                                   |     (so the internal Nyquist IS the transition
 *                                                                   |     frequency, ~3.7 kHz, and a plain first-order
 *                                                                   |     allpass behaves like the "stretched" allpass of
 *                                                                   |     the literature at 1/6 of the cost):
 *                                                                   |     3 springs of different length, each a loop of
 *                                                                   |       [chirp cascade: 44..60 first-order allpasses]
 *                                                                   |       -> delay line -> [slowly, randomly modulated
 *                                                                   |       allpass: the spring never sits still]
 *                                                                   |       -> damping -> feedback (sets the RT60)
 *                                                                   |     two taps per spring, different for L and R
 *                                                                   +-> HIGH BAND, full rate, quiet and heavily damped:
 *                                                                         a small diffusing loop for what real tanks
 *                                                                         leak above the transition frequency ("air")
 *   Everything at the internal rate is rendered block-wise (the loops are far longer than a block), cascade section by
 *   section, so the allpass coefficient and state sit in registers. Polyphase Kaiser FIRs go down to fi and back up.
 *   All times are in seconds, so the character is the same at 44.1k .. 96k (fi is 7.35 .. 8.0 kHz depending on the rate).
 *
 * SAFETY
 *   Each loop holds a soft clipper (unity gain for small signals, so it does not touch the decay time) and the wet sum
 *   is soft clipped: bounded for any input. A 1e-18 bias keeps every recursive state away from denormals.
 *   Output does not depend on how the caller chops the stream into chunks (the internal clock is the sample count).
 */
#include "rp.h"

#define NSPR   3
#define MAXM   72                 /* chirp allpasses per spring (60 at fi = 7.35 kHz, scaled with fi) */
#define DLN    512                /* spring delay lines, internal-rate samples (longest loop ~41 ms = 330) */
#define DLM    (DLN - 1)
#define FIRP   8                  /* FIR taps per polyphase branch */
#define MAXD   24                 /* largest decimation factor (192 kHz) */
#define INN    256                /* input ring >= FIRP * MAXD */
#define HDN    8192               /* high band loop delay, full rate (23 ms at 192 kHz = 4474) */
#define HAN    1024               /* high band diffuser allpasses (3.1 ms at 192 kHz = 597) */
#define NHAP   2
#define TINY   1e-18f

/* smoothed, block-rate coefficients */
enum { P_G0, P_G1, P_G2, P_IG0, P_IG1, P_IG2, P_B0, P_B1, P_B2, P_GH, P_A, P_EMPH, P_KT, P_HLEV, NP };

typedef struct {
  float ap[MAXM];                 /* chirp cascade states */
  float dl[DLN];
  float mst, mc, mct;             /* modulated allpass: state, coefficient, where it is wandering to */
  int   mcnt;                     /* internal samples until it picks a new place */
  float lp;                       /* damping lowpass */
  int   M, len, tl, tr;           /* sections, delay length, the two output taps */
} spring;

static struct {
  float sr, fi;
  int   D, N;                     /* decimation factor, FIR length = FIRP * D */
  int   ph;                       /* full-rate samples since the last internal sample, 0..D-1 */
  int   primed;                   /* 0 until the first process call: parameters snap instead of gliding */
  float fxc[4];                   /* the RP.fx values the targets below were computed from */
  float cur[NP], tgt[NP];
  float ksm;                      /* smoothing per internal sample */
  float dr, drt, dmk, dmkt, kfull;/* pre-drive and its make-up, smoothed per sample */
  float mg, mgt, mstep;           /* return level, linear ramp (reaches 0 exactly) */
  /* down / up sampling */
  float fir[FIRP * MAXD];
  float fup[MAXD][FIRP];
  float ring[2 * INN]; int rpos;
  float hl[2 * FIRP], hr[2 * FIRP]; int hpos;
  /* low band */
  spring sp[NSPR];
  int   w;                        /* write index of all three delay lines */
  float kd, kmod;                 /* damping lowpass, modulation slew */
  float eq_hp, k_hp, eq_lp, k_emph;   /* input equaliser states / coefficients */
  float tl, tr;                   /* output tone lowpass */
  float zl, zr;                   /* droop compensation (previous sample) */
  uint32_t rng;
  /* high band */
  float hp1, hp2, k_hhp, hlp, k_hlp;
  float hd[HDN]; int hw, hlen, htl, htr;
  float ha[NHAP][HAN]; int haw, halen[NHAP];
} S;

static const float SPR_T[NSPR]  = { 0.0413f, 0.0337f, 0.0271f };   /* round-trip times, seconds */
static const int   SPR_M[NSPR]  = { 60, 52, 44 };                  /* chirp sections at fi = 7350 Hz */
static const float SPR_TL[NSPR] = { 0.23f, 0.61f, 0.43f };         /* output taps as a fraction of the delay line */
static const float SPR_TR[NSPR] = { 0.67f, 0.29f, 0.83f };
static const float SPR_PL[NSPR] = { 1.0f, 0.25f, 0.7f };           /* each spring leans to one side */
static const float SPR_PR[NSPR] = { 0.25f, 1.0f, 0.7f };
static const float SPR_SG[NSPR] = { 1.0f, -1.0f, 1.0f };           /* feedback sign: different mode patterns */
static const float HAP_T[NHAP]  = { 0.00137f, 0.00311f };
#define HB_T      0.0233f
#define HAP_G     0.55f
#define LOOP_LIM  1.5f            /* soft clip level inside the spring loops */
#define WET_LIM   2.0f            /* soft clip level of the wet sum */
#define RT_CAL(q) (1.0f + 0.62f * (q) / (0.8f + (q)))   /* measured: Schroeder RT60 vs loop gain, see test_spring.c */
#define DROOP_C   0.30f           /* first-order lift towards the internal Nyquist: undoes the FIRs' droop */

static inline float expneg(float x) { return vd_exp2(-1.442695f * x); }

/* cubic soft clip: slope 1 at 0, reaches +-lim at |x| = 1.5 lim and stays there */
static inline float sclip(float x, float lim)
{
  float m = 1.5f * lim;
  x = x > m ? m : (x < -m ? -m : x);
  return x - x * x * x * (4.0f / (27.0f * lim * lim));
}

static float bessel_i0(float x)
{
  float s = 1.0f, t = 1.0f, h = 0.5f * x;
  for (int k = 1; k < 24; k++) { t *= h / (float)k; s += t * t; }
  return s;
}

static float rnd(void)   /* -1..1; our own generator: the shared vd_rand belongs to the control flow too */
{
  uint32_t x = S.rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; S.rng = x;
  return (float)(int32_t)x * (1.0f / 2147483648.0f);
}

void rp_spring_init(float sr)
{
  memset(&S, 0, sizeof S);
  if (sr < 8000.0f) sr = 8000.0f;
  if (sr > 192000.0f) sr = 192000.0f;
  S.sr = sr;
  int D = (int)(sr / 7400.0f + 0.5f);
  S.D = D < 1 ? 1 : (D > MAXD ? MAXD : D);
  S.fi = sr / (float)S.D;
  S.N = FIRP * S.D;
  S.rng = 0x52454450u;

  /* Kaiser-windowed sinc, -6 dB at 0.46 fi. beta 3.6 ~ 42 dB: images and aliases sit near fi/2, under the tail. */
  {
    const float beta = 3.6f, fc = 0.46f / (float)S.D, c = 0.5f * (float)(S.N - 1), i0b = bessel_i0(beta);
    float sum = 0.0f;
    for (int i = 0; i < S.N; i++) {
      float t = (float)i - c, u = t / (c + 0.5f);
      float win = bessel_i0(beta * vd_sqrt(1.0f - u * u)) / i0b;
      float sinc = vd_absf(t) < 1e-4f ? 2.0f * fc : vd_sin(fc * t) / (VD_PI * t);
      S.fir[i] = sinc * win; sum += S.fir[i];
    }
    for (int i = 0; i < S.N; i++) S.fir[i] /= sum;
    /* one branch per phase, oldest sample first, each normalised to unity DC gain (no ripple at fi) */
    for (int p = 0; p < S.D; p++) {
      float ps = 0.0f;
      for (int k = 0; k < FIRP; k++) { S.fup[p][k] = S.fir[p + (FIRP - 1 - k) * S.D]; ps += S.fup[p][k]; }
      for (int k = 0; k < FIRP; k++) S.fup[p][k] /= ps;
    }
  }

  for (int s = 0; s < NSPR; s++) {
    spring *sp = &S.sp[s];
    int m = (int)((float)SPR_M[s] * S.fi / 7350.0f + 0.5f);   /* the same chirp length in seconds at every rate */
    sp->M = m > MAXM ? MAXM : m;
    /* an allpass delays by 1 sample on average over the band, the modulated one by ~1 more */
    int len = (int)(SPR_T[s] * S.fi + 0.5f) - sp->M - 1;
    sp->len = len < 40 ? 40 : (len > DLN - 8 ? DLN - 8 : len);
    sp->tl = (int)(SPR_TL[s] * (float)sp->len);
    sp->tr = (int)(SPR_TR[s] * (float)sp->len);
    sp->mcnt = 1 + s * 97;
  }
  S.kd     = 1.0f - expneg(VD_TAU * 1200.0f / S.fi);
  S.kmod   = 1.0f - expneg(1.0f / (0.25f * S.fi));
  S.k_hp   = 1.0f - expneg(VD_TAU * 90.0f / S.fi);
  S.k_emph = 1.0f - expneg(VD_TAU * 1500.0f / S.fi);
  S.ksm    = 1.0f - expneg(1.0f / (0.03f * S.fi));
  S.kfull  = 1.0f - expneg(1.0f / (0.02f * sr));
  S.mstep  = 1.0f / (0.02f * sr);

  S.k_hhp = 1.0f - expneg(VD_TAU * 4000.0f / sr);
  S.k_hlp = 1.0f - expneg(VD_TAU * 6500.0f / sr);
  S.hlen = (int)(HB_T * sr); if (S.hlen > HDN - 4) S.hlen = HDN - 4;
  S.htl = (int)(0.41f * (float)S.hlen); S.htr = (int)(0.67f * (float)S.hlen);
  for (int a = 0; a < NHAP; a++) { S.halen[a] = (int)(HAP_T[a] * sr); if (S.halen[a] > HAN - 4) S.halen[a] = HAN - 4; }
}

/* M first-order allpasses over a block of ni samples (ni a compile-time constant at every call) */
static inline __attribute__((always_inline)) void cascade(float *ap, int M, float a, float *buf, const int ni)
{
  float b[8];
  for (int j = 0; j < ni; j++) b[j] = buf[j];
  for (int m = 0; m < M; m++) {
    float st = ap[m];
    for (int j = 0; j < ni; j++) { float x = b[j], y = a * x + st; st = x - a * y; b[j] = y; }
    ap[m] = st;
  }
  for (int j = 0; j < ni; j++) buf[j] = b[j];
}

/* RP.fx -> coefficient targets. A handful of vd_exp2, only when a knob moved. */
static void targets(void)
{
  float mix = vd_clamp(RP.fx[RP_FX_SPRING_MIX], 0.0f, 1.0f), dec = vd_clamp(RP.fx[RP_FX_SPRING_DECAY], 0.0f, 1.0f);
  float tone = vd_clamp(RP.fx[RP_FX_SPRING_TONE], 0.0f, 1.0f), drip = vd_clamp(RP.fx[RP_FX_SPRING_DRIP], 0.0f, 1.0f);
  if (S.primed && mix == S.fxc[0] && dec == S.fxc[1] && tone == S.fxc[2] && drip == S.fxc[3]) return;
  S.fxc[0] = mix; S.fxc[1] = dec; S.fxc[2] = tone; S.fxc[3] = drip;

  float rt = 0.5f * vd_exp2(3.585f * dec);                       /* 0.5 .. 6 s */
  /* The damping takes highs out of every round trip, so the broadband decay is shorter than the loop gain alone
     says; RT_CAL (measured, see test_spring.c) puts the labelled time back on the knob at mid TONE. */
  float q = 0.15f * vd_exp2(4.3f * (1.0f - tone));               /* highs decay (1 + q) times faster: 0.15 .. 3 */
  float rtc = rt * RT_CAL(q);
  for (int s = 0; s < NSPR; s++) {
    float g = vd_exp2(-9.966f * SPR_T[s] / rtc);                 /* -60 dB after rt seconds of round trips */
    S.tgt[P_G0 + s] = g * SPR_SG[s];
    /* a longer decay rings up louder: take half of that back (in dB), the rest is what a long spring sounds like */
    S.tgt[P_IG0 + s] = 0.55f * vd_sqrt(vd_sqrt(1.0f - g * g));
    S.tgt[P_B0 + s] = 1.0f - vd_exp2(q * vd_log2(g));            /* the lowpassed share of each round trip */
  }
  S.tgt[P_GH]   = vd_exp2(-9.966f * HB_T / (0.2f + 0.25f * rt)); /* the high band dies much sooner */
  S.tgt[P_A]    = 0.50f + 0.22f * drip;                          /* more of the delay piles up under the transition */
  S.tgt[P_EMPH] = 0.3f + 1.3f * drip;                            /* lift the band where the chirp lives */
  float kt = 1.0f - expneg(VD_TAU * 900.0f * vd_exp2(3.0f * tone) / S.fi);
  S.tgt[P_KT]   = kt;
  S.tgt[P_HLEV] = 0.5f * tone * tone;
  S.drt  = 0.5f * vd_exp2(3.2f * drip);                          /* 0.5 .. 4.6 into the saturator */
  S.dmkt = 1.0f / vd_sqrt(S.drt);                                /* half of the drive is given back as level */
  S.mgt  = mix * mix;
  if (!S.primed) {
    for (int i = 0; i < NP; i++) S.cur[i] = S.tgt[i];
    S.dr = S.drt; S.dmk = S.dmkt; S.mg = S.mgt;
    S.primed = 1;
  }
}

/* n <= RP_MAX_CHUNK frames */
static void block(const float *in, float *l, float *r, int n)
{
  float xi[RP_MAX_CHUNK], yl[RP_MAX_CHUNK], yr[RP_MAX_CHUNK], hbl[RP_MAX_CHUNK], hbr[RP_MAX_CHUNK];
  const int D = S.D, N = S.N;
  int ph = S.ph, ni = 0;

  /* ---- A: full rate in: drive, high band, down to the internal rate ---- */
  {
    float dr = S.dr, dmk = S.dmk, hp1 = S.hp1, hp2 = S.hp2, hlp = S.hlp;
    const float drt = S.drt, dmkt = S.dmkt, kf = S.kfull, khp = S.k_hhp, klp = S.k_hlp, gh = S.cur[P_GH];
    int rpos = S.rpos, hw = S.hw, haw = S.haw;
    for (int i = 0; i < n; i++) {
      dr += (drt - dr) * kf; dmk += (dmkt - dmk) * kf;
      float x = sclip(in[i] * dr, 1.0f) * dmk + TINY;           /* the transducer runs out of travel, softly */
      S.ring[rpos] = S.ring[rpos + INN] = x;
      /* high band: what is above the transition frequency, through a small damped diffusing loop */
      hp1 += khp * (x - hp1); float h = x - hp1;
      hp2 += khp * (h - hp2); h -= hp2;
      float fb = S.hd[(hw - S.hlen) & (HDN - 1)];
      hlp += klp * (fb - hlp);
      float v = 0.5f * h + gh * hlp + TINY;
      for (int a = 0; a < NHAP; a++) {
        float d = S.ha[a][(haw - S.halen[a]) & (HAN - 1)];
        float y = d - HAP_G * v;
        S.ha[a][haw] = v + HAP_G * y;
        v = y;
      }
      S.hd[hw] = v;
      hbl[i] = S.hd[(hw - S.htl) & (HDN - 1)];
      hbr[i] = -S.hd[(hw - S.htr) & (HDN - 1)];
      hw = (hw + 1) & (HDN - 1); haw = (haw + 1) & (HAN - 1);
      if (++ph == D) {
        ph = 0;
        const float *w = &S.ring[(rpos - N + 1) & (INN - 1)];
        float a0 = 0.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;      /* four sums: no N-long chain of dependent adds */
        for (int k = 0; k < N; k += 4) {
          a0 += S.fir[k] * w[k]; a1 += S.fir[k + 1] * w[k + 1]; a2 += S.fir[k + 2] * w[k + 2]; a3 += S.fir[k + 3] * w[k + 3];
        }
        xi[ni++] = (a0 + a1) + (a2 + a3);
      }
      rpos = (rpos + 1) & (INN - 1);
    }
    S.dr = dr; S.dmk = dmk; S.hp1 = hp1; S.hp2 = hp2; S.hlp = hlp; S.rpos = rpos; S.hw = hw; S.haw = haw;
  }

  /* ---- B: the tank, ni samples at the internal rate ---- */
  if (ni > 0) {
    {
      float k = S.ksm * (float)ni; if (k > 1.0f) k = 1.0f;       /* one glide step for the block */
      for (int i = 0; i < NP; i++) S.cur[i] += (S.tgt[i] - S.cur[i]) * k;
    }
    {
      /* no DC and no rumble into the springs; then the drip emphasis */
      float hp = S.eq_hp, lp = S.eq_lp; const float e = S.cur[P_EMPH];
      for (int j = 0; j < ni; j++) {
        float x = xi[j];
        hp += S.k_hp * (x - hp); x -= hp;
        lp += S.k_emph * (x - lp);
        xi[j] = x + e * (x - lp);
        yl[j] = 0.0f; yr[j] = 0.0f;
      }
      S.eq_hp = hp; S.eq_lp = lp;
    }
    const int w = S.w;
    const float a = S.cur[P_A], kd = S.kd, kmod = S.kmod;
    for (int s = 0; s < NSPR; s++) {
      spring *sp = &S.sp[s];
      float buf[RP_MAX_CHUNK];
      float c = sp->mc, mst = sp->mst, lp = sp->lp;
      const float g = S.cur[P_G0 + s], ig = S.cur[P_IG0 + s], beta = S.cur[P_B0 + s];
      for (int j = 0; j < ni; j++) {
        if (--sp->mcnt <= 0) {                        /* the spring drifts somewhere else every 0.15 .. 0.5 s */
          sp->mct = 0.45f * rnd();
          sp->mcnt = (int)(S.fi * (0.325f + 0.175f * rnd()));
        }
        c += (sp->mct - c) * kmod;
        float d = sp->dl[(w + j - sp->len) & DLM];
        float y = c * d + mst; mst = d - c * y;       /* an allpass whose delay wanders by about +-1 sample */
        lp += kd * (y - lp);
        y += beta * (lp - y);                         /* highs lose a little on every round trip */
        buf[j] = sclip(xi[j] * ig + g * y + TINY, LOOP_LIM);
      }
      sp->mc = c; sp->mst = mst; sp->lp = lp;
      /* The chirp cascade: more than half of the whole reverb's work. With the block length a constant the compiler
         keeps the block in registers and each section costs one load, one store and four operations per sample. */
      switch (ni) {
        case 1: cascade(sp->ap, sp->M, a, buf, 1); break;
        case 2: cascade(sp->ap, sp->M, a, buf, 2); break;
        case 3: cascade(sp->ap, sp->M, a, buf, 3); break;
        case 4: cascade(sp->ap, sp->M, a, buf, 4); break;
        case 5: cascade(sp->ap, sp->M, a, buf, 5); break;
        case 6: cascade(sp->ap, sp->M, a, buf, 6); break;
        case 7: cascade(sp->ap, sp->M, a, buf, 7); break;
        case 8: cascade(sp->ap, sp->M, a, buf, 8); break;
        default:                                      /* only below 26 kHz, where a block holds more */
          for (int m = 0; m < sp->M; m++) {
            float st = sp->ap[m];
            for (int j = 0; j < ni; j++) { float x = buf[j], y = a * x + st; st = x - a * y; buf[j] = y; }
            sp->ap[m] = st;
          }
      }
      const float pl = SPR_PL[s], pr = SPR_PR[s];
      for (int j = 0; j < ni; j++) {
        sp->dl[(w + j) & DLM] = buf[j];
        yl[j] += pl * sp->dl[(w + j - sp->tl) & DLM];
        yr[j] += pr * sp->dl[(w + j - sp->tr) & DLM];
      }
    }
    S.w = (w + ni) & DLM;
    {
      /* TONE on the way out, and the lift that undoes the resampling filters' droop near the transition frequency */
      float tl = S.tl, tr = S.tr, zl = S.zl, zr = S.zr; const float kt = S.cur[P_KT];
      const float c1 = 1.0f / (1.0f - DROOP_C), c2 = DROOP_C / (1.0f - DROOP_C);
      for (int j = 0; j < ni; j++) {
        tl += kt * (yl[j] - tl); tr += kt * (yr[j] - tr);
        yl[j] = c1 * tl - c2 * zl; zl = tl;
        yr[j] = c1 * tr - c2 * zr; zr = tr;
      }
      S.tl = tl; S.tr = tr; S.zl = zl; S.zr = zr;
    }
  }

  /* ---- C: back up to full rate, add the high band, return level ---- */
  {
    int j = 0, hpos = S.hpos; ph = S.ph;
    float mg = S.mg; const float mgt = S.mgt, ms = S.mstep, hlev = S.cur[P_HLEV];
    for (int i = 0; i < n; i++) {
      if (++ph == D) {
        ph = 0;
        S.hl[hpos] = S.hl[hpos + FIRP] = yl[j];
        S.hr[hpos] = S.hr[hpos + FIRP] = yr[j];
        j++; hpos = hpos + 1 == FIRP ? 0 : hpos + 1;
      }
      const float *f = S.fup[ph], *al = &S.hl[hpos], *ar = &S.hr[hpos];
      float wl = 0.0f, wr = 0.0f;
      for (int k = 0; k < FIRP; k++) { wl += f[k] * al[k]; wr += f[k] * ar[k]; }
      wl = sclip(wl + hlev * hbl[i], WET_LIM);
      wr = sclip(wr + hlev * hbr[i], WET_LIM);
      if (mg < mgt) { mg += ms; if (mg > mgt) mg = mgt; }
      else if (mg > mgt) { mg -= ms; if (mg < mgt) mg = mgt; }
      if (mg > 0.0f) { l[i] += wl * mg; r[i] += wr * mg; }
    }
    S.hpos = hpos; S.mg = mg; S.ph = ph;
  }
}

void rp_spring_process(const float *in, float *l, float *r, int frames)
{
  targets();
  while (frames > 0) {
    int n = frames > RP_MAX_CHUNK ? RP_MAX_CHUNK : frames;
    block(in, l, r, n);
    in += n; l += n; r += n; frames -= n;
  }
}
