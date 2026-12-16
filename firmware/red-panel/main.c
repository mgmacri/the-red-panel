/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – main.c: the four callbacks. The only file that talks to the host about events and sound.
 *
 * What it is: the patch bay between the host and the modules.
 *   CONTROL flow  vibe_on_event   SAVE -> store, PARAM -> daw, everything else to the UI first; what the UI leaves
 *                                 (notes, bend, pressure, sustain, pedal) becomes rp_cmd's for the audio flow.
 *                 vibe_on_draw    the UI's picture, then the two housekeepers (DAW sync, autosave).
 *   AUDIO flow    vibe_on_audio   commands -> keys / sequencer / voices; then the block in event-exact spans of at most
 *                                 RP_MAX_CHUNK frames: voices -> spring -> levelling amplifier -> master -> soft clip.
 *
 * Why the span loop is nested: rp_seq_run() and rp_keys_run() each fire what is due NOW and return how many frames may
 * pass before their next event – and each can only keep its own clock by counting what it returned. So the sequencer's
 * span is rendered completely, cut into the keyboard's (arpeggiator's) spans inside it; neither clock ever runs ahead
 * of the sound.
 *
 * Nothing here allocates, logs or stores in the audio flow. Cross-flow state: RP is read-only in vibe_on_audio, ST is
 * written only there, and the few statics below belong to exactly one flow each (marked [C] / [A]).
 */
#include "rp.h"

VIBE_PARALLEL_AUDIO

#define BEND_RANGE_ST   2.0f      /* pitch bend range in semitones (a +-12 option is planned: make it a project setting) */
#define SOFT_KNEE       0.9f      /* the output clipper is the identity below this */

/* ---- [C] which note a key / MIDI note started, and on which track – so its note-off finds it again even when the
 *      octave, the transpose or the selected track moved while it was held ---------------------------------------- */
static uint8_t key_note[128];           /* by the host's note number: the shifted note + 1, 0 = not held */
static uint8_t key_track[128];
static uint8_t midi_track[16][128];     /* by channel and note: track + 1, 0 = not held */

/* ---- [A] the audio flow's own state (zeroed / set in vibe_on_init, which runs alone) ---- */
static float chunk_l[RP_MAX_CHUNK], chunk_r[RP_MAX_CHUNK], chunk_send[RP_MAX_CHUNK];
static float master_now;             /* the smoothed master gain */
static float k_smooth, k_click;      /* one-pole factors, computed once in init (vd_coef is not for the audio flow) */
static float click_env, click_ph, click_hz;
static int   click_beat = -1;        /* the quarter the metronome last clicked on, -1 = not playing */
static float click_q = -1.0f;        /* the position (quarters) at the end of the last chunk */
static int   bad_blocks;             /* blocks in a row that had to be silenced */

static int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

/* RP.keys.midi_mode (KEYS page, KEYBOARD tab): OMNI (default) = every channel plays the selected track, so a
   one-channel keyboard follows the panel; MULTI = channels 1-8 address tracks 1-8 (a DAW's eight lanes), the rest
   the selected track. A held note remembers its track (midi_track), so switching mid-note never hangs one. */
static int track_of_channel(int ch)
{
  return RP.keys.midi_mode == RP_MIDI_MULTI && ch >= 0 && ch < RP_TRACKS ? ch : rp_ui_track();
}

static void forget_held(void)
{
  memset(key_note, 0, sizeof key_note);
  memset(midi_track, 0, sizeof midi_track);
}

static void ev_note(const vibe_event *e)
{
  int note = e->id & 127;
  if (e->midi[1] == VIBE_NOTE_KEYS || e->midi[1] == VIBE_NOTE_PADS) {   /* the device's own keys: octave + transpose */
    if (e->down) {
      int t = clampi(rp_ui_track(), 0, RP_TRACKS - 1);
      int n = clampi(note + RP.keys.octave * 12 + RP.keys.transpose, 0, 127);
      if (key_note[note]) rp_send(RP_CMD_NOTE_OFF, key_track[note], key_note[note] - 1, 0, 0.0f);   /* a stuck one */
      key_note[note] = (uint8_t)(n + 1); key_track[note] = (uint8_t)t;
      rp_send(RP_CMD_NOTE_ON, t, n, 0, e->value);
      if (RP.rec && ST.playing) rp_edit_rec_note(t, n, e->value);
    } else if (key_note[note]) {
      rp_send(RP_CMD_NOTE_OFF, key_track[note], key_note[note] - 1, 0, 0.0f);
      key_note[note] = 0;
    }
    return;
  }
  /* MIDI in and the DAW's notes: played as written */
  int ch = e->midi[0] & 15;
  if (e->down) {
    int t = clampi(track_of_channel(ch), 0, RP_TRACKS - 1);
    if (midi_track[ch][note]) rp_send(RP_CMD_NOTE_OFF, midi_track[ch][note] - 1, note, 0, 0.0f);
    midi_track[ch][note] = (uint8_t)(t + 1);
    rp_send(RP_CMD_NOTE_ON, t, note, 0, e->value);
    if (RP.rec && ST.playing) rp_edit_rec_note(t, note, e->value);
  } else if (midi_track[ch][note]) {
    rp_send(RP_CMD_NOTE_OFF, midi_track[ch][note] - 1, note, 0, 0.0f);
    midi_track[ch][note] = 0;
  }
}

/* the sustain pedal: its own state, never the saved HOLD setting (review A9: the pedal used to switch a latched HOLD
   off and could be saved as HOLD on). rp_keys latches while either is on; letting go of the pedal lets its notes go. */
static uint8_t pedal_down;           /* [C] */
static void set_hold(int on)
{
  on = on ? 1 : 0;
  if (pedal_down == on) return;
  if (rp_send(RP_CMD_PEDAL, 0, on, 0, 0.0f)) pedal_down = (uint8_t)on;   /* a dropped one is sent at the next change */
}

static void ev_midi(const vibe_event *e)
{
  int st = e->midi[0] & 0xF0, ch = e->midi[0] & 15, d1 = e->midi[1] & 127, d2 = e->midi[2] & 127;
  int t = clampi(track_of_channel(ch), 0, RP_TRACKS - 1);
  switch (st) {
  case 0xE0: {                                                   /* pitch bend, 14 bit around 8192 */
    float b = (float)((d2 << 7 | d1) - 8192) / 8192.0f;
    rp_send(RP_CMD_BEND, t, 0, 0, b * BEND_RANGE_ST);
    break;
  }
  case 0xD0: rp_send(RP_CMD_PRESSURE, t, 0, 0, (float)d1 / 127.0f); break;    /* channel aftertouch */
  case 0xA0: rp_send(RP_CMD_PRESSURE, t, 0, 0, (float)d2 / 127.0f); break;    /* poly aftertouch: the voice is mono */
  case 0xB0:
    if (d1 == 1) rp_send(RP_CMD_PRESSURE, t, 0, 0, (float)d2 / 127.0f);       /* mod wheel = the Easel's pressure */
    else if (d1 == 64) set_hold(d2 >= 64);
    else if (d1 == 120 || d1 == 123) { rp_send(RP_CMD_ALL_OFF, 0xFF, 0, 0, 0.0f); forget_held(); }
    break;
  default: break;
  }
}

/* ================================================================================================================ */

void vibe_on_init(float sample_rate)
{
  RP_SR = sample_rate > 1000.0f ? sample_rate : 48000.0f;
  rp_core_init();
  rp_voice_init(RP_SR);
  rp_keys_init(RP_SR);
  rp_seq_init(RP_SR);
  rp_spring_init(RP_SR);
  rp_comp_init(RP_SR);
  rp_store_init();                   /* the saved project replaces the factory one – before the DAW learns the values */
  rp_daw_init();
  rp_ui_init();
  forget_held(); pedal_down = 0;
  k_smooth = vd_coef(0.02f, RP_SR); k_click = vd_coef(0.012f, RP_SR);
  master_now = 0.0f; click_env = 0.0f; click_beat = -1; click_q = -1.0f; bad_blocks = 0;
  /* the keyboard's octave is the project's (RP.keys.octave, the KEYS page), so the SDK must not move it as well */
  vibe_notes(VIBE_NOTES | VIBE_NOTES_OWN_OCTAVE);
}

void vibe_on_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_SAVE) { rp_store_save(); return; }       /* the host reads our files right after this call */
  if (e->type == VIBE_EV_PARAM) { rp_daw_event(e); return; }
  if (rp_ui_event(e)) return;

  switch (e->type) {
  case VIBE_EV_NOTE: ev_note(e); break;
  case VIBE_EV_MIDI: ev_midi(e); break;
  case VIBE_EV_PEDAL:
    if (e->id == VIBE_PEDAL_EXPR) {
      float v = e->value < 0.0f ? 0.0f : (e->value > 1.0f ? 1.0f : e->value);
      rp_send(RP_CMD_PRESSURE, clampi(rp_ui_track(), 0, RP_TRACKS - 1), 0, 0, v);
    } else if (e->id == VIBE_PEDAL_SWITCH) set_hold(e->down);
    break;
  case VIBE_EV_BUTTON:               /* a UI that leaves OCT -/+ alone still gets a keyboard that moves */
    if (e->down && (e->id == VB_OCT_DOWN || e->id == VB_OCT_UP)) {
      RP.keys.octave = (int8_t)clampi(RP.keys.octave + (e->id == VB_OCT_UP ? 1 : -1), -4, 4);
      rp_edit_touch_global();
    }
    break;
  default: break;
  }
}

/* ---- [A] the audio flow ----------------------------------------------------------------------------------------- */
static int finite_bits(float x)      /* -ffast-math would fold `x != x` away: ask the exponent */
{
  union { float f; uint32_t u; } v; v.f = x;
  return (v.u & 0x7F800000u) != 0x7F800000u;
}

static float soft_clip(float x)
{
  float a = x < 0.0f ? -x : x;
  if (a <= SOFT_KNEE) return x;
  a = SOFT_KNEE + (1.0f - SOFT_KNEE) * vd_tanh((a - SOFT_KNEE) / (1.0f - SOFT_KNEE));
  if (a > 1.0f) a = 1.0f;
  return x < 0.0f ? -a : a;
}

static void dispatch(const rp_cmd *c)
{
  int all = c->track == 0xFF, ok = c->track < RP_TRACKS;
  switch (c->type) {
  case RP_CMD_NOTE_ON: case RP_CMD_NOTE_OFF: if (ok) rp_keys_cmd(c); break;
  case RP_CMD_KEYS_RESET: case RP_CMD_PEDAL: rp_keys_cmd(c); break;
  case RP_CMD_ALL_OFF:
    if (!all && !ok) break;
    rp_keys_cmd(c);                                   /* the arp and the latch forget their notes … */
    rp_voice_all_off(all ? -1 : c->track);            /* … and whatever still sounds is released */
    break;
  case RP_CMD_PRESSURE: if (ok) rp_voice_pressure(c->track, c->f); break;
  case RP_CMD_BEND:     if (ok) rp_voice_bend(c->track, c->f); break;
  case RP_CMD_STOP:
    rp_seq_cmd(c);
    rp_voice_all_off(-1);                             /* STOP never leaves a note hanging */
    break;
  case RP_CMD_PREVIEW: if (ok) rp_seq_cmd(c); break;
  case RP_CMD_PLAY: case RP_CMD_PATTERN: case RP_CMD_SONG_ROW: case RP_CMD_FILL: case RP_CMD_SONG_SHIFT: rp_seq_cmd(c); break;
  default: break;
  }
}

/* the metronome: a short sine ping on every quarter, higher on the first of four. q1 = the sequencer's position in
   quarters at the END of this chunk (rp_seq_beat_phase: right at every pattern scale), qpf = quarters per frame.
   Returns the frame of the chunk where the quarter begins, -1 = no click in this chunk. */
static int click_check(int n, float q1, float qpf)
{
  if (!RP.metronome || !(q1 >= 0.0f) || !(qpf > 0.0f)) { click_beat = -1; click_q = -1.0f; return -1; }
  if (q1 < click_q - 1e-4f) click_beat = -1;          /* the pattern started over: its first quarter clicks again */
  click_q = q1;
  int beat = (int)q1;
  if (beat == click_beat) return -1;
  float back = (q1 - (float)beat) / qpf;              /* frames from the quarter's start to the chunk's end */
  click_beat = beat;
  if (back > (float)n + 1.0f) return -1;              /* switched on (or joined) in the middle of a quarter */
  int at = n - 1 - (int)back;
  click_hz = (beat & 3) == 0 ? 1760.0f : 1175.0f;
  return at < 0 ? 0 : (at > n - 1 ? n - 1 : at);
}

static void render_chunk(float *out_l, float *out_r, int n, float bpm, float q1)
{
  for (int i = 0; i < n; i++) chunk_l[i] = chunk_r[i] = chunk_send[i] = 0.0f;
  rp_voice_render(chunk_l, chunk_r, chunk_send, n, bpm);
  rp_spring_process(chunk_send, chunk_l, chunk_r, n);
  rp_comp_process(chunk_l, chunk_r, n);

  float m = RP.fx[RP_FX_MASTER];
  m = m < 0.0f ? 0.0f : (m > 1.0f ? 1.0f : m);
  const float target = m * m;                         /* square law (as rp_fx_format reads it): top half 12 dB, 0.88 = -2.2 dB */
  const int click_at = click_check(n, q1, bpm / (60.0f * RP_SR));
  const float smooth = k_smooth, click_dec = k_click, click_dt = click_hz / RP_SR;
  for (int i = 0; i < n; i++) {
    master_now = target + (master_now - target) * smooth;
    if (i == click_at) { click_env = 0.3f; click_ph = 0.0f; }
    float l = chunk_l[i] * master_now, r = chunk_r[i] * master_now;
    if (click_env > 1e-4f) {                          /* after the master: the click keeps its level */
      float c = vd_sin(click_ph) * click_env;
      click_ph += click_dt; if (click_ph >= 1.0f) click_ph -= 1.0f;
      click_env *= click_dec;
      l += c; r += c;
    }
    /* transparent below the knee, then a tanh shoulder that lands at exactly +-1: slope 1 at the knee, so no kink */
    out_l[i] = soft_clip(l); out_r[i] = soft_clip(r);
  }
  /* x * k rounds back to x in the denormal range: land on 0 instead of multiplying denormals forever (review A5) */
  if (target == 0.0f && master_now < 1e-9f) master_now = 0.0f;
}

void vibe_on_audio(const float *in, float *out_l, float *out_r, int frames)
{
  (void)in;
  if (frames <= 0) return;

  rp_cmd c;
  for (int k = 0; k < 256 && rp_cmd_pop(&c); k++) dispatch(&c);   /* bounded: one ring's worth a block at most */

  rp_seq_block(frames);
  int pos = 0;
  while (pos < frames) {
    int want = frames - pos; if (want > RP_MAX_CHUNK) want = RP_MAX_CHUNK;
    int span = rp_seq_run(want);                      /* the sequencer's trigs due now; its clock moves on by `span` */
    if (span < 1) span = 1; else if (span > want) span = want;
    const float q_end = rp_seq_beat_phase();          /* quarters at the end of the span (-1: stopped) */
    for (int done = 0; done < span;) {
      float bpm = rp_seq_bpm();
      int n = rp_keys_run(span - done, bpm);          /* the keyboard's / arpeggiator's notes due now */
      if (n < 1) n = 1; else if (n > span - done) n = span - done;
      float q1 = q_end < 0.0f ? -1.0f : q_end - (float)(span - done - n) * bpm / (60.0f * RP_SR);
      render_chunk(out_l + pos + done, out_r + pos + done, n, bpm, q1);
      done += n;
    }
    pos += span;
  }

  /* meters + the one safety net: a block with a NaN or an infinity in it is never played */
  float pl = 0.0f, pr = 0.0f; int bad = 0;
  for (int i = 0; i < frames; i++) {
    if (!finite_bits(out_l[i]) || !finite_bits(out_r[i])) { bad = 1; break; }
    float a = out_l[i] < 0.0f ? -out_l[i] : out_l[i], b = out_r[i] < 0.0f ? -out_r[i] : out_r[i];
    if (a > pl) pl = a;
    if (b > pr) pr = b;
  }
  if (bad) {
    for (int i = 0; i < frames; i++) out_l[i] = out_r[i] = 0.0f;
    pl = pr = 0.0f; master_now = 0.0f; click_env = 0.0f;
    rp_voice_all_off(-1);
    bad_blocks++;
    /* a NaN that sits in a filter's memory survives a note-off: clear the voices' state, then the effects' */
    if (bad_blocks >= 2) for (int t = 0; t < RP_TRACKS; t++) { rp_osc_reset(t); rp_lpg_reset(t); rp_mod_reset(t); }
    if (bad_blocks == 4) { rp_spring_init(RP_SR); rp_comp_init(RP_SR); }
  } else bad_blocks = 0;

  float fall = 1.0f - (float)frames / (0.3f * RP_SR);   /* the meters fall back in about a third of a second */
  if (fall < 0.0f) fall = 0.0f;
  float ml = ST.peak_l * fall, mr = ST.peak_r * fall;
  ST.peak_l = pl > ml ? pl : (ml > 1e-6f ? ml : 0.0f);
  ST.peak_r = pr > mr ? pr : (mr > 1e-6f ? mr : 0.0f);
  float gr = rp_comp_gr_db();
  ST.gr_db = finite_bits(gr) && gr > 0.0f ? gr : 0.0f;
}

void vibe_on_draw(uint16_t *fb)
{
  rp_cmd_retry();                    /* note offs / controller values that found the ring full (review A2) */
  rp_ui_draw(fb);
  rp_daw_sync();
  rp_store_tick();
}
