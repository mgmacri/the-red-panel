/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_fx_params.c: the parameter table of the two master effects (spring reverb, optical levelling
 * amplifier) and the master level, and how their values read in natural units.
 *
 * The mappings printed here are the ones rp_spring.c and rp_comp.c use: keep the three files in step.
 * MASTER is applied in main.c with a square law (gain = knob * knob); it reads in dB of that law here.
 * The leveller's PEAK RD default (0.44) is voiced on the factory demo (notes/sound-qa.md): ~2.5 dB of gain reduction on
 * average. Its make-up is in MASTER (0.80 -> 0.88, +1.66 dB), not in GAIN: GAIN's default is unity (tests/native/test_comp.c
 * pins it), and MASTER sits right after the leveller. Result: the loudness of the old setting (mix ~-18.5 dBFS RMS),
 * peaks under -1 dBFS before the soft clip.
 */
#include "rp.h"

static const char *const CH_MODE[] = { "COMPRESS", "LIMIT" };
static const char *const CH_ON[]   = { "OFF", "ON" };

/*                                  id              name               abbr      def    steps bip grp daw choices */
const rp_param_desc RP_FX_PARAM[RP_FX_COUNT] = {
  [RP_FX_SPRING_MIX]   = { "spring_mix",   "Spring Mix",      "SPRING",  0.50f, 0, 0, 0, 1, 0 },
  [RP_FX_SPRING_DECAY] = { "spring_decay", "Spring Decay",    "DECAY",   0.55f, 0, 0, 0, 1, 0 },   /* ~2.0 s */
  [RP_FX_SPRING_TONE]  = { "spring_tone",  "Spring Tone",     "TONE",    0.50f, 0, 1, 0, 1, 0 },
  [RP_FX_SPRING_DRIP]  = { "spring_drip",  "Spring Drip",     "DRIP",    0.40f, 0, 0, 0, 1, 0 },
  [RP_FX_COMP_PEAK]    = { "comp_peak",    "Peak Reduction",  "PEAK RD", 0.44f, 0, 0, 0, 1, 0 },   /* demo: ~2.5 dB */
  [RP_FX_COMP_GAIN]    = { "comp_gain",    "Gain",            "GAIN",    0.00f, 0, 0, 0, 1, 0 },   /* unity */
  [RP_FX_COMP_MODE]    = { "comp_mode",    "Mode",            "MODE",    0.00f, 2, 0, 0, 1, CH_MODE },
  [RP_FX_COMP_ON]      = { "comp_on",      "Leveller",        "ON",      1.00f, 2, 0, 0, 1, CH_ON },
  [RP_FX_MASTER]       = { "master",       "Master",          "MASTER",  0.88f, 0, 0, 0, 1, 0 },   /* -2.2 dB (square law, main.c) */
};

/* ---- small text helpers (no libc): everything stays within 11 characters + the zero ---------------------------- */
static char *put_s(char *p, const char *s) { while (*s) *p++ = *s++; return p; }
static char *put_u(char *p, int v)
{
  char t[10]; int n = 0;
  do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 10);
  while (n) *p++ = t[--n];
  return p;
}
/* one decimal, rounded; sign: 0 = only '-', 1 = always */
static char *put_f1(char *p, float v, int sign)
{
  int t = (int)(v * 10.0f + (v < 0 ? -0.5f : 0.5f));
  if (t < 0) { *p++ = '-'; t = -t; } else if (sign && t > 0) *p++ = '+';
  p = put_u(p, t / 10); *p++ = '.'; *p++ = (char)('0' + t % 10);
  return p;
}

void rp_fx_format(int fx, float norm, char *buf)
{
  char *p = buf;
  float v = vd_clamp(norm, 0.0f, 1.0f);
  if (fx < 0 || fx >= RP_FX_COUNT) { *p = 0; return; }
  const rp_param_desc *d = &RP_FX_PARAM[fx];
  if (d->steps && d->choices) {
    int n = d->steps, i = (int)(v * (float)(n - 1) + 0.5f);
    p = put_s(p, d->choices[i < 0 ? 0 : (i >= n ? n - 1 : i)]);
    *p = 0; return;
  }
  switch (fx) {
    case RP_FX_SPRING_DECAY:                                     /* 0.5 .. 6 s, as rp_spring.c */
      p = put_f1(p, 0.5f * vd_exp2(3.585f * v), 0); p = put_s(p, " s"); break;
    case RP_FX_SPRING_TONE: {                                    /* -50 dark .. +50 bright */
      int t = (int)(v * 100.0f + 0.5f) - 50;
      if (t < 0) { *p++ = '-'; t = -t; } else if (t > 0) *p++ = '+';
      p = put_u(p, t); break;
    }
    case RP_FX_COMP_PEAK:                                        /* the knob's own 0 .. 100 scale */
      p = put_u(p, (int)(v * 100.0f + 0.5f)); break;
    case RP_FX_COMP_GAIN:                                        /* 0 .. +24 dB, as rp_comp.c */
      p = put_f1(p, 24.0f * v, 1); p = put_s(p, " dB"); break;
    case RP_FX_MASTER:                                           /* main.c: gain = knob squared */
      if (v < 0.003f) p = put_s(p, "-inf dB");
      else { p = put_f1(p, 12.0412f * vd_log2(v), 0); p = put_s(p, " dB"); }
      break;
    default:                                                     /* SPRING, DRIP */
      p = put_u(p, (int)(v * 100.0f + 0.5f)); p = put_s(p, " %"); break;
  }
  *p = 0;
}
