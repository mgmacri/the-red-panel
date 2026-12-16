/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – native regression tests of the factory content (rp_factory.c) through the REAL voice, oscillator,
 * gate, sequencer and effects: every sound sounds, at a sane level, without DC or clipping; the tables are valid;
 * the demo is a real groove (enough tracks, valid conditions and locks, the A:B indices really are 1:2 / 2:2) and its
 * rendered mix sits in the level windows of notes/sound-qa.md; the plucks answer velocity (level and brightness); the
 * breakdown A02 and the factory song are valid, and the rendered song plays through both patterns without a gap or a clip.
 *   sh tests/native/run.sh tests/native/test_factory.c firmware/red-panel/rp_factory.c firmware/red-panel/rp_params.c firmware/red-panel/rp_core.c firmware/red-panel/rp_voice.c firmware/red-panel/rp_mod.c firmware/red-panel/rp_keys.c firmware/red-panel/rp_osc.c firmware/red-panel/rp_lpg.c firmware/red-panel/rp_seq.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_spring.c firmware/red-panel/rp_comp.c firmware/red-panel/rp_fx_params.c
 * The measurement tools behind the numbers: tools/render/ (render.c + analyse.py).
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "rp.h"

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
    CHECK(rms >= -32.0, "%s: loudest 200 ms only %.1f dBFS RMS (silent?)", nm, rms);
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
  /* the song: valid rows on used patterns, both demos in it, an end; song mode itself stays OFF (PLAY loops A01) */
  CHECK(!RP.song_mode, "song mode is off by default");
  CHECK(RP.song_len >= 2 && RP.song_len <= RP_SONG_ROWS, "song: %d rows", RP.song_len);
  int has[2] = { 0, 0 }, end = 0;
  for (int r = 0; r < RP.song_len; r++) {
    const rp_song_row *w = &RP.song[r];
    CHECK(w->pattern < RP_PATTERNS && RP.pat[w->pattern].used, "song row %d: pattern %d is not a used pattern", r + 1, w->pattern);
    CHECK(w->repeats >= 1 && w->repeats <= 64, "song row %d: %d repeats", r + 1, w->repeats);
    if (w->pattern < 2) has[w->pattern] = 1;
    end |= (w->flags & 1) || r == RP.song_len - 1;
  }
  CHECK(has[0] && has[1] && end, "the song plays A01 and A02 and ends");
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
static int seen_pat[RP_PATTERNS];                     /* play(): the patterns heard */
static double win_min;                                /* play(): the quietest 250 ms while the sequencer ran (dBFS) */
static long played;                                   /* play(): frames until the sequencer stopped */

static void play(int pattern, int solo, float seconds, mixres *m)
{
  boot();
  RP.song_mode = (uint8_t)song_on;
  memset(seen_pat, 0, sizeof seen_pat); win_min = 0.0; played = 0;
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
          if (pos + p + done + k >= skip) m->e_skip += e;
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

/* ---- 5. the factory song, rendered: through both patterns, no gap, no clip, and it stops at its END -------------- */
static void test_song_mix(void)
{
  float pass = 4.0f * 60.0f / 108.0f * 2.0f, len = 0.0f;
  for (int r = 0; r < RP.song_len; r++) len += pass * (float)RP.song[r].repeats;
  mixres m;
  song_on = 1;
  play(0, -1, len + 3.0f, &m);
  song_on = 0;
  double rms = dB(sqrt(m.e)), pk = dB(m.pre_peak), secs = (double)played / SR;
  printf("  song: %.1f s (%d rows), RMS %.1f dBFS, peak before the clipper %.1f dBFS, quietest 250 ms %.1f dBFS\n",
         secs, RP.song_len, rms, pk, win_min);
  CHECK(!m.bad, "song: %d NaN samples", m.bad);
  CHECK(seen_pat[0] && seen_pat[1], "song: played A01 %d, A02 %d", seen_pat[0], seen_pat[1]);
  CHECK(fabs(secs - len) < 0.5, "song: stopped after %.1f s, want %.1f s (its END)", secs, len);
  CHECK(win_min > -40.0, "song: a gap (%.1f dBFS over 250 ms)", win_min);
  CHECK(pk < -1.0, "song: peak %.1f dBFS before the soft clip (want < -1)", pk);
  CHECK(rms >= -23.0 && rms <= -16.0, "song: RMS %.1f dBFS outside -23 .. -16", rms);
}

int main(void)
{
  test_tables();
  test_sounds();
  test_velocity();
  test_demo_data();
  test_demo_mix();
  boot();                                             /* rp_factory_load() through rp_core_init(): the song table */
  test_song_mix();
  if (fails) { printf("FAIL: %d of %d checks\n", fails, checks); return 1; }
  printf("PASS (%d checks)\n", checks);
  return 0;
}
