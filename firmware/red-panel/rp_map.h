/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_map.h: the VOICE agent's private header (rp_params.c, rp_mod.c, rp_voice.c, rp_keys.c).
 *
 * The normalised (0..1) -> natural-unit mappings of the track parameters live in rp_params.c, next to the table that
 * describes them and the formatter that prints them, so that what you hear, what is stored and what the display says
 * can never drift apart. Everything here is [*] (pure functions) unless tagged.
 */
#ifndef RP_MAP_H
#define RP_MAP_H
#include "rp.h"

float rp_map_tune_st(float v);        /* RP_TUNE: whole semitones -24..+24 */
float rp_map_fine_st(float v);        /* RP_FINE: -1..+1 semitone (+-100 cents) */
float rp_map_lfo_hz(float v);         /* RP_MOD_RATE in LOW range: 0.05..50 Hz */
float rp_map_ratio(float v);          /* RP_MOD_RATE in HIGH range: 0.25..16, snapped to musical ratios near the detents */
float rp_map_atk_s(float v);          /* RP_ENV_ATK: 0.001..2 s */
float rp_map_sus_s(float v);          /* RP_ENV_SUS: 0..4 s (0 really is 0) */
float rp_map_dec_s(float v);          /* RP_ENV_DEC: 0.005..10 s */
float rp_map_pulse_hz(float v);       /* RP_PULSE_RATE in FREE mode: 0.1..40 Hz */
#define RP_PULSE_DIVS 10
int   rp_map_pulse_div(float v);      /* RP_PULSE_RATE in SYNC mode: division index 0..RP_PULSE_DIVS-1 (1/1 .. 1/32) */
float rp_map_pulse_div_beats(int i);  /* the division's length in quarter notes */
const char *rp_map_pulse_div_name(int i);   /* "1/8T" */
float rp_map_rnd_hz(float v);         /* RP_RND_RATE: 0.05..50 Hz */
float rp_map_porta_s(float v);        /* RP_PORTA: 0..2 s (0 = off) */
float rp_map_level(float v);          /* RP_LEVEL: linear gain 0..1 (square law) */

/* the inverses (natural -> normalised, clamped to 0..1) – for the factory tables, the tests and editors */
float rp_unmap_tune_st(float st);
float rp_unmap_fine_st(float st);
float rp_unmap_lfo_hz(float hz);
float rp_unmap_ratio(float ratio);
float rp_unmap_atk_s(float s);
float rp_unmap_sus_s(float s);
float rp_unmap_dec_s(float s);
float rp_unmap_pulse_hz(float hz);
float rp_unmap_pulse_div(int i);
float rp_unmap_rnd_hz(float hz);
float rp_unmap_porta_s(float s);
float rp_unmap_level(float gain);

/* rp_param_format() cannot know which unit RP_MOD_RATE (Hz / ratio) and RP_PULSE_RATE (Hz / division) are in: it
 * prints Hz. This one looks at the sound's own RP_MOD_RANGE / RP_PULSE_MODE: p = the sound's RP_P_COUNT values. */
void rp_param_format_snd(int param, const float *p, char *buf);

/* [A] frames rendered by rp_voice_render since init: the audio flow's sample clock (the arpeggiator runs on it, so
 * it stays sample accurate however main.c combines the event horizons of rp_seq_run and rp_keys_run). */
uint32_t rp_voice_frames(void);

#endif
