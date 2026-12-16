/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_comp.c: an optical levelling amplifier on the master (in the manner of the Teletronix LA-2A).
 *
 * WHAT IT MODELS
 *   The levelling amplifier has no threshold, ratio, attack or release controls: an electroluminescent panel shines on
 *   a cadmium-sulphide photoresistor (the "T4" cell) which pulls the signal down, and everything it does is the
 *   physics of that cell. PEAK REDUCTION is how hard the sidechain drives the lamp, GAIN is the make-up amplifier.
 *     - The sidechain listens to the signal AFTER the cell (feedback detector): the more it reduces, the less it sees,
 *       which gives the soft, self-correcting curve (about 3:1) and makes attack and release depend on the depth.
 *     - The cell answers light within ~10 ms, but lets go in two stages: about half of the reduction is gone within
 *       ~60 ms, the rest takes one to several seconds – and the longer and harder it was lit, the slower (the cell
 *       "remembers" light).
 *     - A valve output stage and transformer: a little even + odd harmonic warmth when pushed, clean when not.
 *
 * HOW
 *   per sample: gain cell (interpolated gain) -> make-up -> valve curve -> 5 Hz DC block (the transformer);
 *               sidechain rectifier (stereo-linked: the louder side) with a short peak follower (the lamp).
 *               The follower runs on the INPUT and the cell's own reduction is subtracted afterwards: the same
 *               feedback law (the sidechain sees input minus reduction), but the follower's 15 ms fall time is not
 *               inside the loop, so the loop is first order and cannot overshoot or ring.
 *   every ~0.35 ms (an internal clock, so the result does not depend on the caller's chunk size):
 *     level in dB -> soft-knee gain computer -> the cell, all in dB of gain reduction:
 *       f  the fast part:  attack 25 ms (closed loop: ~10 ms), release 60 ms
 *       s  the cell's memory: charges towards f over ~0.7 s, discharges over 1 .. 4.5 s
 *       m  how long / hard it has been lit lately: stretches the discharge of s
 *       reduction r = f while compressing;  on release r = f + 0.35 (s - f): 65 % fast, 35 % slow
 *     COMPRESS: pure feedback, slope 2 dB per dB of output over threshold = 3:1, loop gain 2.
 *     LIMIT:    the sidechain also sees a little of the input (the real unit re-feeds the sidechain too): 12:1 with a
 *               loop gain of only 3, so it stays as well damped as COMPRESS. See notes/fx.md for the algebra.
 */
#include "rp.h"

#define KNEE_C   10.0f            /* knee width, dB: very soft in COMPRESS */
#define KNEE_L   5.0f
#define SLOW_MIX 0.35f            /* share of the release that is slow */
#define MAX_GR   36.0f            /* the cell runs out of range */
#define TUBE_B   0.12f            /* bias of the valve curve: the even harmonics */
#define TUBE_C   2.4f             /* where it clips: the odd harmonics (1.4 % third at full scale, ~0 at -20 dB) */

static struct {
  float sr;
  int   K, cnt;                   /* control every K samples */
  float env, kda, kdr;            /* the lamp: peak follower */
  float f, s, m, r;               /* the cell, dB */
  float ka, kr, kc, kd, km;
  float g, dg;                    /* the gain cell: now, and its step per sample */
  float mk, mkt, kmk;             /* make-up gain, smoothed */
  float xf, xstep;                /* bypass crossfade: 0 = bypassed, 1 = in */
  float hxl, hyl, hxr, hyr, hpr;  /* DC block */
  float tb0, tnorm;               /* the valve curve's offset and small-signal normalisation */
  float gainc; int primed, started;
} C;

static inline float coef(float seconds, float rate) { return 1.0f - vd_exp2(-1.442695f / (seconds * rate)); }

static void dyn_reset(void)
{
  C.env = 0.0f; C.f = C.s = C.m = C.r = 0.0f; C.g = 1.0f; C.dg = 0.0f; C.cnt = 0;
  C.hxl = C.hyl = C.hxr = C.hyr = 0.0f;
}

void rp_comp_init(float sr)
{
  memset(&C, 0, sizeof C);
  if (sr < 8000.0f) sr = 8000.0f;
  C.sr = sr;
  C.K = (int)(sr / 12000.0f + 0.5f); if (C.K < 1) C.K = 1;
  float cr = sr / (float)C.K;
  C.kda = coef(0.001f, sr); C.kdr = coef(0.015f, sr);
  C.ka = coef(0.025f, cr); C.kr = coef(0.060f, cr);
  C.kc = coef(0.7f, cr);   C.kd = coef(1.0f, cr);  C.km = coef(3.0f, cr);
  C.kmk = coef(0.02f, sr);
  C.xstep = 1.0f / (0.015f * sr);
  C.hpr = 1.0f - VD_TAU * 5.0f / sr;
  C.tb0 = TUBE_B - TUBE_B * TUBE_B * TUBE_B / (3.0f * TUBE_C * TUBE_C);
  C.tnorm = 1.0f / (1.0f - TUBE_B * TUBE_B / (TUBE_C * TUBE_C));
  C.mk = C.mkt = 1.0f; C.gainc = -1.0f;
  dyn_reset();
}

/* the valve stage: a biased cubic, unity gain and no offset for small signals */
static inline float tube(float x)
{
  float v = x + TUBE_B;
  v = v > TUBE_C ? TUBE_C : (v < -TUBE_C ? -TUBE_C : v);
  v -= v * v * v * (1.0f / (3.0f * TUBE_C * TUBE_C));
  return (v - C.tb0) * C.tnorm;
}

/* the sidechain and the cell, once every K samples */
static void control(float thr, float slope, float alpha, float knee)
{
  /* what the sidechain sees is the signal after the cell: the input level minus the reduction now in force */
  float lvl = 6.0206f * vd_log2(C.env + 1e-10f) - C.r;
  float over = lvl - thr + alpha * C.r, u;
  if (over <= -0.5f * knee) u = 0.0f;
  else if (over < 0.5f * knee) { float t = over + 0.5f * knee; u = slope * t * t / (2.0f * knee); }
  else u = slope * over;
  if (u > MAX_GR) u = MAX_GR;

  float f = C.f, s = C.s, m = C.m;
  f += (u - f) * (u > f ? C.ka : C.kr);
  if (f > s) s += (f - s) * C.kc;                                /* being lit: the memory charges */
  else       s += (f - s) * C.kd * 6.0f / (6.0f + 3.5f * m);     /* letting go: 1 s when fresh .. 4.5 s when soaked */
  m += (s - m) * C.km;
  if (f < 1e-5f && u <= 0.0f) f = 0.0f;                          /* no denormals in long silences */
  if (s < 1e-5f) s = 0.0f;
  if (m < 1e-5f) m = 0.0f;
  C.f = f; C.s = s; C.m = m;
  C.r = s > f ? f + SLOW_MIX * (s - f) : f;
  C.dg = (vd_exp2(-0.166096f * C.r) - C.g) / (float)C.K;
}

void rp_comp_process(float *l, float *r, int frames)
{
  const int on = RP.fx[RP_FX_COMP_ON] >= 0.5f;
  if (!C.started) { C.started = 1; C.xf = on ? 1.0f : 0.0f; }      /* the first block after init: no fade-in from dry */
  if (!on && C.xf <= 0.0f) { dyn_reset(); C.primed = 0; return; }   /* fully bypassed: bit-exact, no CPU */

  const float peak = vd_clamp(RP.fx[RP_FX_COMP_PEAK], 0.0f, 1.0f);
  const int limit = RP.fx[RP_FX_COMP_MODE] >= 0.5f;
  /* PEAK REDUCTION drives the sidechain = lowers the threshold: +12 dBFS (never reached) .. -40 dBFS */
  const float thr = peak > 0.0f ? 12.0f - 52.0f * peak : 200.0f;
  const float slope = limit ? 3.6667f : 2.0f, alpha = limit ? 0.18182f : 0.0f, knee = limit ? KNEE_L : KNEE_C;
  float gn = vd_clamp(RP.fx[RP_FX_COMP_GAIN], 0.0f, 1.0f);
  if (gn != C.gainc) { C.gainc = gn; C.mkt = vd_exp2(gn * (24.0f / 6.0206f)); }
  if (!C.primed) { C.mk = C.mkt; C.primed = 1; }

  float env = C.env, g = C.g, mk = C.mk, xf = C.xf;
  const float xt = on ? 1.0f : 0.0f;
  for (int i = 0; i < frames; i++) {
    const float il = l[i], ir = r[i];
    g += C.dg;
    float yl = il * g, yr = ir * g;
    float al = vd_absf(il), ar = vd_absf(ir), rect = (al > ar ? al : ar) + 1e-12f;
    env += (rect - env) * (rect > env ? C.kda : C.kdr);
    if (++C.cnt >= C.K) { C.cnt = 0; C.env = env; C.g = g; control(thr, slope, alpha, knee); }
    mk += (C.mkt - mk) * C.kmk;
    float tl = tube(yl * mk), tr = tube(yr * mk);
    float ol = tl - C.hxl + C.hpr * C.hyl; C.hxl = tl; C.hyl = vd_absf(ol) < 1e-15f ? 0.0f : ol;
    float orr = tr - C.hxr + C.hpr * C.hyr; C.hxr = tr; C.hyr = vd_absf(orr) < 1e-15f ? 0.0f : orr;
    if (xf < xt) { xf += C.xstep; if (xf > 1.0f) xf = 1.0f; }
    else if (xf > xt) { xf -= C.xstep; if (xf < 0.0f) xf = 0.0f; }
    l[i] = il + xf * (ol - il);
    r[i] = ir + xf * (orr - ir);
  }
  C.env = env; C.g = g; C.mk = mk; C.xf = xf;
}

float rp_comp_gr_db(void) { return C.r; }
