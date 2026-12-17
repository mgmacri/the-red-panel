/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tools/factory/rp_ops.h: the "ops" listing – every value of a project, a sound library and an empty
 * pattern as plain numbers, one record per line. Host tools only, never in the firmware.
 *
 * It is the bridge between the text files in data/factory/ (factory.py reads and writes those, by name) and the
 * firmware's own structures (C reads and writes these, by number). No defaults and no names to resolve: floats are
 * their 32 bits in hex, so nothing is lost either way. The grammar (one record per line, names to the end of the line):
 *   lib <count>                                       the library has <count> sounds
 *   snd <i> <name>                                    the records below fill library sound i ...
 *   tsnd <pattern> <track> <name>                     ... or the sound of a pattern's track
 *     p <param> <hex>   m <src> <dst> <amount> <on 0|1>   pv <a> <b> <c> <d>
 *   pat <pattern> <length> <per_track> <swing> <scale> <bpm hex> <name>      a used pattern
 *   trk <pattern> <track> <length> <scale>
 *   st <pattern> <track> <step> <flags> <note> <vel> <len> <micro> <cond> <retrig>   (steps that are all zero are left out)
 *   lane <pattern> <track> <lane> <param, 255 = free>                       (every lane of every track of a used pattern)
 *   lv <pattern> <track> <lane> <step> <byte 1..255>                         (zero bytes are left out)
 *   head <bpm hex> <song_len> <song_loop> <song_mode> <tempo_per_pattern> <mute> <solo> <metronome> <open pattern>
 *   fx <i> <hex>   keys <12 numbers, rp_keys_cfg order>   view <4 numbers, rp_view order>
 *   row <i> <pattern> <repeats> <mutes> <flags>                              (every row)
 *   blank <length> <per_track> <swing> <scale> <bpm hex>    btrk <track> <length> <scale> <kit sound name>
 */
#ifndef RP_OPS_H
#define RP_OPS_H
#include <stdio.h>
#include "rp.h"

void ops_sound(FILE *f, const rp_sound *s);              /* p / m / pv records of one sound */
void ops_project(FILE *f, int open_pattern);             /* head, fx, keys, view, rows, every used pattern of RP */
void ops_blank(FILE *f, const rp_pattern *p);            /* an empty pattern as "blank" + "btrk" (kit = its sound names) */
#endif
