/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – test_slots.c: project slots and the PROJECT menu's actions (ADR 0028), against an in-memory card
 * that can be made to run full. Real rp_store.c, rp_edit.c, rp_proj.c, rp_factory.c on the TEST data
 * (tests/fixtures/factory, tests/fixtures/ *.rpf – never data/factory, CLAUDE.md rule 1).
 *   sh tests/native/run.sh tests/native/test_slots.c firmware/red-panel/rp_proj.c firmware/red-panel/rp_edit.c \
 *      firmware/red-panel/rp_core.c firmware/red-panel/rp_params.c firmware/red-panel/rp_fx_params.c \
 *      firmware/red-panel/rp_factory.c tests/fixtures/rp_fixture.c
 * What matters: SAVE AS + LOAD comes back bit for bit; an overwrite replaces the slot whole; a full card, a damaged or a
 * newer slot never change the working project (nor the old copy of the slot); NEW is exactly the blank project's data; each
 * CLEAR erases exactly what its warning says and nothing else; UNDO brings back the project as it was (and a second
 * UNDO the one it replaced); the UNSAVED mark follows content edits only, and survives a restart; every action stops
 * the sequencer first (STOP, ALL OFF through the ring) and the bulk edit leaves every track's seqlock even.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rp.h"
#include "../fixtures/rp_fixture.h"

/* ---- the host: files in memory, with a byte budget (0 = unlimited) ---------------------------------------------- */
#define MAXF 400
#define FMAX 12000
typedef struct { char name[32]; int len; uint8_t data[FMAX]; } file_t;
static file_t F[MAXF];
static long cap_bytes;
static uint64_t now_frames;
static file_t *find(const char *n) { for (int i = 0; i < MAXF; i++) if (F[i].name[0] && !strcmp(F[i].name, n)) return &F[i]; return 0; }
static long used_bytes(void) { long b = 0; for (int i = 0; i < MAXF; i++) if (F[i].name[0]) b += F[i].len; return b; }
static int count_prefix(const char *p) { int n = 0; for (int i = 0; i < MAXF; i++) if (F[i].name[0] && !strncmp(F[i].name, p, strlen(p))) n++; return n; }
int vibe_store_write(const char *n, const void *d, int bytes)
{
  for (const char *c = n; *c; c++) if (!((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '.' || *c == '_' || *c == '-' || *c == '/')) {
    printf("FAIL bad file name '%s'\n", n); exit(1);
  }
  if (bytes < 0 || bytes > FMAX) return -1;
  file_t *f = find(n);
  long after = used_bytes() - (f ? f->len : 0) + bytes;
  if (cap_bytes && after > cap_bytes) return -1;          /* the card is full: nothing changes, as on a real store */
  if (!f) for (int i = 0; i < MAXF && !f; i++) if (!F[i].name[0]) f = &F[i];
  if (!f) return -1;
  strcpy(f->name, n); f->len = bytes; memcpy(f->data, d, (size_t)bytes);
  return 0;
}
int vibe_store_read(const char *n, void *d, int max) { file_t *f = find(n); if (!f) return -1; int k = f->len < max ? f->len : max; memcpy(d, f->data, (size_t)k); return k; }
int vibe_store_size(const char *n) { file_t *f = find(n); return f ? f->len : -1; }
int vibe_store_delete(const char *n) { file_t *f = find(n); if (!f) return -1; f->name[0] = 0; return 0; }
void vibe_log(const char *t) { (void)t; }
uint64_t vibe_frames(void) { return now_frames; }

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static rp_project A, B, C;                                /* snapshots */
static int first_diff(const void *a, const void *b, size_t n) { const uint8_t *x = a, *y = b; for (size_t i = 0; i < n; i++) if (x[i] != y[i]) return (int)i; return -1; }
static int same_project(const rp_project *want, const char *what)
{
  int d = first_diff(want, &RP, sizeof RP);
  if (d >= 0) printf("     %s: differs at byte %d (pattern %d)\n", what, d, d / (int)sizeof(rp_pattern));
  return d < 0;
}
static void drain(void) { rp_cmd c; while (rp_cmd_pop(&c)) {} }
/* the commands an action sent, in order: STOP, ALL OFF, PATTERN (at once), KEYS RESET */
static int sent_stop_first(int open)
{
  rp_cmd c;
  int ok = rp_cmd_pop(&c) && c.type == RP_CMD_STOP;
  ok = ok && rp_cmd_pop(&c) && c.type == RP_CMD_ALL_OFF && c.track == 0xFF;
  ok = ok && rp_cmd_pop(&c) && c.type == RP_CMD_PATTERN && c.a == open && c.b == 1;
  ok = ok && rp_cmd_pop(&c) && c.type == RP_CMD_KEYS_RESET;
  drain();
  return ok;
}
static int gens_even(void) { for (int t = 0; t < RP_TRACKS; t++) if (rp_edit_gen(t) & 1u) return 0; return 1; }

static void boot(void) { RP_SR = 48000.0f; rp_core_init(); rp_store_init(); drain(); }
/* a busy project from the fixtures: three patterns, a song, settings far from the defaults */
static void busy_project(void)
{
  rp_fixture_need(FIX_POSSUM, &RP.pat[0]);
  rp_fixture_need(FIX_ACID, &RP.pat[5]);
  rp_fixture_need(FIX_BACKBONE, &RP.pat[33]);
  RP.pat[0].used = RP.pat[5].used = RP.pat[33].used = 1;
  RP.song_len = 3; RP.song_mode = 1; RP.song_loop = 1;
  RP.song[0] = (rp_song_row){ 0, 2, 0, 0 }; RP.song[1] = (rp_song_row){ 5, 1, 0x10, 0 }; RP.song[2] = (rp_song_row){ 33, 4, 0, 1 };
  RP.bpm = 131.5f; RP.mute = 0x24; RP.tempo_per_pattern = 1; RP.metronome = 1;
  RP.fx[RP_FX_SPRING_MIX] = 0.31f; RP.fx[RP_FX_MASTER] = 0.77f;
  RP.keys.arp_on = 1; RP.keys.octave = -2; RP.keys.transpose = 5;
  ST.pattern = 5;
  rp_edit_touch_global();
}

static void test_save_as_and_load(void)
{
  char name[RP_NAME_LEN + 1]; int pats = 0;
  boot();
  CHECK(rp_store_proj_slot() == 0 && !rp_store_proj_changed() && !rp_store_proj_name()[0], "a fresh start: no slot, nothing changed");
  for (int k = 1; k <= RP_SLOTS; k++) CHECK(rp_store_slot_info(k, name, 0) == RP_SLOT_EMPTY, "slot %d is not empty on an empty card", k);
  busy_project();
  CHECK(rp_store_proj_changed(), "an edit must show as UNSAVED");
  memcpy(&A, &RP, sizeof RP);
  CHECK(rp_proj_save_as(3, "my song") == 0, "SAVE AS slot 3");
  CHECK(find("rp/s3a/head.bin") && find("rp/s3a/p00.bin") && find("rp/s3a/p05.bin") && find("rp/s3a/p33.bin") && !find("rp/s3a/p01.bin"),
        "slot 3's files (head + the three patterns in use)");
  CHECK(rp_store_slot_info(3, name, &pats) == RP_SLOT_USED && !strcmp(name, "MY SONG") && pats == 3, "slot 3 info: '%s', %d patterns", name, pats);
  CHECK(rp_store_proj_slot() == 3 && !strcmp(rp_store_proj_name(), "MY SONG") && !rp_store_proj_changed(), "after SAVE AS: slot 3, saved");
  CHECK(!memcmp(&A, &RP, sizeof RP), "SAVE AS changed the working project");

  /* LOAD after other edits: bit for bit, the view stays where the player is, motion / MIDI mode are the player's */
  RP.pat[0].seq[2].step[7].note = 1; RP.bpm = 61.0f; RP.pat[12].used = 1; RP.view.track = 6; RP.keys.motion = RP_MOTION_CALM;
  rp_edit_touch_global();
  CHECK(rp_store_proj_changed(), "UNSAVED after an edit");
  drain();
  CHECK(rp_proj_load(3) == 0, "LOAD slot 3");
  CHECK(sent_stop_first(5), "LOAD: STOP, ALL OFF, then the open pattern (5) and KEYS RESET through the ring");
  CHECK(gens_even(), "every track's seqlock is even after the bulk edit");
  memcpy(&B, &A, sizeof A); B.view = RP.view; B.keys.motion = RP_MOTION_CALM;
  CHECK(same_project(&B, "load"), "LOAD did not bring slot 3 back bit for bit");
  CHECK(rp_store_proj_slot() == 3 && !rp_store_proj_changed(), "after LOAD: slot 3, nothing changed");
  rp_edit_touch_view();
  CHECK(!rp_store_proj_changed(), "moving the view (track, FOLLOW) is not an unsaved change");

  /* UNDO of the LOAD: the edited project comes back; a second UNDO (REDO) the loaded one */
  CHECK(rp_proj_undo_what() == RP_PROJ_LOAD && !rp_proj_undo_redo(), "UNDO offers the LOAD");
  memcpy(&C, &RP, sizeof RP);
  CHECK(rp_proj_undo() == 0 && rp_proj_undo_redo(), "UNDO");
  CHECK(RP.bpm == 61.0f && RP.pat[0].seq[2].step[7].note == 1 && RP.pat[12].used, "UNDO brought the edited project back");
  CHECK(rp_store_proj_changed(), "the project UNDO brought back still has its unsaved edits");
  CHECK(rp_proj_undo() == 0 && same_project(&C, "redo"), "a second UNDO brings the loaded project back");
  drain();
}

static void test_restart_keeps_identity(void)
{
  /* the working head keeps slot, name and UNSAVED across a restart */
  RP.bpm = 99.0f; rp_edit_touch_global();
  CHECK(rp_store_save() == 0, "working save");
  boot();
  CHECK(rp_store_proj_slot() == 3 && !strcmp(rp_store_proj_name(), "MY SONG") && rp_store_proj_changed() && RP.bpm == 99.0f,
        "after a restart: slot 3, MY SONG, still UNSAVED");
  CHECK(rp_proj_save() == 0 && !rp_store_proj_changed(), "SAVE to its own slot");
  CHECK(rp_store_save() == 0, "working save");
  boot();
  CHECK(rp_store_proj_slot() == 3 && !rp_store_proj_changed(), "after SAVE + a restart: saved");
}

static void test_overwrite_and_full(void)
{
  char name[RP_NAME_LEN + 1];
  boot();
  memcpy(&A, &RP, sizeof RP);                               /* what slot 3 holds now */
  RP.pat[5].sound[1].p[RP_FOLD] = 0.111f; RP.bpm = 140.0f; rp_edit_touch();
  memcpy(&B, &RP, sizeof RP);
  CHECK(rp_proj_save_as(3, "SECOND") == 0, "overwrite slot 3");
  CHECK(rp_store_slot_info(3, name, 0) == RP_SLOT_USED && !strcmp(name, "SECOND"), "slot 3 is SECOND");
  CHECK(count_prefix("rp/s3a/") + count_prefix("rp/s3b/") == 4, "one copy of slot 3 is left (%d files)", count_prefix("rp/s3a/") + count_prefix("rp/s3b/"));
  RP.bpm = 50.0f; rp_edit_touch_global();
  CHECK(rp_proj_load(3) == 0, "load SECOND");
  memcpy(&C, &B, sizeof B); C.view = RP.view;
  CHECK(same_project(&C, "overwrite"), "the overwritten slot loads the new project");

  /* a full card: the save fails, slot 3 keeps SECOND whole, the working project is untouched, nothing half written stays */
  RP.bpm = 77.0f; RP.pat[33].seq[0].step[0].note = 3; rp_edit_touch();
  memcpy(&A, &RP, sizeof RP);
  int before = count_prefix("rp/s3");
  cap_bytes = used_bytes() + 2 * 10848;                     /* room for two pattern files, not three + a head */
  CHECK(rp_proj_save_as(3, "THIRD") == -1, "a save on a full card must fail");
  CHECK(!memcmp(&A, &RP, sizeof RP), "a failed save changed the working project");
  CHECK(rp_store_slot_info(3, name, 0) == RP_SLOT_USED && !strcmp(name, "SECOND"), "a failed save damaged the old slot ('%s')", name);
  CHECK(count_prefix("rp/s3") == before, "a failed save left %d files behind", count_prefix("rp/s3") - before);
  CHECK(rp_store_proj_changed() && !strcmp(rp_store_proj_name(), "SECOND"), "after a failed save the project is still UNSAVED");
  CHECK(rp_proj_save() == -1, "SAVE on a full card fails too");
  cap_bytes = 0;
  CHECK(rp_proj_load(3) == 0 && RP.bpm == 140.0f, "the old slot still loads after the failed saves");
  CHECK(rp_proj_undo() == 0 && !memcmp(&A.pat, &RP.pat, sizeof RP.pat), "and UNDO brings the unsaved work back");
  drain();
}

static void test_damaged_and_newer(void)
{
  boot();
  busy_project();
  CHECK(rp_proj_save_as(1, "ONE") == 0, "save slot 1");
  RP.bpm = 66.0f; rp_edit_touch_global();
  memcpy(&A, &RP, sizeof RP);
  /* a flipped byte in one pattern: refused, the working project untouched */
  const char *side = find("rp/s1a/head.bin") ? "rp/s1a/" : "rp/s1b/";
  char fn[32]; snprintf(fn, sizeof fn, "%sp05.bin", side);
  file_t *p = find(fn);
  CHECK(p != 0, "slot 1 has p05");
  if (!p) return;
  p->data[500] ^= 0x10;
  CHECK(rp_proj_load(1) == RP_SLOT_DAMAGED, "a damaged pattern file must refuse the load");
  CHECK(!memcmp(&A, &RP, sizeof RP), "a refused load changed the working project");
  p->data[500] ^= 0x10;
  /* a missing pattern file: refused as well */
  { file_t keep = *p; p->name[0] = 0;
    CHECK(rp_proj_load(1) == RP_SLOT_DAMAGED && !memcmp(&A, &RP, sizeof RP), "a slot missing a pattern must refuse the load");
    *p = keep; }
  /* a damaged head: the slot reads as damaged */
  snprintf(fn, sizeof fn, "%shead.bin", side);
  file_t *h = find(fn);
  h->data[40] ^= 0xFF;
  CHECK(rp_store_slot_info(1, 0, 0) == RP_SLOT_DAMAGED && rp_proj_load(1) == RP_SLOT_DAMAGED, "a damaged head");
  CHECK(!memcmp(&A, &RP, sizeof RP), "a damaged head changed the working project");
  h->data[40] ^= 0xFF;
  /* a slot written by a newer firmware */
  h->data[4] = 9;
  CHECK(rp_store_slot_info(1, 0, 0) == RP_SLOT_NEWER && rp_proj_load(1) == RP_SLOT_NEWER, "a newer slot");
  h->data[4] = 1;
  CHECK(rp_store_slot_info(1, 0, 0) == RP_SLOT_USED && rp_proj_load(1) == 0, "the repaired slot loads again");
  /* an interrupted save: the new side has pattern files but no head yet – the old side is the slot */
  { char other[32]; snprintf(other, sizeof other, "rp/s1%c/p00.bin", side[5] == 'a' ? 'b' : 'a');
    uint8_t junk[64]; memset(junk, 0xAB, sizeof junk); vibe_store_write(other, junk, sizeof junk);
    CHECK(rp_store_slot_info(1, 0, 0) == RP_SLOT_USED && rp_proj_load(1) == 0, "a half-written other side is ignored"); }
  drain();
}

static int pattern_is_blank(const rp_pattern *p, const rp_pattern *blank) { return !memcmp(p, blank, sizeof *p); }

static void test_new_and_clears(void)
{
  static rp_pattern blank;
  rp_sound kit[RP_TRACKS];
  boot();
  busy_project();
  RP.keys.motion = RP_MOTION_CALM;
  memcpy(&A, &RP, sizeof RP);
  rp_pattern_init(&blank);
  rp_factory_kit(kit);
  CHECK(!strcmp(blank.sound[0].name, "BONGO LO") && blank.bpm == 120.0f, "the TEST blank data (tests/fixtures/factory/blank.txt)");

  /* NEW = the blank project's data (tests/fixtures/factory/new-project.txt, through the normal loader), byte for byte,
     except the two things that are the player's set-up (MOTION, the MIDI mode) and the view (where the player is) */
  static rp_project want;
  RP.keys.midi_mode = RP_MIDI_MULTI;
  CHECK(rp_factory_new(&want) == 0, "the blank project's data loads");
  want.keys.motion = RP_MOTION_CALM; want.keys.midi_mode = RP_MIDI_MULTI;
  drain();
  CHECK(rp_proj_new() == 0, "NEW");
  CHECK(sent_stop_first(0), "NEW: STOP + ALL OFF first, then pattern A01");
  want.view = RP.view;
  CHECK(same_project(&want, "new"), "NEW is the blank project's data byte for byte (but MOTION, MIDI mode and the view)");
  int nb = 0; for (int i = 0; i < RP_PATTERNS; i++) nb += pattern_is_blank(&RP.pat[i], &blank);
  CHECK(nb == RP_PATTERNS, "NEW: %d of 64 patterns equal the empty pattern", nb);
  CHECK(RP.song_len == 0 && !RP.song_mode && !RP.song_loop && !RP.tempo_per_pattern && !RP.mute && !RP.solo && !RP.metronome, "NEW: no song, no mutes");
  CHECK(RP.bpm == 100.0f, "NEW: the TEST blank project's tempo (100), not %g", (double)RP.bpm);
  CHECK(memcmp(RP.fx, A.fx, sizeof RP.fx) && RP.keys.arp_on == 0 && RP.keys.octave == 0 && RP.keys.transpose == 0,
        "NEW resets the effects and the keyboard");
  CHECK(RP.keys.motion == RP_MOTION_CALM && RP.keys.midi_mode == RP_MIDI_MULTI, "NEW keeps MOTION CALM and the MIDI mode");
  CHECK(rp_store_proj_slot() == 0 && !rp_store_proj_changed() && !rp_store_proj_name()[0], "NEW: no slot, nothing to save yet");
  CHECK(rp_proj_undo_what() == RP_PROJ_NEW && rp_proj_undo() == 0, "UNDO NEW");
  memcpy(&B, &A, sizeof A); B.view = RP.view; B.keys.midi_mode = RP_MIDI_MULTI;
  CHECK(same_project(&B, "undo new"), "UNDO NEW brings the project back bit for bit");

  /* CLEAR ALL PATTERNS: every trig, lock and lane; and the song. Kits, lengths, speeds, swing, tempos, names stay. */
  CHECK(rp_proj_clear_patterns() == 0, "CLEAR ALL PATTERNS");
  int bad = 0;
  for (int i = 0; i < RP_PATTERNS; i++) {
    const rp_pattern *p = &RP.pat[i], *o = &A.pat[i];
    if (memcmp(p->sound, o->sound, sizeof p->sound) || p->length != o->length || p->swing != o->swing || p->scale != o->scale ||
        p->bpm != o->bpm || strcmp(p->name, o->name) || p->used != o->used || p->per_track != o->per_track) bad++;
    for (int t = 0; t < RP_TRACKS; t++) {
      const rp_track_seq *q = &p->seq[t];
      if (q->length != o->seq[t].length || q->scale != o->seq[t].scale) bad++;
      for (int s = 0; s < RP_STEPS; s++) if (q->step[s].flags || q->step[s].note) bad++;
      for (int k = 0; k < RP_LOCK_LANES; k++) { if (q->lock_param[k] != 0xFF) bad++; for (int s = 0; s < RP_STEPS; s++) if (q->lock_val[k][s]) bad++; }
    }
  }
  CHECK(!bad, "CLEAR ALL PATTERNS: %d things wrong (notes left, or kits / settings touched)", bad);
  CHECK(RP.song_len == 0 && !RP.song_mode, "CLEAR ALL PATTERNS empties the song");
  CHECK(RP.bpm == A.bpm && !memcmp(RP.fx, A.fx, sizeof RP.fx) && RP.mute == A.mute, "CLEAR ALL PATTERNS keeps tempo, effects, mutes");
  CHECK(rp_store_proj_changed(), "a CLEAR is an unsaved change");
  CHECK(rp_proj_undo() == 0, "UNDO CLEAR ALL PATTERNS");
  CHECK(same_project(&B, "undo clear patterns"), "UNDO CLEAR ALL PATTERNS brings every note back");
  drain();

  /* CLEAR ALL TRACKS: every pattern's eight sounds = the blank data's kit; the notes, locks, song and settings stay */
  CHECK(rp_proj_clear_tracks() == 0, "CLEAR ALL TRACKS");
  bad = 0;
  for (int i = 0; i < RP_PATTERNS; i++) {
    if (memcmp(RP.pat[i].sound, kit, sizeof kit)) bad++;
    if (memcmp(RP.pat[i].seq, A.pat[i].seq, sizeof RP.pat[i].seq) || RP.pat[i].length != A.pat[i].length) bad++;
  }
  CHECK(!bad, "CLEAR ALL TRACKS: %d patterns wrong", bad);
  CHECK(RP.song_len == A.song_len && !memcmp(RP.song, A.song, sizeof RP.song) && RP.bpm == A.bpm, "CLEAR ALL TRACKS keeps the song and the tempo");
  CHECK(rp_proj_undo() == 0 && same_project(&B, "undo clear tracks"), "UNDO CLEAR ALL TRACKS");
  drain();

  /* LOAD FACTORY: the factory files (here the TEST factory) through the same reader */
  CHECK(rp_proj_load_factory() == 0, "LOAD FACTORY");
  CHECK(RP.bpm == 120.0f && rp_store_proj_slot() == 0 && RP.keys.motion == RP_MOTION_CALM, "LOAD FACTORY: the test factory's tempo, MOTION kept");
  CHECK(rp_proj_undo_what() == RP_PROJ_FACTORY && rp_proj_undo() == 0 && same_project(&B, "undo factory"), "UNDO LOAD FACTORY");
  drain();
}

static void test_old_working_store(void)
{
  /* a working project saved before slots existed (no META block) still loads, in no slot, counted as not saved in one */
  boot(); busy_project();
  CHECK(rp_store_save() == 0, "working save");
  memcpy(&A, &RP, sizeof RP);
  file_t *h = find("rp/head.bin");
  int meta = 1 + 1 + 1 + 4 + RP_NAME_LEN;
  CHECK(h && h->data[h->len - meta] == meta - 1, "the working head ends with its META block");
  h->len -= meta;
  { /* the frame put right: length + CRC (bitwise, independent of the firmware's) */
    uint32_t c = 0xFFFFFFFFu; int n = h->len - 16;
    for (int i = 0; i < n; i++) { c ^= h->data[16 + i]; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; }
    c = ~c;
    for (int i = 0; i < 4; i++) { h->data[8 + i] = (uint8_t)((uint32_t)n >> (8 * i)); h->data[12 + i] = (uint8_t)(c >> (8 * i)); } }
  boot();
  CHECK(!memcmp(&A.pat, &RP.pat, sizeof RP.pat) && RP.bpm == A.bpm, "an old-format working project loads");
  CHECK(rp_store_proj_slot() == 0 && rp_store_proj_changed(), "an old-format project: no slot, UNSAVED");
  drain();
}

int main(void)
{
  test_save_as_and_load();
  test_restart_keeps_identity();
  test_overwrite_and_full();
  test_damaged_and_newer();
  test_new_and_clears();
  test_old_working_store();
  printf(fails ? "FAIL test_slots (%d of %d)\n" : "PASS test_slots (%d checks)\n", fails ? fails : checks, checks);
  return fails ? 1 : 0;
}
