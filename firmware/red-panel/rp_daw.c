/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_daw.c: what the host sees of the instrument – its parameters (SDK 8), its mixer (SDK 11) and the
 * layout of the plugin's Editor (SDK 9). Control flow only.
 *
 * What it models: a remote panel. Every entry of the list is a window onto ONE value in RP, fixed to its track:
 *   t<n>_<id>        each RP_PARAM with daw = 1, for tracks 1..8 (an automation lane always moves the same track,
 *                    whichever one the panel shows). They address the kit of the pattern that is open (rp_snd).
 *   mix_<n>_level / _pan / _mute / _solo, mix_select    the SDK's fixed mixer ids: any mixer controller works the tracks
 *   fx_<id>          the spring and the levelling amplifier
 *   tempo
 * The order is tracks, mixer, effects, tempo. A host knows a parameter by its id; the ids never change.
 *
 * Both directions, without echoes: `shadow[]` is what the host was last told (or told us). rp_daw_event writes RP and
 * the shadow; rp_daw_sync compares RP with the shadow and reports only real differences – a bounded few per call, so a
 * pattern change (a whole new kit: ~100 values) is spread over a few draws instead of stalling one.
 *
 * Ranges as a person reads them: continuous 0..1, bipolar -1..+1 (pan, tune, tilt), stepped 0..n-1 with its choices.
 * All of it is built once into static storage; nothing is allocated.
 */
#include "rp_ui.h"            /* rp.h + the palette and rpui_set_track (mix_select follows / moves the selected track) */

#define DAW_MAX      VIBE_MAX_PARAMS
#define SYNC_PER_CALL 16
#define MIDDOT       " \xC2\xB7 "         /* the Editor splits "TAB · CARD" here */

enum { K_TRACK, K_LEVEL, K_PAN, K_MUTE, K_SOLO, K_SELECT, K_FX, K_TEMPO };

static vibe_param  list[DAW_MAX];
static const char *group[DAW_MAX];
static uint8_t     kind[DAW_MAX], trk[DAW_MAX], par[DAW_MAX];
static float       shadow[DAW_MAX];
static char        ids[DAW_MAX][24], names[DAW_MAX][32];
static char        tab_name[RP_TRACKS][4];                       /* "T1" */
static char        grp_name[RP_TRACKS][RP_G_COUNT][28];          /* "T1 · OSC" */
static vibe_card   cards[RP_G_COUNT + 3];
static const char *track_choice[RP_TRACKS];
static char        track_digit[RP_TRACKS][2];
static int         N, sync_at;

static const char *const ON_OFF[2] = { "OFF", "ON" };
static const char G_SPRING[] = "MASTER" MIDDOT "SPRING", G_LEVELLER[] = "MASTER" MIDDOT "LEVELLER", G_OUTPUT[] = "MASTER" MIDDOT "OUTPUT";

static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static int scat(char *d, int k, int max, const char *s) { while (*s && k < max - 1) d[k++] = *s++; d[k] = 0; return k; }

/* ---- normalised (RP) <-> the host's range ------------------------------------------------------------------------- */
static float to_host(const rp_param_desc *d, float norm)
{
  norm = clampf(norm, 0.0f, 1.0f);
  if (d->steps > 1) return (float)(int)(norm * (float)(d->steps - 1) + 0.5f);
  return d->bipolar ? norm * 2.0f - 1.0f : norm;
}
static float to_norm(const rp_param_desc *d, float host)
{
  if (d->steps > 1) return clampf((float)(int)(host + 0.5f) / (float)(d->steps - 1), 0.0f, 1.0f);
  return clampf(d->bipolar ? (host + 1.0f) * 0.5f : host, 0.0f, 1.0f);
}

/* the value in RP behind entry i, in the host's range */
static float current(int i)
{
  int t = trk[i];
  switch (kind[i]) {
  case K_TRACK:  return to_host(&RP_PARAM[par[i]], rp_snd(t)->p[par[i]]);
  case K_LEVEL:  return clampf(rp_snd(t)->p[RP_LEVEL], 0.0f, 1.0f);
  case K_PAN:    return clampf(rp_snd(t)->p[RP_PAN], 0.0f, 1.0f) * 2.0f - 1.0f;
  case K_MUTE:   return (float)(RP.mute >> t & 1);
  case K_SOLO:   return (float)(RP.solo >> t & 1);
  case K_SELECT: { int s = rp_ui_track(); return (float)((s < 0 ? 0 : (s >= RP_TRACKS ? RP_TRACKS - 1 : s)) + 1); }
  case K_FX:     return to_host(&RP_FX_PARAM[par[i]], RP.fx[par[i]]);
  default:       return clampf(RP.bpm, 30.0f, 300.0f);
  }
}

/* ---- building the list ---------------------------------------------------------------------------------------------- */
static int add(int k, int t, int p, const char *grp)
{
  int i = N;
  if (i >= DAW_MAX) return -1;
  kind[i] = (uint8_t)k; trk[i] = (uint8_t)t; par[i] = (uint8_t)p; group[i] = grp;
  list[i].id = ids[i]; list[i].name = names[i]; list[i].unit = "";
  list[i].min = 0.0f; list[i].max = 1.0f; list[i].def = 0.0f; list[i].steps = 0; list[i].choices = 0;
  N++;
  return i;
}
static void describe(int i, const rp_param_desc *d)      /* range, steps and the Editor's control from a description */
{
  if (d->steps > 1) {
    list[i].max = (float)(d->steps - 1); list[i].steps = d->steps; list[i].choices = d->choices;
    vibe_editor_control(i, d->steps == 2 ? VIBE_CTL_TOGGLE : VIBE_CTL_MENU);
  } else if (d->bipolar) {
    list[i].min = -1.0f;
    vibe_editor_control(i, VIBE_CTL_BIPOLAR);
  }
}
static int prefix(char *d, int max, const char *a, int t, const char *b)   /* a + track number + b */
{
  int k = scat(d, 0, max, a);
  if (k < max - 1) { d[k++] = (char)('1' + t); d[k] = 0; }
  return scat(d, k, max, b);
}

static void help_texts(int i, int k, int p)
{
  if (k == K_TRACK) switch (p) {
    case RP_SCAN_CENTER: vibe_param_help(i, "Which harmonic the scan window sits on: sweep it to walk up the overtone series."); break;
    case RP_SCAN_WIDTH:  vibe_param_help(i, "How many harmonics the scan window lets through: one alone, up to all eight."); break;
    case RP_SCAN_MIX:    vibe_param_help(i, "From the eight harmonic sliders alone to the scan window alone."); break;
    case RP_FOLD:        vibe_param_help(i, "Timbre: how hard the wavefolder folds the oscillator back on itself."); break;
    case RP_WOOD:        vibe_param_help(i, "The wooden body: a resonant block and soft saturation after the folder."); break;
    case RP_FM:          vibe_param_help(i, "How far the modulation oscillator bends the pitch of the harmonic oscillator."); break;
    case RP_LPG_DECAY:   vibe_param_help(i, "The vactrol's memory: short and tight, or a long ringing tail after each strike."); break;
    case RP_LPG_LEVEL:   vibe_param_help(i, "How far the low pass gate stands open by itself, without a strike."); break;
    case RP_SEND:        vibe_param_help(i, "How much of this track goes into the spring reverb."); break;
    default: break;
  }
  if (k == K_FX) switch (p) {
    case RP_FX_SPRING_DRIP: vibe_param_help(i, "How hard the tank is driven: more gives the wet splash of a struck spring."); break;
    case RP_FX_COMP_PEAK:   vibe_param_help(i, "Peak reduction: more levelling. The optical cell lets go slowly after loud parts."); break;
    case RP_FX_COMP_GAIN:   vibe_param_help(i, "Make-up gain after the levelling amplifier."); break;
    case RP_FX_COMP_MODE:   vibe_param_help(i, "COMPRESS is gentle, LIMIT holds peaks harder."); break;
    default: break;
  }
  if (k == K_SELECT) vibe_param_help(i, "The track the panel shows and the keys play.");
  if (k == K_TEMPO) vibe_param_help(i, "The project's tempo. A playing host's tempo takes over while it runs.");
}

void rp_daw_init(void)
{
  static const char *const MIX_ID[4] = { "_level", "_pan", "_mute", "_solo" };
  static const char *const MIX_NAME[4] = { " Level", " Pan", " Mute", " Solo" };
  uint8_t group_used[RP_G_COUNT];
  N = 0; sync_at = 0;
  memset(group_used, 0, sizeof group_used);

  /* how many per-track parameters fit: the host takes VIBE_MAX_PARAMS, and the mixer, effects and tempo must be in */
  int fixed = RP_TRACKS * 4 + 1 + RP_FX_COUNT + 1, want = 0;
  for (int p = 0; p < RP_P_COUNT; p++) if (RP_PARAM[p].daw && p != RP_LEVEL && p != RP_PAN) want++;
  int room = (DAW_MAX - fixed) / RP_TRACKS;
  if (want > room) vibe_log("red panel: more DAW parameters per track than the host takes - the last ones are left out");

  for (int t = 0; t < RP_TRACKS; t++) {
    prefix(tab_name[t], (int)sizeof tab_name[t], "T", t, "");
    for (int g = 0; g < RP_G_COUNT; g++) {
      int k = prefix(grp_name[t][g], (int)sizeof grp_name[t][g], "T", t, MIDDOT);
      scat(grp_name[t][g], k, (int)sizeof grp_name[t][g], RP_GROUP_NAME[g] ? RP_GROUP_NAME[g] : "SOUND");
    }
    track_digit[t][0] = (char)('1' + t); track_digit[t][1] = 0; track_choice[t] = track_digit[t];
  }

  /* 1. the tracks' sound parameters (level and pan are the mixer's, below) */
  for (int t = 0; t < RP_TRACKS; t++) {
    int n = 0;
    for (int p = 0; p < RP_P_COUNT && n < room; p++) {
      const rp_param_desc *d = &RP_PARAM[p];
      if (!d->daw || p == RP_LEVEL || p == RP_PAN) continue;
      int g = d->group < RP_G_COUNT ? d->group : 0;
      int i = add(K_TRACK, t, p, grp_name[t][g]);
      if (i < 0) break;
      n++; group_used[g] = 1;
      scat(ids[i], prefix(ids[i], (int)sizeof ids[i], "t", t, "_"), (int)sizeof ids[i], d->id);
      scat(names[i], prefix(names[i], (int)sizeof names[i], "T", t, " "), (int)sizeof names[i], d->name);
      describe(i, d);
      if (p >= RP_H1 && p <= RP_H8) vibe_editor_control(i, VIBE_CTL_SLIDER);   /* the harmonics are sliders on the panel too */
      help_texts(i, K_TRACK, p);
    }
  }
  /* 2. the mixer, with the SDK's fixed ids */
  for (int t = 0; t < RP_TRACKS; t++)
    for (int w = 0; w < 4; w++) {
      int i = add(K_LEVEL + w, t, 0, grp_name[t][RP_G_MIX]);
      if (i < 0) break;
      group_used[RP_G_MIX] = 1;
      prefix(ids[i], (int)sizeof ids[i], "mix_", t, MIX_ID[w]);
      prefix(names[i], (int)sizeof names[i], "T", t, MIX_NAME[w]);
      if (w == 0) vibe_editor_control(i, VIBE_CTL_SLIDER);
      if (w == 1) { list[i].min = -1.0f; vibe_editor_control(i, VIBE_CTL_BIPOLAR); }
      if (w >= 2) { list[i].steps = 2; list[i].choices = ON_OFF; vibe_editor_control(i, VIBE_CTL_TOGGLE); }
    }
  {
    int i = add(K_SELECT, 0, 0, G_OUTPUT);
    if (i >= 0) {
      scat(ids[i], 0, (int)sizeof ids[i], "mix_select"); scat(names[i], 0, (int)sizeof names[i], "Track");
      list[i].min = 1.0f; list[i].max = (float)RP_TRACKS; list[i].steps = RP_TRACKS; list[i].choices = track_choice;
      vibe_editor_control(i, VIBE_CTL_MENU);
      help_texts(i, K_SELECT, 0);
    }
  }
  /* 3. the two effects and the master */
  for (int f = 0; f < RP_FX_COUNT; f++) {
    const rp_param_desc *d = &RP_FX_PARAM[f];
    int i = add(K_FX, 0, f, f <= RP_FX_SPRING_DRIP ? G_SPRING : (f <= RP_FX_COMP_ON ? G_LEVELLER : G_OUTPUT));
    if (i < 0) break;
    scat(ids[i], scat(ids[i], 0, (int)sizeof ids[i], "fx_"), (int)sizeof ids[i], d->id);
    scat(names[i], 0, (int)sizeof names[i], d->name);
    describe(i, d);
    help_texts(i, K_FX, f);
  }
  /* 4. the tempo */
  {
    int i = add(K_TEMPO, 0, 0, G_OUTPUT);
    if (i >= 0) {
      scat(ids[i], 0, (int)sizeof ids[i], "tempo"); scat(names[i], 0, (int)sizeof names[i], "Tempo");
      list[i].min = 30.0f; list[i].max = 300.0f; list[i].unit = "BPM";
      help_texts(i, K_TEMPO, 0);
    }
  }

  /* the defaults are the project as it stands (loaded or factory): the host starts in step with the panel */
  for (int i = 0; i < N; i++) { shadow[i] = current(i); list[i].def = shadow[i]; }
  vibe_params(list, N);
  vibe_param_groups(group);

  /* the Editor: the cards of a track's tab in the panel's order (only groups that have a parameter), then MASTER's */
  int nc = 0;
  for (int g = 0; g < RP_G_COUNT; g++)
    if (group_used[g]) {
      cards[nc].card = RP_GROUP_NAME[g] ? RP_GROUP_NAME[g] : "SOUND";
      cards[nc].width = g == RP_G_OSC ? 12 : 6; cards[nc].note = 0; nc++;
    }
  cards[nc++] = (vibe_card){ "SPRING", 6, "a spring tank, driven from each track's SEND" };
  cards[nc++] = (vibe_card){ "LEVELLER", 6, "an optical levelling amplifier on the whole mix" };
  cards[nc++] = (vibe_card){ "OUTPUT", 12, 0 };
  vibe_editor_cards(cards, nc);
  vibe_editor_accent(RPC_PANEL);
  for (int t = 0; t < RP_TRACKS; t++) vibe_editor_tab_color(tab_name[t], RPC_TRACK[t]);
}

/* ---- the host changed a parameter ------------------------------------------------------------------------------------ */
void rp_daw_event(const vibe_event *e)
{
  if (e->type != VIBE_EV_PARAM || e->id >= N) return;
  int i = e->id, t = trk[i];
  float v = e->value;
  union { float f; uint32_t u; } bits; bits.f = v;
  if ((bits.u & 0x7F800000u) == 0x7F800000u) return;            /* a NaN from outside changes nothing */
  v = clampf(v, list[i].min, list[i].max);
  switch (kind[i]) {
  case K_TRACK:  rp_snd(t)->p[par[i]] = to_norm(&RP_PARAM[par[i]], v); break;
  case K_LEVEL:  rp_snd(t)->p[RP_LEVEL] = v; break;
  case K_PAN:    rp_snd(t)->p[RP_PAN] = (v + 1.0f) * 0.5f; break;
  case K_MUTE:   RP.mute = (uint8_t)(v >= 0.5f ? RP.mute | 1u << t : RP.mute & ~(1u << t)); break;
  case K_SOLO:   RP.solo = (uint8_t)(v >= 0.5f ? RP.solo | 1u << t : RP.solo & ~(1u << t)); break;
  case K_SELECT: rpui_set_track((int)(v + 0.5f) - 1); break;
  case K_FX:     RP.fx[par[i]] = to_norm(&RP_FX_PARAM[par[i]], v); break;
  default:       RP.bpm = v; break;
  }
  shadow[i] = current(i);            /* what RP holds now is what the host knows: no echo from rp_daw_sync */
  if (kind[i] == K_TRACK || kind[i] == K_LEVEL || kind[i] == K_PAN) rp_edit_touch();   /* the open pattern's kit */
  else if (kind[i] != K_SELECT) rp_edit_touch_global();                              /* mutes, fx, tempo: the project */
}

/* ---- the panel changed something: tell the host, a few at a time ------------------------------------------------------ */
void rp_daw_sync(void)
{
  int sent = 0;
  for (int n = 0; n < N && sent < SYNC_PER_CALL; n++) {
    int i = sync_at; sync_at = sync_at + 1 < N ? sync_at + 1 : 0;   /* round robin: no parameter starves */
    float v = current(i), d = v - shadow[i];
    if (d < 1e-6f && d > -1e-6f) continue;
    shadow[i] = v;
    vibe_param_set(i, v);
    sent++;
  }
}
