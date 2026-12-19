/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_factory.h: the factory project as DATA (ADR 0026, docs/CONTENT.md).
 *
 * The factory project is a set of store files – the same files rp_store.c writes for a saved project, plus two kinds
 * only the factory has: the sound library (rp/sounds.bin) and the empty pattern (rp/blank.bin). They are written by
 * rp_store.c's own writer from the text files in data/factory/ (tools/factory/), and built into the firmware as the
 * generated table RP_FACTORY_FILES (build/gen/rp_factory_data.c – generated, never edited, never committed).
 * rp_factory.c loads them with rp_store.c's loader, exactly as a saved project loads. No content lives in C.
 */
#ifndef RP_FACTORY_H
#define RP_FACTORY_H
#include "rp.h"

/* one file of a store held in memory: the factory's files in the firmware, or a folder read by a host tool */
typedef struct { const char *name; const uint8_t *data; uint32_t size; } rp_file;

/* the generated table (build/gen/rp_factory_data.c, from data/factory/ by tools/factory/factory.py) */
extern const rp_file RP_FACTORY_FILES[];
extern const int     RP_FACTORY_NFILES;

/* how big the sound library may be: a capacity of the firmware's RAM, not content. One library file must also fit the
   store's read buffer (rp_store.c BUF_MAX, 16 KB = about 50 sounds); the build fails when data/factory/ has more. */
#define RP_FACTORY_SOUNDS_MAX 48

/* the empty pattern (rp/blank.bin): what rp_pattern_init() makes – an untouched pattern slot */
typedef struct {
  uint8_t length, per_track, swing, scale;      /* as rp_pattern */
  float   bpm;
  uint8_t trk_length[RP_TRACKS], trk_scale[RP_TRACKS];
  char    kit[RP_TRACKS][12];                   /* each track's sound, by its name in the library */
} rp_blank;

/* ---- rp_store.c: the format's one authority (reading and writing) -------------------------------------------- */
/* load a project (head + used patterns) from files in memory instead of the host's store. factory = 1: the files are
   the factory's (the autosave's idea of what is on the card is not touched). Returns 0 = ok, -1 = no or bad head;
   *open_pattern = the pattern that was open when the files were written. */
int rp_store_load_files(const rp_file *files, int n, int factory, int *open_pattern);
int rp_store_read_library(const rp_file *files, int n, rp_sound *lib, int max);   /* sounds read, -1 = none / bad */
int rp_store_read_blank(const rp_file *files, int n, rp_blank *b);                 /* 0 = ok */
/* a project from files in memory into d, as a slot is read (RP untouched): its head and patterns are in `folder`
   ("rp/" = the factory project, "rp/new/" = the blank project; 0 = "rp/"). 0 = ok, RP_SLOT_DAMAGED */
int rp_store_files_read(const rp_file *files, int n, const char *folder, rp_project *d, int *open);
/* the writers of the two factory-only kinds (through vibe_store_write, as every file): used by tools/factory/ */
int rp_store_save_library(const rp_sound *lib, int n);                             /* 0 = ok */
int rp_store_save_blank(const rp_blank *b);                                        /* 0 = ok */

/* ---- rp_factory.c ------------------------------------------------------------------------------------------- */
void rp_factory_blank(rp_pattern *p);           /* [C,I] fills an empty pattern from rp/blank.bin (rp_pattern_init) */

#endif
