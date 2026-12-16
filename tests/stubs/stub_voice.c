/* SPDX-License-Identifier: GPL-3.0-or-later
 * PLATFORM's stub of rp_voice.c (+ the resets of osc / lpg / mod that main.c's safety net calls) and of the two effects:
 * a beeping sine per track with a plucked decay, a pass-through spring and leveller. Only so the skeleton sounds. */
#include "rp.h"

static struct { float ph, dt, env, gate_env, bend, press; int note, gate; } V[RP_TRACKS];
static float rel;
void rp_osc_reset(int t) { V[t].ph = 0.0f; }
void rp_lpg_reset(int t) { V[t].env = 0.0f; }
void rp_mod_reset(int t) { (void)t; }
void rp_voice_init(float sr) { memset(V, 0, sizeof V); rel = vd_coef(0.25f, sr); }
void rp_voice_note_on(int t, int note, float vel, const float *locks, int slide)
{
  (void)locks;
  V[t].note = note; V[t].gate = 1;
  if (!slide) V[t].env = 0.3f + 0.7f * vel;
}
void rp_voice_note_off(int t, int note) { if (note < 0 || note == V[t].note) V[t].gate = 0; }
void rp_voice_set_locks(int t, const float *locks) { (void)t; (void)locks; }
void rp_voice_pressure(int t, float v) { V[t].press = v; }
void rp_voice_bend(int t, float st) { V[t].bend = st; }
void rp_voice_preset(int t, int which) { (void)t; (void)which; }
void rp_voice_all_off(int t) { for (int i = 0; i < RP_TRACKS; i++) if (t < 0 || t == i) V[i].gate = 0; }
void rp_voice_render(float *l, float *r, float *send, int frames, float bpm)
{
  (void)bpm;
  for (int t = 0; t < RP_TRACKS; t++) {
    const rp_sound *s = rp_snd(t);
    float lvl = s->p[RP_LEVEL] * 0.5f, pan = s->p[RP_PAN], snd = s->p[RP_SEND];
    float dt = vd_mtof((float)V[t].note + V[t].bend) / RP_SR;
    ST.gate[t] = V[t].gate; ST.note[t] = V[t].note; ST.glow[t] = V[t].env;
    if (V[t].env < 1e-5f) { V[t].env = 0.0f; continue; }
    for (int i = 0; i < frames; i++) {
      float x = vd_sin(V[t].ph) * V[t].env * lvl;
      V[t].ph += dt; if (V[t].ph >= 1.0f) V[t].ph -= 1.0f;
      V[t].env *= V[t].gate ? 0.99998f : rel;
      l[i] += x * (1.0f - pan); r[i] += x * pan; send[i] += x * snd;
    }
  }
}

void  rp_spring_init(float sr) { (void)sr; }
void  rp_spring_process(const float *in, float *l, float *r, int frames)
{
  float m = RP.fx[RP_FX_SPRING_MIX] * 0.5f;
  for (int i = 0; i < frames; i++) { l[i] += in[i] * m; r[i] += in[i] * m; }
}
void  rp_comp_init(float sr) { (void)sr; }
void  rp_comp_process(float *l, float *r, int frames) { (void)l; (void)r; (void)frames; }
float rp_comp_gr_db(void) { return 0.0f; }
