/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tools/factory/rp_ops.c: writes the ops listing (grammar in rp_ops.h) from the firmware's structures.
 * Host tools only. Used by rpfac (export: a store folder -> ops) and by the one-off extractor (extract.c). */
#include <string.h>
#include "rp_ops.h"

static unsigned hx(float v) { unsigned u; memcpy(&u, &v, 4); return u; }

void ops_sound(FILE *f, const rp_sound *s)
{
  for (int i = 0; i < RP_P_COUNT; i++) fprintf(f, "p %d %08x\n", i, hx(s->p[i]));
  for (int a = 0; a < RP_SRC_COUNT; a++)
    for (int d = 0; d < RP_DST_COUNT; d++) fprintf(f, "m %d %d %d %d\n", a, d, s->mtx_amt[a][d], (s->mtx_on[a] >> d) & 1);
  fprintf(f, "pv %d %d %d %d\n", s->preset_v[0], s->preset_v[1], s->preset_v[2], s->preset_v[3]);
}

static void ops_pattern(FILE *f, int i)
{
  const rp_pattern *p = &RP.pat[i];
  char nm[sizeof p->name + 1]; memcpy(nm, p->name, sizeof p->name); nm[sizeof p->name] = 0;
  fprintf(f, "pat %d %d %d %d %d %08x %s\n", i, p->length, p->per_track, p->swing, p->scale, hx(p->bpm), nm);
  for (int t = 0; t < RP_TRACKS; t++) {
    const rp_track_seq *q = &p->seq[t];
    fprintf(f, "tsnd %d %d %.11s\n", i, t, p->sound[t].name);
    ops_sound(f, &p->sound[t]);
    fprintf(f, "trk %d %d %d %d\n", i, t, q->length, q->scale);
    for (int s = 0; s < RP_STEPS; s++) {
      const rp_step *e = &q->step[s];
      if (!e->flags && !e->note && !e->vel && !e->len && !e->micro && !e->cond && !e->retrig) continue;
      fprintf(f, "st %d %d %d %d %d %d %d %d %d %d\n", i, t, s, e->flags, e->note, e->vel, e->len, e->micro, e->cond, e->retrig);
    }
    for (int l = 0; l < RP_LOCK_LANES; l++) fprintf(f, "lane %d %d %d %d\n", i, t, l, q->lock_param[l]);
    for (int l = 0; l < RP_LOCK_LANES; l++)
      for (int s = 0; s < RP_STEPS; s++) if (q->lock_val[l][s]) fprintf(f, "lv %d %d %d %d %d\n", i, t, l, s, q->lock_val[l][s]);
  }
}

void ops_project(FILE *f, int open_pattern)
{
  fprintf(f, "head %08x %d %d %d %d %d %d %d %d\n", hx(RP.bpm), RP.song_len, RP.song_loop, RP.song_mode, RP.tempo_per_pattern,
          RP.mute, RP.solo, RP.metronome, open_pattern);
  for (int i = 0; i < RP_FX_COUNT; i++) fprintf(f, "fx %d %08x\n", i, hx(RP.fx[i]));
  const rp_keys_cfg *k = &RP.keys;
  fprintf(f, "keys %d %d %d %d %d %d %d %d %d %d %d %d\n", k->arp_on, k->arp_mode, k->arp_rate, k->arp_octaves, k->arp_gate,
          k->hold, k->octave, k->transpose, k->preset, k->legato, k->midi_mode, k->motion);
  fprintf(f, "view %d %d %d %d\n", RP.view.track, RP.view.seq_follow, RP.view.mtx_row, RP.view.mtx_col);
  for (int i = 0; i < RP_SONG_ROWS; i++)
    fprintf(f, "row %d %d %d %d %d\n", i, RP.song[i].pattern, RP.song[i].repeats, RP.song[i].mutes, RP.song[i].flags);
  for (int i = 0; i < RP_PATTERNS; i++) if (RP.pat[i].used) ops_pattern(f, i);
}

void ops_blank(FILE *f, const rp_pattern *p)
{
  fprintf(f, "blank %d %d %d %d %08x\n", p->length, p->per_track, p->swing, p->scale, hx(p->bpm));
  for (int t = 0; t < RP_TRACKS; t++) fprintf(f, "btrk %d %d %d %.11s\n", t, p->seq[t].length, p->seq[t].scale, p->sound[t].name);
}
