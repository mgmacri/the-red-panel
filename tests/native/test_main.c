/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – native tests of main.c + the command ring (rp_core.c), with the real keys / voice / sequencer / effects
 * and stubs for the oscillator, the gate, the UI and the DAW (below); it starts from the TEST project (tests/fixtures/factory):
 *   sh tests/native/run.sh tests/native/test_main.c firmware/red-panel/main.c firmware/red-panel/rp_core.c \
 *      firmware/red-panel/rp_voice.c firmware/red-panel/rp_mod.c firmware/red-panel/rp_keys.c firmware/red-panel/rp_params.c \
 *      firmware/red-panel/rp_factory.c firmware/red-panel/rp_seq.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_spring.c \
 *      firmware/red-panel/rp_comp.c firmware/red-panel/rp_fx_params.c tests/native/stub_osc_for_voice.c tests/native/stub_lpg_for_voice.c
 * A2 (notes/review-audio.md): the audio flow stalls (a DAW suspends processing) while notes and a dense controller stream
 * come in – no NOTE_OFF may be lost, no gate may stay high, and the newest controller value must arrive. */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "rp.h"

/* ---- stubs: the host, the UI, the DAW (the store is the real rp_store.c on an empty store: tests/native/host_weak.c) ---- */
static vibe_transport_info tr;
const vibe_transport_info *vibe_transport(void) { return &tr; }
void vibe_notes(int flags) { (void)flags; }
void rp_ui_init(void) {}
int  rp_ui_event(const vibe_event *e) { (void)e; return 0; }
void rp_ui_draw(uint16_t *fb) { (void)fb; }
int  rp_ui_track(void) { return 0; }
void rp_daw_init(void) {}
void rp_daw_event(const vibe_event *e) { (void)e; }
void rp_daw_sync(void) {}

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __func__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float out_l[VIBE_MAX_BLOCK], out_r[VIBE_MAX_BLOCK];
static uint16_t fb[4];

static void note(int ch, int n, int down)
{
  vibe_event e = { VIBE_EV_NOTE, (uint8_t)n, (uint8_t)down, { (uint8_t)(0x90 | ch), VIBE_NOTE_MIDI, 0 }, down ? 0.8f : 0.0f };
  vibe_on_event(&e);
}
static void cc(int ch, int num, int val)
{
  vibe_event e = { VIBE_EV_MIDI, 0, 0, { (uint8_t)(0xB0 | ch), (uint8_t)num, (uint8_t)val }, 0.0f };
  vibe_on_event(&e);
}
static void audio(int blocks) { for (int i = 0; i < blocks; i++) { vibe_on_audio(0, out_l, out_r, 256); if (!(i & 3)) vibe_on_draw(fb); } }
static int gates(void) { int n = 0; for (int t = 0; t < RP_TRACKS; t++) n += ST.gate[t] != 0; return n; }

static void t_stalled_ring(void)
{
  vibe_on_init(48000.0f);
  RP.keys.midi_mode = RP_MIDI_MULTI;                                         /* channels 1-8 = tracks 1-8 */
  for (int t = 0; t < RP_TRACKS; t++) for (int s = 0; s < RP_STEPS; s++) RP.pat[0].seq[t].step[s].flags = 0;   /* no sequencer */
  audio(4);
  /* the audio flow stalls: eight notes, then a mod wheel stream far longer than the ring, then the keys let go */
  for (int t = 0; t < RP_TRACKS; t++) note(t, 60 + t, 1);
  for (int i = 0; i < 2000; i++) cc(i % RP_TRACKS, 1, i % 128);
  for (int t = 0; t < RP_TRACKS; t++) cc(t, 1, 100 + t);                     /* the last word per track */
  for (int t = 0; t < RP_TRACKS; t++) note(t, 60 + t, 0);
  audio(1);
  int g1 = gates();
  audio(200);                                                                /* ~1 s */
  CHECK(gates() == 0, "%d gates still high after the stall (one block after: %d)", gates(), g1);
  for (int t = 0; t < RP_TRACKS; t++)
    CHECK(fabsf(ST.src[t][RP_SRC_PRESSURE] - (float)(100 + t) / 127.0f) < 0.02f, "track %d: pressure %.3f, want the newest %.3f",
          t, ST.src[t][RP_SRC_PRESSURE], (float)(100 + t) / 127.0f);

  /* stalled again: hundreds of key taps (more offs than the ring and the pending list hold) */
  for (int i = 0; i < 600; i++) { note(i % RP_TRACKS, 40 + i % 30, 1); note(i % RP_TRACKS, 40 + i % 30, 0); }
  note(0, 90, 1);                                                            /* ... and one key is still held */
  audio(200);
  CHECK(gates() == 0 || (gates() == 1 && ST.gate[0]), "taps: %d gates high", gates());
  note(0, 90, 0);
  audio(100);
  CHECK(gates() == 0, "the held key let go: %d gates high", gates());

  /* a normal note still plays after all that */
  note(3, 64, 1);
  audio(4);
  CHECK(ST.gate[3] == 1, "a new note plays");
  note(3, 64, 0);
  audio(100);
  CHECK(gates() == 0, "and stops");
}

/* A4: the metronome clicks on every quarter of real time since PLAY, whatever the pattern's length (3, 4, 5, 16 steps) */
static void t_metronome(void)
{
  static const int lens[4] = { 3, 4, 5, 16 };
  static float buf[48000 * 4];
  for (int k = 0; k < 4; k++) {
    vibe_on_init(48000.0f);
    RP.bpm = 120.0f; RP.tempo_per_pattern = 0; RP.metronome = 1;
    RP.song_mode = 0;                                                        /* PLAY loops the pattern built here, whatever the project's song mode */
    for (int t = 0; t < RP_TRACKS; t++) RP.pat[0].sound[t].p[RP_LEVEL] = 0.0f;   /* only the clicks: no sound may hum (stub gate) */
    for (int t = 0; t < RP_TRACKS; t++) for (int s = 0; s < RP_STEPS; s++) RP.pat[0].seq[t].step[s].flags = 0;
    RP.pat[0].length = (uint8_t)lens[k]; RP.pat[0].per_track = 0; RP.pat[0].scale = 4;
    rp_send(RP_CMD_PLAY, 0, 0, 0, 0.0f);
    for (int f = 0; f < 48000 * 4; f += 256) { vibe_on_audio(0, out_l, out_r, 256); for (int i = 0; i < 256; i++) buf[f + i] = out_l[i]; }
    int n = 0, quiet = 100000; long at[16];
    for (int f = 0; f < 48000 * 4; f++) {
      if (fabsf(buf[f]) > 1e-3f) { if (quiet > 2000 && n < 16) at[n++] = f; quiet = 0; } else quiet++;
    }
    CHECK(n == 8, "pattern of %d steps: %d clicks in 4 s, want 8", lens[k], n);
    for (int i = 0; i < n && i < 8; i++) CHECK(labs(at[i] - i * 24000L) <= 2, "pattern of %d steps: click %d at %ld, want %d", lens[k], i, at[i], i * 24000);
  }
}

/* A5: a smoother toward 0 must reach 0, not hang in the denormal range (a CPU tax on x86 hosts): MASTER at 0 while a
   note sounds gives exactly 0.0 out after a few seconds */
static void t_denormal(void)
{
  vibe_on_init(48000.0f);
  for (int t = 0; t < RP_TRACKS; t++) for (int s = 0; s < RP_STEPS; s++) RP.pat[0].seq[t].step[s].flags = 0;
  RP.pat[0].sound[0].p[RP_LPG_LEVEL] = 1.0f;                                 /* the gate open: it sounds while held */
  RP.pat[0].sound[0].p[RP_LEVEL] = 1.0f;
  note(0, 60, 1);
  audio(20);
  float pk = 0.0f;
  for (int i = 0; i < 256; i++) pk = fabsf(out_l[i]) > pk ? fabsf(out_l[i]) : pk;
  CHECK(pk > 0.01f, "the note sounds (%g)", pk);
  RP.fx[RP_FX_MASTER] = 0.0f;
  audio(48000 * 4 / 256);
  int nz = 0;
  for (int i = 0; i < 256; i++) nz += out_l[i] != 0.0f || out_r[i] != 0.0f;
  CHECK(nz == 0, "MASTER 0: %d samples of the last block are not exactly 0 (%g)", nz, out_l[0]);
  RP.fx[RP_FX_MASTER] = 1.0f;                                                /* the same for a voice's LEVEL at 0 */
  RP.fx[RP_FX_SPRING_MIX] = 0.0f; RP.fx[RP_FX_COMP_ON] = 0.0f;               /* (the spring's tiny bias stays out) */
  RP.pat[0].sound[0].p[RP_LEVEL] = 0.0f;
  audio(48000 * 4 / 256);
  nz = 0;
  for (int i = 0; i < 256; i++) nz += out_l[i] != 0.0f || out_r[i] != 0.0f;
  CHECK(nz == 0 && ST.gate[0] == 1, "LEVEL 0: %d samples of the last block are not exactly 0 (%g), gate %d", nz, out_l[0], ST.gate[0]);
  note(0, 60, 0);
}

/* A9: the sustain pedal is not the HOLD setting: a latched HOLD survives a pedal press + release, and is not switched */
static void t_pedal(void)
{
  vibe_on_init(48000.0f);
  for (int t = 0; t < RP_TRACKS; t++) for (int s = 0; s < RP_STEPS; s++) RP.pat[0].seq[t].step[s].flags = 0;
  RP.keys.hold = 1; RP.keys.arp_on = 0;
  note(0, 60, 1); audio(4); note(0, 60, 0); audio(20);
  CHECK(ST.gate[0] == 1, "HOLD latches the note");
  cc(0, 64, 127); audio(4); cc(0, 64, 0); audio(20);
  CHECK(RP.keys.hold == 1, "the pedal switched the saved HOLD off");
  CHECK(ST.gate[0] == 1, "the pedal let the HOLD-latched note go");
  RP.keys.hold = 0; audio(20);
  CHECK(ST.gate[0] == 0, "HOLD off lets it go");
  cc(0, 64, 127); audio(2);                                                  /* the pedal alone latches ... */
  CHECK(RP.keys.hold == 0, "the pedal wrote HOLD");
  note(0, 62, 1); audio(4); note(0, 62, 0); audio(20);
  CHECK(ST.gate[0] == 1, "the pedal latches");
  cc(0, 64, 0); audio(20);                                                   /* ... and letting go lets go */
  CHECK(ST.gate[0] == 0, "the pedal let go: %d", ST.gate[0]);
}

int main(void)
{
  t_pedal();          printf("pedal done\n");
  t_denormal();       printf("denormal done\n");
  t_metronome();      printf("metronome done\n");
  t_stalled_ring();   printf("stalled ring done\n");
  if (fails) { printf("FAIL test_main: %d checks failed\n", fails); return 1; }
  printf("PASS test_main\n");
  return 0;
}
