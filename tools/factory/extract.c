/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tools/factory/extract.c: ONE-OFF. Kept for the record of ADR 0026; not part of the build or the tests.
 *
 * It moved the factory content out of C, mechanically, so that nothing was typed by hand: it is linked with the LAST
 * rp_factory.c that built content in code (git: the commit before ADR 0026), runs it as a fresh boot does, and prints
 * what it built as an ops listing (rp_ops.h) – the sound library, the empty pattern and the whole project. Then
 *   python3 tools/factory/factory.py import <ops> data/factory
 * wrote the text files in data/factory/. It also writes the fresh project (RP) and the sound pool as raw bytes, the
 * reference for the bit-identity check of the change (docs/CONTENT.md, "How the move was checked").
 *
 *   build (against the old firmware, e.g. a `git worktree` of the commit before ADR 0026 in $OLD):
 *     cc -std=c11 -O1 -I$OLD/sdk/sdk/include -I$OLD/firmware/red-panel -Itools/factory -o build/factory/extract \
 *        tools/factory/extract.c tools/factory/rp_ops.c $OLD/firmware/red-panel/{rp_factory,rp_edit,rp_core,rp_params,
 *        rp_fx_params,rp_seq,rp_voice,rp_mod,rp_keys,rp_osc,rp_lpg}.c tests/native/vd_native.c -lm
 *   run:  build/factory/extract <out.ops> <out.rp.bin> <out.pool.bin>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rp_ops.h"

static vibe_transport_info tr;
const vibe_transport_info *vibe_transport(void) { return &tr; }
void vibe_log(const char *t) { fprintf(stderr, "extract: firmware says: %s\n", t); }

int main(int argc, char **argv)
{
  if (argc != 4) { fprintf(stderr, "usage: extract <out.ops> <out.rp.bin> <out.pool.bin>\n"); return 2; }
  RP_SR = 48000.0f;
  rp_core_init();                                  /* the old rp_factory_load(), as a fresh boot runs it */
  FILE *f = fopen(argv[1], "w");
  if (!f) return 1;
  int n = rp_factory_sound_count();
  fprintf(f, "lib %d\n", n);
  for (int i = 0; i < n; i++) { rp_sound s; rp_factory_sound(i, &s); fprintf(f, "snd %d %.11s\n", i, s.name); ops_sound(f, &s); }

  /* the empty pattern: it must be exactly what "blank" + "btrk" can say, and every unused slot must be it */
  static rp_pattern b, r;
  rp_pattern_init(&b);
  memset(&r, 0, sizeof r);
  r.length = b.length; r.per_track = b.per_track; r.swing = b.swing; r.scale = b.scale; r.bpm = b.bpm;
  for (int t = 0; t < RP_TRACKS; t++) {
    r.seq[t].length = b.seq[t].length; r.seq[t].scale = b.seq[t].scale; memset(r.seq[t].lock_param, 0xFF, RP_LOCK_LANES);
    int k = -1;
    for (int i = 0; i < n && k < 0; i++) if (!strcmp(rp_factory_sound_name(i), b.sound[t].name)) k = i;
    if (k < 0) { fprintf(stderr, "extract: the kit's sound %s is not in the pool\n", b.sound[t].name); return 1; }
    rp_factory_sound(k, &r.sound[t]);
  }
  if (memcmp(&r, &b, sizeof r)) { fprintf(stderr, "extract: the empty pattern holds more than blank/btrk can say\n"); return 1; }
  for (int i = 0; i < RP_PATTERNS; i++)
    if (!RP.pat[i].used && memcmp(&RP.pat[i], &b, sizeof b)) { fprintf(stderr, "extract: unused pattern %d is not the empty pattern\n", i); return 1; }
  if (RP.rec) { fprintf(stderr, "extract: recording is armed in the factory project\n"); return 1; }
  ops_blank(f, &b);
  ops_project(f, ST.pattern);
  fclose(f);

  f = fopen(argv[2], "wb"); if (!f) return 1;
  fwrite(&RP, sizeof RP, 1, f); fclose(f);
  f = fopen(argv[3], "wb"); if (!f) return 1;
  for (int i = 0; i < n; i++) { rp_sound s; rp_factory_sound(i, &s); fwrite(&s, sizeof s, 1, f); }
  fclose(f);
  int used = 0;
  for (int i = 0; i < RP_PATTERNS; i++) used += RP.pat[i].used;
  fprintf(stderr, "extract: %d sounds, %d used patterns\n", n, used);
  return 0;
}
