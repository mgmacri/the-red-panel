/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native tests of rp_keys.c: mono last-note priority and legato, the arpeggiator's order per mode, octave span,
 * gate length and timing to the sample, hold / latch, ALL OFF, and the event horizon.
 *   sh tests/native/run.sh tests/native/test_keys.c firmware/red-panel/rp_keys.c tests/native/stub_voice_for_keys.c
 */
#include <stdio.h>
#include <math.h>
#include "stub_voice_for_keys.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float BPM = 120.0f;
static uint32_t lcg = 7;
static int rnd(int n) { lcg = lcg * 1664525u + 1013904223u; return (int)((lcg >> 8) % (uint32_t)n); }

static void start(float sr)
{
  memset(&RP, 0, sizeof RP);
  RP.keys.arp_mode = RP_ARP_UP; RP.keys.arp_rate = 3; RP.keys.arp_octaves = 1; RP.keys.arp_gate = 50;
  RP_SR = sr; kev_n = 0; kev_clock = 0; BPM = 120.0f;
  rp_keys_init(sr);
}
static void cmd(int type, int track, int note, float vel) { rp_cmd c = { (uint8_t)type, (uint8_t)track, (uint8_t)note, 0, vel }; rp_keys_cmd(&c); }
static void on(int note) { cmd(RP_CMD_NOTE_ON, 0, note, 0.8f); }
static void off(int note) { cmd(RP_CMD_NOTE_OFF, 0, note, 0); }

/* runs the clock the way main.c does: render what the horizon allows (sometimes less, as when the sequencer has an
   earlier event) */
static void run(uint32_t frames, int ragged)
{
  uint32_t end = kev_clock + frames;
  while (kev_clock != end) {
    int want = (int)(end - kev_clock > 32 ? 32 : end - kev_clock);
    int n = rp_keys_run(want, BPM);
    CHECK(n >= 1 && n <= want, "horizon %d of %d", n, want);
    if (n < 1) n = 1;
    if (ragged && n > 1) n = 1 + rnd(n);
    kev_clock += (uint32_t)n;
  }
  rp_keys_run(1, BPM);                          /* what is due exactly at `end` */
}

/* the i-th event of a type on track 0 */
static kev *ev(int type, int i)
{
  static kev none = { -1, -1, -1, 0, 0, 0 };
  for (int k = 0; k < kev_n; k++) if (kev_log[k].type == type && i-- == 0) return &kev_log[k];
  return &none;
}
static int count(int type) { int n = 0; for (int k = 0; k < kev_n; k++) n += kev_log[k].type == type; return n; }

static void expect_notes(const char *what, const int *want, int n)
{
  for (int i = 0; i < n; i++) {
    int got = ev(KEV_ON, i)->note;
    if (got != want[i]) {
      fails++; printf("FAIL %s: step %d is %d, want %d  (got:", what, i, got, want[i]);
      for (int k = 0; k < n; k++) printf(" %d", ev(KEV_ON, k)->note);
      printf(")\n"); return;
    }
  }
}

static void mono(void)
{
  start(48000);
  on(60);
  CHECK(kev_n == 1 && kev_log[0].type == KEV_ON && kev_log[0].note == 60 && !kev_log[0].slide, "a key sounds at once");
  CHECK(fabsf(kev_log[0].vel - 0.8f) < 1e-6f, "velocity passed on");
  on(64);
  CHECK(kev_n == 2 && kev_log[1].note == 64 && !kev_log[1].slide, "last note priority, no legato: strikes");
  off(64);
  CHECK(kev_n == 3 && kev_log[2].type == KEV_ON && kev_log[2].note == 60, "falls back to the key still down");
  off(60);
  CHECK(kev_n == 4 && kev_log[3].type == KEV_OFF && kev_log[3].note == 60, "the last key up ends the note");
  on(62); on(65); off(62);
  CHECK(kev_n == 6, "releasing a key that does not sound changes nothing (%d)", kev_n);
  off(65);
  CHECK(kev_n == 7 && kev_log[6].type == KEV_OFF && kev_log[6].note == 65, "off");
  off(65); off(99);
  CHECK(kev_n == 7, "stray note-offs are ignored");

  start(48000); RP.keys.legato = 1;
  on(60); on(64);
  CHECK(!kev_log[0].slide && kev_log[1].slide, "legato: overlapping notes glide, the first one strikes");
  off(64);
  CHECK(kev_log[2].type == KEV_ON && kev_log[2].note == 60 && kev_log[2].slide, "legato: glides back");
  off(60); on(67);
  CHECK(kev_log[4].note == 67 && !kev_log[4].slide, "legato: a detached note strikes");
  run(48000, 0);
  CHECK(kev_n == 5, "no arpeggiator events while it is off");
}

static void arp_orders(void)
{
  static const int UP[] = { 60, 64, 67, 60, 64, 67, 60 }, DOWN[] = { 67, 64, 60, 67, 64, 60, 67 };
  static const int UPDOWN[] = { 60, 64, 67, 64, 60, 64, 67, 64, 60 }, PLAYED[] = { 64, 60, 67, 64, 60, 67 };
  static const int UP2[] = { 60, 64, 67, 72, 76, 79, 60, 64 }, DOWN2[] = { 79, 76, 72, 67, 64, 60, 79 };
  static const int UPDOWN2[] = { 60, 64, 67, 72, 76, 79, 76, 72, 67, 64, 60, 64 }, UP4[] = { 60, 72, 84, 96, 60 };
  static const int ONE[] = { 60, 60, 60 };
  struct { const char *name; int mode, oct, notes; const int *want; int n; } T[] = {
    { "UP", RP_ARP_UP, 1, 3, UP, 7 }, { "DOWN", RP_ARP_DOWN, 1, 3, DOWN, 7 }, { "UPDOWN", RP_ARP_UPDOWN, 1, 3, UPDOWN, 9 },
    { "PLAYED", RP_ARP_PLAYED, 1, 3, PLAYED, 6 }, { "UP 2 oct", RP_ARP_UP, 2, 3, UP2, 8 }, { "DOWN 2 oct", RP_ARP_DOWN, 2, 3, DOWN2, 7 },
    { "UPDOWN 2 oct", RP_ARP_UPDOWN, 2, 3, UPDOWN2, 12 }, { "UP 4 oct", RP_ARP_UP, 4, 1, UP4, 5 }, { "UPDOWN one note", RP_ARP_UPDOWN, 1, 1, ONE, 3 },
  };
  for (unsigned i = 0; i < sizeof T / sizeof T[0]; i++) {
    start(48000);
    RP.keys.arp_on = 1; RP.keys.arp_mode = (uint8_t)T[i].mode; RP.keys.arp_octaves = (uint8_t)T[i].oct;
    rp_keys_run(1, BPM);
    if (T[i].notes == 3) { on(64); on(60); on(67); } else on(60);
    run(6000u * 12u, 0);
    expect_notes(T[i].name, T[i].want, T[i].n);
  }
  /* RANDOM: only notes of the chord's span, never the same twice running, all of them sooner or later */
  start(48000);
  RP.keys.arp_on = 1; RP.keys.arp_mode = RP_ARP_RANDOM; RP.keys.arp_octaves = 2;
  rp_keys_run(1, BPM);
  on(64); on(60); on(67);
  run(6000u * 200u, 0);
  int seen[128] = { 0 }, last = -1, ok = 1, rep = 0, n = count(KEV_ON);
  for (int i = 0; i < n; i++) {
    int x = ev(KEV_ON, i)->note;
    if (x != 60 && x != 64 && x != 67 && x != 72 && x != 76 && x != 79) ok = 0;
    if (x == last) rep++;
    seen[x] = 1; last = x;
  }
  CHECK(n >= 200 && ok && !rep, "RANDOM: %d notes, in the chord %d, repeats %d", n, ok, rep);
  CHECK(seen[60] && seen[64] && seen[67] && seen[72] && seen[76] && seen[79], "RANDOM reaches every note");
}

static void arp_timing(float sr, int rate, float beats, int gate, int ragged)
{
  start(sr);
  RP.keys.arp_on = 1; RP.keys.arp_rate = (uint8_t)rate; RP.keys.arp_gate = (uint8_t)gate;
  rp_keys_run(1, BPM);
  run(1234, ragged);                            /* the arpeggio starts where the key lands, not on a grid of its own */
  uint32_t t0 = kev_clock;
  on(60); on(64); on(67);
  double step = (double)sr * 60.0 / BPM * beats;
  run((uint32_t)(step * 40.0) + 10u, ragged);
  int n = count(KEV_ON);
  CHECK(n == 41, "sr %g rate %d: %d steps in 40 step lengths (+ the first)", sr, rate, n);
  double worst_on = 0, worst_off = 0;
  for (int i = 0; i < 40; i++) {
    double want = (double)t0 + step * i, d = fabs((double)ev(KEV_ON, i)->frame - want);
    if (d > worst_on) worst_on = d;
    double woff = want + step * gate / 100.0; d = fabs((double)ev(KEV_OFF, i)->frame - woff);
    if (d > worst_off) worst_off = d;
    CHECK(ev(KEV_OFF, i)->note == ev(KEV_ON, i)->note, "the note-off is for the note that sounds");
  }
  CHECK(worst_on < 1.0, "sr %g rate %d ragged %d: steps land within %g frames (want < 1)", sr, rate, ragged, worst_on);
  CHECK(worst_off <= 1.5, "sr %g rate %d gate %d: note-offs within %g frames", sr, rate, gate, worst_off);
  if (sr == 48000.0f && rate == 3) CHECK(ev(KEV_ON, 7)->frame == t0 + 42000u, "1/16 at 120 bpm / 48k is 6000 frames, exactly");
  /* in the log, every note ends before the next begins – also at gate 100 % */
  int open = 0, clean = 1;
  for (int k = 0; k < kev_n; k++) { if (kev_log[k].type == KEV_ON) { if (open) clean = 0; open = 1; } else if (kev_log[k].type == KEV_OFF) open = 0; }
  CHECK(clean, "gate %d: off before the next on", gate);
  /* keys up: the arpeggio stops, its last note ends */
  int before = count(KEV_ON);
  off(60); off(64); off(67);
  run((uint32_t)(step * 4.0), ragged);
  CHECK(count(KEV_ON) == before && count(KEV_OFF) == before, "stops when the keys are up (on %d off %d)", count(KEV_ON), count(KEV_OFF));
}

static void arp_tempo(void)
{
  start(48000);
  RP.keys.arp_on = 1; rp_keys_run(1, BPM);
  on(60);
  run(6000u * 4u, 0);                           /* 5 steps at 120 */
  BPM = 60.0f;
  run(12000u * 4u, 0);                          /* the 5th was already on its way at 120, the next ones at 60 */
  CHECK(ev(KEV_ON, 6)->frame - ev(KEV_ON, 5)->frame == 12000u, "the tempo is followed from the next step on (%u)",
        ev(KEV_ON, 6)->frame - ev(KEV_ON, 5)->frame);
}

static void hold(void)
{
  /* mono latch */
  start(48000); RP.keys.hold = 1;
  on(60); off(60);
  CHECK(kev_n == 1, "HOLD: the note stays when the key is released");
  on(64);
  CHECK(kev_n == 2 && kev_log[1].note == 64, "HOLD: a new key replaces it");
  off(64); RP.keys.hold = 0; run(64, 0);
  CHECK(kev_n == 3 && kev_log[2].type == KEV_OFF && kev_log[2].note == 64, "HOLD off: the latched note ends");
  /* held keys survive HOLD going off */
  start(48000); RP.keys.hold = 1;
  on(60); RP.keys.hold = 0; run(64, 0);
  CHECK(kev_n == 1, "HOLD off: a key that is down keeps sounding");

  /* arpeggiator latch */
  start(48000); RP.keys.hold = 1; RP.keys.arp_on = 1; rp_keys_run(1, BPM);
  on(60); on(64); on(67); off(60); off(64); off(67);
  run(6000u * 6u, 0);
  { static const int W[] = { 60, 64, 67, 60, 64, 67 }; expect_notes("latched chord", W, 6); }
  kev_n = 0;
  on(62);                                       /* all keys were up: a new chord */
  on(65);                                       /* 62 still down: joins it */
  off(62); off(65);
  run(6000u * 8u, 0);
  int ok = 1;
  for (int i = 0; i < count(KEV_ON); i++) { int x = ev(KEV_ON, i)->note; if (x != 62 && x != 65) ok = 0; }
  CHECK(ok && count(KEV_ON) >= 7, "HOLD: the new chord replaced the old one (%d steps)", count(KEV_ON));
  { static const int W[] = { 62, 65, 62, 65 }; expect_notes("new latched chord", W, 4); }
  kev_n = 0;
  RP.keys.hold = 0;
  run(6000u * 4u, 0);
  CHECK(count(KEV_ON) == 0 && count(KEV_OFF) == 1, "HOLD off: the latched arpeggio stops (on %d off %d)", count(KEV_ON), count(KEV_OFF));
}

static void switches(void)
{
  /* arpeggiator switched on while keys are down, and off again */
  start(48000);
  on(60); on(64);
  RP.keys.arp_on = 1;
  run(6000u * 3u, 0);
  CHECK(kev_log[2].type == KEV_OFF && kev_log[2].note == 64, "ARP on: the held note is handed over");
  CHECK(ev(KEV_ON, 2)->note == 60 && ev(KEV_ON, 3)->note == 64, "ARP on: the held keys arpeggiate");
  RP.keys.arp_on = 0; kev_n = 0;
  run(6000u * 3u, 0);
  CHECK(count(KEV_ON) == 1 && ev(KEV_ON, 0)->note == 64, "ARP off: back to the newest key (%d ons)", count(KEV_ON));
  /* KEYS_RESET restarts the pattern now */
  start(48000); RP.keys.arp_on = 1; rp_keys_run(1, BPM);
  on(60); on(64); on(67);
  run(6000u + 1000u, 0);
  kev_n = 0;
  cmd(RP_CMD_KEYS_RESET, 0, 0, 0);
  uint32_t t0 = kev_clock;
  run(6000u * 2u, 0);
  CHECK(ev(KEV_ON, 0)->note == 60 && ev(KEV_ON, 0)->frame == t0 && ev(KEV_ON, 1)->frame == t0 + 6000u, "KEYS_RESET restarts the arpeggio");
  /* ALL OFF */
  kev_n = 0;
  cmd(RP_CMD_ALL_OFF, 0xFF, 0, 0);
  CHECK(kev_n == 1 && kev_log[0].type == KEV_ALL_OFF && kev_log[0].track == -1, "ALL OFF reaches the voices");
  run(48000, 0);
  CHECK(kev_n == 1, "ALL OFF: nothing plays afterwards (%d)", kev_n);
  on(60); run(100, 0);
  CHECK(count(KEV_ON) == 1, "and the keys work again");
  /* tracks are independent */
  start(48000); RP.keys.arp_on = 1; rp_keys_run(1, BPM);
  cmd(RP_CMD_NOTE_ON, 2, 50, 1.0f); run(3000, 0); cmd(RP_CMD_NOTE_ON, 5, 70, 1.0f);
  run(6000u * 4u, 0);
  int a = 0, b = 0, bad = 0;
  for (int k = 0; k < kev_n; k++) if (kev_log[k].type == KEV_ON) {
    if (kev_log[k].track == 2 && kev_log[k].note == 50) { a++; if (kev_log[k].frame % 6000u) bad++; }
    else if (kev_log[k].track == 5 && kev_log[k].note == 70) { b++; if (kev_log[k].frame % 6000u != 3000u) bad++; }
    else bad++;
  }
  CHECK(a == 5 && b == 5 && !bad, "two tracks arpeggiate each on its own clock (%d %d bad %d)", a, b, bad);
  cmd(RP_CMD_ALL_OFF, 2, 0, 0); kev_n = 0;
  run(6000u * 2u, 0);
  for (int k = 0; k < kev_n; k++) CHECK(kev_log[k].track == 5, "ALL OFF of one track leaves the others");
  /* junk */
  cmd(RP_CMD_NOTE_ON, 200, 60, 1.0f); cmd(RP_CMD_NOTE_OFF, 9, 60, 0);
}

static void torture(void)
{
  start(44100);
  for (int i = 0; i < 20000; i++) {
    int r = rnd(100);
    if (r < 45) cmd(RP_CMD_NOTE_ON, rnd(8), 20 + rnd(100), (float)rnd(100) / 99.0f);
    else if (r < 85) cmd(RP_CMD_NOTE_OFF, rnd(8), 20 + rnd(100), 0);
    else if (r < 88) cmd(RP_CMD_ALL_OFF, rnd(2) ? 0xFF : rnd(8), 0, 0);
    else if (r < 90) cmd(RP_CMD_KEYS_RESET, 0, 0, 0);
    else if (r < 92) RP.keys.arp_on = (uint8_t)rnd(2);
    else if (r < 94) RP.keys.hold = (uint8_t)rnd(2);
    else if (r < 96) { RP.keys.arp_mode = (uint8_t)rnd(7); RP.keys.arp_octaves = (uint8_t)rnd(6); RP.keys.arp_rate = (uint8_t)rnd(10); RP.keys.arp_gate = (uint8_t)rnd(120); }
    else if (r < 97) BPM = 20.0f + (float)rnd(300);
    else RP.keys.legato = (uint8_t)rnd(2);
    kev_n = 0;
    run((uint32_t)rnd(3000), 1);
    for (int k = 0; k < kev_n; k++)
      CHECK(kev_log[k].track >= -1 && kev_log[k].track < 8 && kev_log[k].note >= -1 && kev_log[k].note <= 127, "event out of range");
  }
  /* after it all: ALL OFF, and silence */
  RP.keys.hold = 0; cmd(RP_CMD_ALL_OFF, 0xFF, 0, 0); kev_n = 0;
  run(44100, 1);
  CHECK(count(KEV_ON) == 0, "silent after ALL OFF (%d)", count(KEV_ON));
}

int main(void)
{
  mono();
  arp_orders();
  for (int ragged = 0; ragged < 2; ragged++) {
    arp_timing(48000, 3, 0.25f, 50, ragged);
    arp_timing(44100, 3, 0.25f, 50, ragged);
    arp_timing(96000, 4, 1.0f / 6.0f, 25, ragged);
    arp_timing(44100, 0, 1.0f, 100, ragged);
    arp_timing(48000, 7, 0.0625f, 100, ragged);
    arp_timing(44100, 2, 1.0f / 3.0f, 5, ragged);
  }
  arp_tempo();
  hold();
  switches();
  torture();
  printf(fails ? "FAIL test_keys (%d)\n" : "PASS test_keys\n", fails);
  return fails ? 1 : 0;
}
