/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – test_content.c: the factory project travels as store files and loads like a saved project (ADR 0026).
 *   sh tests/native/run.sh tests/native/test_content.c build/gen/rp_factory_data.c firmware/red-panel/rp_factory.c \
 *      firmware/red-panel/rp_store.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_core.c firmware/red-panel/rp_params.c \
 *      firmware/red-panel/rp_fx_params.c
 * This is one of the two tests that read the factory's own data (build/gen/rp_factory_data.c, from data/factory/); the
 * other is test_factory, whose subject is how the content sounds. Every other test uses tests/fixtures/factory.
 * Checks 1 to 5 hold for WHATEVER the data holds:
 *   1. the embedded files load with no complaint from the loader;
 *   2. ROUND TRIP: the loaded project, saved with the normal writer (rp_store_save), gives the embedded head and pattern
 *      files byte for byte, and no other file; the library and the empty pattern, written again, give theirs;
 *   3. the empty pattern (rp_pattern_init) is exactly what rp/blank.bin says, and every slot the data leaves empty holds it;
 *   4. the library's names are unique and the kit's names are in it (a name is a sound's key, ADR 0024);
 *   5. a second boot gives the same project, bit for bit (nothing depends on what was in memory before);
 *   6. THE PIN: the fresh project (all of RP) and the library, hashed, are what they were when the content was C code
 *      (git 8ccd626, captured by tools/factory/extract.c). This proves the move to data changed nothing. It fails on
 *      purpose when data/factory changes: then check the change was meant, and put the two printed numbers below
 *      (docs/CONTENT.md, "After a change").
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rp_factory.h"

/* ---- the host: files in memory ------------------------------------------------------------------------------------ */
#define MAXF 80
#define FMAX 20000
typedef struct { char name[32]; int len; uint8_t data[FMAX]; } file_t;
static file_t F[MAXF];
static int logs;
static file_t *find(const char *n) { for (int i = 0; i < MAXF; i++) if (F[i].name[0] && !strcmp(F[i].name, n)) return &F[i]; return 0; }
int vibe_store_write(const char *n, const void *d, int bytes)
{
  if (bytes < 0 || bytes > FMAX) return -1;
  file_t *f = find(n);
  if (!f) for (int i = 0; i < MAXF && !f; i++) if (!F[i].name[0]) f = &F[i];
  if (!f) return -1;
  snprintf(f->name, sizeof f->name, "%s", n); f->len = bytes; memcpy(f->data, d, (size_t)bytes);
  return 0;
}
int vibe_store_read(const char *n, void *d, int max) { file_t *f = find(n); if (!f) return -1; int k = f->len < max ? f->len : max; memcpy(d, f->data, (size_t)k); return k; }
int vibe_store_size(const char *n) { file_t *f = find(n); return f ? f->len : -1; }
int vibe_store_delete(const char *n) { file_t *f = find(n); if (!f) return -1; f->name[0] = 0; return 0; }
void vibe_log(const char *t) { printf("  firmware log: %s\n", t); logs++; }
uint64_t vibe_frames(void) { return 0; }
static vibe_transport_info tr;
const vibe_transport_info *vibe_transport(void) { return &tr; }

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static const rp_file *factory_file(const char *n)
{
  for (int i = 0; i < RP_FACTORY_NFILES; i++) if (!strcmp(RP_FACTORY_FILES[i].name, n)) return &RP_FACTORY_FILES[i];
  return 0;
}
/* 6. the pin: FNV-1a 64 of the bytes (git 8ccd626: old.rp.bin and old.pool.bin of tools/factory/extract.c).
   PIN_RP re-pinned 18 Dec 2026 for the velocity refit of MOTM FULL's bass (C01 - D03, track 1, trig velocities only;
   notes/accent.md "Velocity refit"); it was 0xa584d14601558c61. The library is unchanged.
   Re-pinned 19 Dec 2026 (ADR 0028, addendum): the library gains INIT at its END (PIN_LIBRARY_BEFORE_INIT: the
   sounds before it are checked against the old pin), and the empty pattern's kit (blank.txt) is INIT on every track, so
   every UNUSED pattern of the fresh project holds INIT (PIN_RP was 0x2e34e0f352fb5fb4). */
#define PIN_RP      0xce9a2142d9a171fcull
#define PIN_LIBRARY 0x334c77d361a9c0e7ull
#define PIN_LIBRARY_BEFORE_INIT 0x2d38b4db8887cc28ull
static uint64_t fnv64(const void *d, size_t n, uint64_t h)
{
  const uint8_t *b = d;
  for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 0x100000001b3ull; }
  return h;
}

static int same(const file_t *a, const rp_file *b) { return a && b && a->len == (int)b->size && !memcmp(a->data, b->data, b->size); }

int main(void)
{
  static rp_project first;
  RP_SR = 48000.0f;
  rp_core_init();
  CHECK(logs == 0, "the factory files load with %d complaints", logs);
  CHECK(RP_FACTORY_NFILES >= 3, "%d factory files", RP_FACTORY_NFILES);
  memcpy(&first, &RP, sizeof RP);

  /* 6. the pin (before anything below touches RP) */
  {
    uint64_t hr = fnv64(&RP, sizeof RP, 0xcbf29ce484222325ull), hl = 0xcbf29ce484222325ull;
    for (int i = 0; i < rp_factory_sound_count(); i++) { rp_sound s; rp_factory_sound(i, &s); hl = fnv64(&s, sizeof s, hl); }
    CHECK(hr == PIN_RP, "the fresh project is not the pinned one: PIN_RP 0x%016llxull", (unsigned long long)hr);
    CHECK(hl == PIN_LIBRARY, "the library is not the pinned one: PIN_LIBRARY 0x%016llxull", (unsigned long long)hl);
    { uint64_t h0 = 0xcbf29ce484222325ull; int n = rp_factory_sound_count();
      for (int i = 0; i < n - 1; i++) { rp_sound s; rp_factory_sound(i, &s); h0 = fnv64(&s, sizeof s, h0); }
      CHECK(h0 == PIN_LIBRARY_BEFORE_INIT && !strcmp(rp_factory_sound_name(n - 1), "INIT"),
            "the sounds before INIT changed, or INIT is not the last (0x%016llx)", (unsigned long long)h0); }
    for (int i = 0; i < RP_PATTERNS; i++)            /* every unused pattern: the INIT kit */
      if (!RP.pat[i].used) for (int t = 0; t < RP_TRACKS; t++) CHECK(!strcmp(RP.pat[i].sound[t].name, "INIT"), "pattern %d track %d: not INIT", i, t);
    if (hr == PIN_RP && hl == PIN_LIBRARY) printf("  the fresh project and the library are bit-identical to the pinned capture\n");
  }

  /* 2. the round trip through the normal writer */
  memset(F, 0, sizeof F);
  CHECK(rp_store_save() == 0, "the factory project does not save");
  int saved = 0;
  for (int i = 0; i < MAXF; i++) {
    if (!F[i].name[0]) continue;
    saved++;
    CHECK(same(&F[i], factory_file(F[i].name)), "%s saved differs from the embedded file (or is not one)", F[i].name);
  }
  int expect = 0;
  for (int i = 0; i < RP_FACTORY_NFILES; i++) {
    const char *n = RP_FACTORY_FILES[i].name;
    if (!strcmp(n, "rp/sounds.bin") || !strcmp(n, "rp/blank.bin") || !strncmp(n, "rp/new/", 7)) continue;   /* (rp/new/: the blank project, ADR 0028) */
    expect++;
    CHECK(find(n) != 0, "%s is embedded but the project does not save it", n);
  }
  CHECK(saved == expect, "%d files saved, %d embedded", saved, expect);

  static rp_sound lib[RP_FACTORY_SOUNDS_MAX];
  int n = rp_store_read_library(RP_FACTORY_FILES, RP_FACTORY_NFILES, lib, RP_FACTORY_SOUNDS_MAX);
  CHECK(n > 0 && n == rp_factory_sound_count(), "library: %d sounds read, %d served", n, rp_factory_sound_count());
  memset(F, 0, sizeof F);
  CHECK(rp_store_save_library(lib, n) == 0 && same(find("rp/sounds.bin"), factory_file("rp/sounds.bin")), "the library does not write back to the same bytes");
  rp_blank b;
  CHECK(rp_store_read_blank(RP_FACTORY_FILES, RP_FACTORY_NFILES, &b) == 0, "the empty pattern does not read");
  CHECK(rp_store_save_blank(&b) == 0 && same(find("rp/blank.bin"), factory_file("rp/blank.bin")), "the empty pattern does not write back to the same bytes");

  /* 3. the empty pattern */
  static rp_pattern e;
  rp_pattern_init(&e);
  CHECK(e.length == b.length && e.per_track == b.per_track && e.swing == b.swing && e.scale == b.scale && e.bpm == b.bpm,
        "rp_pattern_init does not take the empty pattern's settings");
  for (int t = 0; t < RP_TRACKS; t++) {
    CHECK(e.seq[t].length == b.trk_length[t] && e.seq[t].scale == b.trk_scale[t], "track %d of the empty pattern", t + 1);
    CHECK(!strcmp(e.sound[t].name, b.kit[t]), "kit track %d is '%s', the data says '%s'", t + 1, e.sound[t].name, b.kit[t]);
  }
  for (int i = 0; i < RP_PATTERNS; i++)
    if (!RP.pat[i].used) CHECK(!memcmp(&RP.pat[i], &e, sizeof e), "empty slot %d is not the empty pattern", i);

  /* 4. names */
  for (int i = 0; i < n; i++) {
    CHECK(lib[i].name[0], "sound %d has no name", i);
    for (int j = 0; j < i; j++) CHECK(strcmp(lib[i].name, lib[j].name), "sounds %d and %d are both '%s'", j, i, lib[i].name);
    rp_sound s; rp_factory_sound(i, &s);
    CHECK(!memcmp(&s, &lib[i], sizeof s), "rp_factory_sound(%d) is not the library's sound", i);
  }
  CHECK(rp_factory_sound_name(-1)[0] == 0 && rp_factory_sound_name(n)[0] == 0, "names out of range are empty");

  /* 5. a second boot */
  memset(&RP, 0x5A, sizeof RP);
  rp_core_init();
  CHECK(!memcmp(&first, &RP, sizeof RP), "a second boot gives a different project");
  CHECK(logs == 0, "%d complaints", logs);

  printf("%s test_content: %d files, %d sounds, round trip %s\n", fails ? "FAIL" : "PASS", RP_FACTORY_NFILES, n, fails ? "BROKEN" : "byte for byte");
  return fails ? 1 : 0;
}
