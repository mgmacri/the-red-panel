/* SPDX-License-Identifier: GPL-3.0-or-later – the event log of stub_voice_for_keys.c */
#ifndef STUB_VOICE_FOR_KEYS_H
#define STUB_VOICE_FOR_KEYS_H
#include "rp.h"
enum { KEV_ON, KEV_OFF, KEV_ALL_OFF };
typedef struct { int type, track, note, slide; float vel; uint32_t frame; } kev;
#define KEV_MAX 4096
extern kev kev_log[KEV_MAX]; extern int kev_n; extern uint32_t kev_clock;
#endif
