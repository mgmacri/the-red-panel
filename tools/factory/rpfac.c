/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tools/factory/rpfac.c: the host side of the content pipeline (ADR 0026, docs/CONTENT.md).
 * Host tool only. Linked with the firmware's OWN rp_store.c (the one authority for the file format), rp_edit.c,
 * rp_core.c, the parameter tables and the sequencer (for the condition names). factory.py drives it.
 *
 *   rpfac names                 the firmware's names as JSON: parameters (id, steps), matrix sources and destinations,
 *                               effects, trig conditions, retrig rates, sizes. factory.py checks every name against it.
 *   rpfac pack <ops> <dir>      reads an ops listing (rp_ops.h), fills the firmware's structures and writes the store
 *                               files with rp_store.c's writer into <dir>/rp/: head.bin, p<NN>.bin, sounds.bin, blank.bin
 *   rpfac dump <dir>            the inverse: reads the files in <dir>/rp/ with rp_store.c's loader (sounds.bin and blank.bin
 *                               when they are there) and prints the ops listing
 *   build: sh tools/factory/build.sh  (-> build/factory/rpfac)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include "rp_factory.h"
#include "rp_ops.h"

/* ---- what the firmware's rp_factory.c serves, here from the ops listing or the folder ----------------------------- */
static rp_sound lib[RP_FACTORY_SOUNDS_MAX];
static int nlib;
static rp_blank blank;
int rp_factory_sound_count(void) { return nlib; }
const char *rp_factory_sound_name(int i) { return i >= 0 && i < nlib ? lib[i].name : ""; }
void rp_factory_sound(int i, rp_sound *o) { if (i < 0 || i >= nlib) { memset(o, 0, sizeof *o); return; } *o = lib[i]; }
void rp_factory_kit(rp_sound kit[RP_TRACKS])
{
  for (int t = 0; t < RP_TRACKS; t++) {
    memset(&kit[t], 0, sizeof kit[t]);
    for (int i = 0; i < nlib; i++) if (!strcmp(lib[i].name, blank.kit[t])) { kit[t] = lib[i]; break; }
  }
}
void rp_factory_blank(rp_pattern *p)
{
  rp_factory_kit(p->sound);
  p->length = blank.length; p->per_track = blank.per_track; p->swing = blank.swing; p->scale = blank.scale; p->bpm = blank.bpm;
  for (int t = 0; t < RP_TRACKS; t++) { p->seq[t].length = blank.trk_length[t]; p->seq[t].scale = blank.trk_scale[t]; }
}
void rp_factory_load(void) {}

/* ---- the host: a store folder (<dir>/rp/<file>) ------------------------------------------------------------------ */
static char root[1024];
static int failed;
int vibe_store_write(const char *n, const void *d, int bytes)
{
  char path[1200]; snprintf(path, sizeof path, "%s/%s", root, n);
  FILE *f = fopen(path, "wb");
  if (!f || fwrite(d, 1, (size_t)bytes, f) != (size_t)bytes) { fprintf(stderr, "rpfac: cannot write %s\n", path); failed = 1; if (f) fclose(f); return -1; }
  fclose(f);
  return 0;
}
int vibe_store_read(const char *n, void *d, int max) { (void)n; (void)d; (void)max; return -1; }
int vibe_store_size(const char *n) { (void)n; return -1; }
int vibe_store_delete(const char *n) { (void)n; return 0; }
void vibe_log(const char *t) { fprintf(stderr, "rpfac: firmware says: %s\n", t); failed = 1; }
uint64_t vibe_frames(void) { return 0; }
static vibe_transport_info tr;
const vibe_transport_info *vibe_transport(void) { return &tr; }

/* ---- names ----------------------------------------------------------------------------------------------------- */
static unsigned hx(float v) { unsigned u; memcpy(&u, &v, 4); return u; }
static void jstr(const char *s) { putchar('"'); for (; *s; s++) { if (*s == '"' || *s == '\\') putchar('\\'); putchar(*s); } putchar('"'); }
static int names(void)
{
  printf("{\"params\": [");
  for (int i = 0; i < RP_P_COUNT; i++) { printf(i ? ", " : ""); printf("{\"id\": "); jstr(RP_PARAM[i].id); printf(", \"steps\": %d, \"def\": \"%08x\", \"choices\": [", RP_PARAM[i].steps, hx(RP_PARAM[i].def));
    for (int k = 0; RP_PARAM[i].choices && k < RP_PARAM[i].steps; k++) { printf(k ? ", " : ""); jstr(RP_PARAM[i].choices[k]); }
    printf("]}"); }
  printf("],\n \"src\": ["); for (int i = 0; i < RP_SRC_COUNT; i++) { printf(i ? ", " : ""); jstr(RP_SRC_NAME[i]); }
  printf("],\n \"dst\": ["); for (int i = 0; i < RP_DST_COUNT; i++) { printf(i ? ", " : ""); jstr(RP_DST_NAME[i]); }
  printf("],\n \"fx\": ["); for (int i = 0; i < RP_FX_COUNT; i++) { printf(i ? ", " : ""); jstr(RP_FX_PARAM[i].id); }
  printf("],\n \"cond\": ["); for (int i = 0; i < RP_C_COUNT; i++) { printf(i ? ", " : ""); jstr(rp_cond_name(i)); }
  printf("],\n \"retrig\": ["); for (int i = 0; i <= 8; i++) { printf(i ? ", " : ""); jstr(rp_retrig_name(i)); }
  printf("],\n \"tracks\": %d, \"steps\": %d, \"lanes\": %d, \"patterns\": %d, \"rows\": %d, \"sounds_max\": %d,"
         " \"sound_name\": %d, \"pattern_name\": %d,\n \"flags\": {\"trig\": %d, \"lock\": %d, \"slide\": %d, \"accent\": %d}}\n",
         RP_TRACKS, RP_STEPS, RP_LOCK_LANES, RP_PATTERNS, RP_SONG_ROWS, RP_FACTORY_SOUNDS_MAX, (int)sizeof lib[0].name - 1,
         (int)sizeof RP.pat[0].name - 1, RP_ST_TRIG, RP_ST_LOCK, RP_ST_SLIDE, RP_ST_ACCENT);
  return 0;
}

/* ---- pack: ops -> structures -> rp_store.c's writer ---------------------------------------------------------------- */
static float fhex(const char *s) { unsigned u = (unsigned)strtoul(s, 0, 16); float v; memcpy(&v, &u, 4); return v; }
static const char *rest(const char *line, int skip)        /* the text after `skip` words (a name, to the line's end) */
{
  const char *s = line;
  for (int k = 0; k < skip; k++) { while (*s == ' ') s++; while (*s && *s != ' ') s++; }
  if (*s == ' ') s++;
  return s;
}
#define NEED(c) do { if (!(c)) { fprintf(stderr, "rpfac: ops line %d is wrong: %s\n", ln, line); return 1; } } while (0)

static int pack(const char *ops, const char *dir)
{
  FILE *f = fopen(ops, "r");
  if (!f) { fprintf(stderr, "rpfac: cannot read %s\n", ops); return 1; }
  memset(&RP, 0, sizeof RP); memset(&ST, 0, sizeof ST); memset(lib, 0, sizeof lib); memset(&blank, 0, sizeof blank);
  int open = 0, ln = 0, have_head = 0, have_blank = 0;
  rp_sound *cur = 0;
  char line[512];
  while (fgets(line, sizeof line, f)) {
    ln++;
    line[strcspn(line, "\r\n")] = 0;
    char w[16][24]; int a[16] = { 0 };
    int n = sscanf(line, "%23s %23s %23s %23s %23s %23s %23s %23s %23s %23s %23s %23s %23s", w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9], w[10], w[11], w[12]);
    if (n < 1) continue;
    for (int k = 1; k < n; k++) a[k] = atoi(w[k]);
    const char *c = w[0];
    if (!strcmp(c, "lib")) { NEED(n == 2 && a[1] >= 0 && a[1] <= RP_FACTORY_SOUNDS_MAX); nlib = a[1]; }
    else if (!strcmp(c, "snd")) { NEED(n >= 2 && a[1] >= 0 && a[1] < nlib); cur = &lib[a[1]]; strncpy(cur->name, rest(line, 2), sizeof cur->name - 1); }
    else if (!strcmp(c, "tsnd")) {
      NEED(n >= 3 && a[1] >= 0 && a[1] < RP_PATTERNS && a[2] >= 0 && a[2] < RP_TRACKS);
      cur = &RP.pat[a[1]].sound[a[2]]; strncpy(cur->name, rest(line, 3), sizeof cur->name - 1);
    }
    else if (!strcmp(c, "p")) { NEED(cur && n == 3 && a[1] >= 0 && a[1] < RP_P_COUNT); cur->p[a[1]] = fhex(w[2]); }
    else if (!strcmp(c, "m")) {
      NEED(cur && n == 5 && a[1] >= 0 && a[1] < RP_SRC_COUNT && a[2] >= 0 && a[2] < RP_DST_COUNT && a[3] >= -100 && a[3] <= 100);
      cur->mtx_amt[a[1]][a[2]] = (int8_t)a[3];
      if (a[4]) cur->mtx_on[a[1]] |= (uint8_t)(1u << a[2]); else cur->mtx_on[a[1]] &= (uint8_t)~(1u << a[2]);
    }
    else if (!strcmp(c, "pv")) { NEED(cur && n == 5); for (int k = 0; k < 4; k++) cur->preset_v[k] = (uint8_t)a[k + 1]; }
    else if (!strcmp(c, "pat")) {
      NEED(n >= 7 && a[1] >= 0 && a[1] < RP_PATTERNS);
      rp_pattern *p = &RP.pat[a[1]];
      p->used = 1; p->length = (uint8_t)a[2]; p->per_track = (uint8_t)a[3]; p->swing = (uint8_t)a[4]; p->scale = (uint8_t)a[5];
      p->bpm = fhex(w[6]); strncpy(p->name, rest(line, 7), sizeof p->name - 1);
    }
    else if (!strcmp(c, "trk")) { NEED(n == 5 && a[1] >= 0 && a[1] < RP_PATTERNS && a[2] >= 0 && a[2] < RP_TRACKS); RP.pat[a[1]].seq[a[2]].length = (uint8_t)a[3]; RP.pat[a[1]].seq[a[2]].scale = (uint8_t)a[4]; }
    else if (!strcmp(c, "st")) {
      NEED(n == 11 && a[1] >= 0 && a[1] < RP_PATTERNS && a[2] >= 0 && a[2] < RP_TRACKS && a[3] >= 0 && a[3] < RP_STEPS);
      rp_step *e = &RP.pat[a[1]].seq[a[2]].step[a[3]];
      e->flags = (uint8_t)a[4]; e->note = (uint8_t)a[5]; e->vel = (uint8_t)a[6]; e->len = (uint8_t)a[7]; e->micro = (int8_t)a[8];
      e->cond = (uint8_t)a[9]; e->retrig = (uint8_t)a[10];
    }
    else if (!strcmp(c, "lane")) { NEED(n == 5 && a[1] >= 0 && a[1] < RP_PATTERNS && a[2] >= 0 && a[2] < RP_TRACKS && a[3] >= 0 && a[3] < RP_LOCK_LANES); RP.pat[a[1]].seq[a[2]].lock_param[a[3]] = (uint8_t)a[4]; }
    else if (!strcmp(c, "lv")) {
      NEED(n == 6 && a[1] >= 0 && a[1] < RP_PATTERNS && a[2] >= 0 && a[2] < RP_TRACKS && a[3] >= 0 && a[3] < RP_LOCK_LANES && a[4] >= 0 && a[4] < RP_STEPS);
      RP.pat[a[1]].seq[a[2]].lock_val[a[3]][a[4]] = (uint8_t)a[5];
    }
    else if (!strcmp(c, "head")) {
      NEED(n == 10 && a[9] >= 0 && a[9] < RP_PATTERNS);
      RP.bpm = fhex(w[1]); RP.song_len = (uint8_t)a[2]; RP.song_loop = (uint8_t)a[3]; RP.song_mode = (uint8_t)a[4];
      RP.tempo_per_pattern = (uint8_t)a[5]; RP.mute = (uint8_t)a[6]; RP.solo = (uint8_t)a[7]; RP.metronome = (uint8_t)a[8]; open = a[9];
      have_head = 1;
    }
    else if (!strcmp(c, "fx")) { NEED(n == 3 && a[1] >= 0 && a[1] < RP_FX_COUNT); RP.fx[a[1]] = fhex(w[2]); }
    else if (!strcmp(c, "keys")) {
      NEED(n == 13);
      rp_keys_cfg *k = &RP.keys;
      k->arp_on = (uint8_t)a[1]; k->arp_mode = (uint8_t)a[2]; k->arp_rate = (uint8_t)a[3]; k->arp_octaves = (uint8_t)a[4];
      k->arp_gate = (uint8_t)a[5]; k->hold = (uint8_t)a[6]; k->octave = (int8_t)a[7]; k->transpose = (int8_t)a[8];
      k->preset = (uint8_t)a[9]; k->legato = (uint8_t)a[10]; k->midi_mode = (uint8_t)a[11]; k->motion = (uint8_t)a[12];
    }
    else if (!strcmp(c, "view")) { NEED(n == 5); RP.view.track = (uint8_t)a[1]; RP.view.seq_follow = (uint8_t)a[2]; RP.view.mtx_row = (uint8_t)a[3]; RP.view.mtx_col = (uint8_t)a[4]; }
    else if (!strcmp(c, "row")) {
      NEED(n == 6 && a[1] >= 0 && a[1] < RP_SONG_ROWS);
      rp_song_row *r = &RP.song[a[1]];
      r->pattern = (uint8_t)a[2]; r->repeats = (uint8_t)a[3]; r->mutes = (uint8_t)a[4]; r->flags = (uint8_t)a[5];
    }
    else if (!strcmp(c, "blank")) {
      NEED(n == 6);
      blank.length = (uint8_t)a[1]; blank.per_track = (uint8_t)a[2]; blank.swing = (uint8_t)a[3]; blank.scale = (uint8_t)a[4]; blank.bpm = fhex(w[5]);
      have_blank = 1;
    }
    else if (!strcmp(c, "btrk")) {
      NEED(n >= 4 && a[1] >= 0 && a[1] < RP_TRACKS);
      blank.trk_length[a[1]] = (uint8_t)a[2]; blank.trk_scale[a[1]] = (uint8_t)a[3]; strncpy(blank.kit[a[1]], rest(line, 4), sizeof blank.kit[0] - 1);
    }
    else NEED(0);
  }
  fclose(f);
  if (!have_head) { fprintf(stderr, "rpfac: the ops listing has no head\n"); return 1; }
  snprintf(root, sizeof root, "%s", dir);
  char sub[1100]; snprintf(sub, sizeof sub, "%s/rp", dir); mkdir(dir, 0777); mkdir(sub, 0777);
  if (nlib && rp_store_save_library(lib, nlib) != 0) { fprintf(stderr, "rpfac: the sound library does not fit a file\n"); return 1; }
  if (have_blank && rp_store_save_blank(&blank) != 0) { fprintf(stderr, "rpfac: the empty pattern does not write\n"); return 1; }
  ST.pattern = open;
  if (rp_store_save() != 0) { fprintf(stderr, "rpfac: the project does not write\n"); return 1; }
  return failed;
}

/* ---- dump: a store folder -> rp_store.c's loader -> ops ------------------------------------------------------------ */
#define MAXFILES 80
static rp_file files[MAXFILES];
static char fnames[MAXFILES][300];
static int read_dir(const char *dir)
{
  char sub[1100]; snprintf(sub, sizeof sub, "%s/rp", dir);
  DIR *d = opendir(sub);
  if (!d) { fprintf(stderr, "rpfac: no folder %s\n", sub); return -1; }
  int n = 0; struct dirent *e;
  while ((e = readdir(d)) && n < MAXFILES) {
    if (e->d_name[0] == '.' || strlen(e->d_name) > 24) continue;
    char path[1400]; snprintf(path, sizeof path, "%s/%s", sub, e->d_name);
    FILE *f = fopen(path, "rb"); if (!f) continue;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc((size_t)sz + 1);
    if (fread(b, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); free(b); continue; }
    fclose(f);
    snprintf(fnames[n], sizeof fnames[n], "rp/%s", e->d_name);
    files[n].name = fnames[n]; files[n].data = b; files[n].size = (uint32_t)sz; n++;
  }
  closedir(d);
  return n;
}

static int dump(const char *dir)
{
  int n = read_dir(dir);
  if (n < 0) return 1;
  memset(&RP, 0, sizeof RP); memset(&ST, 0, sizeof ST); memset(&blank, 0, sizeof blank);
  nlib = rp_store_read_library(files, n, lib, RP_FACTORY_SOUNDS_MAX);
  if (nlib < 0) nlib = 0;
  int has_blank = rp_store_read_blank(files, n, &blank) == 0;
  for (int i = 0; i < RP_PATTERNS; i++) rp_pattern_init(&RP.pat[i]);
  int open = 0;
  failed = 0;
  if (rp_store_load_files(files, n, 1, &open) != 0) { fprintf(stderr, "rpfac: %s/rp/head.bin does not load\n", dir); return 1; }
  if (failed) return 1;
  if (nlib) {
    printf("lib %d\n", nlib);
    for (int i = 0; i < nlib; i++) { printf("snd %d %.11s\n", i, lib[i].name); ops_sound(stdout, &lib[i]); }
  }
  if (has_blank) {                                     /* the kit by its names, also one the library does not have */
    static rp_pattern p; rp_pattern_init(&p);
    for (int t = 0; t < RP_TRACKS; t++) memcpy(p.sound[t].name, blank.kit[t], sizeof blank.kit[t]);
    ops_blank(stdout, &p);
  }
  ops_project(stdout, open);
  return 0;
}

int main(int argc, char **argv)
{
  if (argc == 2 && !strcmp(argv[1], "names")) return names();
  if (argc == 4 && !strcmp(argv[1], "pack")) return pack(argv[2], argv[3]);
  if (argc == 3 && !strcmp(argv[1], "dump")) return dump(argv[2]);
  fprintf(stderr, "usage: rpfac names | pack <ops> <dir> | dump <dir>\n");
  return 2;
}
