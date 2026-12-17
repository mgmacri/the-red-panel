/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_voice.c: one West Coast voice per track, the matrix router and the mixer.
 *
 * This is the glue that turns the modules into an instrument, patched the way an Easel is:
 *
 *   parameters in force = the sound's p[] with the step's parameter locks on top (they hold until the next note
 *   or trigless trig);
 *   8 sources (ENV, MOD, RANDOM, PULSER, PRESSURE, KEY, SVS, PRESET) -> the 8 x 8 matrix -> 8 destinations;
 *   harmonic oscillator complex (rp_osc) -> low pass gate (rp_lpg) -> level, equal-power pan, spring send.
 *
 * THE ROUTER IS THE PATCH BAY. The envelope reaches the gate only through the route ENV -> LPG; nothing is wired
 * behind the panel. What a note does by itself is STRIKE the vactrol (an impulse scaled by velocity through
 * RP_LPG_VEL): with no route at all a sound is still a pluck, like a 292 pinged by a pulse.
 * Two musical details on top of that:
 *   - velocity also scales the ENV -> LPG route (same law as the strike), so sustained sounds answer to touch;
 *   - when ENV -> LPG is ON and the attack is slow, the strike is softened in proportion: a swell stays a swell.
 *
 * NOISE AND THE FUNCTION GENERATOR (appended, notes/noise-fg.md). A 266 -> 292 patch: the source of uncertainty's noise
 * goes into the gate's SIGNAL input next to the oscillator complex – after the wood body, which does not ring on it
 * (measured on the 606 SNARE with the noise fed into the body as well: the best WOOD setting scored the same, cost
 * 1.04 against 1.05, and every stronger body pulled the centroid down a further 300 - 1000 Hz and lengthened the decay,
 * notes/noise-fg.md) – so the vactrol strikes, colours and silences it together with the tone. Its gain is RP_NOISE (square law) times the FG's VCA,
 * NOISE x (1 - FG_NOISE x (1 - fg)), ramped per sample across the chunk. The 281-style FG (rp_mod.c) is no matrix
 * source (the 8 x 8 matrix keeps its shape); it has its own depths, which locks can reach: FG_PITCH (semitones, the
 * value at the chunk's END – rp_osc glides the phase increment linearly to it within the chunk, so a sweep is
 * piecewise linear at <= 0.67 ms), FG_LPG (added to the gate's control, scaled by velocity like ENV -> LPG) and
 * FG_NOISE. With RP_NOISE at 0 and the three depths at their centre / 0 nothing of this runs: bit-identical.
 *
 * Everything here runs per chunk (<= 32 frames): a few vd_exp2 per sounding voice, nothing per sample but the mix.
 * A voice whose gate cannot open (no strike, control at zero) and whose vactrol has gone dark for 100 ms is IDLE:
 * its oscillator and gate are not rendered at all, only the (cheap) modulation sources keep running so that a
 * pulser can wake it. Pitch glides exponentially in the pitch domain (portamento = time to cover ~95 %).
 */
#include "rp_map.h"

#define SLIDE_S      0.06f     /* a sequencer slide / legato when the sound has no portamento of its own */
#define IDLE_AFTER_S 0.10f
#define IDLE_GLOW    1.0e-3f
#define IDLE_CV      1.0e-3f

typedef struct {
  float locks[RP_P_COUNT];
  int   has_locks;
  float note, cur;             /* the key in semitones: where it is going, where the glide is */
  int   note_i, started;
  int   slide;                 /* this note glides even without portamento */
  float vel;
  int   gate;
  int   strike;                /* a note struck since the last chunk */
  float press_t, press, bend;
  int   preset_ovr;            /* -1 = follow RP.keys.preset */
  float preset;
  float gl, gr, gs;            /* mixer gains at the end of the last chunk */
  float quiet;                 /* seconds the voice has been silent */
  int   idle;
  float ng;                    /* the noise gain at the end of the last chunk (0 = no noise ran) */
} voice;

static voice vc[RP_TRACKS];
static float inv_sr = 1.0f / 48000.0f, sr_hz = 48000.0f;
static uint32_t clock_frames;
static int keys_preset;

static int finite_f(float x) { union { float f; uint32_t u; } b; b.f = x; return (b.u & 0x7F800000u) != 0x7F800000u; }
static float c01(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }

uint32_t rp_voice_frames(void) { return clock_frames; }

void rp_voice_init(float sr)
{
  sr_hz = sr > 1000.0f ? sr : 48000.0f;
  inv_sr = 1.0f / sr_hz;
  rp_osc_init(sr_hz); rp_lpg_init(sr_hz); rp_mod_init(sr_hz);
  memset(vc, 0, sizeof vc);
  for (int t = 0; t < RP_TRACKS; t++) {
    vc[t].note = vc[t].cur = 60.0f; vc[t].note_i = 60; vc[t].vel = 0.8f;
    vc[t].preset_ovr = -1; vc[t].idle = 1;
  }
  clock_frames = 0;
  keys_preset = -1;
}

static void set_locks(voice *v, const float *locks)
{
  v->has_locks = 0;
  if (!locks) return;
  for (int i = 0; i < RP_P_COUNT; i++) {
    float x = locks[i];
    if (finite_f(x) && x >= 0.0f) { v->locks[i] = x; v->has_locks = 1; } else v->locks[i] = -1.0f;
  }
}

void rp_voice_note_on(int track, int note, float vel, const float *locks, int slide)
{
  if (track < 0 || track >= RP_TRACKS) return;
  voice *v = &vc[track];
  set_locks(v, locks);
  note = note < 0 ? 0 : (note > 127 ? 127 : note);
  v->note = (float)note; v->note_i = note;
  if (!v->started) { v->cur = v->note; v->started = 1; }      /* the very first note has nowhere to glide from */
  int legato = slide && v->gate;                               /* a slide into silence has to strike after all */
  v->slide = slide != 0;
  if (!legato) { v->vel = finite_f(vel) ? c01(vel) : 0.8f; v->strike = 1; }
  v->gate = 1;
  rp_mod_gate(track, 1, !legato);
}

void rp_voice_note_off(int track, int note)
{
  if (track < 0 || track >= RP_TRACKS) return;
  voice *v = &vc[track];
  if (note >= 0 && note != v->note_i) return;
  v->gate = 0;
  rp_mod_gate(track, 0, 0);
}

void rp_voice_set_locks(int track, const float *locks)
{
  if (track >= 0 && track < RP_TRACKS) set_locks(&vc[track], locks);
}

void rp_voice_pressure(int track, float x)
{
  if (track >= 0 && track < RP_TRACKS && finite_f(x)) vc[track].press_t = c01(x);
}

void rp_voice_bend(int track, float semitones)
{
  if (track >= 0 && track < RP_TRACKS && finite_f(semitones)) vc[track].bend = vd_clamp(semitones, -48.0f, 48.0f);
}

void rp_voice_preset(int track, int which)
{
  if (track >= 0 && track < RP_TRACKS) vc[track].preset_ovr = which & 3;
}

/* Releasing the gates is all it takes: the envelope decays and the vactrol goes dark by itself – no click.
   The step's locks go too: a lock that holds the gate open (LPG LEVEL, a pulser) must not outlive STOP. Parameters
   move at control rate through the modules' own smoothing, so that is click-free as well. */
void rp_voice_all_off(int track)
{
  for (int t = 0; t < RP_TRACKS; t++) {
    if (track >= 0 && track != t) continue;
    vc[t].gate = 0; vc[t].strike = 0; vc[t].has_locks = 0;
    rp_mod_gate(t, 0, 0);
  }
}

void rp_voice_render(float *l, float *r, float *send, int frames, float bpm)
{
  if (frames <= 0) return;
  if (frames > RP_MAX_CHUNK) frames = RP_MAX_CHUNK;
  if (!finite_f(bpm) || bpm < 20.0f) bpm = 120.0f;
  float dt = (float)frames * inv_sr;
  float inv_n = 1.0f / (float)frames;
  float k_gain = dt / (0.004f + dt);            /* one-pole smoothers at control rate: mixer gains, */
  float k_ctl = dt / (0.015f + dt);             /* pressure and the preset voltage */
  const rp_pattern *pat = rp_pat();
  int kp = RP.keys.preset & 3;
  if (kp != keys_preset) {                      /* a new preset key: every track follows the keyboard again */
    keys_preset = kp;
    for (int t = 0; t < RP_TRACKS; t++) vc[t].preset_ovr = -1;
  }

  for (int t = 0; t < RP_TRACKS; t++) {
    voice *v = &vc[t];
    const rp_sound *snd = &pat->sound[t];
    float p[RP_P_COUNT];
    for (int i = 0; i < RP_P_COUNT; i++) {
      float x = snd->p[i];
      p[i] = finite_f(x) ? c01(x) : RP_PARAM[i].def;
    }
    if (v->has_locks)
      for (int i = 0; i < RP_P_COUNT; i++) if (v->locks[i] >= 0.0f) p[i] = c01(v->locks[i]);

    /* ---- the 8 sources ---- */
    rp_mod_out mo;
    rp_mod_tick(t, p, bpm, frames, &mo);
    float src[RP_SRC_COUNT];
    v->press += (v->press_t - v->press) * k_ctl;
    v->preset += ((float)snd->preset_v[v->preset_ovr >= 0 ? v->preset_ovr : kp] * (1.0f / 255.0f) - v->preset) * k_ctl;

    /* portamento: the key voltage glides, everything else (tune, bend, modulation) is added after it */
    float porta = rp_map_porta_s(p[RP_PORTA]);
    if (v->slide && porta < SLIDE_S) porta = SLIDE_S;
    float d = v->cur - v->note;
    if (porta <= 0.0f || (d > -0.002f && d < 0.002f)) v->cur = v->note;
    else v->cur = v->note + d * vd_exp2(-4.328f * dt / porta);          /* e^(-3 dt / T): ~95 % of the way after T */

    src[RP_SRC_ENV] = mo.env;
    src[RP_SRC_MOD] = vd_clamp(rp_osc_mod_value(t), -1.0f, 1.0f);
    src[RP_SRC_RANDOM] = mo.random;
    src[RP_SRC_PULSER] = mo.pulser;
    src[RP_SRC_PRESSURE] = v->press;
    src[RP_SRC_KEY] = vd_clamp((v->cur - 60.0f) * (1.0f / 48.0f), -1.0f, 1.0f);
    src[RP_SRC_SVS] = mo.svs;
    ST.svs_stage[t] = mo.svs_stage;
    src[RP_SRC_PRESET] = v->preset;
    for (int s = 0; s < RP_SRC_COUNT; s++) { if (!finite_f(src[s])) src[s] = 0.0f; ST.src[t][s] = src[s]; }
    float fg = finite_f(mo.fg) ? c01(mo.fg) : 0.0f;
    ST.fg[t] = fg;

    /* ---- the matrix ---- */
    float vscale = 1.0f - p[RP_LPG_VEL] * (1.0f - v->vel);              /* velocity through RP_LPG_VEL */
    float dst[RP_DST_COUNT] = { 0 };
    float cv_reach = 0.0f;                      /* how far the frozen mod osc of an idle voice could still open the gate */
    for (int s = 0; s < RP_SRC_COUNT; s++) {
      unsigned on = snd->mtx_on[s];
      if (!on) continue;
      for (int j = 0; j < RP_DST_COUNT; j++) {
        if (!((on >> j) & 1u)) continue;
        float amt = (float)snd->mtx_amt[s][j] * 0.01f;
        float x = src[s] * amt;
        if (j == RP_DST_LPG) {
          if (s == RP_SRC_ENV) x *= vscale;
          if (s == RP_SRC_MOD) cv_reach = vd_absf(amt) - x;
        }
        dst[j] += x;
      }
    }

    int env_on = (snd->mtx_on[RP_SRC_ENV] >> RP_DST_LPG) & 1, env_amt = snd->mtx_amt[RP_SRC_ENV][RP_DST_LPG];
    int env_gate = env_on && env_amt > 0;
    float strike = 0.0f;
    if (v->strike || mo.env_fired) {            /* a note, or the pulser / the cycling envelope firing by itself */
      strike = vscale;
      if (env_gate) {
        float a = rp_map_atk_s(p[RP_ENV_ATK]); if (a > 0.005f) strike *= 0.005f / a;
        /* A shallow patch strikes shallowly: below the factory's +50 the ENV -> LPG amount scales the strike too, so
           that the route is the gate's one depth control (a gate pattern into the CV input: MOTM ACID, notes/acid-tuning.md).
           At +50 and above nothing changes. */
        if (env_amt < 50) strike *= (float)env_amt * 0.02f;
        /* A bare gate (SUSTAINED, E.DECAY at 0) is a gate pattern into the CV input: it does not flash the LED at all.
           The strike fades in over E.DECAY 0 .. 0.1, so no other patch changes (MOTM ACID, notes/acid-tuning.md s. 9). */
        if (rp_param_choice(RP_ENV_MODE, p[RP_ENV_MODE]) == 1 && p[RP_ENV_DEC] < 0.1f) strike *= p[RP_ENV_DEC] * 10.0f;
      } else if (env_on && env_amt == 0) strike = 0.0f;   /* ... and the knob's bottom end is no strike at all */
      v->strike = 0;
    }
    float fg_lpg = p[RP_FG_LPG] * 2.0f - 1.0f;                       /* exactly 0 at the centre */
    if (fg_lpg != 0.0f) dst[RP_DST_LPG] += fg * fg_lpg * vscale;
    float cv = vd_clamp(p[RP_LPG_LEVEL] + dst[RP_DST_LPG], 0.0f, 1.5f);

    /* the noise's gain at the end of this chunk; it ramps from the last chunk's (a burst cannot click) */
    float ng0 = v->ng, ng1 = 0.0f;
    if (p[RP_NOISE] > 0.0f) ng1 = rp_map_noise(p[RP_NOISE]) * (1.0f - p[RP_FG_NOISE] * (1.0f - fg));
    v->ng = ng1;

    ST.gate[t] = v->gate;
    ST.note[t] = v->note_i;

    /* ---- idle voices cost nothing ---- */
    int can_sound = strike > 0.0f || cv + cv_reach > IDLE_CV;
    int woke = 0;
    if (v->idle) {
      if (!can_sound) { ST.glow[t] = 0.0f; continue; }
      v->idle = 0; v->quiet = 0.0f; woke = 1;
    }

    /* ---- oscillator ---- */
    rp_osc_in oi;
    float pitch = v->cur + rp_map_tune_st(p[RP_TUNE]) + rp_map_fine_st(p[RP_FINE]) + v->bend + dst[RP_DST_PITCH] * 24.0f;
    if (p[RP_FG_PITCH] != 0.5f) pitch += fg * rp_map_fg_pitch_st(p[RP_FG_PITCH]);
    oi.freq = vd_clamp(vd_mtof(vd_clamp(pitch, -36.0f, 140.0f)), 4.0f, sr_hz * 0.45f);
    for (int i = 0; i < RP_HARM; i++) oi.slider[i] = p[RP_H1 + i];
    oi.center = c01(p[RP_SCAN_CENTER] + dst[RP_DST_SCAN]);
    oi.width = c01(p[RP_SCAN_WIDTH] + dst[RP_DST_WIDTH]);
    oi.tilt = p[RP_SCAN_TILT];
    oi.mix = p[RP_SCAN_MIX];
    oi.fold = c01(p[RP_FOLD] + dst[RP_DST_FOLD]);
    oi.sym = p[RP_SYM];
    oi.wood = p[RP_WOOD];
    oi.wood_tone = p[RP_WOOD_TONE];
    float mf = rp_param_choice(RP_MOD_RANGE, p[RP_MOD_RANGE]) ? oi.freq * rp_map_ratio(p[RP_MOD_RATE]) : rp_map_lfo_hz(p[RP_MOD_RATE]);
    if (dst[RP_DST_MODRATE] != 0.0f) mf *= vd_exp2(vd_clamp(dst[RP_DST_MODRATE], -4.0f, 4.0f) * 4.0f);
    oi.mod_freq = vd_clamp(mf, 0.01f, sr_hz * 0.45f);
    oi.mod_shape = p[RP_MOD_SHAPE];
    oi.fm = c01(p[RP_FM] + dst[RP_DST_FM]);
    oi.am = p[RP_AM];
    oi.series = p[RP_SERIES];
    float buf[RP_MAX_CHUNK];
    rp_osc_render(t, &oi, buf, frames);

    /* ---- the noise, into the gate's signal input next to the oscillator ---- */
    if (ng0 > 0.0f || ng1 > 0.0f) {
      float nb[RP_MAX_CHUNK];
      rp_noise_render(t, rp_param_choice(RP_NOISE_COLOR, p[RP_NOISE_COLOR]), nb, frames);
      float g = ng0, dg = (ng1 - ng0) * inv_n;
      for (int i = 0; i < frames; i++) { g += dg; buf[i] += g * nb[i]; }
    }

    /* ---- low pass gate ---- */
    rp_lpg_in li;
    li.mode = rp_param_choice(RP_LPG_MODE, p[RP_LPG_MODE]);
    li.cv = cv;
    li.strike = strike;
    li.decay = p[RP_LPG_DECAY];
    li.reso = p[RP_LPG_RESO];
    rp_lpg_render(t, &li, buf, frames);
    float glow = rp_lpg_glow(t);
    if (!finite_f(glow)) glow = 0.0f;
    ST.glow[t] = c01(glow);
    const float *h = rp_osc_harm(t);
    if (h) for (int i = 0; i < RP_HARM; i++) ST.harm[t][i] = finite_f(h[i]) ? c01(h[i]) : 0.0f;

    /* a module that blew up must not take the mix with it: drop the chunk and start the voice's DSP afresh */
    float e = 0.0f;
    for (int i = 0; i < frames; i++) e += buf[i] * buf[i];
    if (!finite_f(e) || e > 16.0f * (float)frames) {
      rp_osc_reset(t); rp_lpg_reset(t);
      v->gl = v->gr = v->gs = 0.0f;
      continue;
    }

    /* ---- level, equal-power pan, send (gains ramp across the chunk) ---- */
    float g = rp_map_level(p[RP_LEVEL]);
    float pan = c01(p[RP_PAN] + dst[RP_DST_PAN]) * 0.25f;               /* a quarter turn: cos / sin */
    float tl = g * vd_sin(0.25f + pan), tr = g * vd_sin(pan), ts = g * p[RP_SEND];
    if (woke) { v->gl = tl; v->gr = tr; v->gs = ts; }                   /* a strike out of silence keeps its edge */
    float gl = v->gl + (tl - v->gl) * k_gain;
    float gr = v->gr + (tr - v->gr) * k_gain;
    float gs = v->gs + (ts - v->gs) * k_gain;

    /* going idle: silent for a while and nothing that could open the gate. The last chunk fades, in case the
       gate leaks a little when closed. */
    if (!can_sound && (glow < IDLE_GLOW || e < 1.0e-9f * (float)frames)) v->quiet += dt; else v->quiet = 0.0f;
    if (v->quiet >= IDLE_AFTER_S) {
      v->idle = 1;
      gl = gr = gs = 0.0f;
      rp_lpg_reset(t);
    }

    float a = v->gl, b = v->gr, c = v->gs;
    float da = (gl - a) * inv_n, db = (gr - b) * inv_n, dc = (gs - c) * inv_n;
    for (int i = 0; i < frames; i++) {
      float x = buf[i];
      a += da; b += db; c += dc;
      l[i] += x * a; r[i] += x * b; send[i] += x * c;
    }
    v->gl = gl; v->gr = gr; v->gs = gs;
    /* one-poles toward 0 hang in the denormal range (x * k rounds back to x): land on 0 (review A5) */
    if (v->gl < 1e-12f) v->gl = 0.0f;
    if (v->gr < 1e-12f) v->gr = 0.0f;
    if (v->gs < 1e-12f) v->gs = 0.0f;
    if (v->press < 1e-12f) v->press = 0.0f;
    if (v->preset < 1e-12f) v->preset = 0.0f;
  }
  clock_frames += (uint32_t)frames;
}
