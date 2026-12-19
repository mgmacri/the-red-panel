/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – test_store.c: the project's storage (rp_store.c) against an in-memory card.
 *   sh tests/native/run.sh tests/native/test_store.c firmware/red-panel/rp_store.c firmware/red-panel/rp_core.c \
 *      tests/stubs/stub_params.c tests/stubs/stub_factory.c
 * What matters: a saved project comes back bit for bit; the autosave waits, then writes one file per draw; and NOTHING a
 * card can hold – cut-off files, flipped bits, a newer version, garbage with a valid checksum – crashes the loader or
 * leaves a value outside its range (1000 random corruptions, under ASan / UBSan).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "rp.h"

/* ---- the host: files in memory ------------------------------------------------------------------------------------ */
#define MAXF 80
#define FMAX 20000
typedef struct { char name[32]; int len; uint8_t data[FMAX]; } file_t;
static file_t F[MAXF], GOOD[MAXF];
static int writes, deletes, write_fails;
static uint64_t now_frames;

static file_t *find(const char *n) { for (int i = 0; i < MAXF; i++) if (F[i].name[0] && !strcmp(F[i].name, n)) return &F[i]; return 0; }
static int name_ok(const char *n)
{
  int len = (int)strlen(n);
  if (len < 1 || len > 31) return 0;
  for (int i = 0; i < len; i++) { char c = n[i]; if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-' || c == '/')) return 0; }
  return 1;
}
int vibe_store_write(const char *n, const void *d, int bytes)
{
  if (!name_ok(n)) { printf("FAIL bad file name '%s'\n", n); exit(1); }
  if (write_fails || bytes < 0 || bytes > FMAX) return -1;
  file_t *f = find(n);
  if (!f) for (int i = 0; i < MAXF && !f; i++) if (!F[i].name[0]) f = &F[i];
  if (!f) return -1;
  strcpy(f->name, n); f->len = bytes; memcpy(f->data, d, (size_t)bytes); writes++;
  return 0;
}
int vibe_store_read(const char *n, void *d, int max) { file_t *f = find(n); if (!f) return -1; int k = f->len < max ? f->len : max; memcpy(d, f->data, (size_t)k); return k; }
int vibe_store_size(const char *n) { file_t *f = find(n); return f ? f->len : -1; }
int vibe_store_delete(const char *n) { file_t *f = find(n); if (!f) return -1; f->name[0] = 0; deletes++; return 0; }
void vibe_log(const char *t) { (void)t; }
uint64_t vibe_frames(void) { return now_frames; }

/* ---- helpers --------------------------------------------------------------------------------------------------------- */
static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static uint32_t rng = 0x1234567u;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static int rndi(int a, int b) { return a + (int)(rnd() % (uint32_t)(b - a + 1)); }
static float rndf(void) { return (float)(rnd() & 0xFFFF) / 65535.0f; }

#define META (2 + 4 + RP_NAME_LEN + 1)                     /* the head's META block (ADR 0028): length byte + slot, changed, gen, name */
static uint32_t crc_ref(const uint8_t *p, int n)          /* the textbook bitwise CRC32: an independent check of the format */
{
  uint32_t c = 0xFFFFFFFFu;
  for (int i = 0; i < n; i++) { c ^= p[i]; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; }
  return ~c;
}
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t get32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void fix_frame(file_t *f)                           /* make length + CRC right again after tampering with the payload */
{
  if (f->len < 16) return;
  put32(f->data + 8, (uint32_t)(f->len - 16)); put32(f->data + 12, crc_ref(f->data + 16, f->len - 16));
}

static rp_project SNAP, FACTORY;
static rp_pattern PAT17;       /* pattern 17 as first saved (what GOOD holds) */

static void random_sound(rp_sound *s)
{
  for (int i = 0; i < RP_P_COUNT; i++) s->p[i] = rndf();
  for (int a = 0; a < RP_SRC_COUNT; a++) { s->mtx_on[a] = (uint8_t)rnd(); for (int b = 0; b < RP_DST_COUNT; b++) s->mtx_amt[a][b] = (int8_t)rndi(-100, 100); }
  for (int i = 0; i < 4; i++) s->preset_v[i] = (uint8_t)rnd();
  memset(s->name, 0, sizeof s->name); snprintf(s->name, sizeof s->name, "SND %d", rndi(0, 999));
}
static void random_pattern(rp_pattern *p)
{
  memset(p, 0, sizeof *p);
  p->used = 1; p->length = (uint8_t)rndi(1, 64); p->per_track = (uint8_t)rndi(0, 1); p->swing = (uint8_t)rndi(50, 80);
  p->scale = (uint8_t)rndi(0, 6); p->bpm = 30.0f + rndf() * 270.0f; snprintf(p->name, sizeof p->name, "PATTERN %d", rndi(0, 99));
  for (int t = 0; t < RP_TRACKS; t++) {
    random_sound(&p->sound[t]);
    rp_track_seq *q = &p->seq[t];
    for (int i = 0; i < RP_STEPS; i++) {
      rp_step *e = &q->step[i];
      e->flags = (uint8_t)rndi(0, 15); e->note = (uint8_t)rndi(0, 127); e->vel = (uint8_t)rndi(1, 127); e->len = (uint8_t)rndi(1, 255);
      e->micro = (int8_t)rndi(-23, 23); e->cond = (uint8_t)rndi(0, RP_C_COUNT - 1); e->retrig = (uint8_t)rndi(0, 8);
    }
    for (int a = 0; a < RP_LOCK_LANES; a++) {
      q->lock_param[a] = rndi(0, 2) ? (uint8_t)rndi(0, RP_P_COUNT - 1) : 0xFF;
      for (int i = 0; i < RP_STEPS; i++) q->lock_val[a][i] = (uint8_t)rnd();
    }
    q->length = (uint8_t)rndi(1, 64); q->scale = (uint8_t)rndi(0, 6);
  }
}
static void random_project(void)
{
  static const int USED[] = { 0, 1, 5, 17, 40, 63 };
  for (unsigned i = 0; i < sizeof USED / sizeof USED[0]; i++) random_pattern(&RP.pat[USED[i]]);
  for (int i = 0; i < RP_SONG_ROWS; i++) { RP.song[i].pattern = (uint8_t)rndi(0, 63); RP.song[i].repeats = (uint8_t)rndi(1, 64); RP.song[i].mutes = (uint8_t)rnd(); RP.song[i].flags = (uint8_t)rndi(0, 1); }
  RP.song_len = (uint8_t)rndi(0, 64); RP.song_loop = 1; RP.song_mode = 1; RP.tempo_per_pattern = 1;
  RP.mute = 0x5A; RP.solo = 0x04; RP.rec = 0; RP.metronome = 1; RP.bpm = 97.5f;
  for (int i = 0; i < RP_FX_COUNT; i++) RP.fx[i] = rndf();
  RP.keys = (rp_keys_cfg){ 1, RP_ARP_RANDOM, 6, 3, 77, 1, -3, 7, 2, 1, RP_MIDI_MULTI, { 0 } };
  RP.view = (rp_view){ 5, 1, 4, 2 };
  ST.pattern = 17;
}

static int finite01(float v) { return isfinite(v) && v >= 0.0f && v <= 1.0f; }
/* every value of the project inside its documented range: what the rest of the firmware relies on */
static int valid_project(const char *what)
{
  int bad = 0;
#define V(c) do { if (!(c)) { if (!bad) printf("FAIL %s: out of range: %s\n", what, #c); bad++; } } while (0)
  V(isfinite(RP.bpm) && RP.bpm >= 30.0f && RP.bpm <= 300.0f);
  for (int i = 0; i < RP_FX_COUNT; i++) V(finite01(RP.fx[i]));
  V(RP.song_len <= RP_SONG_ROWS); V(RP.song_loop <= 1); V(RP.song_mode <= 1); V(RP.tempo_per_pattern <= 1); V(RP.metronome <= 1); V(RP.rec == 0);
  for (int i = 0; i < RP_SONG_ROWS; i++) { V(RP.song[i].pattern < RP_PATTERNS); V(RP.song[i].repeats >= 1 && RP.song[i].repeats <= 64); V(RP.song[i].flags <= 1); }
  const rp_keys_cfg *k = &RP.keys;
  V(k->arp_on <= 1); V(k->arp_mode < RP_ARP_MODES); V(k->arp_rate <= 7); V(k->arp_octaves >= 1 && k->arp_octaves <= 4);
  V(k->arp_gate >= 5 && k->arp_gate <= 100); V(k->hold <= 1); V(k->octave >= -4 && k->octave <= 4);
  V(k->transpose >= -12 && k->transpose <= 12); V(k->preset <= 3); V(k->legato <= 1); V(k->midi_mode <= RP_MIDI_MULTI);
  V(RP.view.track < RP_TRACKS); V(RP.view.seq_follow <= 1); V(RP.view.mtx_row <= 4); V(RP.view.mtx_col <= 4);
  V(ST.pattern >= 0 && ST.pattern < RP_PATTERNS);
  for (int n = 0; n < RP_PATTERNS; n++) {
    const rp_pattern *p = &RP.pat[n];
    V(p->length >= 1 && p->length <= 64); V(p->per_track <= 1); V(p->swing >= 50 && p->swing <= 80); V(p->scale <= 6);
    V(isfinite(p->bpm) && p->bpm >= 30.0f && p->bpm <= 300.0f); V(memchr(p->name, 0, sizeof p->name) != 0);
    for (int t = 0; t < RP_TRACKS; t++) {
      const rp_sound *s = &p->sound[t]; const rp_track_seq *q = &p->seq[t];
      for (int i = 0; i < RP_P_COUNT; i++) V(finite01(s->p[i]));
      for (int a = 0; a < RP_SRC_COUNT; a++) for (int b = 0; b < RP_DST_COUNT; b++) V(s->mtx_amt[a][b] >= -100 && s->mtx_amt[a][b] <= 100);
      V(memchr(s->name, 0, sizeof s->name) != 0);
      for (int i = 0; i < RP_STEPS; i++) {
        const rp_step *e = &q->step[i];
        V(e->flags <= 15); V(e->note <= 127); V(e->vel >= 1 && e->vel <= 127); V(e->len >= 1);
        V(e->micro >= -23 && e->micro <= 23); V(e->cond < RP_C_COUNT); V(e->retrig <= 8);
      }
      for (int a = 0; a < RP_LOCK_LANES; a++) V(q->lock_param[a] == 0xFF || q->lock_param[a] < RP_P_COUNT);
      V(q->length >= 1 && q->length <= 64); V(q->scale <= 6);
    }
  }
#undef V
  if (bad) fails++;
  return !bad;
}

static void boot(void) { rp_core_init(); rp_store_init(); }      /* as vibe_on_init does */
static int first_diff(const void *a, const void *b, size_t n) { const uint8_t *x = a, *y = b; for (size_t i = 0; i < n; i++) if (x[i] != y[i]) return (int)i; return -1; }

int main(void)
{
  /* 1. an empty card: the factory project stays */
  rp_core_init(); memcpy(&FACTORY, &RP, sizeof RP);
  CHECK(valid_project("factory"), "the stub factory project itself is out of range");
  rp_store_init();
  CHECK(rp_store_load() == -1, "load on an empty card must say -1");
  CHECK(!memcmp(&FACTORY, &RP, sizeof RP), "an empty card changed the project");

  /* 2. save -> wipe -> load: bit for bit */
  random_project(); memcpy(&SNAP, &RP, sizeof RP); memcpy(&PAT17, &RP.pat[17], sizeof PAT17);
  CHECK(rp_store_save() == 0, "save failed");
  CHECK(find("rp/head.bin") && find("rp/p00.bin") && find("rp/p17.bin") && find("rp/p63.bin") && !find("rp/p02.bin"), "the files expected are not there");
  { file_t *h = find("rp/head.bin"); CHECK(h && get32(h->data) == 0x4C4E5052u && get32(h->data + 12) == crc_ref(h->data + 16, h->len - 16), "head frame: magic / CRC32"); }
  int w0 = writes;
  CHECK(rp_store_save() == 0 && writes == w0, "saving an unchanged project wrote %d files again", writes - w0);
  memcpy(GOOD, F, sizeof F);
  boot();
  { int d = first_diff(&SNAP, &RP, sizeof RP); CHECK(d < 0, "round trip differs at byte %d of RP (pattern %d)", d, d / (int)sizeof(rp_pattern)); }
  CHECK(ST.pattern == 17, "the open pattern was not restored (%d)", ST.pattern);
  { rp_cmd c; CHECK(rp_cmd_pop(&c) && c.type == RP_CMD_PATTERN && c.a == 17 && c.b == 1, "no RP_CMD_PATTERN for the sequencer after loading"); }
  CHECK(!rp_edit_dirty(), "a freshly loaded project is dirty");

  /* 3. the autosave: waits ~3 s after the last edit, then at most one file per draw, then everything is stored */
  now_frames = 1000; RP_SR = 48000.0f;
  RP.pat[5].sound[2].p[RP_FOLD] = 0.123f; RP.pat[40].seq[1].step[3].note = 99; RP.fx[RP_FX_MASTER] = 0.5f; ST.pattern = 5; rp_edit_touch();
  w0 = writes;
  for (int i = 0; i < 50; i++) { now_frames += 2000; rp_store_tick(); }             /* ~2.1 s */
  CHECK(writes == w0, "the autosave wrote before the 3 s were over");
  RP.bpm = 133.0f; rp_edit_touch(); rp_store_tick();                                 /* another edit: the wait starts again */
  for (int i = 0; i < 50; i++) { now_frames += 2000; rp_store_tick(); }
  CHECK(writes == w0, "an edit did not restart the autosave's wait");
  int most = 0, ticks = 0;
  for (; ticks < 200; ticks++) { int b = writes; now_frames += 2000; rp_store_tick(); if (writes - b > most) most = writes - b; }
  CHECK(most == 1, "the autosave wrote %d files in one draw (1 at most)", most);
  CHECK(writes - w0 >= 3 && writes - w0 <= 8, "the autosave wrote %d files (the changed ones were expected)", writes - w0);
  memcpy(&SNAP, &RP, sizeof RP);
  boot();
  { int d = first_diff(&SNAP, &RP, sizeof RP); CHECK(d < 0, "after the autosave the project differs at byte %d", d); }
  CHECK(ST.pattern == 5, "autosave: the open pattern (%d)", ST.pattern);
  /* a host whose audio stands still: the wait counted in draws */
  rp_edit_touch(); RP.bpm = 61.0f; w0 = writes;
  for (int i = 0; i < 400; i++) rp_store_tick();
  CHECK(writes > w0, "no autosave while the host's audio clock stands still");

  /* 3b. dirty means UNSAVED: it stays set until a walk has completed; an edit arriving during a walk (to a file the
         walk already passed) and a refused write both bring another walk */
  boot(); now_frames = 1000;
  RP.pat[1].seq[0].step[0].note = 11; ST.pattern = 1; rp_edit_touch(); rp_store_tick();
  CHECK(rp_edit_dirty(), "the project must stay dirty until it is saved");
  w0 = writes;
  for (int i = 0; i < 400 && writes == w0; i++) { now_frames += 2000; rp_store_tick(); }       /* the walk's first write: p01 */
  CHECK(writes == w0 + 1 && rp_edit_dirty(), "mid-walk: one file written, still dirty");
  ST.pattern = 0; RP.pat[0].seq[0].step[0].note = 22; rp_edit_touch(); ST.pattern = 1;        /* p00: behind the walk */
  for (int i = 0; i < 30; i++) { now_frames += 2000; rp_store_tick(); }                         /* the walk ends, 1.2 s */
  CHECK(rp_edit_dirty(), "an edit during the walk was forgotten when the walk ended");
  for (int i = 0; i < 200; i++) { now_frames += 2000; rp_store_tick(); }
  CHECK(!rp_edit_dirty(), "a completed autosave must leave the project clean");
  boot(); CHECK(RP.pat[0].seq[0].step[0].note == 22 && RP.pat[1].seq[0].step[0].note == 11, "the edit made during a walk was not saved");
  now_frames = 1000; RP.bpm = 77.0f; rp_edit_touch_global(); write_fails = 1;
  for (int i = 0; i < 200; i++) { now_frames += 2000; rp_store_tick(); }
  CHECK(rp_edit_dirty(), "a refused autosave must leave the project dirty");
  write_fails = 0;
  for (int i = 0; i < 200; i++) { now_frames += 2000; rp_store_tick(); }
  CHECK(!rp_edit_dirty(), "the autosave did not try again after a refused write");
  boot(); CHECK(RP.bpm == 77.0f, "the retried autosave did not store the tempo");
  { int used = RP.pat[1].used; ST.pattern = 1; RP.pat[1].used = 0; rp_edit_touch_global();
    CHECK(RP.pat[1].used == 0, "rp_edit_touch_global marked the open pattern used"); RP.pat[1].used = (uint8_t)used; }

  /* 4. a pattern that falls out of use loses its file on the next save; a full card reports failure */
  boot(); RP.pat[40].used = 0; deletes = 0;
  CHECK(rp_store_save() == 0 && deletes == 1 && !find("rp/p40.bin"), "the unused pattern's file was not deleted");
  boot(); CHECK(!RP.pat[40].used, "an unused pattern came back");
  RP.bpm = 200.0f; write_fails = 1; CHECK(rp_store_save() == -1, "a failing write must be reported"); write_fails = 0;
  CHECK(rp_store_save() == 0, "the save after a failed one");
  boot(); CHECK(RP.bpm == 200.0f, "the retried save did not store the tempo");

  /* 5. cut-off files */
  memcpy(F, GOOD, sizeof F);
  { file_t *h = find("rp/head.bin"); int full = h->len;
    for (int n = 0; n < full; n += (n < 40 ? 1 : 7)) {
      memcpy(F, GOOD, sizeof F); find("rp/head.bin")->len = n; rp_core_init();
      CHECK(rp_store_load() == -1, "a head cut to %d bytes was accepted", n);
      CHECK(!memcmp(&FACTORY, &RP, sizeof RP), "a head cut to %d bytes changed the project", n);
    }
    for (int n = full - META - 4; n < full - META; n++) {         /* cut inside the view block, frame put right: only the view is lost */
      memcpy(F, GOOD, sizeof F); file_t *h = find("rp/head.bin"); h->len = n; fix_frame(h); rp_core_init();
      CHECK(rp_store_load() == 0 && RP.mute == 0x5A && RP.view.track == 0, "a head cut inside its view block (%d bytes)", n);
    }
    for (int n = full - META + 1; n < full; n++) {                /* cut inside the META block (ADR 0028): only the name / slot is lost */
      memcpy(F, GOOD, sizeof F); file_t *h = find("rp/head.bin"); h->len = n; fix_frame(h); rp_core_init();
      CHECK(rp_store_load() == 0 && RP.mute == 0x5A && RP.view.track == 5 && rp_store_proj_slot() == 0,
            "a head cut inside its META block (%d bytes)", n);
    } }
  { memcpy(F, GOOD, sizeof F); file_t *p = find("rp/p17.bin"); p->len -= 100; rp_core_init();
    CHECK(rp_store_load() == 0, "a damaged pattern must not reject the whole project");
    CHECK(!memcmp(&FACTORY.pat[17], &RP.pat[17], sizeof(rp_pattern)), "a cut-off pattern was half loaded");
    CHECK(RP.pat[5].used && RP.mute == 0x5A, "the rest of the project did not load next to a damaged pattern"); }

  /* 6. versions: a newer head keeps the factory project; version 0 and a foreign magic are damage */
  { memcpy(F, GOOD, sizeof F); file_t *h = find("rp/head.bin"); h->data[4] = 99; rp_core_init();
    CHECK(rp_store_load() == -1 && !memcmp(&FACTORY, &RP, sizeof RP), "a head of a newer version was loaded");
    h->data[4] = 0; rp_core_init(); CHECK(rp_store_load() == -1, "version 0 was loaded");
    h->data[4] = 1; h->data[0] ^= 0xFF; rp_core_init(); CHECK(rp_store_load() == -1, "a foreign magic was loaded");
    memcpy(F, GOOD, sizeof F); find("rp/p05.bin")->data[4] = 2; rp_core_init();
    CHECK(rp_store_load() == 0 && !memcmp(&FACTORY.pat[5], &RP.pat[5], sizeof(rp_pattern)), "a pattern of a newer version was loaded");
    memcpy(F, GOOD, sizeof F); find("rp/p05.bin")->data[6] = 1; rp_core_init();
    CHECK(rp_store_load() == 0 && !memcmp(&FACTORY.pat[5], &RP.pat[5], sizeof(rp_pattern)), "a file of the wrong kind was loaded as a pattern"); }

  /* 6b. the head's later additions: the MIDI mode (a keyboard byte that used to be 0) and the trailing view block.
         A head from before them loads (OMNI, a fresh view); one from a newer firmware with a longer view block too. */
  { memcpy(F, GOOD, sizeof F); boot();
    static rp_project want; memcpy(&want, &RP, sizeof RP);
    CHECK(RP.keys.midi_mode == RP_MIDI_MULTI && RP.view.track == 5 && RP.view.seq_follow == 1 && RP.view.mtx_row == 4 && RP.view.mtx_col == 2,
          "midi mode / view did not round trip");
    file_t *h = find("rp/head.bin"); const int keys10 = 16 + 4 + 4 + RP_FX_COUNT * 4 + 10;
    CHECK(h->data[h->len - META - 5] == 4 && h->data[h->len - META] == META - 1 && h->data[keys10] == RP_MIDI_MULTI,
          "head layout: view block, then the META block last; midi mode at keys byte 10");
    h->len -= 5 + META; h->data[keys10] = 0; fix_frame(h);                                      /* = a head written before both */
    boot();
    want.keys.midi_mode = RP_MIDI_OMNI; memset(&want.view, 0, sizeof want.view);
    { int d = first_diff(&want, &RP, sizeof RP); CHECK(d < 0, "an old head (no view block) loads differently at byte %d", d); }
    CHECK(rp_store_proj_slot() == 0 && rp_store_proj_changed(), "a head from before slots: in no slot, counted as not saved in one");
    memcpy(F, GOOD, sizeof F); h = find("rp/head.bin"); h->len -= META;
    h->data[h->len - 5] = 9; for (int i = 0; i < 5; i++) h->data[h->len++] = 0xEE; fix_frame(h);   /* a newer, longer view block */
    boot(); CHECK(RP.view.track == 5 && RP.view.mtx_col == 2 && RP.keys.midi_mode == RP_MIDI_MULTI, "a longer view block was not read");
    valid_project("longer view block"); }

  /* 7. valid checksum, impossible values: all clamped */
  { memcpy(F, GOOD, sizeof F);
    file_t *p = find("rp/p01.bin"); memset(p->data + 24, 0xFF, (size_t)(p->len - 24)); fix_frame(p);     /* NaNs, 255s (dims kept) */
    file_t *h = find("rp/head.bin"); memset(h->data + 20, 0xFF, (size_t)(h->len - 20)); fix_frame(h);
    boot();
    valid_project("all-ones payload");
    CHECK(RP.pat[1].used && RP.pat[1].sound[3].p[RP_LEVEL] == RP_PARAM[RP_LEVEL].def, "a NaN parameter must become its default");
    memcpy(F, GOOD, sizeof F); p = find("rp/p01.bin"); memset(p->data + 24, 0x00, (size_t)(p->len - 24)); fix_frame(p);
    h = find("rp/head.bin"); memset(h->data + 20, 0x00, (size_t)(h->len - 20)); fix_frame(h);
    boot(); valid_project("all-zero payload"); }

  /* 8. forward / backward compatibility: files with fewer (older firmware) and more (newer) parameters per sound */
  { memcpy(F, GOOD, sizeof F);
    static file_t orig; static uint8_t out[FMAX];
    const file_t *p = &orig; orig = *find("rp/p17.bin");                                       /* a copy: F is rewritten below */
    const int per_track = RP_P_COUNT * 4 + RP_SRC_COUNT * RP_DST_COUNT + RP_SRC_COUNT + 4 + 12 + RP_STEPS * 8 + RP_LOCK_LANES + RP_LOCK_LANES * RP_STEPS + 2;
    const int head = 16 + 8 + 4 + 4 + 16;
    CHECK(p->len == head + RP_TRACKS * per_track, "pattern file size %d, expected %d (the layout this test knows)", p->len, head + RP_TRACKS * per_track);
    /* -3 / +2: a few parameters fewer / more; RP_SERIES + 1 - RP_P_COUNT: a file saved before the noise and the function
       generator were appended (49 per sound; notes/noise-fg.md) – they must load at their defaults */
    static const int DELTA[3] = { -3, 2, RP_SERIES + 1 - RP_P_COUNT };
    CHECK(RP_SERIES + 1 == 49 && RP_P_COUNT > 49, "the layout this test knows: 49 parameters before the noise / FG");
    for (int di = 0; di < 3; di++) {
      int delta = DELTA[di];
      int o = head; memcpy(out, p->data, (size_t)head); out[16 + 1] = (uint8_t)(RP_P_COUNT + delta);
      for (int t = 0; t < RP_TRACKS; t++) {
        const uint8_t *src = p->data + head + t * per_track;
        int keep = (RP_P_COUNT + (delta < 0 ? delta : 0)) * 4;
        memcpy(out + o, src, (size_t)keep); o += keep;
        for (int i = 0; i < delta * 4; i++) out[o++] = 0x3F;                                   /* parameters this firmware does not know */
        memcpy(out + o, src + RP_P_COUNT * 4, (size_t)(per_track - RP_P_COUNT * 4)); o += per_track - RP_P_COUNT * 4;
      }
      memcpy(F, GOOD, sizeof F); file_t *q = find("rp/p17.bin"); memcpy(q->data, out, (size_t)o); q->len = o; fix_frame(q);
      boot();
      const rp_pattern *a = &PAT17, *b = &RP.pat[17];
      int same = 1;
      for (int t = 0; t < RP_TRACKS; t++) {
        for (int i = 0; i < RP_P_COUNT + (delta < 0 ? delta : 0); i++) if (a->sound[t].p[i] != b->sound[t].p[i]) same = 0;
        if (delta < 0) for (int i = RP_P_COUNT + delta; i < RP_P_COUNT; i++) CHECK(b->sound[t].p[i] == RP_PARAM[i].def, "a parameter missing in an older file must get its default (track %d, %d)", t, i);
        if (memcmp(&a->seq[t], &b->seq[t], sizeof a->seq[t]) || memcmp(a->sound[t].mtx_amt, b->sound[t].mtx_amt, sizeof a->sound[t].mtx_amt) || strcmp(a->sound[t].name, b->sound[t].name)) same = 0;
      }
      CHECK(b->used && same, "a pattern with %d parameters per sound (this firmware: %d) did not load as written", RP_P_COUNT + delta, RP_P_COUNT);
      valid_project("other parameter count");
    } }

  /* 9. fuzz: 1000 random corruptions of a good card – half of them with the checksum put right again, so the parser
        itself (not only the CRC) meets the garbage. Whatever happens: no crash, everything in range, and it saves. */
  for (int it = 0; it < 1000; it++) {
    memcpy(F, GOOD, sizeof F);
    int nf = 0, idx[MAXF];
    for (int i = 0; i < MAXF; i++) if (F[i].name[0]) idx[nf++] = i;
    for (int k = rndi(1, 3); k > 0; k--) {
      file_t *f = &F[idx[rndi(0, nf - 1)]];
      switch (rndi(0, 5)) {
      case 0: f->len = rndi(0, f->len); break;                                                               /* cut off */
      case 1: for (int n = rndi(1, 8); n > 0; n--) f->data[rndi(0, f->len - 1)] ^= (uint8_t)(1 << rndi(0, 7)); break;   /* bit flips */
      case 2: for (int n = rndi(1, 64), at = rndi(0, f->len - 1); n > 0 && at < f->len; n--, at++) f->data[at] = (uint8_t)rnd(); break;   /* a burst */
      case 3: for (int i = 16; i < f->len; i++) if (!rndi(0, 9)) f->data[i] = (uint8_t)rnd(); break;       /* 10 % noise */
      case 4: for (int i = 16; i < 24 && i < f->len; i++) f->data[i] = (uint8_t)rnd(); break;              /* the dimensions */
      default: f->len = rndi(f->len, FMAX); for (int i = 0; i < 200; i++) f->data[rndi(0, f->len - 1)] = (uint8_t)rnd(); break;   /* longer */
      }
      if (rndi(0, 1)) fix_frame(f);
    }
    boot();
    if (!valid_project("fuzz")) { printf("     (iteration %d)\n", it); break; }
    if (rp_store_save() != 0) { CHECK(0, "fuzz %d: the project did not save after a damaged load", it); break; }
    boot();
    if (!valid_project("fuzz, reloaded")) { printf("     (iteration %d)\n", it); break; }
  }

  printf(fails ? "FAIL test_store (%d)\n" : "PASS test_store\n", fails);
  return fails ? 1 : 0;
}
