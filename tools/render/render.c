/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tools/render/render.c: an offline renderer for sound design QA (host only, not firmware).
 *
 * Links the REAL modules (voice, mod, keys, osc, lpg, seq, edit, spring, comp, params, factory, core) with the SDK's
 * native vd_* maths, and renders exactly what main.c renders: voices -> spring(send) -> levelling amplifier -> master
 * -> soft clip. Writes raw little-endian float32 files that tools/render/analyse.py reads (and turns into WAVs).
 *
 *   build:  sh tools/render/build.sh            (-> build/render/render)
 *   render sound <idx> <note> <vel> <hold_s> <total_s> <out.f32> [pressure 0..1] [seed]
 *          one factory sound on track 1, dry (voice output only), stereo interleaved.
 *   render demo <seconds> <prefix> [pattern] [fill_from_s]
 *          the pattern through the real sequencer and FX chain from rp_factory_load():
 *            <prefix>.mix.f32   stereo, the final output (after soft clip)
 *            <prefix>.pre.f32   stereo, before the soft clip (after the master gain)
 *            <prefix>.gr.f32    the leveller's gain reduction in dB, one value per 32-frame chunk
 *            <prefix>.dry.f32   stereo, the voices before any effect
 *            <prefix>.trkN.f32  stereo, track N alone (solo), dry, N = 0..7
 *            <prefix>.send.f32  mono, the spring send bus
 *          FX="4:0.45,5:0.07" overrides effect settings (enum rp_fx order) for the run; the factory's song mode is on, so
 *          pattern 0 with no SONG plays the song (a fresh project's PLAY); SONG=0 loops the given pattern instead
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "rp.h"

static vibe_transport_info tr;                     /* no host transport: the sequencer runs on its own clock */
const vibe_transport_info *vibe_transport(void) { return &tr; }

#ifndef SR
#define SR 48000.0f                                 /* build with -DSR=44100.0f for the phone path at 44.1 kHz */
#endif
static float cl[RP_MAX_CHUNK], cr[RP_MAX_CHUNK], cs[RP_MAX_CHUNK];

static float soft_clip(float x)                    /* main.c's, with libm */
{
  float a = fabsf(x);
  if (a <= 0.9f) return x;
  a = 0.9f + 0.1f * tanhf((a - 0.9f) / 0.1f);
  if (a > 1.0f) a = 1.0f;
  return x < 0.0f ? -a : a;
}

extern float rp_osc_life;                          /* rp_osc.c: the analogue drift, 1 = as designed */
static void boot(void)
{
  if (getenv("LIFE")) rp_osc_life = (float)atof(getenv("LIFE"));   /* LIFE=0: no drift, for line spectra (notes/accent.md) */
  RP_SR = SR;
  rp_core_init();
  rp_voice_init(SR); rp_keys_init(SR); rp_seq_init(SR); rp_spring_init(SR); rp_comp_init(SR);
}

static FILE *fo(const char *prefix, const char *suf)
{
  char n[512]; snprintf(n, sizeof n, "%s%s", prefix, suf);
  FILE *f = fopen(n, "wb"); if (!f) { perror(n); exit(1); }
  return f;
}

/* experiments without recompiling: OVR="fold=0.3,wood=0.6"  ROUTES="ENV:LPG:100,PRESS:FOLD:40" (replaces the ON routes)
   PRIOR=n plays n notes before the measured one (0.5 s apart; the random source has moved on) */
static void overrides(rp_sound *s)
{
  const char *o = getenv("OVR");
  while (o && *o) {
    char key[32]; int k = 0; while (*o && *o != '=' && k < 31) key[k++] = *o++; key[k] = 0;
    if (*o != '=') break;
    float v = strtof(o + 1, (char **)&o);
    int found = 0;
    for (int i = 0; i < RP_P_COUNT; i++) if (!strcmp(RP_PARAM[i].id, key)) { s->p[i] = v; found = 1; }
    if (!found) { fprintf(stderr, "unknown param %s\n", key); exit(2); }
    if (*o == ',') o++;
  }
  const char *r = getenv("ROUTES");
  if (r) {
    memset(s->mtx_on, 0, sizeof s->mtx_on);
    while (*r) {
      char a[16], b[16]; int amt, n = 0;
      if (sscanf(r, "%15[^:]:%15[^:]:%d%n", a, b, &amt, &n) != 3) break;
      int si = -1, di = -1;
      for (int i = 0; i < RP_SRC_COUNT; i++) if (!strcmp(RP_SRC_NAME[i], a)) si = i;
      for (int i = 0; i < RP_DST_COUNT; i++) if (!strcmp(RP_DST_NAME[i], b)) di = i;
      if (si < 0 || di < 0) { fprintf(stderr, "bad route %s:%s\n", a, b); exit(2); }
      s->mtx_on[si] |= (uint8_t)(1u << di); s->mtx_amt[si][di] = (int8_t)amt;
      r += n; if (*r == ',') r++;
    }
  }
}

static void chunk_dry(void)
{
  memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(cs, 0, sizeof cs);
  rp_voice_render(cl, cr, cs, 32, 108.0f);
}

static int do_sound(int argc, char **argv)
{
  if (argc < 8) { fprintf(stderr, "render sound <idx> <note> <vel> <hold_s> <total_s> <out.f32> [pressure] [seed]\n"); return 2; }
  int idx = atoi(argv[2]), note = atoi(argv[3]);
  float vel = (float)atof(argv[4]), hold = (float)atof(argv[5]), total = (float)atof(argv[6]);
  float press = argc > 8 ? (float)atof(argv[8]) : 0.0f;
  boot();
  for (int t = 0; t < RP_TRACKS; t++) rp_voice_all_off(t);
  rp_factory_sound(idx, &RP.pat[0].sound[0]);
  for (int t = 1; t < RP_TRACKS; t++) RP.pat[0].sound[t].p[RP_LEVEL] = 0.0f;
  overrides(&RP.pat[0].sound[0]);
  int prior = getenv("PRIOR") ? atoi(getenv("PRIOR")) : 0;
  for (int k = 0; k < prior; k++) {
    rp_voice_note_on(0, note, vel, 0, 0);
    for (int i = 0; i < 1500; i++) { if (i == 300) rp_voice_note_off(0, -1); chunk_dry(); }
  }
  FILE *f = fopen(argv[7], "wb"); if (!f) { perror(argv[7]); return 1; }
  /* let the idle voices settle, then the note */
  for (int i = 0; i < 10; i++) chunk_dry();
  rp_voice_pressure(0, press);
  rp_voice_note_on(0, note, vel, 0, 0);
  long n = (long)(total * SR), off = (long)(hold * SR);
  for (long i = 0; i < n; i += 32) {
    if (i <= off && off < i + 32) rp_voice_note_off(0, -1);
    memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(cs, 0, sizeof cs);
    rp_voice_render(cl, cr, cs, 32, 108.0f);
    for (int k = 0; k < 32; k++) { float lr[2] = { cl[k], cr[k] }; fwrite(lr, 4, 2, f); }
  }
  fclose(f);
  return 0;
}

/* one pass of the pattern; solo < 0: everything with FX, else that track alone, dry */
static void demo_pass(float seconds, int pattern, int solo, float fill_from, FILE *mix, FILE *pre, FILE *gr, FILE *dry, FILE *snd)
{
  boot();
  RP.solo = solo >= 0 ? (uint8_t)(1u << solo) : 0;
  for (const char *f = getenv("FX"); f && *f;) {     /* FX="4:0.45,5:0.07" – try other effect settings (enum rp_fx) */
    char *e; long i = strtol(f, &e, 10); if (*e != ':') break;
    float v = strtof(e + 1, &e); if (i >= 0 && i < RP_FX_COUNT) RP.fx[i] = v;
    f = *e == ',' ? e + 1 : e; if (!*e) break;
  }
  /* song mode: the factory project has it ON (PLAY runs MOTM FULL from row 1, ADR 0025); SONG=0 turns it off, so PLAY
     loops the chosen pattern; SONG=1 forces it on */
  if (getenv("SONG")) RP.song_mode = atoi(getenv("SONG")) != 0;
  /* the factory has BPM/PAT on (each pattern at its own bpm: A01 and MOTM FULL 95.9); TEMPO_PP=0 plays at the
     project's 108 instead, TEMPO_PP=1 forces it on */
  if (getenv("TEMPO_PP")) RP.tempo_per_pattern = atoi(getenv("TEMPO_PP")) != 0;
  /* SND=<idx>: factory sound idx on track 1 of the pattern; OVR / ROUTES then apply to that track's sound */
  rp_sound *t1 = &RP.pat[pattern].sound[0];
  if (getenv("SND")) rp_factory_sound(atoi(getenv("SND")), t1);
  if (getenv("OVR") || getenv("ROUTES")) overrides(t1);
  if (getenv("PRESS")) rp_voice_pressure(0, (float)atof(getenv("PRESS")));
  /* AUTO="lpg_level:0:0.3,4:0.1,8:0.5" – a hand on a knob of track 1: piecewise linear in seconds, held at the ends.
     Several parameters: separate them with ';'. The key "env_lpg" is the ENV -> LPG matrix amount (-100..100). */
  int au_p[4], au_n[4] = { 0 }, n_au = 0; float au_t[4][256], au_v[4][256];
  for (const char *a = getenv("AUTO"); a && *a && n_au < 4;) {
    char key[32]; int k = 0; while (*a && *a != ':' && k < 31) key[k++] = *a++; key[k] = 0;
    au_p[n_au] = -1;
    for (int i = 0; i < RP_P_COUNT; i++) if (!strcmp(RP_PARAM[i].id, key)) au_p[n_au] = i;
    if (!strcmp(key, "env_lpg")) au_p[n_au] = RP_P_COUNT;
    if (au_p[n_au] < 0) { fprintf(stderr, "AUTO: unknown param %s\n", key); exit(2); }
    while (*a == ':' || *a == ',') {
      char *e; float tt = strtof(a + 1, &e); if (*e != ':') break;
      float vv = strtof(e + 1, &e);
      if (au_n[n_au] < 256) { au_t[n_au][au_n[n_au]] = tt; au_v[n_au][au_n[n_au]] = vv; au_n[n_au]++; }
      a = e;
    }
    n_au++;
    if (*a == ';') a++; else break;
  }
  FILE *glow = (solo < 0 && getenv("GLOW")) ? fopen(getenv("GLOW"), "wb") : 0;   /* GLOW=path: track 1's lamp per chunk */
  const char *fills = getenv("FILLS");               /* FILLS="a:b,c:d": FILL held from a to b seconds, … */
  int fill_on = 0;
  if (pattern) rp_send(RP_CMD_PATTERN, 0, pattern, 1, 0.0f);
  rp_send(RP_CMD_PLAY, 0, 0, 0, 0.0f);
  long total = (long)(seconds * SR), pos = 0;
  float master = 0.0f, k_smooth = expf(-1.0f / (0.02f * SR));
  int filled = 0;
  while (pos < total) {
    if (fill_from > 0.0f && !filled && pos >= (long)(fill_from * SR)) { rp_send(RP_CMD_FILL, 0, 1, 0, 0.0f); filled = 1; }
    if (fills) {
      int want = 0; const char *q = fills;
      while (*q) {
        char *e; float a = strtof(q, &e); if (*e != ':') break;
        float b = strtof(e + 1, &e);
        if (pos >= (long)(a * SR) && pos < (long)(b * SR)) want = 1;
        q = *e == ',' ? e + 1 : e; if (!*e) break;
      }
      if (want != fill_on) { rp_send(RP_CMD_FILL, 0, want, 0, 0.0f); fill_on = want; }
    }
    for (int j = 0; j < n_au; j++) {
      float ts = (float)pos / SR, v = au_v[j][0];
      for (int i = 1; i < au_n[j]; i++) {
        if (ts >= au_t[j][i]) v = au_v[j][i];
        else { float a0 = au_t[j][i - 1], a1 = au_t[j][i]; if (ts > a0) v = au_v[j][i - 1] + (au_v[j][i] - au_v[j][i - 1]) * (ts - a0) / (a1 - a0); break; }
      }
      if (au_p[j] == RP_P_COUNT) RP.pat[pattern].sound[0].mtx_amt[RP_SRC_ENV][RP_DST_LPG] = (int8_t)lrintf(v);
      else RP.pat[pattern].sound[0].p[au_p[j]] = v;
    }
    rp_cmd c;
    while (rp_cmd_pop(&c)) {
      if (c.type == RP_CMD_STOP) { rp_seq_cmd(&c); rp_voice_all_off(-1); }
      else if (c.type == RP_CMD_NOTE_ON || c.type == RP_CMD_NOTE_OFF) rp_keys_cmd(&c);
      else rp_seq_cmd(&c);
    }
    int frames = 128;
    rp_seq_block(frames);
    int p = 0;
    while (p < frames) {
      int want = frames - p; if (want > RP_MAX_CHUNK) want = RP_MAX_CHUNK;
      int span = rp_seq_run(want); if (span < 1) span = 1; else if (span > want) span = want;
      for (int done = 0; done < span;) {
        float bpm = rp_seq_bpm();
        int n = rp_keys_run(span - done, bpm); if (n < 1) n = 1; else if (n > span - done) n = span - done;
        memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(cs, 0, sizeof cs);
        rp_voice_render(cl, cr, cs, n, bpm);
        if (dry) for (int k = 0; k < n; k++) { float lr[2] = { cl[k], cr[k] }; fwrite(lr, 4, 2, dry); }
        if (glow) { float g[2] = { (float)n, ST.glow[0] }; fwrite(g, 4, 2, glow); }
        if (snd) fwrite(cs, 4, (size_t)n, snd);
        if (solo < 0) {
          rp_spring_process(cs, cl, cr, n);
          rp_comp_process(cl, cr, n);
          float m = RP.fx[RP_FX_MASTER]; float tgt = m * m;
          for (int k = 0; k < n; k++) {
            master = tgt + (master - tgt) * k_smooth;
            float l = cl[k] * master, r = cr[k] * master;
            float a[2] = { l, r }, b[2] = { soft_clip(l), soft_clip(r) };
            fwrite(a, 4, 2, pre); fwrite(b, 4, 2, mix);
          }
          float g = rp_comp_gr_db(); fwrite(&g, 4, 1, gr);
        }
        done += n;
      }
      p += span;
    }
    pos += frames;
  }
  if (glow) fclose(glow);
}

static int do_demo(int argc, char **argv)
{
  if (argc < 4) { fprintf(stderr, "render demo <seconds> <prefix> [pattern] [fill_from_s]\n"); return 2; }
  float secs = (float)atof(argv[2]);
  const char *px = argv[3];
  int pat = argc > 4 ? atoi(argv[4]) : 0;
  float fill = argc > 5 ? (float)atof(argv[5]) : 0.0f;
  FILE *mix = fo(px, ".mix.f32"), *pre = fo(px, ".pre.f32"), *gr = fo(px, ".gr.f32"), *dry = fo(px, ".dry.f32"), *snd = fo(px, ".send.f32");
  demo_pass(secs, pat, -1, fill, mix, pre, gr, dry, snd);
  fclose(mix); fclose(pre); fclose(gr); fclose(dry); fclose(snd);
  for (int t = 0; t < RP_TRACKS && !getenv("NOSOLO"); t++) {
    char s[16]; snprintf(s, sizeof s, ".trk%d.f32", t);
    FILE *f = fo(px, s);
    demo_pass(secs, pat, t, fill, 0, 0, 0, f, 0);
    fclose(f);
  }
  return 0;
}

/* render notes <idx> <total_s> <out.f32> <t_s:note:vel:len_s:flags> …   (tools/render/acid.py)
   one factory sound on track 1, dry, a little phrase: flags bit0 = SLIDE (a note_on with slide = 1 and no note_off in
   between, exactly what rp_seq.c sends), bit1 = ACCENT (velocity + 0.25, clamped, as rp_seq.c does).
   Overlapping notes without SLIDE get a note_off first (rp_seq.c's order). OVR / ROUTES as for `sound`. */
typedef struct { long on, off; int note, flags; float vel; } nev;
static int do_notes(int argc, char **argv)
{
  if (argc < 6) { fprintf(stderr, "render notes <idx> <total_s> <out.f32> <t:note:vel:len:flags> …\n"); return 2; }
  int idx = atoi(argv[2]); float total = (float)atof(argv[3]);
  nev ev[256]; int n = 0;
  for (int i = 5; i < argc && n < 256; i++) {
    float t, v, len; int note, fl;
    if (sscanf(argv[i], "%f:%d:%f:%f:%d", &t, &note, &v, &len, &fl) != 5) { fprintf(stderr, "bad event %s\n", argv[i]); return 2; }
    ev[n].on = (long)(t * SR); ev[n].off = (long)((t + len) * SR); ev[n].note = note; ev[n].flags = fl;
    ev[n].vel = v + ((fl & 2) ? 0.25f : 0.0f); if (ev[n].vel > 1.0f) ev[n].vel = 1.0f;
    n++;
  }
  boot();
  for (int t = 0; t < RP_TRACKS; t++) rp_voice_all_off(t);
  rp_factory_sound(idx, &RP.pat[0].sound[0]);
  for (int t = 1; t < RP_TRACKS; t++) RP.pat[0].sound[t].p[RP_LEVEL] = 0.0f;
  overrides(&RP.pat[0].sound[0]);
  if (getenv("PRESS")) rp_voice_pressure(0, (float)atof(getenv("PRESS")));
  FILE *f = fopen(argv[4], "wb"); if (!f) { perror(argv[4]); return 1; }
  for (int i = 0; i < 10; i++) chunk_dry();
  long N = (long)(total * SR); int sounding = -1;
  for (long pos = 0; pos < N;) {
    /* events due now; render up to the next event (at most 32 frames) */
    long next = pos + 32;
    for (int k = 0; k < n; k++) {
      if (ev[k].on == pos) {
        int slide = ev[k].flags & 1;
        if (sounding >= 0 && !slide) rp_voice_note_off(0, -1);
        rp_voice_note_on(0, ev[k].note, ev[k].vel, 0, slide); sounding = k;
      }
      if (ev[k].off == pos && sounding == k) { rp_voice_note_off(0, -1); sounding = -1; }
      if (ev[k].on > pos && ev[k].on < next) next = ev[k].on;
      if (ev[k].off > pos && ev[k].off < next) next = ev[k].off;
    }
    int fr = (int)(next - pos); if (fr > N - pos) fr = (int)(N - pos);
    memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(cs, 0, sizeof cs);
    rp_voice_render(cl, cr, cs, fr, 126.0f);
    for (int k = 0; k < fr; k++) { float lr[2] = { cl[k], cr[k] }; fwrite(lr, 4, 2, f); }
    pos += fr;
  }
  fclose(f);
  return 0;
}

/* render fmt <idx>: every parameter that differs from INIT, in natural units (rp_param_format_snd), and the ON routes */
static int do_fmt(int argc, char **argv)
{
  if (argc < 3) return 2;
  int idx = atoi(argv[2]);
  boot();
  rp_sound s; rp_factory_sound(idx, &s);
  printf("%s\n", s.name);
  for (int i = 0; i < RP_P_COUNT; i++) {
    if (fabsf(s.p[i] - RP_PARAM[i].def) < 1e-6f) continue;
    char b[32]; rp_param_format_snd(i, s.p, b);
    printf("  %-12s %-8s %.3f  %s\n", RP_PARAM[i].id, RP_PARAM[i].abbr, s.p[i], b);
  }
  for (int a = 0; a < RP_SRC_COUNT; a++)
    for (int d = 0; d < RP_DST_COUNT; d++)
      if ((s.mtx_on[a] >> d) & 1) printf("  route %s -> %s %+d\n", RP_SRC_NAME[a], RP_DST_NAME[d], s.mtx_amt[a][d]);
  return 0;
}

static int do_list(void)
{
  boot();
  for (int i = 0; i < rp_factory_sound_count(); i++) {
    rp_sound s; rp_factory_sound(i, &s);
    printf("%d\t%s\t%d\n", i, rp_factory_sound_name(i), (int)((s.p[RP_TUNE] - 0.5f) * 48.0f + (s.p[RP_TUNE] < 0.5f ? -0.5f : 0.5f)));
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1 && !strcmp(argv[1], "sound")) return do_sound(argc, argv);
  if (argc > 1 && !strcmp(argv[1], "demo")) return do_demo(argc, argv);
  if (argc > 1 && !strcmp(argv[1], "list")) return do_list();
  if (argc > 1 && !strcmp(argv[1], "notes")) return do_notes(argc, argv);
  if (argc > 1 && !strcmp(argv[1], "fmt")) return do_fmt(argc, argv);
  fprintf(stderr, "render list | sound … | demo …  (see the header of tools/render/render.c)\n");
  return 2;
}
