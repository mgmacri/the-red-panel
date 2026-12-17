/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tests/fixtures/rp_fixture.h: patterns as test data. A fixture file (.rpf, plain text, format in
 * rp_fixture.c) holds one whole rp_pattern – its eight sounds, every lane, every lock – so a test can load a busy,
 * known pattern without any factory content. Test code only; never linked into the firmware. */
#ifndef RP_FIXTURE_H
#define RP_FIXTURE_H
#include <stdio.h>
#include "rp.h"

/* the fixtures in this folder (paths from the repository root, where the tests run) */
#define FIX_POSSUM   "tests/fixtures/possum-strut.rpf"   /* the first demo groove: 32 steps, conditions, locks, a retrig */
#define FIX_BACKBONE "tests/fixtures/backbone.rpf"       /* its breakdown, the same kit */
#define FIX_ACID     "tests/fixtures/acid.rpf"           /* an acid line: accents, tied slides, a FILL roll, 126 bpm */
#define FIX_MOTM_OLD "tests/fixtures/motm-a04.rpf"       /* the MOTM loop as the factory held it in A04 (FILL drums) */

int  rp_fixture_load(const char *path, rp_pattern *p);   /* 0 = loaded; else a message on stderr and p is zeroed */
void rp_fixture_write(FILE *f, const rp_pattern *p);      /* the inverse: load(write(p)) == p, byte for byte */
void rp_fixture_need(const char *path, rp_pattern *p);    /* load or exit(1): a missing fixture is a broken test */
#endif
