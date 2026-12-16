/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ private build only: a toy sequencer standing in for rp_seq.c + rp_voice.c. It pops the command ring and
 * moves ST (playhead per track, cued pattern, song row / repeat, FILL, the eight modulation sources) the way the
 * contract says the real engine will. No sound. Drop this file once the real engine links. */
#include "rp.h"
#include "vibe_gfx.h"

const char *rp_cond_name(int c)
{
  static const char *const N[] = { "-", "FILL", "!FILL", "PRE", "!PRE", "NEI", "!NEI", "1ST", "!1ST", "1%", "2%", "4%", "6%", "9%", "13%",
    "19%", "25%", "33%", "41%", "50%", "59%", "67%", "75%", "81%", "87%", "91%", "94%", "96%", "98%", "99%" };
  static char b[8];
  if (c < 0) c = 0;
  if (c < RP_C_AB) return N[c];
  c -= RP_C_AB;
  for (int n = 2; n <= 8; n++) { if (c < n) { b[0] = (char)('1' + c); b[1] = ':'; b[2] = (char)('0' + n); b[3] = 0; return b; } c -= n; }
  return "?";
}

const char *rp_retrig_name(int r)
{
  static const char *const N[9] = { "OFF", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64", "1/64T" };
  return N[r < 0 || r > 8 ? 0 : r];
}

static float pos, env[RP_TRACKS], pph[RP_TRACKS], rnd[RP_TRACKS], rtg[RP_TRACKS], mph;
static int   stage[RP_TRACKS];
static const float MULT[7] = { 0.125f, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };

static void song_goto(int row)
{
  if (row >= RP.song_len) { if (RP.song_loop && RP.song_len) row = 0; else { ST.playing = 0; ST.song_row = -1; return; } }
  ST.song_row = row; ST.song_rep = 0; ST.pattern = RP.song[row].pattern;
}

void stub_seq_run(int frames)
{
  rp_cmd c;
  while (rp_cmd_pop(&c)) {
    int t = c.track < RP_TRACKS ? c.track : 0;
    switch (c.type) {
      case RP_CMD_NOTE_ON:  ST.gate[t] = 1; ST.note[t] = c.a; ST.glow[t] = 1.0f; env[t] = 1.0f; stage[t]++; break;
      case RP_CMD_NOTE_OFF: ST.gate[t] = 0; break;
      case RP_CMD_PREVIEW:  ST.note[t] = c.a; ST.glow[t] = 1.0f; env[t] = 1.0f; break;
      case RP_CMD_PLAY:     ST.playing = 1; if (!c.a) pos = 0; if (RP.song_mode && RP.song_len) song_goto(0); break;
      case RP_CMD_STOP:     ST.playing = 0; ST.song_row = -1; for (int i = 0; i < RP_TRACKS; i++) { ST.step[i] = -1; ST.gate[i] = 0; } break;
      case RP_CMD_PATTERN:  if (ST.playing && !c.b) ST.cued = c.a; else { ST.pattern = c.a; ST.cued = -1; } break;
      case RP_CMD_SONG_ROW: if (c.a < RP.song_len) song_goto(c.a); break;
      case RP_CMD_FILL:     ST.fill = c.a; break;
      default: break;
    }
  }
  float dt = (float)frames / RP_SR;
  const rp_pattern *p = rp_pat();
  ST.bpm = RP.tempo_per_pattern && p->bpm >= 30.0f ? p->bpm : RP.bpm;
  if (ST.playing) {
    pos += dt * ST.bpm / 60.0f * 4.0f * MULT[p->scale > 6 ? 4 : p->scale];
    if (pos >= (float)p->length) {
      pos -= (float)p->length;
      if (ST.song_row >= 0 && RP.song_mode) { if (++ST.song_rep >= RP.song[ST.song_row].repeats) { if (RP.song[ST.song_row].flags & 1 && !RP.song_loop) { ST.playing = 0; ST.song_row = -1; } else song_goto(ST.song_row + 1); } }
      else if (ST.cued >= 0) { ST.pattern = ST.cued; ST.cued = -1; }
      p = rp_pat();
    }
    ST.tick = (int)(pos * 24.0f);
    for (int t = 0; t < RP_TRACKS; t++) {
      const rp_track_seq *q = &p->seq[t];
      int len = p->per_track ? q->length : p->length, s;
      float m = p->per_track ? MULT[q->scale > 6 ? 4 : q->scale] / MULT[p->scale > 6 ? 4 : p->scale] : 1.0f;
      if (len < 1) len = 1;
      s = (int)(pos * m) % len;
      if (s != ST.step[t]) {
        ST.step[t] = s;
        if ((q->step[s].flags & RP_ST_TRIG) && !rp_track_muted(t)) { ST.glow[t] = 1.0f; env[t] = 1.0f; ST.note[t] = q->step[s].note; stage[t]++; rtg[t] = vd_rand() * 2.0f - 1.0f; }
      }
    }
  }
  mph += dt * 0.7f; if (mph >= 1.0f) mph -= 1.0f;
  for (int t = 0; t < RP_TRACKS; t++) {
    const rp_sound *s = rp_snd(t);
    int n = 3 + rp_param_choice(RP_SVS_STAGES, s->p[RP_SVS_STAGES]);
    env[t] *= vd_exp2(-dt / (0.05f + s->p[RP_ENV_DEC] * 0.5f));
    ST.glow[t] *= vd_exp2(-dt / (0.03f + s->p[RP_LPG_DECAY] * 0.6f));
    pph[t] += dt * (0.5f + s->p[RP_PULSE_RATE] * 6.0f);
    if (pph[t] >= 1.0f) { pph[t] -= 1.0f; rtg[t] = vd_rand() * 2.0f - 1.0f; }
    rnd[t] += (rtg[t] - rnd[t]) * (s->p[RP_RND_SMOOTH] > 0.3f ? 0.02f : 1.0f);
    ST.src[t][RP_SRC_ENV] = env[t];
    ST.src[t][RP_SRC_MOD] = vd_sin(mph + (float)t * 0.125f - (float)(int)(mph + (float)t * 0.125f));
    ST.src[t][RP_SRC_RANDOM] = rnd[t];
    ST.src[t][RP_SRC_PULSER] = rp_param_choice(RP_PULSE_MODE, s->p[RP_PULSE_MODE]) ? (1.0f - pph[t]) * (1.0f - pph[t]) : 0.0f;
    ST.src[t][RP_SRC_PRESSURE] = 0.0f;
    ST.src[t][RP_SRC_KEY] = (float)(ST.note[t] ? ST.note[t] - 60 : 0) / 48.0f;
    ST.src[t][RP_SRC_SVS] = s->p[RP_SVS_1 + stage[t] % n];
    ST.svs_stage[t] = stage[t] % n;
    ST.src[t][RP_SRC_PRESET] = (float)s->preset_v[RP.keys.preset & 3] / 255.0f;
  }
}
