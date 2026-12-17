/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tools/render/m606.c: the offline renderer (render.c) + the MOTM FULL / 606 kit work (notes/motm-full.md).
 *
 * The factory is rp_factory.c as it is (the 606 kit = sounds 23 .. 28, MOTM FULL = C01 .. D03, song rows 1 .. 19).
 * (Before the integration this file laid the kit and the chain over the factory from a header of its own; the recipes
 * and the per-bar data now live only in rp_factory.c – tools/render/m606.py gen rewrites its MF-DATA block.)
 *
 *   m606 <anything render.c takes>                  as build/render/render (sound, demo, notes, fmt, list)
 *   m606 chain <seconds> <prefix> [row] [start_s]   the song from `row` (default: the MOTM FULL start row) with SONG mode
 *        and BPM/PAT on, exactly as a player would start it: <prefix>.mix.f32 / .pre.f32 (stereo, after / before the soft
 *        clip), .dry.f32 (the voices, before the effects), .gr.f32 (leveller GR per chunk);
 *        SOLOS="1,62" adds one dry pass per track mask: <prefix>.solo<mask>.f32 (1 = the bass, 62 = the drums …)
 *        FX="i:v,…" as render.c. start_s skips that many seconds of output (the clock still runs from the row's start).
 *   m606 info                                       the chain: start row, patterns, rows, sounds
 */
#include "rp_factory.c"

#define main render_main
#include "render.c"
#undef main

static int start_row(void)
{
  for (int r = 0; r < RP.song_len; r++) if (!strncmp(RP.pat[RP.song[r].pattern].name, "MF ", 3)) return r;
  return 0;
}

static void chain_pass(float seconds, float skip, int row, int solo, FILE *mix, FILE *pre, FILE *gr, FILE *dry)
{
  boot();
  RP.solo = (uint8_t)solo;
  for (const char *f = getenv("FX"); f && *f;) {
    char *e; long i = strtol(f, &e, 10); if (*e != ':') break;
    float v = strtof(e + 1, &e); if (i >= 0 && i < RP_FX_COUNT) RP.fx[i] = v;
    f = *e == ',' ? e + 1 : e; if (!*e) break;
  }
  RP.song_mode = 1; RP.tempo_per_pattern = 1;         /* SEQ > SONG > F1 SONG; BPM/PAT is on in the factory already */
  if (row < 0) row = start_row();
  rp_send(RP_CMD_SONG_ROW, 0, row, 0, 0.0f);          /* select the row while stopped, then PLAY */
  rp_send(RP_CMD_PLAY, 0, 0, 0, 0.0f);
  long total = (long)((seconds + skip) * SR), pos = 0, from = (long)(skip * SR);
  float master = 0.0f, k_smooth = expf(-1.0f / (0.02f * SR));
  while (pos < total) {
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
        long at = pos + p + done;
        int w = at >= from;
        if (dry && w) for (int k = 0; k < n; k++) { float lr[2] = { cl[k], cr[k] }; fwrite(lr, 4, 2, dry); }
        if (mix) {
          rp_spring_process(cs, cl, cr, n);
          rp_comp_process(cl, cr, n);
          float mm = RP.fx[RP_FX_MASTER]; float tgt = mm * mm;
          for (int k = 0; k < n; k++) {
            master = tgt + (master - tgt) * k_smooth;
            float l = cl[k] * master, r = cr[k] * master;
            float a[2] = { l, r }, b[2] = { soft_clip(l), soft_clip(r) };
            if (w) { fwrite(a, 4, 2, pre); fwrite(b, 4, 2, mix); }
          }
          float g = rp_comp_gr_db(); if (w) fwrite(&g, 4, 1, gr);
        }
        done += n;
      }
      p += span;
    }
    pos += frames;
  }
}

static int do_chain(int argc, char **argv)
{
  if (argc < 4) { fprintf(stderr, "m606 chain <seconds> <prefix> [row] [skip_s]\n"); return 2; }
  float secs = (float)atof(argv[2]); const char *px = argv[3];
  int row = argc > 4 ? atoi(argv[4]) : -1; float skip = argc > 5 ? (float)atof(argv[5]) : 0.0f;
  FILE *mix = fo(px, ".mix.f32"), *pre = fo(px, ".pre.f32"), *gr = fo(px, ".gr.f32"), *dry = fo(px, ".dry.f32");
  chain_pass(secs, skip, row, 0, mix, pre, gr, dry);
  fclose(mix); fclose(pre); fclose(gr); fclose(dry);
  for (const char *s = getenv("SOLOS"); s && *s;) {
    char *e; long m = strtol(s, &e, 10);
    char suf[32]; snprintf(suf, sizeof suf, ".solo%ld.f32", m);
    FILE *f = fo(px, suf); chain_pass(secs, skip, row, (int)m, 0, 0, 0, f); fclose(f);
    if (*e != ',') break; s = e + 1;
  }
  return 0;
}

static int do_info(void)
{
  boot();
  int r0 = start_row();
  printf("sounds %d; song_len %d; MOTM FULL start row %d (shown as row %d)\n", rp_factory_sound_count(), RP.song_len, r0, r0 + 1);
  for (int r = r0; r < RP.song_len; r++) {
    const rp_pattern *p = &RP.pat[RP.song[r].pattern];
    printf("  row %2d: pattern %c%02d \"%s\" x%d len %d bpm %.1f mutes %02x%s\n", r + 1, 'A' + RP.song[r].pattern / 16,
           RP.song[r].pattern % 16 + 1, p->name, RP.song[r].repeats, p->length, p->bpm, RP.song[r].mutes, RP.song[r].flags & 1 ? " END" : "");
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1 && !strcmp(argv[1], "chain")) return do_chain(argc, argv);
  if (argc > 1 && !strcmp(argv[1], "info")) return do_info();
  return render_main(argc, argv);
}
