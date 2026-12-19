/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_factory.c: loads the factory project and serves the factory sound library. No content here.
 *
 * The factory sounds, the empty pattern, the demo patterns, the song and the project's settings are DATA: the text
 * files in data/factory/ (docs/CONTENT.md). The build turns them into store files with rp_store.c's own writer and
 * builds those files into the firmware (RP_FACTORY_FILES, rp_factory.h; ADR 0026: a firmware package cannot ship data
 * files of its own). This file reads them with rp_store.c's loader – the same loader as a saved project:
 *   rp/sounds.bin   the sound library: what the browse offers (rp_factory_sound*), by name
 *   rp/blank.bin    the empty pattern: what an untouched pattern slot holds (rp_pattern_init -> rp_factory_blank)
 *   rp/head.bin + rp/p<NN>.bin   the factory project itself, loaded into RP
 *   rp/new/head.bin   the blank project PROJECT > NEW gives (data/factory/new-project.txt, ADR 0028)
 */
#include "rp_factory.h"

static rp_sound lib[RP_FACTORY_SOUNDS_MAX];
static int      nlib;
static rp_blank blank;
static int      kit_idx[RP_TRACKS];              /* the blank pattern's kit as library places, found by name */

static int      ready;                         /* the library and the empty pattern are read (once: the data is const) */

static int find_sound(const char *name)
{
  for (int i = 0; i < nlib; i++) if (!strcmp(lib[i].name, name)) return i;
  return -1;
}

/* read the library and the empty pattern on first use, so the browse works whether or not the project was loaded */
static void need(void)
{
  if (ready) return;
  ready = 1;
  nlib = rp_store_read_library(RP_FACTORY_FILES, RP_FACTORY_NFILES, lib, RP_FACTORY_SOUNDS_MAX);
  if (nlib < 0) { nlib = 0; vibe_log("red panel: the factory sound library does not load (data/factory)"); }
  if (rp_store_read_blank(RP_FACTORY_FILES, RP_FACTORY_NFILES, &blank) != 0)
    vibe_log("red panel: the factory's empty pattern does not load (data/factory)");
  for (int t = 0; t < RP_TRACKS; t++) {
    int i = find_sound(blank.kit[t]);
    if (i < 0) vibe_log("red panel: a kit sound of the empty pattern is not in the library (data/factory)");
    kit_idx[t] = i < 0 ? 0 : i;
  }
}

int rp_factory_sound_count(void) { need(); return nlib; }

const char *rp_factory_sound_name(int i) { need(); return i >= 0 && i < nlib ? lib[i].name : ""; }

void rp_factory_sound(int i, rp_sound *out)
{
  need();
  if (i < 0 || i >= nlib) i = 0;
  if (!nlib) { memset(out, 0, sizeof *out); return; }   /* only when the build's data is broken (the tests catch it) */
  memcpy(out, &lib[i], sizeof *out);
}

void rp_factory_kit(rp_sound kit[RP_TRACKS])
{
  need();
  for (int t = 0; t < RP_TRACKS; t++) rp_factory_sound(kit_idx[t], &kit[t]);
}

void rp_factory_blank(rp_pattern *p)
{
  need();
  rp_factory_kit(p->sound);
  p->length = blank.length; p->per_track = blank.per_track; p->swing = blank.swing; p->scale = blank.scale;
  p->bpm = blank.bpm;
  for (int t = 0; t < RP_TRACKS; t++) { p->seq[t].length = blank.trk_length[t]; p->seq[t].scale = blank.trk_scale[t]; }
}

void rp_factory_load(void)
{
  need();
  for (int i = 0; i < RP_PATTERNS; i++) rp_pattern_init(&RP.pat[i]);
  int open = 0;
  if (rp_store_load_files(RP_FACTORY_FILES, RP_FACTORY_NFILES, 1, &open) != 0)
    vibe_log("red panel: the factory project does not load (data/factory)");
  ST.pattern = open;                             /* core init runs alone: the sequencer starts from here */
}

int rp_factory_read(rp_project *d, int *open)
{
  need();
  return rp_store_files_read(RP_FACTORY_FILES, RP_FACTORY_NFILES, 0, d, open);
}

/* the blank project (data/factory/new-project.txt -> rp/new/head.bin, ADR 0028): no pattern in use, so every pattern is
   the empty pattern of blank.txt (the INIT kit) */
int rp_factory_new(rp_project *d)
{
  need();
  return rp_store_files_read(RP_FACTORY_FILES, RP_FACTORY_NFILES, "rp/new/", d, 0);
}
