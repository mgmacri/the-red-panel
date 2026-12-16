/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_keys.c: the Easel-style keyboard between the keys and the voices (audio flow).
 *
 * Each track has a note stack (the keys that are down, in the order they were played) and plays it one of two ways:
 *
 *   MONO          last-note priority: the newest key sounds, letting it go falls back to the newest key still down.
 *                 With RP.keys.legato, notes that overlap glide into each other without striking the gate again
 *                 (the Easel's portamento feel); without it every note strikes.
 *   ARPEGGIATOR   walks the stack UP / DOWN / UP-DOWN (no repeated end notes) / RANDOM (never the same step twice
 *                 running) / in the order PLAYED, over 1..4 octaves, at a tempo division, with a gate length in %.
 *                 It starts the instant the first key goes down ("it plays at once") and then keeps tempo.
 *   HOLD          latches: keys stay in the stack when released, and the first key of a NEW chord (played when
 *                 all keys are up) replaces the old one.
 *
 * Timing: the arpeggiator's steps and note-offs are absolute positions on the voices' sample clock
 * (rp_voice_frames()), with the fractional part of the step length carried from step to step. rp_keys_run() fires
 * what is due and returns the frames to its next event, so main.c renders up to exactly that sample: steps land on
 * the sample, at any block size, and there is no drift. Because the clock is the voices' own, it does not matter
 * whether main.c renders the full horizon returned here or less (the sequencer has a horizon too).
 *
 * Octave and transpose are applied by main.c before a note gets here. RP.keys is read (never written) every call.
 */
#include "rp_map.h"

#define KN 16                  /* keys a stack remembers */

typedef struct {
  uint8_t  n;                  /* notes in the stack */
  uint8_t  note[KN];           /* in the order played: [n - 1] is the newest */
  uint8_t  down[KN];           /* the key is physically down (0 = only latched by HOLD) */
  float    vel[KN];
  int      phys;               /* keys physically down */
  int      sounding;           /* the note this module has sounding on the voice, -1 = none */
  int      arp_run;
  uint32_t t_step;             /* the next arpeggiator step, in voice frames, */
  float    t_frac;             /* and its fractional part */
  int      off_armed;
  uint32_t t_off;              /* when the arpeggiator's note ends */
  int      idx;                /* steps played since the arpeggio began (-1 before the first) */
  int      last_k;             /* RANDOM: the last position, so it is not drawn twice running */
  vd_noise rng;
} ktrack;

static ktrack kt[RP_TRACKS];
static float sr_hz = 48000.0f;
static int was_arp;
static int pedal;                    /* the sustain pedal (RP_CMD_PEDAL): latches like HOLD, never written into RP.keys.hold */

static const float RATE_BEATS[8] = { 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f, 1.0f / 12.0f, 0.0625f };

void rp_keys_init(float sr)
{
  sr_hz = sr > 1000.0f ? sr : 48000.0f;
  memset(kt, 0, sizeof kt);
  for (int t = 0; t < RP_TRACKS; t++) {
    kt[t].sounding = -1; kt[t].idx = -1; kt[t].last_k = -1;
    kt[t].rng.s = 0xC0FFEE01u + (uint32_t)t * 7919u;
  }
  was_arp = RP.keys.arp_on != 0;
  pedal = 0;
}

static int find(const ktrack *k, int note)
{
  for (int i = 0; i < k->n; i++) if (k->note[i] == note) return i;
  return -1;
}

static void drop(ktrack *k, int i)
{
  for (int j = i; j + 1 < k->n; j++) { k->note[j] = k->note[j + 1]; k->down[j] = k->down[j + 1]; k->vel[j] = k->vel[j + 1]; }
  k->n--;
}

static void arp_start(ktrack *k)
{
  k->arp_run = 1; k->idx = -1; k->last_k = -1;
  k->t_step = rp_voice_frames(); k->t_frac = 0.0f;
}

/* stops whatever this module has sounding on the track */
static void silence(ktrack *k, int track)
{
  if (k->sounding >= 0) rp_voice_note_off(track, k->sounding);
  k->sounding = -1; k->off_armed = 0;
}

/* mono: (re)play the newest key in the stack, or stop if there is none */
static void mono_top(ktrack *k, int track, int legato)
{
  if (!k->n) { silence(k, track); return; }
  int note = k->note[k->n - 1];
  if (note == k->sounding) return;
  rp_voice_note_on(track, note, k->vel[k->n - 1], 0, legato && k->sounding >= 0);
  k->sounding = note;
}

/* HOLD was switched off: everything that is only latched goes */
static void unlatch(ktrack *k, int track, int arp_on, int legato)
{
  for (int i = k->n - 1; i >= 0; i--) if (!k->down[i]) drop(k, i);
  if (arp_on) { if (!k->n) k->arp_run = 0; }
  else mono_top(k, track, legato);
}

/* the stack's i-th note in rising order (n <= 16: a selection is cheaper than keeping a sorted copy) */
static int sorted(const ktrack *k, int i, float *vel)
{
  int best = 0;
  for (int a = 0; a < k->n; a++) {
    int rank = 0;
    for (int b = 0; b < k->n; b++) if (k->note[b] < k->note[a] || (k->note[b] == k->note[a] && b < a)) rank++;
    if (rank == i) { best = a; break; }
  }
  *vel = k->vel[best];
  return k->note[best];
}

/* the arpeggiator's next note */
static int arp_next(ktrack *k, int mode, int octaves, float *vel)
{
  int n = k->n, len = n * octaves, pos;
  k->idx++;
  if (mode == RP_ARP_UPDOWN) {
    int period = len > 1 ? 2 * len - 2 : 1;
    pos = k->idx % period;
    if (pos >= len) pos = period - pos;
  } else if (mode == RP_ARP_RANDOM) {
    pos = (int)((vd_noise_next(&k->rng) * 0.5f + 0.5f) * (float)len);
    if (pos >= len) pos = len - 1;
    if (pos < 0) pos = 0;
    if (len > 1 && pos == k->last_k) pos = (pos + 1) % len;
  } else {
    pos = k->idx % len;
    if (mode == RP_ARP_DOWN) pos = len - 1 - pos;
  }
  if (k->idx >= 1 << 20) k->idx %= 2 * len > 2 ? len * (2 * len - 2) : len;   /* keep the counter small, keep its phase */
  k->last_k = pos;
  int i = pos % n, oct = pos / n, note;
  if (mode == RP_ARP_PLAYED) { note = k->note[i]; *vel = k->vel[i]; } else note = sorted(k, i, vel);
  note += 12 * oct;
  while (note > 127) note -= 12;
  return note;
}

void rp_keys_cmd(const rp_cmd *c)
{
  int arp_on = RP.keys.arp_on != 0, hold = RP.keys.hold != 0 || pedal, legato = RP.keys.legato != 0;
  if (c->type == RP_CMD_ALL_OFF) {
    for (int t = 0; t < RP_TRACKS; t++) {
      if (c->track < RP_TRACKS && c->track != t) continue;
      ktrack *k = &kt[t];
      k->n = 0; k->phys = 0; k->arp_run = 0; k->off_armed = 0; k->sounding = -1;
    }
    rp_voice_all_off(c->track < RP_TRACKS ? c->track : -1);
    return;
  }
  if (c->type == RP_CMD_PEDAL) { pedal = c->a != 0; return; }   /* letting go unlatches in rp_keys_run */
  if (c->type == RP_CMD_KEYS_RESET) {
    for (int t = 0; t < RP_TRACKS; t++) {
      ktrack *k = &kt[t];
      if (!hold) unlatch(k, t, arp_on, legato);
      if (arp_on && k->n) { silence(k, t); arp_start(k); }
    }
    return;
  }
  if (c->track >= RP_TRACKS) return;
  int t = c->track, note = c->a > 127 ? 127 : c->a;
  ktrack *k = &kt[t];

  if (c->type == RP_CMD_NOTE_ON) {
    if (hold && k->phys == 0 && k->n) {         /* the first key of a new chord replaces the latched one */
      k->n = 0;
      if (k->arp_run) { k->idx = -1; k->last_k = -1; }
    }
    int i = find(k, note);
    if (i >= 0) { if (k->down[i]) k->phys--; drop(k, i); }      /* played again: it becomes the newest */
    if (k->n >= KN) { if (k->down[0]) k->phys--; drop(k, 0); }
    k->note[k->n] = (uint8_t)note; k->down[k->n] = 1; k->vel[k->n] = c->f; k->n++;
    k->phys++;
    if (arp_on) { if (!k->arp_run) arp_start(k); }
    else {
      rp_voice_note_on(t, note, c->f, 0, legato && k->sounding >= 0);
      k->sounding = note;
    }
  } else if (c->type == RP_CMD_NOTE_OFF) {
    int i = find(k, note);
    if (i < 0) return;
    if (k->down[i]) { k->down[i] = 0; if (k->phys > 0) k->phys--; }
    if (hold) return;                            /* latched */
    drop(k, i);
    if (arp_on) { if (!k->n) k->arp_run = 0; }   /* the note that sounds ends at its own gate time */
    else if (note == k->sounding) mono_top(k, t, legato);
  }
}

int rp_keys_run(int frames, float bpm)
{
  if (frames < 1) frames = 1;
  /* each field is read once: the control flow may change it at any moment */
  int arp_on = RP.keys.arp_on != 0, hold = RP.keys.hold != 0 || pedal, legato = RP.keys.legato != 0;
  int mode = RP.keys.arp_mode, octaves = RP.keys.arp_octaves, gate = RP.keys.arp_gate, rate = RP.keys.arp_rate;
  if (mode < 0 || mode >= RP_ARP_MODES) mode = RP_ARP_UP;
  octaves = octaves < 1 ? 1 : (octaves > 4 ? 4 : octaves);
  gate = gate < 5 ? 5 : (gate > 100 ? 100 : gate);
  rate = rate < 0 ? 0 : (rate > 7 ? 7 : rate);
  if (!(bpm > 20.0f)) bpm = 20.0f;
  if (bpm > 400.0f) bpm = 400.0f;
  uint32_t now = rp_voice_frames();
  int horizon = frames;

  for (int t = 0; t < RP_TRACKS; t++) {
    ktrack *k = &kt[t];
    if (arp_on != was_arp) {                    /* the arpeggiator was switched: hand the stack to the other player */
      silence(k, t);
      k->arp_run = 0;
      if (k->n) { if (arp_on) arp_start(k); else mono_top(k, t, 0); }
    }
    if (!hold && k->n > k->phys) unlatch(k, t, arp_on, legato);     /* HOLD went off: latched notes go */
    if (!k->arp_run && !k->off_armed) continue;

    for (int guard = 0; guard < 4; guard++) {
      int did = 0;
      if (k->off_armed && (int32_t)(k->t_off - now) <= 0) {
        if (k->sounding >= 0) rp_voice_note_off(t, k->sounding);
        k->sounding = -1; k->off_armed = 0; did = 1;
      }
      if (k->arp_run && (int32_t)(k->t_step - now) <= 0) {
        if (!k->n) k->arp_run = 0;
        else {
          if (k->off_armed) { if (k->sounding >= 0) rp_voice_note_off(t, k->sounding); k->off_armed = 0; }
          float vel = 0.8f;
          int note = arp_next(k, mode, octaves, &vel);
          rp_voice_note_on(t, note, vel, 0, 0);
          k->sounding = note;
          float step = sr_hz * 60.0f / bpm * RATE_BEATS[rate];
          if (step < 16.0f) step = 16.0f;
          int glen = (int)(step * (float)gate * 0.01f + 0.5f);
          k->t_off = k->t_step + (uint32_t)(glen < 1 ? 1 : glen);
          k->off_armed = 1;
          float next = k->t_frac + step;
          uint32_t whole = (uint32_t)next;
          k->t_step += whole; k->t_frac = next - (float)whole;
        }
        did = 1;
      }
      if (!did) break;
    }
    if (k->off_armed) { int32_t d = (int32_t)(k->t_off - now); if (d < horizon) horizon = d; }
    if (k->arp_run) { int32_t d = (int32_t)(k->t_step - now); if (d < horizon) horizon = d; }
  }
  was_arp = arp_on;
  return horizon < 1 ? 1 : horizon;
}
