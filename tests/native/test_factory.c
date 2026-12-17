/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – native regression tests of the factory content (rp_factory.c) through the REAL voice, oscillator,
 * gate, sequencer and effects: every sound sounds, at a sane level, without DC or clipping; the tables are valid;
 * the demo is a real groove (enough tracks, valid conditions and locks, the A:B indices really are 1:2 / 2:2) and its
 * rendered mix sits in the level windows of notes/sound-qa.md; the plucks answer velocity (level and brightness); the
 * breakdown A02 and the factory song are valid, and the rendered song plays through both patterns without a gap or a clip;
 * the acid sounds (an additive 1/n saw, accent, slide, the resonant sweep) and pattern A03 "ACID" (notes/acid.md);
 * the factory song "LANTERN" (bank B, notes/demo-song.md): its patterns and sounds valid, its rows ending, its render
 * shaped (quiet opening, louder peak, quiet end), without a gap, a clip or a NaN, silent after its END; and the factory
 * content that came before it (sounds 0-22, patterns A01-A04) bit-identical to what it was; MOTM FULL (C01 .. D03 after
 * LANTERN's END, notes/motm-full.md): its additive 606 kit (sounds 30 .. 35: level, decay, centroid, the kick's fall),
 * its patterns (the reference's drum transcription bar by bar, the sweep in the bass's velocities) and its render from
 * row 8 (its length, level, no gap, no clip, silent after its END), with sounds 23-29, B01-B07 and rows 1-7 bit-identical.
 *   sh tests/native/run.sh tests/native/test_factory.c firmware/red-panel/rp_factory.c firmware/red-panel/rp_params.c firmware/red-panel/rp_core.c firmware/red-panel/rp_voice.c firmware/red-panel/rp_mod.c firmware/red-panel/rp_keys.c firmware/red-panel/rp_osc.c firmware/red-panel/rp_lpg.c firmware/red-panel/rp_seq.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_spring.c firmware/red-panel/rp_comp.c firmware/red-panel/rp_fx_params.c
 * The measurement tools behind the numbers: tools/render/ (render.c + analyse.py).
 */
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "rp.h"
#include "rp_map.h"

static int fails, checks;
#define CHECK(c, ...) \
  do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static vibe_transport_info tr;                        /* no host: the sequencer runs on its own clock */
const vibe_transport_info *vibe_transport(void) { return &tr; }

#define SR 48000.0f
static float cl[RP_MAX_CHUNK], cr[RP_MAX_CHUNK], cs[RP_MAX_CHUNK];
static double dB(double x) { return 20.0 * log10(x > 1e-12 ? x : 1e-12); }

static void boot(void)
{
  RP_SR = SR;
  rp_core_init();
  rp_voice_init(SR); rp_keys_init(SR); rp_seq_init(SR); rp_spring_init(SR); rp_comp_init(SR);
}

/* ---- 1. the tables ---------------------------------------------------------------------------------------------- */
static void test_tables(void)
{
  int n = rp_factory_sound_count();
  CHECK(n >= 8, "only %d factory sounds", n);
  for (int i = 0; i < n; i++) {
    rp_sound s; rp_factory_sound(i, &s);
    const char *nm = rp_factory_sound_name(i);
    CHECK(nm[0] && strlen(nm) <= 11, "sound %d: name '%s' empty or longer than 11", i, nm);
    CHECK(!strcmp(nm, s.name), "sound %d: name '%s' != '%s'", i, nm, s.name);
    for (int j = 0; j < i; j++) CHECK(strcmp(nm, rp_factory_sound_name(j)), "sounds %d and %d are both '%s'", j, i, nm);
    for (int p = 0; p < RP_P_COUNT; p++) CHECK(s.p[p] >= 0.0f && s.p[p] <= 1.0f, "%s: %s = %f", nm, RP_PARAM[p].id, s.p[p]);
    for (int a = 0; a < RP_SRC_COUNT; a++)
      for (int d = 0; d < RP_DST_COUNT; d++)
        CHECK(s.mtx_amt[a][d] >= -100 && s.mtx_amt[a][d] <= 100, "%s: route %d>%d amount %d", nm, a, d, s.mtx_amt[a][d]);
    CHECK((s.mtx_on[RP_SRC_ENV] >> RP_DST_LPG) & 1, "%s: no ENV -> LPG route", nm);
  }
  rp_sound kit[RP_TRACKS];
  rp_factory_kit(kit);
  for (int t = 0; t < RP_TRACKS; t++)
    for (int u = 0; u < t; u++) CHECK(strcmp(kit[t].name, kit[u].name), "kit tracks %d and %d are both '%s'", u, t, kit[t].name);
}

/* ---- 2. every sound at note 60, velocity 0.8, a short key (a sound that needs a held key fails here) ------------- */
static void test_sounds(void)
{
  for (int i = 0; i < rp_factory_sound_count(); i++) {
    boot();
    rp_factory_sound(i, &RP.pat[0].sound[0]);
    for (int t = 1; t < RP_TRACKS; t++) RP.pat[0].sound[t].p[RP_LEVEL] = 0.0f;
    rp_voice_note_on(0, 60, 0.8f, 0, 0);
    double sum[2] = { 0, 0 }, e = 0, best = 0, win[300] = { 0 };
    float peak = 0.0f; int clip = 0, bad = 0; long nfr = 0; int wi = 0; double ws = 0;
    for (int k = 0; k < (int)(3.0f * SR / 32.0f); k++) {
      if (k == (int)(0.2f * SR / 32.0f)) rp_voice_note_off(0, -1);
      memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(cs, 0, sizeof cs);
      rp_voice_render(cl, cr, cs, 32, 108.0f);
      double ce = 0;
      for (int j = 0; j < 32; j++) {
        float a = fabsf(cl[j]) > fabsf(cr[j]) ? fabsf(cl[j]) : fabsf(cr[j]);
        if (!isfinite(cl[j]) || !isfinite(cr[j])) bad++;
        if (a > peak) peak = a;
        if (a >= 0.999f) clip++;
        sum[0] += cl[j]; sum[1] += cr[j]; ce += 0.5 * ((double)cl[j] * cl[j] + (double)cr[j] * cr[j]);
      }
      e += ce; nfr += 32;
      /* the loudest 200 ms (300 chunks of 32 frames): what a meter shows for one note */
      ws += ce - win[wi]; win[wi] = ce; wi = (wi + 1) % 300;
      if (ws > best) best = ws;
    }
    const char *nm = rp_factory_sound_name(i);
    double pk = dB(peak), rms = dB(sqrt(best / (300.0 * 32.0)));
    double dc = dB(fmax(fabs(sum[0]), fabs(sum[1])) / (double)nfr / (peak > 0 ? peak : 1));
    CHECK(!bad, "%s: %d NaN / inf samples", nm, bad);
    /* plucks sit at -9 .. -5.5, sustained sounds (low crest factor) lower: the window leaves room for oscillator re-voicing */
    CHECK(pk >= -18.0 && pk <= -4.0, "%s: peak %.1f dBFS outside -18 .. -4", nm, pk);
    /* the 606 kit's cymbal is a ~100 ms hit (its level is checked at its own note in section 8) */
    CHECK(rms >= (i >= 30 && i <= 35 ? -36.0 : -32.0), "%s: loudest 200 ms only %.1f dBFS RMS (silent?)", nm, rms);
    CHECK(dc < -40.0, "%s: DC %.1f dB re. peak", nm, dc);
    CHECK(!clip, "%s: %d samples at full scale", nm, clip);
    printf("  %-11s peak %6.1f  rms(200 ms) %6.1f  dc %6.1f\n", nm, pk, rms, dc);
  }
}

/* ---- 2b. velocity: the plucks of the kit are expressive (notes/sound-qa.md: 8 .. 12 dB from 0.3 to 1.0) ---------- */
static float pluck(int idx, int note, float vel, double *cent)
{
  boot();
  rp_factory_sound(idx, &RP.pat[0].sound[0]);
  for (int t = 1; t < RP_TRACKS; t++) RP.pat[0].sound[t].p[RP_LEVEL] = 0.0f;
  rp_voice_note_on(0, note, vel, 0, 0);
  float peak = 0.0f; double e = 0, ce = 0, prev = 0;
  for (int k = 0; k < (int)(0.5f * SR / 32.0f); k++) {
    if (k == (int)(0.2f * SR / 32.0f)) rp_voice_note_off(0, -1);
    memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(cs, 0, sizeof cs);
    rp_voice_render(cl, cr, cs, 32, 108.0f);
    for (int j = 0; j < 32; j++) {
      float a = fabsf(cl[j]) > fabsf(cr[j]) ? fabsf(cl[j]) : fabsf(cr[j]);
      if (a > peak) peak = a;
      /* brightness of the first 30 ms: energy of the first difference re. the signal (a slope-weighted centroid) */
      double m = 0.5 * ((double)cl[j] + cr[j]);
      if (k * 32 + j < (int)(0.03f * SR)) { e += m * m; ce += (m - prev) * (m - prev); }
      prev = m;
    }
  }
  *cent = e > 0 ? sqrt(ce / e) * SR / 6.283185307179586 : 0.0;
  return peak;
}

static void test_velocity(void)
{
  static const int REGNOTE[6] = { 50, 62, 79, 38, 69, 79 };            /* each kit pluck in its own register */
  for (int i = 0; i < 6; i++) {
    double c3, c1;
    float p3 = pluck(i, REGNOTE[i], 0.3f, &c3), p1 = pluck(i, REGNOTE[i], 1.0f, &c1);
    double d = dB(p1) - dB(p3);
    printf("  %-11s velocity 0.3 -> 1.0: %+5.1f dB, brightness %5.0f -> %5.0f Hz\n", rp_factory_sound_name(i), d, c3, c1);
    CHECK(d >= 7.0 && d <= 14.0, "%s: velocity 0.3 -> 1.0 moves the peak %.1f dB (want 7 .. 14)", rp_factory_sound_name(i), d);
    /* the log bass is nearly a sine through a dark body: only its level answers */
    if (i != 3) CHECK(c1 > 1.05 * c3, "%s: brighter at velocity 1.0 (%.0f Hz) than at 0.3 (%.0f Hz)", rp_factory_sound_name(i), c1, c3);
  }
}

/* ---- 3. the demo's data ----------------------------------------------------------------------------------------- */
static void test_demo_data(void)
{
  boot();
  for (int pi = 0; pi < 2; pi++) {
    const rp_pattern *p = &RP.pat[pi];
    int tracks = 0;
    CHECK(p->length >= 16 && p->length <= RP_STEPS, "A0%d: length %d", pi + 1, p->length);
    CHECK(p->bpm >= 100.0f && p->bpm <= 116.0f, "A0%d: %.0f bpm", pi + 1, p->bpm);
    for (int t = 0; t < RP_TRACKS; t++) {
      const rp_track_seq *s = &p->seq[t];
      int trigs = 0;
      CHECK(s->length >= 1 && s->length <= RP_STEPS && s->scale <= 6, "A0%d track %d: length %d scale %d", pi + 1, t, s->length, s->scale);
      for (int i = 0; i < RP_STEPS; i++) {
        const rp_step *x = &s->step[i];
        if (!(x->flags & (RP_ST_TRIG | RP_ST_LOCK))) continue;
        if (x->flags & RP_ST_TRIG) trigs++;
        CHECK(x->note <= 127 && x->vel >= 1 && x->vel <= 127 && x->len >= 1, "A0%d t%d s%d: note %d vel %d len %d",
              pi + 1, t, i, x->note, x->vel, x->len);
        CHECK(x->micro >= -23 && x->micro <= 23 && x->retrig <= 8, "A0%d t%d s%d: micro %d retrig %d", pi + 1, t, i, x->micro, x->retrig);
        CHECK(x->cond < RP_C_COUNT, "A0%d t%d s%d: condition %d", pi + 1, t, i, x->cond);
      }
      for (int k = 0; k < RP_LOCK_LANES; k++) {
        int lp = s->lock_param[k];
        CHECK(lp == 0xFF || lp < RP_P_COUNT, "A0%d t%d lane %d: param %d", pi + 1, t, k, lp);
        for (int j = 0; j < k; j++) CHECK(lp == 0xFF || s->lock_param[j] != lp, "A0%d t%d: param %d in two lanes", pi + 1, t, lp);
        for (int i = 0; i < RP_STEPS; i++)
          if (s->lock_val[k][i]) CHECK(lp < RP_P_COUNT && (s->step[i].flags & (RP_ST_TRIG | RP_ST_LOCK)),
                                       "A0%d t%d s%d: a lock on a free lane or a step without a trig", pi + 1, t, i);
      }
      if (trigs) tracks++;
    }
    CHECK(p->used && p->name[0], "A0%d is marked used and named", pi + 1);
    CHECK(tracks >= (pi ? 3 : 6), "A0%d: trigs on only %d tracks", pi + 1, tracks);
  }
  /* A02 is the sparser variation: fewer trigs than A01, same tempo, the kit of A01 */
  int n0 = 0, n1 = 0;
  for (int t = 0; t < RP_TRACKS; t++)
    for (int i = 0; i < RP_STEPS; i++) {
      n0 += !!(RP.pat[0].seq[t].step[i].flags & RP_ST_TRIG); n1 += !!(RP.pat[1].seq[t].step[i].flags & RP_ST_TRIG);
    }
  CHECK(n1 > 0 && n1 < n0 * 2 / 3, "A02 has %d trigs against A01's %d (want a breakdown: < 2/3)", n1, n0);
  CHECK(RP.pat[1].bpm == RP.pat[0].bpm, "A02 keeps A01's tempo");
  for (int t = 0; t < RP_TRACKS; t++) CHECK(!strcmp(RP.pat[1].sound[t].name, RP.pat[0].sound[t].name), "A02 track %d uses the kit", t + 1);
  /* the song (section 5b checks what it plays); song mode itself stays OFF (PLAY loops A01) */
  CHECK(!RP.song_mode, "song mode is off by default");
  /* the A:B indices: what the demo means is what rp_seq.c plays */
  const rp_pattern *a = &RP.pat[0];
  CHECK(!strcmp(rp_cond_name(a->seq[6].step[0].cond), "2:2"), "lead step 1: '%s', want 2:2", rp_cond_name(a->seq[6].step[0].cond));
  CHECK(!strcmp(rp_cond_name(a->seq[0].step[29].cond), "1:2"), "bongo lo step 30: '%s', want 1:2", rp_cond_name(a->seq[0].step[29].cond));
  CHECK(!strcmp(rp_cond_name(a->seq[4].step[14].cond), "1:2"), "marimba step 15: '%s'", rp_cond_name(a->seq[4].step[14].cond));
  CHECK(!strcmp(rp_cond_name(a->seq[1].step[31].cond), "FILL") && a->seq[1].step[31].retrig, "bongo hi step 32: the FILL roll");
  int conds = 0, locks = 0, micro = 0;
  for (int t = 0; t < RP_TRACKS; t++)
    for (int i = 0; i < RP_STEPS; i++) {
      conds += a->seq[t].step[i].cond != RP_C_NONE && (a->seq[t].step[i].flags & RP_ST_TRIG);
      micro += a->seq[t].step[i].micro != 0 && (a->seq[t].step[i].flags & RP_ST_TRIG);
      for (int k = 0; k < RP_LOCK_LANES; k++) locks += a->seq[t].lock_val[k][i] != 0;
    }
  CHECK(conds >= 6 && locks >= 10 && micro >= 6, "demo: %d conditions, %d locks, %d micro-timed trigs", conds, locks, micro);
  for (int i = 0; i < RP_FX_COUNT; i++) CHECK(RP.fx[i] >= 0.0f && RP.fx[i] <= 1.0f, "fx %d = %f", i, RP.fx[i]);
}

/* ---- 4. the demo through the sequencer, spring, leveller, master and soft clip, as main.c renders it -------------- */
static float soft_clip(float x)
{
  float a = fabsf(x);
  if (a <= 0.9f) return x;
  a = 0.9f + 0.1f * tanhf((a - 0.9f) / 0.1f);
  if (a > 1.0f) a = 1.0f;
  return x < 0.0f ? -a : a;
}

typedef struct { double e, e_skip; float pre_peak, out_peak; double gr; long grn; int bad; } mixres;

static int song_on;                                   /* play(): 1 = with song mode on */
static int tempo_pp;                                  /* play(): 1 = each pattern at its own tempo (A03: 126 bpm) */
static int seen_pat[RP_PATTERNS];                     /* play(): the patterns heard */
static double win_min;                                /* play(): the quietest 250 ms while the sequencer ran (dBFS) */
#define WIN_MAX 1200                                  /* play(): every 250 ms window of the render (5 minutes) */
static float win_db[WIN_MAX]; static int8_t win_row[WIN_MAX]; static uint8_t win_play[WIN_MAX]; static int win_n;
static double aw_e; static long aw_n;                 /* play(): the current window over everything, playing or not */
static long played;                                   /* play(): frames until the sequencer stopped */

static float *cap; static long cap_n;                 /* play(): if set, the output (left) is kept here */
static void (*pre_play)(void);                        /* play(): if set, runs after boot() */
static void play(int pattern, int solo, float seconds, mixres *m)
{
  boot();
  if (pre_play) pre_play();
  RP.song_mode = (uint8_t)song_on;
  RP.tempo_per_pattern = (uint8_t)tempo_pp;
  memset(seen_pat, 0, sizeof seen_pat); win_min = 0.0; played = 0; win_n = 0; aw_e = 0; aw_n = 0;
  double we = 0; long wn = 0;
  RP.solo = solo >= 0 ? (uint8_t)(1u << solo) : 0;
  if (pattern) rp_send(RP_CMD_PATTERN, 0, pattern, 1, 0.0f);
  rp_send(RP_CMD_PLAY, 0, 0, 0, 0.0f);
  memset(m, 0, sizeof *m);
  long total = (long)(seconds * SR), pos = 0, skip = (long)SR;
  float master = 0.0f, ks = expf(-1.0f / (0.02f * SR));
  while (pos < total) {
    rp_cmd c;
    while (rp_cmd_pop(&c)) rp_seq_cmd(&c);
    rp_seq_block(128);
    for (int p = 0; p < 128;) {
      int want = 128 - p; if (want > RP_MAX_CHUNK) want = RP_MAX_CHUNK;
      int span = rp_seq_run(want); if (span < 1) span = 1; else if (span > want) span = want;
      for (int done = 0; done < span;) {
        float bpm = rp_seq_bpm();
        int n = rp_keys_run(span - done, bpm); if (n < 1) n = 1; else if (n > span - done) n = span - done;
        memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(cs, 0, sizeof cs);
        rp_voice_render(cl, cr, cs, n, bpm);
        if (solo < 0) {
          rp_spring_process(cs, cl, cr, n);
          rp_comp_process(cl, cr, n);
          float g = RP.fx[RP_FX_MASTER]; g *= g;
          for (int k = 0; k < n; k++) {
            master = g + (master - g) * ks;
            cl[k] *= master; cr[k] *= master;
            float a = fabsf(cl[k]) > fabsf(cr[k]) ? fabsf(cl[k]) : fabsf(cr[k]);
            if (pos + p + done + k >= skip && a > m->pre_peak) m->pre_peak = a;
            cl[k] = soft_clip(cl[k]); cr[k] = soft_clip(cr[k]);
          }
          if (pos + p + done >= skip) { m->gr += rp_comp_gr_db(); m->grn++; }
        }
        if (ST.playing) { played = pos + p + done + n; if (ST.pattern >= 0 && ST.pattern < RP_PATTERNS) seen_pat[ST.pattern] = 1; }
        for (int k = 0; k < n; k++) {
          if (!isfinite(cl[k]) || !isfinite(cr[k])) m->bad++;
          double e = 0.5 * ((double)cl[k] * cl[k] + (double)cr[k] * cr[k]);
          if (ST.playing) {
            we += e;
            if (++wn == (long)(0.25f * SR)) { double w = dB(sqrt(we / (double)wn)); if (w < win_min) win_min = w; we = 0; wn = 0; }
          }
          aw_e += e;
          if (++aw_n == (long)(0.25f * SR)) {
            if (win_n < WIN_MAX) { win_db[win_n] = (float)dB(sqrt(aw_e / (double)aw_n)); win_row[win_n] = (int8_t)(ST.playing ? ST.song_row : -1);
                                   win_play[win_n] = (uint8_t)ST.playing; win_n++; }
            aw_e = 0; aw_n = 0;
          }
          if (pos + p + done + k >= skip) m->e_skip += e;
          if (cap && pos + p + done + k < cap_n) cap[pos + p + done + k] = cl[k];
          float a = fabsf(cl[k]) > fabsf(cr[k]) ? fabsf(cl[k]) : fabsf(cr[k]);
          if (a > m->out_peak) m->out_peak = a;
        }
        done += n;
      }
      p += span;
    }
    pos += 128;
  }
  m->e = m->e_skip / (double)(total - skip);
}

static void test_demo_mix(void)
{
  const float secs = 1.0f + 4.0f * 60.0f / 108.0f * 2.0f;      /* one second to settle + two passes of the 2-bar pattern */
  mixres m, t;
  play(0, -1, secs, &m);
  double rms = dB(sqrt(m.e)), pk = dB(m.pre_peak), gr = m.grn ? m.gr / (double)m.grn : 0.0;
  printf("  demo mix: RMS %.1f dBFS, peak before the clipper %.1f dBFS, mean gain reduction %.1f dB\n", rms, pk, gr);
  CHECK(!m.bad, "demo: %d NaN samples", m.bad);
  CHECK(rms >= -22.0 && rms <= -16.0, "demo: RMS %.1f dBFS outside -22 .. -16", rms);
  CHECK(pk < -1.0, "demo: peak %.1f dBFS before the soft clip (want < -1)", pk);
  /* the leveller's defaults (rp_fx_params.c) are voiced on the demo: ~2.5 dB of reduction on average */
  CHECK(gr >= 1.5 && gr <= 4.0, "demo: mean gain reduction %.1f dB outside 1.5 .. 4", gr);
  double lo = 0.0, hi = -300.0;
  for (int k = 0; k < RP_TRACKS; k++) {
    play(0, k, secs, &t);
    double r = dB(sqrt(t.e));
    printf("  track %d (%s) alone, dry: RMS %.1f dBFS\n", k + 1, RP.pat[0].sound[k].name, r);
    if (k == 0 || r < lo) lo = r;
    if (r > hi) hi = r;
  }
  CHECK(hi - lo <= 10.0, "demo: per-track RMS spread %.1f dB (> 10: a track is buried)", hi - lo);
}

/* ---- 5. the factory song "LANTERN" (bank B, notes/demo-song.md) ------------------------------------------------ */
#define LAN_FIRST 16                                  /* B01 */
#define LAN_ROWS  7
#define MF_FIRST  32                                  /* C01: MOTM FULL, song rows 8 .. 26 after LANTERN's END (section 8) */
#define MF_ROWS   19
static const char *const LAN_NAMES[LAN_ROWS] = { "EMBER", "KINDLE", "GLOW", "BLAZE", "BLAZE II", "SMOULDER", "ASH" };
static double speed_of(int scale) { static const double SPEED[7] = { 0.125, 0.25, 0.5, 0.75, 1.0, 1.5, 2.0 }; return SPEED[scale >= 0 && scale < 7 ? scale : 4]; }
static double pat_secs(const rp_pattern *p)           /* one pass at the project's tempo: master length x master speed */
{
  return p->length * 0.25 / speed_of(p->scale) * 60.0 / RP.bpm;
}

/* 5a. the data: every B pattern valid, the song's rows valid and ending, its sounds in place, the old content untouched */
static uint32_t fnv(const void *d, size_t n, uint32_t h) { const uint8_t *b = d; for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 16777619u; } return h; }
/* The hashes below were taken when a sound had 49 parameters (RP_SERIES the last). Parameters appended since (the noise
   and the function generator, notes/noise-fg.md) grow the structs, so a sound is hashed in that layout – its first 49
   parameters, then everything after p[] – and the appended ones must sit at their defaults: together that is "the
   content is what it was". A pattern: its eight sounds so, then everything from seq[] on (unchanged layout). */
#define P_LEGACY (RP_SERIES + 1)
static int appended_ok = 1;
static uint32_t fnv_snd(const rp_sound *o, uint32_t h)
{
  h = fnv(o->p, P_LEGACY * sizeof o->p[0], h);
  h = fnv(o->mtx_amt, sizeof *o - offsetof(rp_sound, mtx_amt), h);
  for (int i = P_LEGACY; i < RP_P_COUNT; i++) if (o->p[i] != RP_PARAM[i].def) appended_ok = 0;
  return h;
}
static uint32_t fnv_pat(const rp_pattern *p, uint32_t h)
{
  for (int t = 0; t < RP_TRACKS; t++) h = fnv_snd(&p->sound[t], h);
  return fnv(&p->seq, sizeof *p - offsetof(rp_pattern, seq), h);
}
static void test_song_data(void)
{
  boot();
  /* the factory content that came before the song is bit-identical (sounds 0-22, A01-A04: hashes taken before it) */
  uint32_t h = 2166136261u;
  appended_ok = 1;
  for (int i = 0; i < 23; i++) { rp_sound o; rp_factory_sound(i, &o); h = fnv_snd(&o, h); }
  CHECK(h == 0xfff0e51cu, "sounds 0-22 changed (hash %08x)", h);
  static const uint32_t PH[4] = { 0xc998f207u, 0xfedbda10u, 0x7e9e752du, 0xecc0478fu };
  for (int i = 0; i < 4; i++) { uint32_t g = fnv_pat(&RP.pat[i], 2166136261u); CHECK(g == PH[i], "A0%d changed (hash %08x)", i + 1, g); }
  CHECK(appended_ok, "sounds 0-22 / A01-A04: an appended parameter is not at its default");
  /* the song's sounds, appended after the 23 (ids are permanent) */
  static const char *const NEW[7] = { "ROOT", "PEDAL", "BLOOM", "GLASS", "HOLLOW", "AIR", "FULL SAW" };
  CHECK(rp_factory_sound_count() >= 30, "%d factory sounds, want 30", rp_factory_sound_count());
  for (int i = 0; i < 7; i++) CHECK(!strcmp(rp_factory_sound_name(23 + i), NEW[i]), "sound %d is '%s', want '%s'", 23 + i, rp_factory_sound_name(23 + i), NEW[i]);
  /* the song: B01 .. B07 once each, the END on row 7, no loop, song mode off; bank A plays no part. After that END the
     second piece, MOTM FULL (C01 .. D03 once each, its own END on the last row; section 8) */
  CHECK(!RP.song_mode && !RP.song_loop, "song mode and song loop are off by default");
  CHECK(RP.song_len == LAN_ROWS + MF_ROWS, "song: %d rows, want %d", RP.song_len, LAN_ROWS + MF_ROWS);
  int ends = 0;
  for (int r = 0; r < RP.song_len && r < RP_SONG_ROWS; r++) {
    const rp_song_row *w = &RP.song[r];
    int want = r < LAN_ROWS ? LAN_FIRST + r : MF_FIRST + r - LAN_ROWS;
    CHECK(w->pattern == want && w->repeats == 1 && !w->mutes, "song row %d: pattern %d x%d mutes %02x", r + 1, w->pattern, w->repeats, w->mutes);
    ends += w->flags & 1;
    if (r != LAN_ROWS - 1 && r < RP.song_len - 1) CHECK(!(w->flags & 1), "song row %d ends the song early", r + 1);
  }
  CHECK(ends == 2 && (RP.song[LAN_ROWS - 1].flags & 1) && (RP.song[RP.song_len - 1].flags & 1),
        "the song table has two ENDs: LANTERN's on row %d, MOTM FULL's on its last row", LAN_ROWS);
  for (int r = RP.song_len; r < RP_SONG_ROWS; r++) CHECK(RP.song[r].repeats >= 1 && RP.song[r].pattern < RP_PATTERNS, "unused row %d valid", r + 1);
  double total = 0;
  for (int r = 0; r < LAN_ROWS; r++) total += pat_secs(&RP.pat[LAN_FIRST + r]);
  CHECK(total >= 150.0 && total <= 240.0, "the song lasts %.1f s (want 2.5 .. 4 min)", total);

  for (int i = 0; i < LAN_ROWS; i++) {
    const rp_pattern *p = &RP.pat[LAN_FIRST + i];
    int tracks = 0;
    CHECK(p->used && !strcmp(p->name, LAN_NAMES[i]), "B0%d: used, named %s ('%s')", i + 1, LAN_NAMES[i], p->name);
    CHECK(p->bpm == 108.0f && p->per_track && p->swing == 50 && p->scale == 1 && p->length >= 16 && p->length <= RP_STEPS,
          "B0%d: 108 bpm, per-track, 1/4x, length %d", i + 1, p->length);
    for (int t = 0; t < RP_TRACKS; t++) {
      const rp_track_seq *s = &p->seq[t];
      int trigs = 0;
      CHECK(s->length >= 1 && s->length <= RP_STEPS && s->scale <= 6, "B0%d t%d: length %d scale %d", i + 1, t + 1, s->length, s->scale);
      CHECK(p->sound[t].name[0] && (p->sound[t].mtx_on[RP_SRC_ENV] >> RP_DST_LPG & 1), "B0%d t%d: a sound with ENV -> LPG", i + 1, t + 1);
      for (int q = 0; q < RP_P_COUNT; q++) CHECK(p->sound[t].p[q] >= 0.0f && p->sound[t].p[q] <= 1.0f, "B0%d t%d: %s", i + 1, t + 1, RP_PARAM[q].id);
      for (int st = 0; st < RP_STEPS; st++) {
        const rp_step *x = &s->step[st];
        if (!(x->flags & (RP_ST_TRIG | RP_ST_LOCK))) continue;
        CHECK(x->note <= 127 && x->vel >= 1 && x->vel <= 127 && x->len >= 1 && x->micro >= -23 && x->micro <= 23 && x->retrig <= 8 &&
              x->cond < RP_C_COUNT, "B0%d t%d s%d is valid", i + 1, t + 1, st + 1);
        if (!(x->flags & RP_ST_TRIG)) continue;
        trigs++;
        int pc = x->note % 12;
        /* the harmony: the bass walks A F C G D, everything else stays on A C D E G (so the polymeter cannot clash) */
        if (t == 0 || t == 7) CHECK(pc == 9 || pc == 5 || pc == 0 || pc == 7 || pc == 2, "B0%d t%d (the roots) s%d: note %d not on A F C G D", i + 1, t + 1, st + 1, x->note);
        else CHECK(pc == 9 || pc == 0 || pc == 2 || pc == 4 || pc == 7, "B0%d t%d s%d: note %d not in A C D E G", i + 1, t + 1, st + 1, x->note);
        /* the last pattern lets everything go before its end, so the tails ring inside the row */
        if (i == LAN_ROWS - 1)
          CHECK(x->len != 255 && (st + x->len / 4.0) / speed_of(s->scale) <= p->length / speed_of(p->scale) - 4.0,
                "B07 t%d s%d: the note outlasts the song (or ends in its last beat)", t + 1, st + 1);
      }
      for (int k = 0; k < RP_LOCK_LANES; k++) {
        int lp = s->lock_param[k];
        CHECK(lp == 0xFF || lp < RP_P_COUNT, "B0%d t%d lane %d: param %d", i + 1, t + 1, k, lp);
        for (int j = 0; j < k; j++) CHECK(lp == 0xFF || s->lock_param[j] != lp, "B0%d t%d: param %d in two lanes", i + 1, t + 1, lp);
        int seen = 0;
        for (int st = 0; st < RP_STEPS; st++) {
          int on = (s->step[st].flags & (RP_ST_TRIG | RP_ST_LOCK)) != 0;
          if (s->lock_val[k][st]) CHECK(lp < RP_P_COUNT && on, "B0%d t%d s%d: a lock on a free lane or without a trig", i + 1, t + 1, st + 1);
          /* a lock trig replaces all locks: once a lane has a value, every later lock step of the track carries it too */
          if (lp < RP_P_COUNT && on && st < s->length) { if (seen && (s->step[st].flags & RP_ST_LOCK)) CHECK(s->lock_val[k][st], "B0%d t%d s%d: lane %s dropped", i + 1, t + 1, st + 1, RP_PARAM[lp].id); seen |= s->lock_val[k][st] != 0; }
        }
      }
      if (trigs) tracks++;
    }
    CHECK(tracks >= (i == 0 || i == LAN_ROWS - 1 ? 4 : 6), "B0%d: trigs on %d tracks", i + 1, tracks);
  }
  /* the arc is in the data: the PEDALs' window opens towards BLAZE and closes again (first lock of each pattern) */
  float c[LAN_ROWS];
  for (int i = 0; i < LAN_ROWS; i++) {
    const rp_track_seq *s = &RP.pat[LAN_FIRST + i].seq[1];
    c[i] = -1;
    for (int k = 0; k < RP_LOCK_LANES; k++) if (s->lock_param[k] == RP_SCAN_CENTER) c[i] = (float)(s->lock_val[k][0] - 1) / 254.0f;
  }
  CHECK(c[0] >= 0 && c[0] < c[2] && c[2] < c[4] && c[5] < c[4] && c[6] < c[5], "PEDAL window: %.2f %.2f %.2f %.2f %.2f %.2f %.2f", c[0], c[1], c[2], c[3], c[4], c[5], c[6]);
}

/* 5b. the song rendered through spring, leveller, master and soft clip, as main.c does it */
static void test_song_mix(void)
{
  float len = 0.0f;                                   /* LANTERN: the rows up to its END (row 7) */
  for (int r = 0; r < LAN_ROWS; r++) len += (float)(pat_secs(&RP.pat[RP.song[r].pattern]) * RP.song[r].repeats);
  mixres m;
  song_on = 1;
  play(0, -1, len + 4.0f, &m);
  song_on = 0;
  double rms = dB(sqrt(m.e)), pk = dB(m.pre_peak), secs = (double)played / SR;
  /* per row: RMS over its windows; the longest stretch under -40 dBFS outside the last row (its tails may fade) */
  double re[LAN_ROWS] = { 0 }; int rn[LAN_ROWS] = { 0 }, run = 0, gap = 0, rows_seen = 0;
  for (int i = 0; i < win_n; i++) {
    int r = win_row[i];
    if (win_play[i] && r >= 0 && r < LAN_ROWS) { re[r] += pow(10.0, win_db[i] / 10.0); rn[r]++; }
    if (win_play[i] && r >= 0 && r < LAN_ROWS - 1 && win_db[i] < -40.0f) { if (++run > gap) gap = run; } else run = 0;
  }
  double rr[LAN_ROWS];
  for (int r = 0; r < LAN_ROWS; r++) { rr[r] = rn[r] ? 10.0 * log10(re[r] / rn[r]) : -200.0; rows_seen += rn[r] > 0; }
  double tail = -200.0;                                /* 3 .. 4 s after the stop: nothing may still sound */
  for (int i = 0; i < win_n; i++) if (i * 0.25 >= secs + 3.0 && win_db[i] > tail) tail = win_db[i];
  printf("  song: %.1f s (%d rows), RMS %.1f dBFS, peak before the clipper %.1f dBFS, mean gain reduction %.1f dB\n",
         secs, LAN_ROWS, rms, pk, m.grn ? m.gr / (double)m.grn : 0.0);
  printf("  song rows RMS:"); for (int r = 0; r < LAN_ROWS; r++) printf(" %s %.1f", LAN_NAMES[r], rr[r]);
  printf("\n  longest stretch under -40 dBFS before the last row %.2f s; after the stop %.1f dBFS\n", gap * 0.25, tail);
  CHECK(!m.bad, "song: %d NaN samples", m.bad);
  for (int i = 0; i < LAN_ROWS; i++) CHECK(seen_pat[LAN_FIRST + i], "song: played B0%d", i + 1);
  CHECK(rows_seen == LAN_ROWS, "song: %d of %d rows heard", rows_seen, LAN_ROWS);
  CHECK(fabs(secs - len) < 0.5, "song: stopped after %.1f s, want %.1f s (its END)", secs, len);
  CHECK(gap * 0.25 <= 2.0, "song: %.2f s under -40 dBFS before the last row (a gap)", gap * 0.25);
  CHECK(pk < -1.0, "song: peak %.1f dBFS before the soft clip (want < -1)", pk);
  CHECK(rms >= -23.0 && rms <= -16.0, "song: RMS %.1f dBFS outside -23 .. -16", rms);
  double top = rr[3] > rr[4] ? rr[3] : rr[4];
  CHECK(top >= -19.0 && top <= -15.5, "song: the peak (BLAZE) at %.1f dBFS, want -19 .. -15.5", top);
  CHECK(rr[0] < top - 3.0 && rr[6] < top - 3.0 && rr[1] < top && rr[5] < top, "song: no arc (%.1f .. %.1f .. %.1f)", rr[0], top, rr[6]);
  CHECK(tail < -70.0, "song: %.1f dBFS 3 s after its END (a stuck note?)", tail);
}

/* ---- 6. the acid sounds and A03 (notes/acid.md) ------------------------------------------------------------------- */
static int find_sound(const char *name)
{
  for (int i = 0; i < rp_factory_sound_count(); i++) if (!strcmp(rp_factory_sound_name(i), name)) return i;
  return -1;
}

/* one sound on track 1, dry; ev: up to 2 notes (start s, note, velocity, length s, slide); mono out, n frames */
static float mono[(int)(1.5f * SR)];
static void render_notes(int idx, int n, const float *t, const int *note, const float *vel, const float *len, const int *slide, int frames)
{
  boot();
  rp_factory_sound(idx, &RP.pat[0].sound[0]);
  for (int k = 1; k < RP_TRACKS; k++) RP.pat[0].sound[k].p[RP_LEVEL] = 0.0f;
  int on = -1;
  for (int f = 0; f < frames; f += 32) {
    for (int k = 0; k < n; k++) {
      int a = (int)(t[k] * SR) & ~31, b = (int)((t[k] + len[k]) * SR) & ~31;
      if (f == a) { if (on >= 0 && !slide[k]) rp_voice_note_off(0, -1); rp_voice_note_on(0, note[k], vel[k], 0, slide[k]); on = k; }
      if (f == b && on == k) { rp_voice_note_off(0, -1); on = -1; }
    }
    memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(cs, 0, sizeof cs);
    rp_voice_render(cl, cr, cs, 32, 126.0f);
    for (int j = 0; j < 32 && f + j < frames; j++) mono[f + j] = 0.5f * (cl[j] + cr[j]);
  }
}

static double peak_db_of(int a, int b)
{
  float pk = 0.0f;
  for (int i = a; i < b; i++) if (fabsf(mono[i]) > pk) pk = fabsf(mono[i]);
  return dB(pk);
}

/* amplitude-weighted spectral centroid of n frames from a (Hann window, plain DFT up to 8 kHz in 1/n steps) */
static double amp_centroid(int a, int n)
{
  double num = 0, den = 0;
  for (int k = 1; k * SR / n < 8000.0f; k++) {
    double re = 0, im = 0, w = 6.283185307179586 * k / n;
    for (int i = 0; i < n; i++) { double h = 0.5 - 0.5 * cos(6.283185307179586 * i / n), x = mono[a + i] * h; re += x * cos(w * i); im -= x * sin(w * i); }
    double m = sqrt(re * re + im * im), f = (double)k * SR / n;
    num += f * m; den += m;
  }
  return den > 0 ? num / den : 0.0;
}

/* where the resonant peak is: the strongest line of f * |X(f)| between 1.5 f0 and 8 kHz (the 1/f of the saw evened out,
   so what stands out is what the gate's resonance lifts); 2048 frames from a */
static double reso_peak(int a, double f0)
{
  const int n = 2048; double best = 0, bf = 0;
  for (int k = (int)(1.5 * f0 * n / SR) + 1; k * SR / n < 8000.0f; k++) {
    double re = 0, im = 0, w = 6.283185307179586 * k / n;
    for (int i = 0; i < n; i++) { double h = 0.5 - 0.5 * cos(6.283185307179586 * i / n), x = mono[a + i] * h; re += x * cos(w * i); im -= x * sin(w * i); }
    double f = (double)k * SR / n, v = f * sqrt(re * re + im * im);
    if (v > best) { best = v; bf = f; }
  }
  return bf;
}

/* the loudest 10 ms in the 40 ms after frame a, re. the 10 ms before it (dB): a new attack transient */
static double jump_db(int a)
{
  double before = 0, after = 0;
  for (int i = a - 480; i < a; i++) before += (double)mono[i] * mono[i];
  for (int o = 0; o < 1920; o += 48) {
    double e = 0; for (int i = a + o; i < a + o + 480; i++) e += (double)mono[i] * mono[i];
    if (e > after) after = e;
  }
  return 10.0 * log10((after + 1e-30) / (before + 1e-30));
}

static void test_acid_sounds(void)
{
  static const char *const NAMES[3] = { "ACID 292", "ACID COMBO", "ACID SLOW" };
  static const int NOTES[3] = { 30, 42, 48 };                 /* F#1 46 Hz, F#2 92 Hz, C3 131 Hz: the reference's register */
  const float step = 60.0f / 126.0f / 4.0f;
  for (int s = 0; s < 3; s++) {
    int idx = find_sound(NAMES[s]);
    CHECK(idx >= 19, "%s is in the pool, appended (index %d)", NAMES[s], idx);
    if (idx < 0) continue;
    rp_sound snd; rp_factory_sound(idx, &snd);
    CHECK(rp_param_choice(RP_LPG_MODE, snd.p[RP_LPG_MODE]) == (s == 1 ? 1 : 0), "%s: gate mode", NAMES[s]);
    CHECK(snd.p[RP_LPG_RESO] >= 0.7f && snd.p[RP_FM] == 0.0f, "%s: high resonance, no FM (the additive saw)", NAMES[s]);
    for (int h = 1; h < RP_HARM; h++) {                        /* the sliders are a 1/n saw through the taper a = L (0.2 + 0.8 L) */
      float L = snd.p[RP_H1 + h], a = L * (0.2f + 0.8f * L);
      CHECK(fabsf(dB(a * (h + 1))) < 0.3, "%s: harmonic %d at %.1f dB re. 1/n", NAMES[s], h + 1, dB(a * (h + 1)));
    }
    double pk_sum = 0, acc_sum = 0;
    for (int k = 0; k < 3; k++) {
      /* audible and level with the bass sounds: velocity 0.8, a 2-step note */
      float t0 = 0.05f, v8 = 0.8f, ln = 2.0f * step; int nt = NOTES[k], z = 0;
      render_notes(idx, 1, &t0, &nt, &v8, &ln, &z, (int)(1.0f * SR));
      double pk = peak_db_of(0, (int)(1.0f * SR)), e = 0; int bad = 0;
      for (int i = 0; i < (int)(1.0f * SR); i++) { e += (double)mono[i] * mono[i]; if (!isfinite(mono[i])) bad++; }
      double rms = dB(sqrt(e / (0.3 * SR)));
      CHECK(!bad && pk >= -13.0 && pk <= -5.0 && rms >= -30.0, "%s note %d: peak %.1f dBFS (want -13 .. -5, level with LOG BASS), RMS %.1f", NAMES[s], nt, pk, rms);
      pk_sum += pk;
      /* ACCENT = the sequencer's velocity + 0.25 on a soft note: louder and brighter in the first 30 ms */
      float vp = 0.3f, va = 0.55f;
      render_notes(idx, 1, &t0, &nt, &vp, &ln, &z, (int)(0.6f * SR));
      double p0 = peak_db_of(0, (int)(0.6f * SR)), c0 = amp_centroid((int)(t0 * SR), 1440);
      render_notes(idx, 1, &t0, &nt, &va, &ln, &z, (int)(0.6f * SR));
      double p1 = peak_db_of(0, (int)(0.6f * SR)), c1 = amp_centroid((int)(t0 * SR), 1440);
      printf("  %-10s note %d: peak %.1f dBFS at 0.8 | accent %+.1f dB, first 30 ms %4.0f -> %4.0f Hz\n", NAMES[s], nt, pk, p1 - p0, c0, c1);
      CHECK(p1 - p0 >= 5.0, "%s note %d: the accent adds only %.1f dB", NAMES[s], nt, p1 - p0);
      CHECK(c1 >= 1.3 * c0, "%s note %d: the accent is not brighter in the first 30 ms (%.0f -> %.0f Hz)", NAMES[s], nt, c0, c1);
      acc_sum += p1 - p0;
      /* SLIDE: a tied note a fifth up glides without a new attack; the same note not slid strikes again */
      float tt[2] = { 0.05f, 0.05f + 2.0f * step }, vv[2] = { 0.3f, 0.3f }, ll[2] = { 2.0f * step + 0.01f, 2.0f * step };
      int nn[2] = { nt, nt + 7 }, sl[2] = { 0, 1 }, rt[2] = { 0, 0 };
      int at = (int)(tt[1] * SR) & ~31;
      render_notes(idx, 2, tt, nn, vv, ll, sl, (int)(0.8f * SR));
      double js = jump_db(at), ps = peak_db_of(at, at + (int)(0.2f * SR));
      render_notes(idx, 2, tt, nn, vv, ll, rt, (int)(0.8f * SR));
      double jr = jump_db(at);
      CHECK(js < 3.0 && jr > js + 5.0, "%s note %d: a slide jumps %.1f dB, a retrig %.1f dB (want < 3 / a restrike)", NAMES[s], nt, js, jr);
      CHECK(ps > -32.0, "%s note %d: the slid note is audible (%.1f dBFS)", NAMES[s], nt, ps);
    }
    CHECK(acc_sum / 3.0 >= 6.0, "%s: the accent adds %.1f dB on average (want >= 6)", NAMES[s], acc_sum / 3.0);
    (void)pk_sum;
  }
  /* ACID 292: a resonant peak that sweeps down >= 2 octaves within the note (vactrol closing) */
  int idx = find_sound("ACID 292");
  for (int k = 0; k < 2 && idx >= 0; k++) {
    float t0 = 0.0f, v = 0.8f, ln = 0.2f; int nt = k ? 42 : 30, z = 0;
    double f0 = 440.0 * pow(2.0, (nt - 69) / 12.0);
    render_notes(idx, 1, &t0, &nt, &v, &ln, &z, (int)(1.0f * SR));
    double hi = 0;
    for (int ms = 5; ms <= 60; ms += 5) { double f = reso_peak(ms * 48, f0); if (f > hi) hi = f; }
    double lo = reso_peak(300 * 48, f0);
    printf("  ACID 292 note %d: the resonant peak %.0f Hz (first 60 ms) -> %.0f Hz at 300 ms: %.1f octaves\n", nt, hi, lo, log2(hi / lo));
    CHECK(hi >= 1500.0 && hi / lo >= 4.0, "ACID 292 note %d: the peak sweeps %.0f -> %.0f Hz (want >= 1.5 kHz, >= 2 octaves)", nt, hi, lo);
  }
}

/* rp_lpg.c: LOWPASS keeps its flat level law up to RESO 0.6 (every sound before the acid ones), and follows the light
   above it (the acid range): a soft strike is quieter than a hard one */
static double lpg_peak(int mode, float reso, float strike, float f)
{
  rp_lpg_init(SR); rp_lpg_reset(0);
  float buf[32], pk = 0.0f, ph = 0.0f;
  for (int c = 0; c < (int)(0.4f * SR / 32.0f); c++) {
    for (int i = 0; i < 32; i++) { buf[i] = 0.5f * (2.0f * ph - 1.0f); ph += f / SR; if (ph >= 1.0f) ph -= 1.0f; }
    rp_lpg_in in = { mode, 0.0f, c == 0 ? strike : 0.0f, 0.6f, reso };
    rp_lpg_render(0, &in, buf, 32);
    for (int i = 0; i < 32; i++) if (fabsf(buf[i]) > pk) pk = fabsf(buf[i]);
  }
  return dB(pk);
}

static void test_lpg_acid_law(void)
{
  double a = lpg_peak(0, 0.5f, 0.25f, 92.5f), b = lpg_peak(0, 0.5f, 0.6f, 92.5f);
  double c = lpg_peak(0, 0.9f, 0.25f, 92.5f), d = lpg_peak(0, 0.9f, 0.6f, 92.5f);
  printf("  LOWPASS strike 0.25 -> 0.6: RESO 0.5 %+.1f dB, RESO 0.9 %+.1f dB\n", b - a, d - c);
  CHECK(fabs(b - a) < 1.5, "LOWPASS at RESO 0.5 stays a pure filter: strike 0.25 -> 0.6 moves the peak %.1f dB", b - a);
  CHECK(d - c >= 6.0, "LOWPASS at RESO 0.9 follows the light: strike 0.25 -> 0.6 moves the peak %.1f dB", d - c);
  double e = lpg_peak(0, 0.70f, 0.25f, 92.5f), f = lpg_peak(0, 0.70f, 0.6f, 92.5f);
  CHECK(fabs(f - e) < 1.5, "LOWPASS at RESO 0.70 (MOTM ACID, the reference: loudness does not follow the gate): %.1f dB", f - e);
}

/* ---- 7. MOTM ACID and A04 "MOTM" (notes/acid-tuning.md) --------------------------------------------------------- */
static void test_motm(void)
{
  boot();
  CHECK(!strcmp(rp_factory_sound_name(22), "MOTM ACID"), "sound 22 is MOTM ACID (ids are permanent)");
  rp_sound m; rp_factory_sound(22, &m);
  CHECK(rp_param_choice(RP_LPG_MODE, m.p[RP_LPG_MODE]) == 0 && fabsf(m.p[RP_LPG_RESO] - 0.70f) < 1e-6f && m.p[RP_SERIES] == 1.0f &&
        m.p[RP_FOLD] == 0.0f && m.p[RP_LPG_LEVEL] > 0.01f && m.p[RP_LPG_LEVEL] < 0.04f,
        "MOTM ACID: LOWPASS, RESO 0.70, SERIES on, no folder, a small GATE LEVEL floor (%.3f)", m.p[RP_LPG_LEVEL]);
  CHECK(rp_param_choice(RP_ENV_MODE, m.p[RP_ENV_MODE]) == 1 && m.p[RP_ENV_DEC] == 0.0f && fabsf(m.p[RP_LPG_DECAY] - 0.66f) < 1e-6f,
        "MOTM ACID: a bare gate (SUSTAINED, E.DECAY 0: no strike), DECAY 0.66 (notes/acid-tuning.md s. 9)");
  CHECK(fabsf(rp_map_fine_st(m.p[RP_FINE]) + 0.25f) < 0.02f, "MOTM ACID: 25 cents flat (FINE %.3f st)", rp_map_fine_st(m.p[RP_FINE]));
  int amt = m.mtx_amt[RP_SRC_ENV][RP_DST_LPG];
  CHECK(((m.mtx_on[RP_SRC_ENV] >> RP_DST_LPG) & 1) && amt >= 20 && amt <= 45, "MOTM ACID: the sweep knob ENV -> LPG sits mid-way (%d)", amt);
  /* the fundamental 4..5 dB above a 1/k saw: slider 1 against slider 2 through the audio taper L (0.2 + 0.8 L) */
  double t1 = 1.0 * (0.2 + 0.8 * 1.0), t2 = m.p[RP_H2] * (0.2 + 0.8 * m.p[RP_H2]);
  CHECK(20 * log10(t1 / t2) - 20 * log10(2.0) >= 3.5 && 20 * log10(t1 / t2) - 20 * log10(2.0) <= 5.5,
        "MOTM ACID: H1 %.1f dB over H2, a saw's 6.0 + 4..5", 20 * log10(t1 / t2));
  for (int i = 0; i < 22; i++) { rp_sound o; rp_factory_sound(i, &o); CHECK(o.p[RP_SERIES] == 0.0f, "sound %d: SERIES off (unchanged)", i); }

  const rp_pattern *p = &RP.pat[3];
  CHECK(p->used && !strcmp(p->name, "MOTM") && p->length == 16 && fabsf(p->bpm - 95.9f) < 0.01f, "A04 MOTM: used, 16 steps, 95.9 bpm");
  CHECK(!strcmp(p->sound[0].name, "MOTM ACID"), "A04: T1 MOTM ACID");
  for (int r = 0; r < RP.song_len; r++) CHECK(RP.song[r].pattern != 3, "the song does not play A04 (row %d)", r + 1);
  static const int GATE[16] = { 1, 0, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 0 };            /* the reference's gate */
  static const int PITCH[8] = { 30, 48, 30, 42, 36, 42, 42, 27 };                              /* and its pitch loop */
  const rp_track_seq *s = &p->seq[0];
  int lane = -1; for (int k = 0; k < RP_LOCK_LANES; k++) if (s->lock_param[k] == RP_TUNE) lane = k;
  CHECK(lane >= 0, "A04 T1: a TUNE lane");
  int gate_ok = 1, pitch_ok = 1, note = -1; float held = 0;
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 16; i++) {
    const rp_step *x = &s->step[i];
    int on = (x->flags & RP_ST_TRIG) != 0;
    if (on) { note = x->note; held = (float)x->len / 4.0f; }
    int gate = on || held > 0.0f; held -= 1.0f;
    if (pass && gate != GATE[i]) gate_ok = 0;
    if (!on && !(x->flags & RP_ST_LOCK)) pitch_ok = 0;                      /* every step moves the pitch */
    if (lane >= 0 && pass) {
      int lv = s->lock_val[lane][i];
      float st = lv ? rp_map_tune_st((float)(lv - 1) / 254.0f) : 0.0f;
      if (!lv || note < 0 || (int)lrintf((float)note + st) != PITCH[i & 7]) pitch_ok = 0;
    }
  }
  CHECK(gate_ok, "A04 T1: trigs and lengths give the gate 1010110111010110");
  CHECK(pitch_ok, "A04 T1: note + TUNE lock on every step = F#1 C3 F#1 F#2 C2 F#2 F#2 D#1");
  for (int t = 1; t < RP_TRACKS; t++) for (int i = 0; i < 16; i++)
    if (p->seq[t].step[i].flags & RP_ST_TRIG) CHECK(p->seq[t].step[i].cond == RP_C_FILL, "A04 t%d s%d: drums only on FILL", t + 1, i + 1);

  /* it plays at its own tempo: no NaN, a level, and the drone never gaps for long */
  mixres mr; tempo_pp = 1;
  play(3, -1, 1.0f + 4.0f * 4.0f * 60.0f / 95.9f, &mr);
  double rms = dB(sqrt(mr.e));
  printf("  A04 mix: RMS %.1f dBFS, peak before the clipper %.1f dBFS, quietest 250 ms %.1f dBFS\n", rms, dB(mr.pre_peak), win_min);
  CHECK(!mr.bad && seen_pat[3], "A04: plays, no NaN");
  CHECK(rms >= -24.0 && rms <= -14.0 && dB(mr.pre_peak) < -1.0, "A04: RMS %.1f dBFS (-24 .. -14), peak %.1f (< -1)", rms, dB(mr.pre_peak));
  CHECK(win_min > -40.0, "A04: a gap (%.1f dBFS over 250 ms)", win_min);
  tempo_pp = 0;
}

/* A04 in the dark, through the whole voice: the sweep knob at 7 (the middle of the dark passage), T1 alone. The reference's dark passage (notes/acid-tuning.md
   s. 9, notes/reference-analysis.md): rests close 20 .. 35 dB, -20 dB in ~57 ms; the gates swell ~9.5 dB after the first
   10 ms (the cell's own turn-on: a bare gate does not strike). Measured as tools/render's dark metrics: an 11 ms RMS. */
#define DK_N ((long)(10.5 * SR))
static float dk[DK_N];
static void dark_knob(void) { RP.pat[3].sound[0].mtx_amt[RP_SRC_ENV][RP_DST_LPG] = 7; }
static double dk_lev(long a) { const int w = 528; double e = 0; for (int i = -w / 2; i < w / 2; i++) e += (double)dk[a + i] * dk[a + i]; return 10 * log10(e / w + 1e-30); }
static int dk_cmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static double dk_median(double *v, int n) { qsort(v, n, sizeof *v, dk_cmp); return n ? (n & 1 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2])) : 0; }
static void test_motm_dark(void)
{
  static const char G[] = "O.O.OH.OHH.O.OH.";
  mixres mr; tempo_pp = 1; cap = dk; cap_n = DK_N; pre_play = dark_knob;
  play(3, 0, 10.5f, &mr);
  cap = 0; pre_play = 0; tempo_pp = 0;
  const double stp = 0.15645 * SR; const long ms = (long)(SR / 1000);
  double dep[64], t20[64], sw[64]; int nr = 0, ns = 0;
  for (int k = 16; k < 60; k++) {
    long T = (long)(k * stp + 0.5); char g = G[k % 16], gp = G[(k + 15) % 16];
    double pre = 0; for (int j = 3; j < 20; j++) pre += dk_lev(T - j * ms); pre /= 17;
    if (g == '.' && gp != '.') {
      double mn = 0, t = 999;
      for (int j = 0; j < (int)(stp / ms); j++) { double d = dk_lev(T + j * ms) - pre; if (d < mn) mn = d; if (d < -20 && t > 998) t = j; }
      dep[nr] = -mn; t20[nr++] = t;
    }
    if (g == 'O' && gp == '.') {
      int len = 1; while (G[(k + len) % 16] == 'H') len++;
      double mx = -999; for (int j = 10; j < (int)(len * stp / ms) - 4; j++) { double d = dk_lev(T + j * ms); if (d > mx) mx = d; }
      sw[ns++] = mx - dk_lev(T + 10 * ms);
    }
  }
  double D = dk_median(dep, nr), T20 = dk_median(t20, nr), S = dk_median(sw, ns);
  printf("  A04 dark (sweep 7): %d rests %.1f dB deep, -20 dB after %.0f ms; %d gates swell %.1f dB after 10 ms\n", nr, D, T20, ns, S);
  CHECK(!mr.bad && D >= 20.0 && D <= 35.0, "A04 dark: rests close %.1f dB (the reference 21.9; 20 .. 35)", D);
  CHECK(T20 >= 45 && T20 <= 75, "A04 dark: -20 dB after %.0f ms (the reference 54; 45 .. 75)", T20);
  CHECK(S >= 7.0 && S <= 12.0, "A04 dark: the gates swell %.1f dB after the first 10 ms (the reference 9.5; 7 .. 12)", S);
}

static void test_acid_pattern(void)
{
  boot();
  const rp_pattern *p = &RP.pat[2];
  CHECK(p->used && !strcmp(p->name, "ACID") && p->length == 16 && fabsf(p->bpm - 126.0f) < 0.01f, "A03 ACID: used, 16 steps, 126 bpm");
  CHECK(!RP.tempo_per_pattern, "tempo per pattern stays off (the project's choice)");
  CHECK(!strcmp(p->sound[0].name, "ACID 292") && !strcmp(p->sound[3].name, "ACID SLOW"), "A03: T1 ACID 292, T4 ACID SLOW");
  for (int r = 0; r < RP.song_len; r++) CHECK(RP.song[r].pattern != 2, "the song does not play A03 (row %d)", r + 1);
  for (int t = 0; t < RP_TRACKS; t++) {
    const rp_track_seq *s = &p->seq[t];
    CHECK(s->length >= 1 && s->length <= RP_STEPS && s->scale <= 6, "A03 track %d length / scale", t + 1);
    for (int i = 0; i < RP_STEPS; i++) {
      const rp_step *x = &s->step[i];
      if (!(x->flags & (RP_ST_TRIG | RP_ST_LOCK))) continue;
      CHECK(x->note <= 127 && x->vel >= 1 && x->vel <= 127 && x->len >= 1 && x->micro >= -23 && x->micro <= 23 && x->retrig <= 8 &&
            x->cond < RP_C_COUNT, "A03 t%d s%d is valid", t + 1, i + 1);
    }
    for (int k = 0; k < RP_LOCK_LANES; k++) {
      int lp = s->lock_param[k];
      CHECK(lp == 0xFF || lp < RP_P_COUNT, "A03 t%d lane %d", t + 1, k);
      for (int j = 0; j < k; j++) CHECK(lp == 0xFF || s->lock_param[j] != lp, "A03 t%d: param %d in two lanes", t + 1, lp);
      for (int i = 0; i < RP_STEPS; i++)
        if (s->lock_val[k][i]) CHECK(lp < RP_P_COUNT && (s->step[i].flags & (RP_ST_TRIG | RP_ST_LOCK)), "A03 t%d s%d: a lock without a trig", t + 1, i + 1);
    }
  }
  /* the acid line, per pass (1:2 and 2:2 are the two passes): slides that tie, accents, rests, mixed lengths, locks */
  const rp_track_seq *s = &p->seq[0];
  for (int pass = 0; pass < 2; pass++) {
    int slides = 0, accents = 0, notes = 0, shortn = 0, tied = 0, last = -1;
    for (int i = 0; i < 16; i++) {
      const rp_step *x = &s->step[i];
      if (!(x->flags & RP_ST_TRIG) || x->cond == RP_C_FILL) continue;
      if (!strcmp(rp_cond_name(x->cond), pass ? "1:2" : "2:2")) continue;
      notes++; accents += !!(x->flags & RP_ST_ACCENT); shortn += x->len <= 3; tied += x->len >= 5;
      if (x->flags & RP_ST_SLIDE) {
        slides++;
        CHECK(last >= 0 && last * 4 + s->step[last].len > i * 4, "A03 pass %d: the slide on step %d ties (the note before still sounds)", pass + 1, i + 1);
      }
      last = i;
    }
    CHECK(slides >= 3 && accents >= 3 && accents <= 5 && 16 - notes >= 2 && 16 - notes <= 3 && shortn >= 3 && tied >= 2,
          "A03 pass %d: %d slides, %d accents, %d rests, %d short / %d tied notes", pass + 1, slides, accents, 16 - notes, shortn, tied);
  }
  int lk[RP_P_COUNT] = { 0 };
  for (int k = 0; k < RP_LOCK_LANES; k++) if (s->lock_param[k] < RP_P_COUNT) for (int i = 0; i < 16; i++) lk[s->lock_param[k]] += !!s->lock_val[k][i];
  CHECK(lk[RP_LPG_DECAY] >= 2 && lk[RP_LPG_RESO] + lk[RP_FOLD] >= 2, "A03: locks on DECAY (%d), RESO (%d), FOLD (%d)", lk[RP_LPG_DECAY], lk[RP_LPG_RESO], lk[RP_FOLD]);
  int fill = 0, ab = 0;
  for (int i = 0; i < 16; i++) {
    fill += s->step[i].cond == RP_C_FILL && s->step[i].retrig > 0;
    ab += (s->step[i].flags & RP_ST_TRIG) && (!strcmp(rp_cond_name(s->step[i].cond), "1:2") || !strcmp(rp_cond_name(s->step[i].cond), "2:2"));
  }
  CHECK(fill >= 1 && ab >= 2, "A03: a FILL roll (%d) and a 1:2 / 2:2 turn (%d)", fill, ab);

  /* rendered at its own tempo through spring, leveller, master: no silence, no clip; A03 with FILL held as well */
  mixres m;
  tempo_pp = 1;
  const float secs = 1.0f + 4.0f * 4.0f * 60.0f / 126.0f;        /* a second to settle + four passes */
  play(2, -1, secs, &m);
  double rms = dB(sqrt(m.e)), pk = dB(m.pre_peak), gr = m.grn ? m.gr / (double)m.grn : 0.0;
  printf("  A03 mix: RMS %.1f dBFS, peak before the clipper %.1f dBFS, mean gain reduction %.1f dB, quietest 250 ms %.1f dBFS\n", rms, pk, gr, win_min);
  CHECK(!m.bad && seen_pat[2], "A03: plays, no NaN");
  CHECK(rms >= -21.0 && rms <= -16.0, "A03: RMS %.1f dBFS outside -21 .. -16", rms);
  CHECK(pk < -1.0, "A03: peak %.1f dBFS before the soft clip (want < -1)", pk);
  CHECK(gr >= 1.0 && gr <= 4.0, "A03: mean gain reduction %.1f dB outside 1 .. 4", gr);
  CHECK(win_min > -40.0, "A03: a gap (%.1f dBFS over 250 ms)", win_min);
  mixres t;
  play(2, 0, secs, &t);
  double r1 = dB(sqrt(t.e));
  play(2, 3, secs, &t);
  double r4 = dB(sqrt(t.e));
  printf("  A03 tracks alone, dry: ACID 292 %.1f dBFS, ACID SLOW %.1f dBFS\n", r1, r4);
  CHECK(r1 > r4 + 2.0, "A03: the acid line (%.1f) leads the answer (%.1f)", r1, r4);
  tempo_pp = 0;
}

/* ---- 8. MOTM FULL (C01 .. D03, song rows 8 .. 26) and its additive 606 kit (sounds 30 .. 35; notes/motm-full.md) -- */
#define K606 30
static const char *const K606_NAMES[6] = { "606 KICK", "606 SNARE", "606 HAT", "606 OPENHAT", "606 CYMBAL", "606 TOM" };

/* the time (ms) from the peak of the 5 ms RMS envelope of mono[a ..) until it stays below -thr dB of it */
static double decay_ms(int a, int n, double thr)
{
  const int w = 240; double pk = -300; int ip = 0, last = 0;
  for (int i = a; i + w < a + n; i += w / 2) {
    double e = 0; for (int j = 0; j < w; j++) e += (double)mono[i + j] * mono[i + j];
    double l = 10 * log10(e / w + 1e-30);
    if (l > pk) { pk = l; ip = i; last = i; }
    if (l > pk - thr) last = i;
  }
  return (last - ip) * 1000.0 / SR;
}
/* power-weighted centroid of the first 50 ms from a, 150 Hz .. 16 kHz (Hann; as tools/render/m606.py voice_metrics) */
static double centroid16(int a)
{
  const int n = 2400; double num = 0, den = 0;
  for (int k = 8; k * SR / n < 16000.0f; k++) {
    double re = 0, im = 0, w = 6.283185307179586 * k / n;
    for (int i = 0; i < n; i++) { double x = mono[a + i] * (0.5 - 0.5 * cos(6.283185307179586 * i / n)); re += x * cos(w * i); im -= x * sin(w * i); }
    double p = re * re + im * im, f = (double)k * SR / n;
    num += f * p; den += p;
  }
  return den > 0 ? num / den : 0.0;
}
/* the fundamental from the zero crossings in mono[a .. b) (rising ones, mean period), after two one-pole low passes
   at 400 Hz that take the strike's FM click away (run from 20 ms before a, so they have settled) */
static double zc_hz(int a, int b)
{
  int first = -1, last = -1, n = 0; double y1 = 0, y2 = 0, prev = 0, k = 1.0 - exp(-6.283185307179586 * 400.0 / SR);
  for (int i = a - (int)(0.02f * SR); i < b; i++) {
    y1 += k * ((i >= 0 ? mono[i] : 0.0f) - y1); y2 += k * (y1 - y2);
    if (i > a && prev < 0.0 && y2 >= 0.0) { if (first < 0) first = i; last = i; n++; }
    prev = y2;
  }
  return n >= 2 ? (n - 1) * SR / (double)(last - first) : 0.0;
}
static int onset(void) { for (int i = 0; i < (int)(1.5f * SR); i++) if (fabsf(mono[i]) > 0.01f) return i; return 0; }

static void test_606_sounds(void)
{
  boot();
  uint32_t h = 2166136261u;
  appended_ok = 1;
  for (int i = 23; i < 30; i++) { rp_sound o; rp_factory_sound(i, &o); h = fnv_snd(&o, h); }
  CHECK(h == 0x0fe5ade9u, "sounds 23-29 changed (hash %08x)", h);
  h = 2166136261u; for (int i = 16; i < 23; i++) h = fnv_pat(&RP.pat[i], h);
  CHECK(appended_ok, "sounds 23-29 / B01-B07: an appended parameter is not at its default");
  CHECK(h == 0xa5f4f1a8u, "B01-B07 changed (hash %08x)", h);
  h = 2166136261u; for (int r = 0; r < LAN_ROWS; r++) h = fnv(&RP.song[r], sizeof RP.song[r], h);
  CHECK(h == 0x410dcee2u, "song rows 1-7 changed (hash %08x)", h);
  CHECK(rp_factory_sound_count() >= K606 + 6, "%d factory sounds, want %d", rp_factory_sound_count(), K606 + 6);
  for (int i = 0; i < 6; i++) CHECK(!strcmp(rp_factory_sound_name(K606 + i), K606_NAMES[i]), "sound %d is '%s', want '%s'", K606 + i, rp_factory_sound_name(K606 + i), K606_NAMES[i]);
  /* no samples: the harmonic oscillator (+ the NOISE source on snare, hats and cymbal) through the vactrol in GATE mode
     (COMBO on the snare), LPG VEL 1; kick and tom fall by the FG (FG > PITCH), the snare's noise is an FG burst */
  for (int i = 0; i < 6; i++) {
    rp_sound o; rp_factory_sound(K606 + i, &o);
    int md = rp_param_choice(RP_LPG_MODE, o.p[RP_LPG_MODE]);
    CHECK((md == 2 || (i == 1 && md == 1)) && o.p[RP_LPG_VEL] == 1.0f, "%s: GATE mode (COMBO on the snare), LPG VEL 1", K606_NAMES[i]);
    if (i == 0 || i == 5) CHECK(o.p[RP_NOISE] == 0.0f && rp_map_fg_pitch_st(o.p[RP_FG_PITCH]) > 10.0f && !(o.mtx_on[RP_SRC_ENV] >> RP_DST_PITCH & 1),
                                "%s: a sine pulled by FG > PITCH (%.1f st), no noise", K606_NAMES[i], rp_map_fg_pitch_st(o.p[RP_FG_PITCH]));
    if (i == 1) CHECK(o.p[RP_NOISE] > 0.5f && o.p[RP_FG_NOISE] > 0.3f && rp_param_choice(RP_NOISE_COLOR, o.p[RP_NOISE_COLOR]) == 1, "606 SNARE: an FG-shaped FLAT noise burst");
    if (i == 2 || i == 4) CHECK(o.p[RP_NOISE] > 0.5f && rp_param_choice(RP_NOISE_COLOR, o.p[RP_NOISE_COLOR]) == 2 && o.p[RP_SERIES] == 1.0f,
                                "%s: the additive metal (SERIES) with HIGH noise as the sizzle", K606_NAMES[i]);
  }

  /* each voice alone, one hit at its note in the chain, velocity 1: level, length, and the character measured in the
     reference (notes/motm-full.md s. 2, notes/noise-fg.md): kick 226 -> 47 Hz; snare centroid 3.8 kHz, -20 dB in
     ~125 ms; hat 5.8 kHz, -20 dB in ~40 ms; open hat 5.8 kHz, ~130 ms; cymbal 5.8 kHz */
  static const int NOTE[6] = { 30, 55, 66, 66, 54, 42 };
  static const float PK[6][2] = { { -8, -2 }, { -10, -4 }, { -8, -2 }, { -11, -4 }, { -13, -7 }, { -11, -5 } };
  static const float D20[6][2] = { { 60, 160 }, { 100, 230 }, { 20, 70 }, { 80, 200 }, { 60, 180 }, { 40, 130 } };
  static const float CEN[6][2] = { { 0, 1e9f }, { 3000, 4700 }, { 4800, 7000 }, { 4500, 6500 }, { 4800, 7000 }, { 0, 1e9f } };
  for (int i = 0; i < 6; i++) {
    float t = 0.02f, v = 1.0f, l = 0.05f; int nt = NOTE[i], sl = 0;
    render_notes(K606 + i, 1, &t, &nt, &v, &l, &sl, (int)(0.7f * SR));
    int a = onset();
    double pk = peak_db_of(0, (int)(0.7f * SR)), d20 = decay_ms(a, (int)(0.6f * SR), 20.0), cen = centroid16(a);
    printf("  %-11s peak %6.1f dBFS, -20 dB after %5.0f ms, centroid %5.0f Hz", K606_NAMES[i], pk, d20, cen);
    CHECK(pk >= PK[i][0] && pk <= PK[i][1], "%s: peak %.1f dBFS outside %.0f .. %.0f", K606_NAMES[i], pk, PK[i][0], PK[i][1]);
    CHECK(d20 >= D20[i][0] && d20 <= D20[i][1], "%s: -20 dB after %.0f ms, want %.0f .. %.0f", K606_NAMES[i], d20, D20[i][0], D20[i][1]);
    CHECK(cen >= CEN[i][0] && cen <= CEN[i][1], "%s: centroid %.0f Hz, want %.0f .. %.0f", K606_NAMES[i], cen, CEN[i][0], CEN[i][1]);
    if (i == 0 || i == 5) {
      double f0 = zc_hz(a + (int)(0.004f * SR), a + (int)(0.016f * SR)), f1 = zc_hz(a + (int)(0.1f * SR), a + (int)(0.18f * SR));
      printf(", pitch %.0f Hz -> %.0f Hz", f0, f1);
      if (i == 0) CHECK(f0 >= 180.0 && f0 <= 240.0 && f1 >= 40.0 && f1 <= 60.0, "606 KICK: pitch %.0f -> %.0f Hz, 4 .. 16 ms -> 100 .. 180 ms (want ~210 -> ~50)", f0, f1);
      else CHECK(f0 > 1.5 * f1 && f1 >= 70.0, "606 TOM: pitch %.0f -> %.0f Hz (a falling tom)", f0, f1);
    }
    printf("\n");
  }
}

/* what the reference's drum machine plays in bar b (0 = the synth's first bar, 62.27 s), per track (2 .. 6) */
static int mf_expect(int t, int b)
{
  int m = 0;
  if (t == 1) {                                                           /* kick */
    if (b == 24) m = 1 << 8 | 1 << 11 | 1 << 12;
    else if (b >= 25 && b <= 57) m = 1 << 0 | 1 << 4 | 1 << 8 | 1 << 11 | 1 << 12;
    else if (b >= 58 && b <= 62) m = 1 << 0 | 1 << 4 | 1 << 8 | 1 << 12;
    else if (b == 63) m = 1 << 0 | 1 << 4;
  } else if (t == 2) {                                                    /* snare */
    if (b == 39) m = 1 << 12; else if (b >= 40 && b <= 57) m = 1 << 4 | 1 << 12;
  } else if (t == 3) {                                                    /* closed hat: the off-beat 8ths */
    if (b == 24) m = 1 << 10 | 1 << 14; else if (b >= 25 && b <= 57) m = 1 << 2 | 1 << 6 | 1 << 10 | 1 << 14;
  } else if (t == 4) {                                                    /* open hat: the pickup, then the ticks */
    if (b == 45) m = 1 << 13 | 1 << 15; else if (b >= 46 && b <= 57) m = 1 << 1 | 1 << 7 | 1 << 9 | 1 << 15;
  } else if (t == 5) {                                                    /* cymbal */
    if (b >= 46 && b <= 57) m = 1 << 3 | 1 << 5 | 1 << 11 | 1 << 13;
  }
  return m;
}

static void test_mf_data(void)
{
  boot();
  int drum_ok = 1, bad_bar = -1, bad_t = -1, vmin[74], vmed = 0;
  for (int i = 0; i < MF_ROWS; i++) {
    const rp_pattern *p = &RP.pat[MF_FIRST + i];
    char nm[8]; snprintf(nm, sizeof nm, "MF %02d", i + 1);
    CHECK(p->used && !strcmp(p->name, nm) && fabsf(p->bpm - 95.9f) < 0.01f && p->length == (i < MF_ROWS - 1 ? 64 : 32) && !p->per_track && p->scale == 4,
          "%c%02d: used, '%s', 95.9 bpm, %d steps ('%s', %d)", 'A' + (MF_FIRST + i) / 16, (MF_FIRST + i) % 16 + 1, nm, i < MF_ROWS - 1 ? 64 : 32, p->name, p->length);
    CHECK(!strcmp(p->sound[0].name, "MOTM ACID") && p->sound[0].p[RP_LPG_VEL] == 1.0f && (p->sound[0].mtx_on[RP_SRC_ENV] >> RP_DST_LPG & 1) &&
          p->sound[0].mtx_amt[RP_SRC_ENV][RP_DST_LPG] == 72, "MF %02d: T1 MOTM ACID, the sweep on the velocity (LPG VEL 1, ENV -> LPG 72)", i + 1);
    for (int t = 1; t < 6; t++) CHECK(!strcmp(p->sound[t].name, K606_NAMES[t - 1]), "MF %02d: T%d %s", i + 1, t + 1, K606_NAMES[t - 1]);
    for (int t = 6; t < RP_TRACKS; t++) CHECK(p->sound[t].p[RP_LEVEL] == 0.0f, "MF %02d: T%d silent", i + 1, t + 1);
    for (int t = 0; t < RP_TRACKS; t++) {
      const rp_track_seq *s = &p->seq[t];
      for (int st = 0; st < RP_STEPS; st++) {
        const rp_step *x = &s->step[st];
        if (!(x->flags & (RP_ST_TRIG | RP_ST_LOCK))) continue;
        CHECK(st < p->length && x->note <= 127 && x->vel >= 1 && x->vel <= 127 && x->len >= 1 && !x->micro && x->cond == RP_C_NONE,
              "MF %02d t%d s%d: a valid step, no condition (the drums are not behind FILL any more)", i + 1, t + 1, st + 1);
      }
      for (int k = 0; k < RP_LOCK_LANES; k++) {
        int lp = s->lock_param[k];
        CHECK(lp == 0xFF || (t == 0 && lp == RP_TUNE), "MF %02d t%d lane %d: param %d", i + 1, t + 1, k, lp);
        for (int st = 0; st < RP_STEPS; st++) if (s->lock_val[k][st]) CHECK(s->step[st].flags & (RP_ST_TRIG | RP_ST_LOCK), "MF %02d t%d s%d: a lock without a trig", i + 1, t + 1, st + 1);
      }
    }
    for (int bb = 0; bb < p->length / 16; bb++) {
      int b = 4 * i + bb, lo = 127;
      for (int t = 1; t < 6; t++) {
        int m = 0;
        for (int st = 0; st < 16; st++) if (p->seq[t].step[16 * bb + st].flags & RP_ST_TRIG) m |= 1 << st;
        if (m != mf_expect(t, b) && drum_ok) { drum_ok = 0; bad_bar = b; bad_t = t; }
      }
      for (int st = 0; st < 16; st++) { const rp_step *x = &p->seq[0].step[16 * bb + st]; if (x->flags & RP_ST_TRIG && x->vel < lo) lo = x->vel; }
      vmin[b] = lo;
    }
  }
  CHECK(drum_ok, "the drums play the reference's pattern bar by bar (first difference: bar %d, track %d)", bad_bar, bad_t + 1);
  /* the hand sweep is in the velocities: the dark passage (bars 65 .. 67, 225 .. 232 s) far below the bright bars 48 / 49 */
  for (int b = 46; b < 50; b++) if (vmin[b] > vmed) vmed = vmin[b];
  CHECK(vmin[65] < 40 && vmin[66] < 40 && vmed > 70, "MOTM FULL: the sweep in the velocities (dark bars %d %d, bright %d)", vmin[65], vmin[66], vmed);
}

static void mf_start(void) { rp_send(RP_CMD_SONG_ROW, 0, LAN_ROWS, 0, 0.0f); }   /* row 8 selected while stopped, then PLAY */
static void test_mf_mix(void)
{
  double len = 0;
  for (int i = 0; i < MF_ROWS; i++) len += RP.pat[MF_FIRST + i].length * 0.25 * 60.0 / 95.9;
  mixres m;
  song_on = 1; tempo_pp = 1; pre_play = mf_start;
  play(0, -1, (float)len + 4.0f, &m);
  song_on = 0; tempo_pp = 0; pre_play = 0;
  double rms = dB(sqrt(m.e)), pk = dB(m.pre_peak), secs = (double)played / SR;
  /* per section (bars, 2.503 s each): the bass alone (5 .. 16) and the drums at their fullest (46 .. 57) */
  double ea = 0, eb = 0; int na = 0, nb = 0, run = 0, gap = 0, pats = 0;
  for (int i = 0; i < win_n; i++) {
    double tb = i * 0.25 / (16 * 0.15645);
    if (tb >= 5 && tb < 17) { ea += pow(10.0, win_db[i] / 10.0); na++; }
    if (tb >= 46 && tb < 58) { eb += pow(10.0, win_db[i] / 10.0); nb++; }
    if (win_play[i] && win_db[i] < -40.0f) { if (++run > gap) gap = run; } else run = 0;
  }
  for (int i = 0; i < MF_ROWS; i++) pats += seen_pat[MF_FIRST + i];
  double ra = 10 * log10(ea / (na ? na : 1)), rb = 10 * log10(eb / (nb ? nb : 1)), tail = -200.0;
  for (int i = 0; i < win_n; i++) if (i * 0.25 >= secs + 3.0 && win_db[i] > tail) tail = win_db[i];
  printf("  MOTM FULL: %.1f s (want %.1f), RMS %.1f dBFS, bass alone %.1f, drums at their fullest %.1f, peak before the clipper %.1f dBFS,\n"
         "    longest stretch under -40 dBFS %.2f s, after the stop %.1f dBFS, %d of %d patterns heard\n", secs, len, rms, ra, rb, pk, gap * 0.25, tail, pats, MF_ROWS);
  CHECK(!m.bad, "MOTM FULL: %d NaN samples", m.bad);
  CHECK(pats == MF_ROWS && !seen_pat[LAN_FIRST], "MOTM FULL: played C01 .. D03 (%d) and nothing of LANTERN", pats);
  CHECK(fabs(secs - len) < 0.5, "MOTM FULL: stopped after %.1f s, want %.1f s (its END)", secs, len);
  CHECK(pk < -1.0, "MOTM FULL: peak %.1f dBFS before the soft clip (want < -1)", pk);
  CHECK(rms >= -23.0 && rms <= -16.0, "MOTM FULL: RMS %.1f dBFS outside -23 .. -16", rms);
  CHECK(rb >= -21.0 && rb <= -16.0 && rb - ra >= 0.3 && rb - ra <= 4.0, "MOTM FULL: drums %.1f dBFS, %.1f dB over the bass alone (0.3 .. 4)", rb, rb - ra);
  CHECK(gap * 0.25 <= 2.0, "MOTM FULL: %.2f s under -40 dBFS (a gap)", gap * 0.25);
  CHECK(tail < -70.0, "MOTM FULL: %.1f dBFS 3 s after its END (a stuck note?)", tail);
}

int main(void)
{
  test_tables();
  test_sounds();
  test_velocity();
  test_demo_data();
  test_demo_mix();
  test_song_data();
  boot();                                             /* rp_factory_load() through rp_core_init(): the song table */
  test_song_mix();
  test_lpg_acid_law();
  test_acid_sounds();
  test_acid_pattern();
  test_motm(); test_motm_dark();
  test_606_sounds(); test_mf_data(); test_mf_mix();
  if (fails) { printf("FAIL: %d of %d checks\n", fails, checks); return 1; }
  printf("PASS (%d checks)\n", checks);
  return 0;
}
