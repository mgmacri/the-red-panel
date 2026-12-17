/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_params.c: the table of the 57 track parameters, their names, and their natural units.
 *
 * Every sound parameter is stored normalised (0..1). This file is the one place that knows what a normalised value
 * MEANS: the mapping functions (rp_map.h) turn it into semitones, Hz, seconds or a ratio for the voice and the
 * modulation sources, the inverses go back, and rp_param_format() prints the same number for the display.
 *
 * Curves: rates and times that span decades are exponential (lo * (hi/lo)^v), so a knob feels even across its
 * range. Times that must reach a true zero (sustain duration, portamento) use (2^(8v) - 1) / 255 * max: zero at
 * zero, still exponential in feel. The mod oscillator's HIGH range is a ratio to the principal pitch over six
 * octaves, pulled onto simple ratios when the knob is close to one (harmonic FM where you want it, clangorous
 * in-between ratios when you look for them).
 */
#include "rp_map.h"

static const char *const CH_RANGE[]  = { "LOW", "HIGH" };
static const char *const CH_LPG[]    = { "LOWPASS", "COMBO", "GATE" };
static const char *const CH_ENVMD[]  = { "TRANSIENT", "SUSTAINED", "CYCLE" };
static const char *const CH_TRIG[]   = { "KEY", "PULSER", "BOTH" };
static const char *const CH_PULSE[]  = { "OFF", "FREE", "SYNC" };
static const char *const CH_STAGES[] = { "3", "4", "5" };
static const char *const CH_CLOCK[]  = { "KEY", "PULSER" };
static const char *const CH_COLOR[]  = { "LOW", "FLAT", "HIGH" };

#define O RP_G_OSC
#define T RP_G_TIMBRE
#define M RP_G_MOD
#define L RP_G_LPG
#define E RP_G_ENV
#define S RP_G_SOURCES
#define K RP_G_KEYS
#define X RP_G_MIX
const rp_param_desc RP_PARAM[RP_P_COUNT] = {
  /* id             name             abbr      def     steps bip grp daw choices */
  { "tune",         "Tune",          "TUNE",    0.5f,   49, 1, O, 0, 0 },
  { "fine",         "Fine",          "FINE",    0.5f,    0, 1, O, 0, 0 },
  { "h1",           "Harmonic 1",    "H1",      1.0f,    0, 0, O, 0, 0 },
  { "h2",           "Harmonic 2",    "H2",      0.5f,    0, 0, O, 0, 0 },
  { "h3",           "Harmonic 3",    "H3",      0.3f,    0, 0, O, 0, 0 },
  { "h4",           "Harmonic 4",    "H4",      0.2f,    0, 0, O, 0, 0 },
  { "h5",           "Harmonic 5",    "H5",      0.1f,    0, 0, O, 0, 0 },
  { "h6",           "Harmonic 6",    "H6",      0.05f,   0, 0, O, 0, 0 },
  { "h7",           "Harmonic 7",    "H7",      0.0f,    0, 0, O, 0, 0 },
  { "h8",           "Harmonic 8",    "H8",      0.0f,    0, 0, O, 0, 0 },
  { "scan_center",  "Scan Center",   "CENTER",  0.2f,    0, 0, O, 1, 0 },
  { "scan_width",   "Scan Width",    "WIDTH",   0.4f,    0, 0, O, 1, 0 },
  { "scan_tilt",    "Scan Tilt",     "TILT",    0.5f,    0, 1, O, 1, 0 },
  { "scan_mix",     "Scan Mix",      "S.MIX",   0.0f,    0, 0, O, 0, 0 },
  { "fold",         "Fold",          "FOLD",    0.15f,   0, 0, T, 1, 0 },
  { "sym",          "Symmetry",      "SYM",     0.5f,    0, 1, T, 0, 0 },
  { "wood",         "Wood",          "WOOD",    0.3f,    0, 0, T, 1, 0 },
  { "wood_tone",    "Wood Tone",     "W.TONE",  0.5f,    0, 0, T, 0, 0 },
  { "mod_range",    "Mod Range",     "M.RANGE", 1.0f,    2, 0, M, 0, CH_RANGE },
  { "mod_rate",     "Mod Rate",      "M.RATE",  0.5f,    0, 0, M, 1, 0 },
  { "mod_shape",    "Mod Shape",     "M.SHAPE", 0.0f,    0, 0, M, 0, 0 },
  { "fm",           "FM",            "FM",      0.0f,    0, 0, M, 1, 0 },
  { "am",           "AM",            "AM",      0.0f,    0, 0, M, 0, 0 },
  { "lpg_mode",     "Gate Mode",     "MODE",    0.5f,    3, 0, L, 0, CH_LPG },
  { "lpg_level",    "Gate Level",    "GATE",    0.0f,    0, 0, L, 1, 0 },
  { "lpg_decay",    "Gate Decay",    "DECAY",   0.5f,    0, 0, L, 1, 0 },
  { "lpg_reso",     "Gate Reso",     "RESO",    0.2f,    0, 0, L, 1, 0 },
  { "lpg_vel",      "Gate Velocity", "VEL",     0.6f,    0, 0, L, 0, 0 },
  { "env_atk",      "Env Attack",    "ATTACK",  0.0f,    0, 0, E, 0, 0 },
  { "env_sus",      "Env Sustain",   "SUSTAIN", 0.0f,    0, 0, E, 0, 0 },
  { "env_dec",      "Env Decay",     "E.DECAY", 0.4f,    0, 0, E, 1, 0 },
  { "env_mode",     "Env Mode",      "E.MODE",  0.0f,    3, 0, E, 0, CH_ENVMD },
  { "env_trig",     "Env Trigger",   "E.TRIG",  0.0f,    3, 0, E, 0, CH_TRIG },
  { "pulse_rate",   "Pulser Rate",   "P.RATE",  0.5f,    0, 0, S, 0, 0 },
  { "pulse_mode",   "Pulser Mode",   "P.MODE",  0.0f,    3, 0, S, 0, CH_PULSE },
  { "rnd_rate",     "Random Rate",   "R.RATE",  0.5f,    0, 0, S, 0, 0 },
  { "rnd_smooth",   "Random Smooth", "SMOOTH",  0.0f,    0, 0, S, 0, 0 },
  { "svs_1",        "Stage 1",       "SVS 1",   0.0f,    0, 0, S, 0, 0 },
  { "svs_2",        "Stage 2",       "SVS 2",   0.25f,   0, 0, S, 0, 0 },
  { "svs_3",        "Stage 3",       "SVS 3",   0.5f,    0, 0, S, 0, 0 },
  { "svs_4",        "Stage 4",       "SVS 4",   0.75f,   0, 0, S, 0, 0 },
  { "svs_5",        "Stage 5",       "SVS 5",   1.0f,    0, 0, S, 0, 0 },
  { "svs_stages",   "Stages",        "STAGES",  1.0f,    3, 0, S, 0, CH_STAGES },
  { "svs_clock",    "Stage Clock",   "S.CLOCK", 0.0f,    2, 0, S, 0, CH_CLOCK },
  { "porta",        "Portamento",    "PORTA",   0.0f,    0, 0, K, 0, 0 },
  { "level",        "Level",         "LEVEL",   0.8f,    0, 0, X, 1, 0 },
  { "pan",          "Pan",           "PAN",     0.5f,    0, 1, X, 1, 0 },
  { "send",         "Spring Send",   "SEND",    0.2f,    0, 0, X, 1, 0 },
  { "series",       "Series",        "SERIES",  0.0f,    0, 0, O, 1, 0 },      /* appended: harmonics 9..N */
  /* appended (notes/noise-fg.md): the 266-style noise and the 281-style function generator */
  { "noise",        "Noise",         "NOISE",   0.0f,    0, 0, S, 1, 0 },
  { "noise_color",  "Noise Color",   "N.COLOR", 0.5f,    3, 0, S, 0, CH_COLOR },
  { "fg_atk",       "FG Attack",     "F.ATK",   0.0f,    0, 0, E, 0, 0 },
  { "fg_dec",       "FG Decay",      "F.DEC",   0.5f,    0, 0, E, 1, 0 },
  { "fg_mode",      "FG Mode",       "F.MODE",  0.0f,    3, 0, E, 0, CH_ENVMD },
  { "fg_pitch",     "FG > Pitch",    "F>PITCH", 0.5f,    0, 1, E, 1, 0 },
  { "fg_lpg",       "FG > Gate",     "F>GATE",  0.5f,    0, 1, E, 1, 0 },
  { "fg_noise",     "FG > Noise",    "F>NOISE", 0.0f,    0, 0, E, 1, 0 },
};
#undef O
#undef T
#undef M
#undef L
#undef E
#undef S
#undef K
#undef X

const char *const RP_GROUP_NAME[RP_G_COUNT] = { "OSC", "TIMBRE", "MOD", "GATE", "ENV", "SOURCES", "KEYS", "MIX" };
const char *const RP_SRC_NAME[RP_SRC_COUNT] = { "ENV", "MOD", "RANDOM", "PULSER", "PRESS", "KEY", "SVS", "PRESET" };
const char *const RP_DST_NAME[RP_DST_COUNT] = { "PITCH", "SCAN", "WIDTH", "FOLD", "FM", "LPG", "M.RATE", "PAN" };

/* ---- mappings ----------------------------------------------------------------------------------------------------- */
static float c01(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }   /* written so a NaN comes out as 0 */

/* lo * (hi / lo)^v with the octave span precomputed: L2 = log2(hi / lo) */
static float expmap(float v, float lo, float l2) { return lo * vd_exp2(c01(v) * l2); }
static float expunmap(float x, float lo, float l2) { return x <= lo ? 0.0f : c01(vd_log2(x / lo) / l2); }
/* max * (2^(8v) - 1) / 255: exponential feel, true zero */
static float zexpmap(float v, float mx) { return mx * (vd_exp2(8.0f * c01(v)) - 1.0f) * (1.0f / 255.0f); }
static float zexpunmap(float x, float mx) { return x <= 0.0f ? 0.0f : c01(vd_log2(1.0f + 255.0f * x / mx) * 0.125f); }

#define L2_1000 9.9657843f     /* log2(1000) */
#define L2_2000 10.9657843f    /* log2(2000) */
#define L2_400  8.6438562f     /* log2(400)  */
#define L2_10000 13.2877124f   /* log2(10000) */

float rp_map_tune_st(float v) { int i = (int)(c01(v) * 48.0f + 0.5f); return (float)(i - 24); }
float rp_unmap_tune_st(float st) { return c01((st + 24.0f) * (1.0f / 48.0f)); }
float rp_map_fine_st(float v) { return c01(v) * 2.0f - 1.0f; }
float rp_unmap_fine_st(float st) { return c01((st + 1.0f) * 0.5f); }
float rp_map_lfo_hz(float v) { return expmap(v, 0.05f, L2_1000); }
float rp_unmap_lfo_hz(float hz) { return expunmap(hz, 0.05f, L2_1000); }
float rp_map_atk_s(float v) { return expmap(v, 0.001f, L2_2000); }
float rp_unmap_atk_s(float s) { return expunmap(s, 0.001f, L2_2000); }
float rp_map_dec_s(float v) { return expmap(v, 0.005f, L2_2000); }
float rp_unmap_dec_s(float s) { return expunmap(s, 0.005f, L2_2000); }
float rp_map_sus_s(float v) { return zexpmap(v, 4.0f); }
float rp_unmap_sus_s(float s) { return zexpunmap(s, 4.0f); }
float rp_map_pulse_hz(float v) { return expmap(v, 0.1f, L2_400); }
float rp_unmap_pulse_hz(float hz) { return expunmap(hz, 0.1f, L2_400); }
float rp_map_rnd_hz(float v) { return expmap(v, 0.05f, L2_1000); }
float rp_unmap_rnd_hz(float hz) { return expunmap(hz, 0.05f, L2_1000); }
float rp_map_porta_s(float v) { return zexpmap(v, 2.0f); }
float rp_unmap_porta_s(float s) { return zexpunmap(s, 2.0f); }
float rp_map_level(float v) { v = c01(v); return v * v; }
float rp_unmap_level(float g) { return c01(vd_sqrt(g)); }
float rp_map_fg_s(float v) { return expmap(v, 0.001f, L2_10000); }
float rp_unmap_fg_s(float s) { return expunmap(s, 0.001f, L2_10000); }
/* square law around the centre: 0.25 st steps near zero (a kick's few semitones), +-48 at the ends */
float rp_map_fg_pitch_st(float v) { float b = c01(v) * 2.0f - 1.0f; return 48.0f * b * (b < 0.0f ? -b : b); }
float rp_unmap_fg_pitch_st(float st)
{
  float a = st < 0.0f ? -st : st; float b = a >= 48.0f ? 1.0f : vd_sqrt(a * (1.0f / 48.0f));
  return c01(0.5f + 0.5f * (st < 0.0f ? -b : b));
}
float rp_map_noise(float v) { v = c01(v); return v * v; }
float rp_unmap_noise(float g) { return c01(vd_sqrt(g)); }

/* the ratios the HIGH range snaps to, as octaves above 0.25 (log2(ratio / 0.25)) */
static const float RATIO[] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 12.0f, 16.0f };
static const float RATIO_OCT[] = { 0.0f, 1.0f, 1.5849625f, 2.0f, 2.5849625f, 3.0f, 3.5849625f, 4.0f, 4.3219281f, 4.5849625f,
                                   4.8073549f, 5.0f, 5.1699250f, 5.3219281f, 5.5849625f, 6.0f };
#define RATIO_SNAP 0.035f      /* octaves (= 42 cents) either side of a detent */
float rp_map_ratio(float v)
{
  float oct = c01(v) * 6.0f;
  for (unsigned i = 0; i < sizeof RATIO / sizeof RATIO[0]; i++) {
    float d = oct - RATIO_OCT[i];
    if (d > -RATIO_SNAP && d < RATIO_SNAP) return RATIO[i];
  }
  return 0.25f * vd_exp2(oct);
}
float rp_unmap_ratio(float r)
{
  for (unsigned i = 0; i < sizeof RATIO / sizeof RATIO[0]; i++)       /* exact for the detents (vd_log2 is approximate) */
    if (r > RATIO[i] * 0.9995f && r < RATIO[i] * 1.0005f) return RATIO_OCT[i] * (1.0f / 6.0f);
  return r <= 0.25f ? 0.0f : c01(vd_log2(r * 4.0f) * (1.0f / 6.0f));
}

static const float DIV_BEATS[RP_PULSE_DIVS] = { 4.0f, 2.0f, 4.0f / 3.0f, 1.0f, 2.0f / 3.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };
static const char *const DIV_NAME[RP_PULSE_DIVS] = { "1/1", "1/2", "1/2T", "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static int divclamp(int i) { return i < 0 ? 0 : (i >= RP_PULSE_DIVS ? RP_PULSE_DIVS - 1 : i); }
int   rp_map_pulse_div(float v) { return divclamp((int)(c01(v) * (float)(RP_PULSE_DIVS - 1) + 0.5f)); }
float rp_unmap_pulse_div(int i) { return (float)divclamp(i) / (float)(RP_PULSE_DIVS - 1); }
float rp_map_pulse_div_beats(int i) { return DIV_BEATS[divclamp(i)]; }
const char *rp_map_pulse_div_name(int i) { return DIV_NAME[divclamp(i)]; }

/* ---- formatting (no libc: a tiny number printer) -------------------------------------------------------------------- */
static char *put_s(char *b, const char *s) { while (*s) *b++ = *s++; *b = 0; return b; }
static char *put_u(char *b, uint32_t u)
{
  char t[10]; int n = 0;
  do { t[n++] = (char)('0' + u % 10u); u /= 10u; } while (u && n < 10);
  while (n) *b++ = t[--n];
  *b = 0; return b;
}
/* v with `dec` decimals (0..2); plus: write a '+' in front of positive values */
static char *put_f(char *b, float v, int dec, int plus)
{
  static const uint32_t SC[3] = { 1u, 10u, 100u };
  uint32_t sc = SC[dec < 0 ? 0 : (dec > 2 ? 2 : dec)];
  int neg = v < 0.0f; if (neg) v = -v;
  if (!(v < 1.0e6f)) v = 1.0e6f;
  uint32_t n = (uint32_t)(v * (float)sc + 0.5f);
  if (n) { if (neg) *b++ = '-'; else if (plus) *b++ = '+'; }      /* never "-0" */
  b = put_u(b, n / sc);
  if (sc > 1u) { uint32_t f = n % sc; *b++ = '.'; if (sc == 100u) *b++ = (char)('0' + f / 10u); *b++ = (char)('0' + f % 10u); }
  *b = 0; return b;
}
static void fmt_hz(char *b, float hz) { put_s(put_f(b, hz, hz < 9.995f ? 2 : (hz < 99.95f ? 1 : 0), 0), " Hz"); }
static void fmt_time(char *b, float s)
{
  if (s >= 0.9995f) put_s(put_f(b, s, 2, 0), " s");
  else { float ms = s * 1000.0f; put_s(put_f(b, ms, ms > 0.0f && ms < 9.95f ? 1 : 0, 0), " ms"); }
}
static void fmt_pct(char *b, float v) { put_s(put_f(b, c01(v) * 100.0f, 0, 0), " %"); }

static void format(int p, float v, int hi_ratio, int sync, char *b)
{
  if (p < 0 || p >= RP_P_COUNT) { b[0] = 0; return; }
  v = c01(v);
  const rp_param_desc *d = &RP_PARAM[p];
  if (d->choices) { put_s(b, d->choices[rp_param_choice(p, v)]); return; }
  switch (p) {
    case RP_TUNE:        put_s(put_f(b, rp_map_tune_st(v), 0, 1), " st"); break;
    case RP_FINE:        put_s(put_f(b, rp_map_fine_st(v) * 100.0f, 0, 1), " ct"); break;
    case RP_SCAN_CENTER: put_f(put_s(b, "H "), 1.0f + 7.0f * v, 1, 0); break;
    case RP_SCAN_TILT:
    case RP_SYM:         put_f(b, (v - 0.5f) * 200.0f, 0, 1); break;
    case RP_PAN: {
      int n = (int)((v - 0.5f) * 200.0f + (v < 0.5f ? -0.5f : 0.5f));
      if (!n) put_s(b, "C"); else put_u(put_s(b, n < 0 ? "L " : "R "), (uint32_t)(n < 0 ? -n : n));
    } break;
    case RP_MOD_RATE:
      if (hi_ratio) { float r = rp_map_ratio(v); put_f(put_s(b, "1:"), r, r < 9.995f ? 2 : 1, 0); }
      else fmt_hz(b, rp_map_lfo_hz(v));
      break;
    case RP_ENV_ATK:     fmt_time(b, rp_map_atk_s(v)); break;
    case RP_ENV_SUS:     fmt_time(b, rp_map_sus_s(v)); break;
    case RP_ENV_DEC:     fmt_time(b, rp_map_dec_s(v)); break;
    case RP_PULSE_RATE:
      if (sync) put_s(b, rp_map_pulse_div_name(rp_map_pulse_div(v))); else fmt_hz(b, rp_map_pulse_hz(v));
      break;
    case RP_RND_RATE:    fmt_hz(b, rp_map_rnd_hz(v)); break;
    case RP_PORTA:       if (v <= 0.0f) put_s(b, "OFF"); else fmt_time(b, rp_map_porta_s(v)); break;
    case RP_FG_ATK:
    case RP_FG_DEC:      fmt_time(b, rp_map_fg_s(v)); break;
    case RP_FG_PITCH: {
      float st = rp_map_fg_pitch_st(v);
      put_s(put_f(b, st, (st > -9.95f && st < 9.95f) ? 2 : 1, 1), " st");
    } break;
    case RP_FG_LPG:      put_f(b, (v - 0.5f) * 200.0f, 0, 1); break;
    case RP_LEVEL:
    case RP_NOISE:
      if (v < 0.001f) put_s(b, "OFF");
      else put_s(put_f(b, 12.0412f * vd_log2(v), 1, 1), " dB");                /* 20 log10(v^2) */
      break;
    default:             fmt_pct(b, v); break;
  }
}

void rp_param_format(int param, float norm, char *buf) { format(param, norm, 0, 0, buf); }

void rp_param_format_snd(int param, const float *p, char *buf)
{
  if (param < 0 || param >= RP_P_COUNT || !p) { buf[0] = 0; return; }
  format(param, p[param], rp_param_choice(RP_MOD_RANGE, p[RP_MOD_RANGE]) == 1, rp_param_choice(RP_PULSE_MODE, p[RP_PULSE_MODE]) == 2, buf);
}
