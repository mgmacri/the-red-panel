/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_store.c: the project on the host's storage (vibe_store_*). Control flow only, never from audio.
 *
 * What it models: a card with one small file per thing that changes on its own.
 *   rp/head.bin      the globals: tempo, the two effects, the keyboard, the song, mutes, which patterns are in use,
 *                    and (a trailing block, length first) RP.view: where the player was – selected track, FOLLOW, the
 *                    router's window. Files written before the block existed simply end after the song: they load with
 *                    the view of a fresh start; older firmware stops reading before the block. Format version stays 1.
 *   rp/p<NN>.bin     one file per USED pattern (kit + 8 track sequences, ~10.5 KB)
 *   rp/sounds.bin    (factory only, kind 3) the sound library: the sounds the browse offers, in order
 *   rp/blank.bin     (factory only, kind 4) the empty pattern: lengths, speed, swing, tempo and its kit, by sound name
 * The factory project is these same files, built into the firmware (rp_factory.h, ADR 0026): rp_store_load_files()
 * reads them through the loader below, exactly as a saved project is read. Kinds 3 and 4 are never written to a card.
 * Every file is  [magic "RPNL"][version u16][kind u16][payload bytes u32][CRC32 of the payload u32]  + the payload.
 *
 * Why it is written field by field and not as a dump of the structs:
 *   - the payload starts with the DIMENSIONS it was written with (how many params, steps, lanes, fx …). A firmware
 *     that has appended parameters since reads the old ones and gives the new ones their RP_PARAM default; one that
 *     reads a file from a NEWER firmware of the same version skips what it does not know. Enum order is permanent.
 *   - nothing read is trusted: size, magic, version, kind, length and CRC first, then EVERY value is clamped into its
 *     range (a damaged card must never crash the instrument or put a NaN into a parameter).
 *   - a file that fails is left out: that pattern keeps what the factory project has there. An unknown (newer) version
 *     of the head keeps the whole factory project.
 *
 * Saving: rp_store_save() writes everything that differs from what is known to be stored, in one call (VIBE_EV_SAVE:
 * the host reads the files right after). rp_store_tick() is the autosave: ~3 s after the last edit it walks the files
 * and writes AT MOST ONE per draw, so a draw never takes long. The project counts as dirty (rp_edit_dirty) until a walk
 * has COMPLETED without an error and no edit came in meanwhile; an edit during a walk, or a failed write, brings
 * another walk ~3 s later.
 */
#include "rp_factory.h"

#define ST_MAGIC     0x4C4E5052u     /* "RPNL", little endian */
#define ST_VERSION   1
#define KIND_HEAD    1
#define KIND_PATTERN 2
#define KIND_SOUNDS  3               /* appended (ADR 0026): the factory's sound library */
#define KIND_BLANK   4               /* appended (ADR 0026): the factory's empty pattern */
#define NAME_SOUNDS  "rp/sounds.bin"
#define NAME_BLANK   "rp/blank.bin"
#define SND_NAME     12              /* bytes of a sound's name in a file (rp_sound.name) */
#define HDR          16
#define BUF_MAX      16384           /* one pattern is ~10.6 KB; the writer refuses to overrun (the save then fails) */
#define N_FILES      (RP_PATTERNS + 1)
#define F_HEAD       RP_PATTERNS     /* index of the head in the tables below */
#define AUTOSAVE_S   3.0f
#define AUTOSAVE_DRAWS 300           /* the same wait counted in draws, for a host whose audio stands still */
#define STEP_BYTES   8
#define KEYS_BYTES   12
#define VIEW_BYTES   4

static uint8_t  buf[BUF_MAX];
static uint32_t saved_crc[N_FILES];  /* what we last wrote … */
static uint16_t saved_len[N_FILES];
static uint8_t  on_disk[N_FILES];    /* … 1 = and know to be there in exactly that form */
static uint8_t  exists[RP_PATTERNS]; /* 1 = a pattern file is (probably) in the store – to delete it when it falls out of use */
static rp_pattern tmp_pat;           /* a pattern is read here first: a file that fails halfway changes nothing */
static int      loaded_pattern;      /* the pattern that was open when the project was saved */

static int      pending;             /* edits wait for the autosave */
static int      pass = -1;           /* the autosave's walk: next file index, -1 = idle */
static int      seen_edits;          /* rp_edit_dirty() when the autosave last looked */
static int      walk_edits;          /* … when the running walk began: what it saves */
static int      walk_err;            /* a write of the running walk failed */
static uint64_t edit_frame;
static uint32_t draws, edit_draw;

/* ---- CRC32 (IEEE), a nibble at a time: constant data only, nothing to build at load time ------------------------- */
static uint32_t crc32(const uint8_t *p, int n)
{
  static const uint32_t T[16] = { 0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
                                  0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu };
  uint32_t c = 0xFFFFFFFFu;
  for (int i = 0; i < n; i++) { c ^= p[i]; c = T[c & 15] ^ (c >> 4); c = T[c & 15] ^ (c >> 4); }
  return c ^ 0xFFFFFFFFu;
}

/* ---- a bounded little-endian writer and reader over buf ----------------------------------------------------------- */
static int wpos, wfail;
static void w8(int v) { if (wpos < BUF_MAX) buf[wpos++] = (uint8_t)v; else wfail = 1; }
static void w16(uint32_t v) { w8((int)(v & 255)); w8((int)(v >> 8 & 255)); }
static void w32(uint32_t v) { w16(v & 0xFFFFu); w16(v >> 16); }
static void wf(float f) { union { float f; uint32_t u; } x; x.f = f; w32(x.u); }
static void wbytes(const void *p, int n) { const uint8_t *b = (const uint8_t *)p; for (int i = 0; i < n; i++) w8(b[i]); }
static void wbegin(void) { wpos = HDR; wfail = 0; }
static int wend(int kind)                 /* fills the frame's header; returns the file's length or -1 */
{
  if (wfail) return -1;
  int n = wpos, len = n - HDR;
  uint32_t crc = crc32(buf + HDR, len);
  wpos = 0; w32(ST_MAGIC); w16(ST_VERSION); w16((uint32_t)kind); w32((uint32_t)len); w32(crc);
  wpos = n;
  return n;
}

static int rpos, rend, rfail;
static int r8(void) { if (rpos < rend) return buf[rpos++]; rfail = 1; return 0; }
static uint32_t r16(void) { uint32_t a = (uint32_t)r8(); return a | (uint32_t)r8() << 8; }
static uint32_t r32(void) { uint32_t a = r16(); return a | r16() << 16; }
static void rskip(int n) { if (n < 0 || n > rend - rpos) { rfail = 1; rpos = rend; } else rpos += n; }

/* ---- clamps: every loaded value goes through one of these --------------------------------------------------------- */
static int ci(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
static float rfloat(float lo, float hi, float def)        /* a float in range, or `def` for a NaN / infinity */
{
  union { float f; uint32_t u; } x; x.u = r32();
  if ((x.u & 0x7F800000u) == 0x7F800000u) return def;
  return x.f < lo ? lo : (x.f > hi ? hi : x.f);
}
static float def01(float d) { return d >= 0.0f && d <= 1.0f ? d : 0.5f; }
static void rname(char *d, int mine, int theirs)          /* text: printable ASCII, always terminated */
{
  for (int i = 0; i < theirs; i++) { int c = r8(); if (i < mine) d[i] = (char)(c == 0 ? 0 : (c < 32 || c > 126 ? ' ' : c)); }
  for (int i = theirs; i < mine; i++) d[i] = 0;
  d[mine - 1] = 0;
}

static void fname(int idx, char *n)
{
  if (idx == F_HEAD) { strcpy(n, "rp/head.bin"); return; }
  strcpy(n, "rp/p00.bin");
  n[4] = (char)('0' + idx / 10); n[5] = (char)('0' + idx % 10);
}

/* ---- where files are read from: the host's store, or files in memory (the factory's, rp_factory.h) ------------- */
static const rp_file *src_files;     /* 0 = the host's store (vibe_store_*) */
static int src_n;
static const rp_file *src_find(const char *name)
{
  for (int i = 0; i < src_n; i++) if (!strcmp(src_files[i].name, name)) return &src_files[i];
  return 0;
}
static int src_size(const char *name)
{
  if (!src_files) return vibe_store_size(name);
  const rp_file *f = src_find(name);
  return f ? (int)f->size : -1;
}
static int src_read(const char *name, uint8_t *d, int max)
{
  if (!src_files) return vibe_store_read(name, d, max);
  const rp_file *f = src_find(name);
  if (!f) return -1;
  int n = (int)f->size < max ? (int)f->size : max;
  for (int i = 0; i < n; i++) d[i] = f->data[i];
  return n;
}

/* ---- writing -------------------------------------------------------------------------------------------------------- */
static void put_sound(const rp_sound *s)
{
  for (int i = 0; i < RP_P_COUNT; i++) wf(s->p[i]);
  wbytes(s->mtx_amt, RP_SRC_COUNT * RP_DST_COUNT);
  wbytes(s->mtx_on, RP_SRC_COUNT);
  wbytes(s->preset_v, 4);
  wbytes(s->name, SND_NAME);
}

static int put_pattern(int idx)
{
  const rp_pattern *p = &RP.pat[idx];
  wbegin();
  w8(RP_TRACKS); w8(RP_P_COUNT); w8(RP_STEPS); w8(RP_LOCK_LANES);
  w8(RP_SRC_COUNT); w8(RP_DST_COUNT); w8(STEP_BYTES); w8((int)sizeof p->name);
  w8(p->length); w8(p->per_track); w8(p->swing); w8(p->scale);
  wf(p->bpm);
  wbytes(p->name, (int)sizeof p->name);
  for (int t = 0; t < RP_TRACKS; t++) {
    const rp_sound *s = &p->sound[t];
    const rp_track_seq *q = &p->seq[t];
    put_sound(s);
    for (int i = 0; i < RP_STEPS; i++) {
      const rp_step *e = &q->step[i];
      w8(e->flags); w8(e->note); w8(e->vel); w8(e->len); w8((uint8_t)e->micro); w8(e->cond); w8(e->retrig); w8(0);
    }
    wbytes(q->lock_param, RP_LOCK_LANES);
    wbytes(q->lock_val, RP_LOCK_LANES * RP_STEPS);
    w8(q->length); w8(q->scale);
  }
  return wend(KIND_PATTERN);
}

static int put_head(void)
{
  wbegin();
  w8(RP_FX_COUNT); w8(RP_SONG_ROWS); w8(RP_PATTERNS); w8(KEYS_BYTES);
  wf(RP.bpm);
  for (int i = 0; i < RP_FX_COUNT; i++) wf(RP.fx[i]);
  const rp_keys_cfg *k = &RP.keys;
  w8(k->arp_on); w8(k->arp_mode); w8(k->arp_rate); w8(k->arp_octaves); w8(k->arp_gate); w8(k->hold);
  w8((uint8_t)k->octave); w8((uint8_t)k->transpose); w8(k->preset); w8(k->legato); w8(k->midi_mode); w8(k->motion);
  w8(RP.song_len); w8(RP.song_loop); w8(RP.song_mode); w8(RP.tempo_per_pattern);
  w8(RP.mute); w8(RP.solo); w8(RP.metronome); w8(ci(ST.pattern, 0, RP_PATTERNS - 1));
  for (int b = 0; b < (RP_PATTERNS + 7) / 8; b++) {
    int m = 0;
    for (int i = 0; i < 8 && b * 8 + i < RP_PATTERNS; i++) if (RP.pat[b * 8 + i].used) m |= 1 << i;
    w8(m);
  }
  for (int i = 0; i < RP_SONG_ROWS; i++) { const rp_song_row *r = &RP.song[i]; w8(r->pattern); w8(r->repeats); w8(r->mutes); w8(r->flags); }
  w8(VIEW_BYTES); w8(RP.view.track); w8(RP.view.seq_follow); w8(RP.view.mtx_row); w8(RP.view.mtx_col);
  return wend(KIND_HEAD);
}

/* the factory's sound library: dimensions, the count, then each sound as a pattern stores it */
static int put_library(const rp_sound *lib, int n)
{
  wbegin();
  w8(RP_P_COUNT); w8(RP_SRC_COUNT); w8(RP_DST_COUNT); w8(SND_NAME);
  w16((uint32_t)n);
  for (int i = 0; i < n; i++) put_sound(&lib[i]);
  return wend(KIND_SOUNDS);
}

/* the factory's empty pattern: the pattern's settings, then per track its length, speed and the kit's sound name */
static int put_blank(const rp_blank *b)
{
  wbegin();
  w8(RP_TRACKS); w8(SND_NAME);
  w8(b->length); w8(b->per_track); w8(b->swing); w8(b->scale);
  wf(b->bpm);
  for (int t = 0; t < RP_TRACKS; t++) { w8(b->trk_length[t]); w8(b->trk_scale[t]); wbytes(b->kit[t], SND_NAME); }
  return wend(KIND_BLANK);
}

static int write_named(const char *name, int n)
{
  if (n < 0) return -1;
  return vibe_store_write(name, buf, n) != 0 ? -1 : 0;
}
int rp_store_save_library(const rp_sound *lib, int n) { return n < 0 || n > 0xFFFF ? -1 : write_named(NAME_SOUNDS, put_library(lib, n)); }
int rp_store_save_blank(const rp_blank *b) { return write_named(NAME_BLANK, put_blank(b)); }

/* 1 = written, 0 = the store has exactly this already, -1 = failed */
static int save_file(int idx)
{
  char name[16];
  int n = idx == F_HEAD ? put_head() : put_pattern(idx);
  if (n < 0) return -1;
  uint32_t crc = crc32(buf + HDR, n - HDR);
  if (on_disk[idx] && saved_crc[idx] == crc && saved_len[idx] == (uint16_t)n) return 0;
  fname(idx, name);
  if (vibe_store_write(name, buf, n) != 0) { on_disk[idx] = 0; return -1; }
  saved_crc[idx] = crc; saved_len[idx] = (uint16_t)n; on_disk[idx] = 1;
  if (idx != F_HEAD) exists[idx] = 1;
  return 1;
}

int rp_store_save(void)
{
  int err = 0;
  for (int i = 0; i < RP_PATTERNS; i++) {
    if (RP.pat[i].used) { if (save_file(i) < 0) err = -1; }
    else if (exists[i]) { char name[16]; fname(i, name); vibe_store_delete(name); exists[i] = 0; on_disk[i] = 0; }
  }
  if (save_file(F_HEAD) < 0) err = -1;    /* the head last: it names only patterns that are there */
  if (!err) { rp_edit_clean(); seen_edits = 0; pending = 0; pass = -1; }
  return err;
}

/* ---- reading -------------------------------------------------------------------------------------------------------- */
/* reads + checks a file's frame into buf; the payload is then buf[HDR .. rend). 0 = ok, -1 = no such file, -2 = damaged,
   -3 = written by a newer firmware */
static int get_frame_named(const char *name, int kind)
{
  int sz = src_size(name);
  if (sz < 0) return -1;
  if (sz < HDR || sz > BUF_MAX) return -2;
  int n = src_read(name, buf, BUF_MAX);
  if (n != sz) return n < 0 ? -1 : -2;
  rpos = 0; rend = n; rfail = 0;
  uint32_t magic = r32(), ver = r16(), k = r16(), len = r32(), crc = r32();
  if (magic != ST_MAGIC) return -2;
  if (ver > ST_VERSION) return -3;
  if (ver < 1 || k != (uint32_t)kind || len != (uint32_t)(n - HDR)) return -2;
  if (crc32(buf + HDR, n - HDR) != crc) return -2;
  return 0;
}
static int get_frame(int idx, int kind) { char name[16]; fname(idx, name); return get_frame_named(name, kind); }

static void get_step(rp_step *e, int bytes)
{
  int v[STEP_BYTES];
  for (int i = 0; i < STEP_BYTES; i++) v[i] = r8();
  rskip(bytes - STEP_BYTES);
  if (!e) return;
  e->flags = (uint8_t)(v[0] & (RP_ST_TRIG | RP_ST_LOCK | RP_ST_SLIDE | RP_ST_ACCENT));
  e->note = (uint8_t)ci(v[1], 0, 127);
  e->vel = (uint8_t)ci(v[2], 1, 127);
  e->len = (uint8_t)ci(v[3], 1, 255);
  e->micro = (int8_t)ci((int8_t)v[4], -23, 23);
  e->cond = (uint8_t)(v[5] < RP_C_COUNT ? v[5] : RP_C_NONE);
  e->retrig = (uint8_t)ci(v[6], 0, 8);
  e->rsv = 0;
}

/* one sound as put_sound() wrote it, with the file's dimensions; s = 0 skips it */
static void get_sound(rp_sound *s, int np, int nsrc, int ndst, int nname)
{
  for (int i = 0; i < np; i++) {
    float d = i < RP_P_COUNT ? def01(RP_PARAM[i].def) : 0.0f, v = rfloat(0.0f, 1.0f, d);
    if (s && i < RP_P_COUNT) s->p[i] = v;
  }
  if (s) for (int i = np; i < RP_P_COUNT; i++) s->p[i] = def01(RP_PARAM[i].def);   /* parameters appended since */
  for (int a = 0; a < nsrc; a++)
    for (int b = 0; b < ndst; b++) {
      int v = ci((int8_t)r8(), -100, 100);
      if (s && a < RP_SRC_COUNT && b < RP_DST_COUNT) s->mtx_amt[a][b] = (int8_t)v;
    }
  for (int a = 0; a < nsrc; a++) { int v = r8(); if (s && a < RP_SRC_COUNT) s->mtx_on[a] = (uint8_t)(v & ((1 << RP_DST_COUNT) - 1)); }
  for (int i = 0; i < 4; i++) { int v = r8(); if (s) s->preset_v[i] = (uint8_t)v; }
  if (s) rname(s->name, SND_NAME, nname); else rskip(nname);
}

static int get_pattern(int idx)
{
  int r = get_frame(idx, KIND_PATTERN);
  if (r) return r;
  rp_pattern *p = &tmp_pat;
  rp_pattern_init(p);                                   /* what the file does not bring stays an empty pattern's */
  int nt = r8(), np = r8(), ns = r8(), nl = r8(), nsrc = r8(), ndst = r8(), sb = r8(), nn = r8();
  if (rfail || sb < STEP_BYTES || nt < 1 || ns < 1) return -2;
  p->length = (uint8_t)ci(r8(), 1, RP_STEPS);
  p->per_track = (uint8_t)(r8() ? 1 : 0);
  p->swing = (uint8_t)ci(r8(), 50, 80);
  p->scale = (uint8_t)ci(r8(), 0, 6);
  p->bpm = rfloat(30.0f, 300.0f, 120.0f);
  rname(p->name, (int)sizeof p->name, nn);
  for (int t = 0; t < nt && !rfail; t++) {
    rp_sound *s = t < RP_TRACKS ? &p->sound[t] : 0;
    rp_track_seq *q = t < RP_TRACKS ? &p->seq[t] : 0;
    get_sound(s, np, nsrc, ndst, SND_NAME);
    for (int i = 0; i < ns && !rfail; i++) get_step(q && i < RP_STEPS ? &q->step[i] : 0, sb);
    for (int a = 0; a < nl; a++) {
      int v = r8();
      if (q && a < RP_LOCK_LANES) q->lock_param[a] = (uint8_t)(v < RP_P_COUNT ? v : 0xFF);
    }
    for (int a = 0; a < nl && !rfail; a++)
      for (int i = 0; i < ns; i++) {
        int v = r8();
        if (q && a < RP_LOCK_LANES && i < RP_STEPS) q->lock_val[a][i] = (uint8_t)v;
      }
    int len = r8(), sc = r8();
    if (q) { q->length = (uint8_t)ci(len, 1, RP_STEPS); q->scale = (uint8_t)ci(sc, 0, 6); q->rsv[0] = q->rsv[1] = 0; }
  }
  if (rfail) return -2;
  p->used = 1;
  memset(p->rsv, 0, sizeof p->rsv);
  memcpy(&RP.pat[idx], p, sizeof *p);
  return 0;
}

static int load_project(int factory, int *open_pattern)
{
  int r = get_frame(F_HEAD, KIND_HEAD);
  if (r == -1) return -1;
  if (r == -3) { vibe_log("red panel: the saved project is from a newer version - factory project kept"); return -1; }
  if (r) { vibe_log("red panel: the saved project's head is damaged - factory project kept"); return -1; }

  /* the head is parsed completely before anything is taken from it */
  static float fx[RP_FX_COUNT];
  static rp_song_row song[RP_SONG_ROWS];
  static uint8_t used[RP_PATTERNS];
  rp_keys_cfg k = RP.keys;
  int nfx = r8(), nrows = r8(), npat = r8(), nkeys = r8();
  float bpm = rfloat(30.0f, 300.0f, RP.bpm);
  for (int i = 0; i < RP_FX_COUNT; i++) fx[i] = RP.fx[i];              /* effects appended since keep the factory's value */
  for (int i = 0; i < nfx; i++) {
    float d = i < RP_FX_COUNT ? def01(RP_FX_PARAM[i].def) : 0.0f, v = rfloat(0.0f, 1.0f, d);
    if (i < RP_FX_COUNT) fx[i] = v;
  }
  if (nkeys < 10) return -1;
  k.arp_on = (uint8_t)(r8() ? 1 : 0);
  k.arp_mode = (uint8_t)ci(r8(), 0, RP_ARP_MODES - 1);
  k.arp_rate = (uint8_t)ci(r8(), 0, 7);
  k.arp_octaves = (uint8_t)ci(r8(), 1, 4);
  k.arp_gate = (uint8_t)ci(r8(), 5, 100);
  k.hold = (uint8_t)(r8() ? 1 : 0);
  k.octave = (int8_t)ci((int8_t)r8(), -4, 4);
  k.transpose = (int8_t)ci((int8_t)r8(), -12, 12);
  k.preset = (uint8_t)ci(r8(), 0, 3);
  k.legato = (uint8_t)(r8() ? 1 : 0);
  k.midi_mode = (uint8_t)(nkeys > 10 ? ci(r8(), RP_MIDI_OMNI, RP_MIDI_MULTI) : RP_MIDI_OMNI);   /* 0 in files from before it */
  k.motion = (uint8_t)(nkeys > 11 && r8() ? RP_MOTION_CALM : RP_MOTION_FULL);   /* the old reserved byte: 0 = FULL */
  rskip(nkeys - (nkeys > 11 ? 12 : nkeys > 10 ? 11 : 10));
  int song_len = ci(r8(), 0, RP_SONG_ROWS), song_loop = r8() ? 1 : 0, song_mode = r8() ? 1 : 0, tpp = r8() ? 1 : 0;
  int mute = r8(), solo = r8(), metro = r8() ? 1 : 0, cur = ci(r8(), 0, RP_PATTERNS - 1);
  memset(used, 0, sizeof used);
  for (int b = 0; b < (npat + 7) / 8; b++) {
    int m = r8();
    for (int i = 0; i < 8; i++) if ((m >> i & 1) && b * 8 + i < RP_PATTERNS && b * 8 + i < npat) used[b * 8 + i] = 1;
  }
  for (int i = 0; i < RP_SONG_ROWS; i++) song[i] = RP.song[i];
  for (int i = 0; i < nrows; i++) {
    int a = r8(), b = r8(), c = r8(), d = r8();
    if (i >= RP_SONG_ROWS) continue;
    song[i].pattern = (uint8_t)ci(a, 0, RP_PATTERNS - 1); song[i].repeats = (uint8_t)ci(b, 1, 64);
    song[i].mutes = (uint8_t)c; song[i].flags = (uint8_t)(d & 1);
  }
  rp_view view = { 0, 0, 0, 0 };                          /* a file from before the view block: a fresh start's view */
  if (!rfail && rpos < rend) {
    int nv = r8(), v[VIEW_BYTES] = { 0, 0, 0, 0 };
    for (int i = 0; i < nv && !rfail; i++) { int b = r8(); if (i < VIEW_BYTES) v[i] = b; }
    if (rfail) { rfail = 0; v[0] = v[1] = v[2] = v[3] = 0; }   /* a cut-off view block costs the view, not the project */
    view.track = (uint8_t)ci(v[0], 0, RP_TRACKS - 1); view.seq_follow = (uint8_t)(v[1] ? 1 : 0);
    view.mtx_row = (uint8_t)ci(v[2], 0, 4); view.mtx_col = (uint8_t)ci(v[3], 0, 4);
  }
  if (rfail) { vibe_log("red panel: the saved project's head is cut short - factory project kept"); return -1; }

  RP.bpm = bpm; RP.keys = k; RP.view = view;
  for (int i = 0; i < RP_FX_COUNT; i++) RP.fx[i] = fx[i];
  for (int i = 0; i < RP_SONG_ROWS; i++) RP.song[i] = song[i];
  RP.song_len = (uint8_t)song_len; RP.song_loop = (uint8_t)song_loop; RP.song_mode = (uint8_t)song_mode;
  RP.tempo_per_pattern = (uint8_t)tpp; RP.mute = (uint8_t)mute; RP.solo = (uint8_t)solo; RP.metronome = (uint8_t)metro;
  RP.rec = 0;                                             /* never wake up recording */
  *open_pattern = cur;

  int lost = 0;
  for (int i = 0; i < RP_PATTERNS; i++) {
    if (!used[i]) continue;
    if (!factory) exists[i] = 1;                            /* the factory's files are not on the card */
    if (get_pattern(i) != 0) lost++;
  }
  if (lost) vibe_log(factory ? "red panel: a factory pattern is unreadable (data/factory)"
                             : "red panel: some saved patterns were unreadable and were left as the factory's");
  return 0;
}

int rp_store_load(void)
{
  src_files = 0; src_n = 0;
  return load_project(0, &loaded_pattern);
}

int rp_store_load_files(const rp_file *files, int n, int factory, int *open_pattern)
{
  int cur = 0;
  src_files = files; src_n = n;
  int r = load_project(factory, &cur);
  src_files = 0; src_n = 0;
  if (open_pattern) *open_pattern = cur;
  return r;
}

int rp_store_read_library(const rp_file *files, int n, rp_sound *lib, int max)
{
  src_files = files; src_n = n;
  int r = get_frame_named(NAME_SOUNDS, KIND_SOUNDS), count = -1;
  if (!r) {
    int np = r8(), nsrc = r8(), ndst = r8(), nname = r8(), k = (int)r16();
    if (!rfail && np >= 1 && nname >= 1) {
      for (int i = 0; i < k && !rfail; i++) {
        rp_sound *s = i < max ? &lib[i] : 0;
        if (s) memset(s, 0, sizeof *s);
        get_sound(s, np, nsrc, ndst, nname);
      }
      if (!rfail) count = k < max ? k : max;
    }
  }
  src_files = 0; src_n = 0;
  return count;
}

int rp_store_read_blank(const rp_file *files, int n, rp_blank *b)
{
  src_files = files; src_n = n;
  int r = get_frame_named(NAME_BLANK, KIND_BLANK);
  if (!r) {
    memset(b, 0, sizeof *b);
    int nt = r8(), nname = r8();
    b->length = (uint8_t)ci(r8(), 1, RP_STEPS);
    b->per_track = (uint8_t)(r8() ? 1 : 0);
    b->swing = (uint8_t)ci(r8(), 50, 80);
    b->scale = (uint8_t)ci(r8(), 0, 6);
    b->bpm = rfloat(30.0f, 300.0f, 120.0f);
    for (int t = 0; t < nt && !rfail; t++) {
      int len = r8(), sc = r8();
      if (t < RP_TRACKS) {
        b->trk_length[t] = (uint8_t)ci(len, 1, RP_STEPS); b->trk_scale[t] = (uint8_t)ci(sc, 0, 6);
        rname(b->kit[t], SND_NAME, nname);
      }
      else rskip(nname);
    }
    if (rfail || nt < RP_TRACKS) r = -2;
  }
  src_files = 0; src_n = 0;
  return r;
}

void rp_store_init(void)
{
  memset(saved_crc, 0, sizeof saved_crc); memset(saved_len, 0, sizeof saved_len);
  memset(on_disk, 0, sizeof on_disk); memset(exists, 0, sizeof exists);
  pending = 0; pass = -1; draws = 0; edit_draw = 0; edit_frame = 0; loaded_pattern = 0;
  seen_edits = 0; walk_edits = 0; walk_err = 0;
  if (rp_store_load() != 0) return;
  /* init runs alone, so ST may be set here for the first picture; the sequencer follows with the first audio block */
  ST.pattern = loaded_pattern;
  rp_send(RP_CMD_PATTERN, 0, loaded_pattern, 1, 0.0f);
  rp_edit_clean();
}

void rp_store_tick(void)
{
  draws++;
  int d = rp_edit_dirty();
  if (d != seen_edits) {              /* a new edit: note it and wait – the save comes when the hands have been still a while */
    seen_edits = d;
    if (d) { pending = 1; edit_frame = vibe_frames(); edit_draw = draws; }
  }
  if (pass < 0) {
    if (!pending) return;
    uint64_t now = vibe_frames();
    int due = now - edit_frame >= (uint64_t)(AUTOSAVE_S * RP_SR) || draws - edit_draw >= AUTOSAVE_DRAWS;
    if (!due) return;
    pending = 0; pass = 0; walk_edits = d; walk_err = 0;   /* an edit during the walk sets `pending` again */
  }
  /* at most one write, and at most a few comparisons, per draw */
  for (int looked = 0; pass <= F_HEAD && looked < 6;) {
    int idx = pass++;
    if (idx != F_HEAD && !RP.pat[idx].used) continue;
    looked++;
    int r = save_file(idx);
    if (r < 0) walk_err = 1;
    if (r != 0) break;
  }
  if (pass > F_HEAD) {
    pass = -1;
    if (walk_err) { pending = 1; edit_frame = vibe_frames(); edit_draw = draws; }   /* the card refused: try again later */
    else if (rp_edit_dirty() == walk_edits) { rp_edit_clean(); seen_edits = 0; }  /* saved, and nothing came in meanwhile */
  }
}
