/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – tests/fixtures/rp_fixture.c: load and write a pattern fixture (.rpf). Test code only.
 *
 * The format: one keyword per line, '#' starts a comment, names to the end of the line. Every field of rp_pattern is
 * written, so a fixture depends on no default anywhere (not the factory's, not RP_PARAM[]'s):
 *   name <text>                    the pattern's name          used | length | per_track | swing | scale <n>
 *   bpm <float>
 *   sound <track 1-8> <text>       the track's sound name; then, for that track:
 *     p <track> <param id> <float>          every parameter, by its id in RP_PARAM[] (rp_params.c)
 *     amt <track> <SRC> <DST> <n>           a non-zero matrix amount (RP_SRC_NAME / RP_DST_NAME); "on" after it = routed
 *     preset <track> <a> <b> <c> <d>        the four preset voltages
 *   track <track> length <n> scale <n>
 *   blank <note> <vel> <len>       what an unset step holds (written once, before the steps)
 *   step <track> <step 1-64> <flags> <note> <vel> <len> <micro> <cond> <retrig>
 *                                  flags: letters T (trig) L (lock trig) S (slide) A (accent), "-" for none; cond is the
 *                                  enum rp_cond number (its name in a comment)
 *   lane <track> <lane 1-8> <param id>
 *   lock <track> <lane 1-8> <step 1-64> <value 1-255>
 * Floats are written with 9 significant digits, which read back to the same float. */
#include <stdlib.h>
#include <string.h>
#include "rp_fixture.h"

static int param_of(const char *id) { for (int i = 0; i < RP_P_COUNT; i++) if (!strcmp(RP_PARAM[i].id, id)) return i; return -1; }
static int src_of(const char *n) { for (int i = 0; i < RP_SRC_COUNT; i++) if (!strcmp(RP_SRC_NAME[i], n)) return i; return -1; }
static int dst_of(const char *n) { for (int i = 0; i < RP_DST_COUNT; i++) if (!strcmp(RP_DST_NAME[i], n)) return i; return -1; }

static const char *rest(const char *line, int skip)     /* the text after `skip` words */
{
  const char *s = line;
  for (int k = 0; k < skip; k++) { while (*s == ' ') s++; while (*s && *s != ' ') s++; }
  while (*s == ' ') s++;
  return s;
}

int rp_fixture_load(const char *path, rp_pattern *p)
{
  memset(p, 0, sizeof *p);
  for (int t = 0; t < RP_TRACKS; t++) memset(p->seq[t].lock_param, 0xFF, sizeof p->seq[t].lock_param);   /* lanes free */
  FILE *f = fopen(path, "r");
  if (!f) { fprintf(stderr, "fixture %s: cannot open\n", path); return -1; }
  char line[512], w[6][32];
  int ln = 0, bad = 0, bn = 60, bv = 100, bl = 4, blanked = 0;
  while (fgets(line, sizeof line, f)) {
    ln++;
    char *e = strchr(line, '#'); if (e) *e = 0;
    e = line + strlen(line); while (e > line && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ')) *--e = 0;
    int n = sscanf(line, "%31s %31s %31s %31s %31s %31s", w[0], w[1], w[2], w[3], w[4], w[5]);
    if (n < 1) continue;
    int t = n > 1 ? atoi(w[1]) - 1 : -1, ok = 1;
    if (!strcmp(w[0], "name")) strncpy(p->name, rest(line, 1), sizeof p->name - 1);
    else if (!strcmp(w[0], "used") && n == 2) p->used = (uint8_t)atoi(w[1]);
    else if (!strcmp(w[0], "length") && n == 2) p->length = (uint8_t)atoi(w[1]);
    else if (!strcmp(w[0], "per_track") && n == 2) p->per_track = (uint8_t)atoi(w[1]);
    else if (!strcmp(w[0], "swing") && n == 2) p->swing = (uint8_t)atoi(w[1]);
    else if (!strcmp(w[0], "scale") && n == 2) p->scale = (uint8_t)atoi(w[1]);
    else if (!strcmp(w[0], "bpm") && n == 2) p->bpm = strtof(w[1], 0);
    else if (!strcmp(w[0], "blank") && n == 4) {
      bn = atoi(w[1]); bv = atoi(w[2]); bl = atoi(w[3]); blanked = 1;
      for (int k = 0; k < RP_TRACKS; k++) for (int s = 0; s < RP_STEPS; s++) {
        rp_step *x = &p->seq[k].step[s]; x->note = (uint8_t)bn; x->vel = (uint8_t)bv; x->len = (uint8_t)bl;
      }
    } else if (t < 0 || t >= RP_TRACKS) ok = 0;
    else if (!strcmp(w[0], "sound")) strncpy(p->sound[t].name, rest(line, 2), sizeof p->sound[t].name - 1);
    else if (!strcmp(w[0], "p") && n == 4) { int k = param_of(w[2]); if (k < 0) ok = 0; else p->sound[t].p[k] = strtof(w[3], 0); }
    else if (!strcmp(w[0], "amt") && n >= 5) {
      int a = src_of(w[2]), d = dst_of(w[3]);
      if (a < 0 || d < 0) ok = 0;
      else {
        p->sound[t].mtx_amt[a][d] = (int8_t)atoi(w[4]);
        if (n == 6 && !strcmp(w[5], "on")) p->sound[t].mtx_on[a] |= (uint8_t)(1u << d);
      }
    } else if (!strcmp(w[0], "preset") && n == 6) for (int k = 0; k < 4; k++) p->sound[t].preset_v[k] = (uint8_t)atoi(w[2 + k]);
    else if (!strcmp(w[0], "track") && n == 6) { p->seq[t].length = (uint8_t)atoi(w[3]); p->seq[t].scale = (uint8_t)atoi(w[5]); }
    else if (!strcmp(w[0], "lane") && n == 4) {
      int l = atoi(w[2]) - 1, k = param_of(w[3]);
      if (l < 0 || l >= RP_LOCK_LANES || k < 0) ok = 0; else p->seq[t].lock_param[l] = (uint8_t)k;
    } else if (!strcmp(w[0], "lock") && n == 5) {
      int l = atoi(w[2]) - 1, s = atoi(w[3]) - 1;
      if (l < 0 || l >= RP_LOCK_LANES || s < 0 || s >= RP_STEPS) ok = 0; else p->seq[t].lock_val[l][s] = (uint8_t)atoi(w[4]);
    } else if (!strcmp(w[0], "step")) {
      int s, fl = 0, v[6]; char fs[8];
      if (sscanf(line, "step %*d %d %7s %d %d %d %d %d %d", &s, fs, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) != 8 || s < 1 || s > RP_STEPS) ok = 0;
      else {
        for (const char *c = fs; *c; c++)
          fl |= *c == 'T' ? RP_ST_TRIG : *c == 'L' ? RP_ST_LOCK : *c == 'S' ? RP_ST_SLIDE : *c == 'A' ? RP_ST_ACCENT : 0;
        rp_step *x = &p->seq[t].step[s - 1];
        x->flags = (uint8_t)fl; x->note = (uint8_t)v[0]; x->vel = (uint8_t)v[1]; x->len = (uint8_t)v[2];
        x->micro = (int8_t)v[3]; x->cond = (uint8_t)v[4]; x->retrig = (uint8_t)v[5];
      }
    } else ok = 0;
    if (!ok) { fprintf(stderr, "fixture %s:%d: cannot read \"%s\"\n", path, ln, line); bad++; }
  }
  fclose(f);
  if (!blanked) { fprintf(stderr, "fixture %s: no 'blank' line\n", path); bad++; }
  if (bad) { memset(p, 0, sizeof *p); return -1; }
  return 0;
}

void rp_fixture_need(const char *path, rp_pattern *p)
{
  if (rp_fixture_load(path, p)) { printf("FAIL fixture %s does not load\n", path); exit(1); }
}

static void flag_str(int fl, char *b)
{
  int n = 0;
  if (fl & RP_ST_TRIG) b[n++] = 'T';
  if (fl & RP_ST_LOCK) b[n++] = 'L';
  if (fl & RP_ST_SLIDE) b[n++] = 'S';
  if (fl & RP_ST_ACCENT) b[n++] = 'A';
  if (!n) b[n++] = '-';
  b[n] = 0;
}

void rp_fixture_write(FILE *f, const rp_pattern *p)
{
  fprintf(f, "name %s\nused %d\nlength %d\nper_track %d\nswing %d\nscale %d\nbpm %.9g\n",
          p->name, p->used, p->length, p->per_track, p->swing, p->scale, (double)p->bpm);
  for (int t = 0; t < RP_TRACKS; t++) {
    const rp_sound *s = &p->sound[t];
    fprintf(f, "\nsound %d %s\n", t + 1, s->name);
    for (int k = 0; k < RP_P_COUNT; k++) fprintf(f, "p %d %s %.9g\n", t + 1, RP_PARAM[k].id, (double)s->p[k]);
    for (int a = 0; a < RP_SRC_COUNT; a++)
      for (int d = 0; d < RP_DST_COUNT; d++) {
        int on = (s->mtx_on[a] >> d) & 1;
        if (s->mtx_amt[a][d] || on) fprintf(f, "amt %d %s %s %d%s\n", t + 1, RP_SRC_NAME[a], RP_DST_NAME[d], s->mtx_amt[a][d], on ? " on" : "");
      }
    fprintf(f, "preset %d %d %d %d %d\n", t + 1, s->preset_v[0], s->preset_v[1], s->preset_v[2], s->preset_v[3]);
  }
  /* the blank step: what the first unset step holds (all unset steps of a factory pattern hold the same) */
  int bn = 60, bv = 100, bl = 4;
  for (int t = RP_TRACKS - 1; t >= 0; t--) for (int s = RP_STEPS - 1; s >= 0; s--) {
    const rp_step *x = &p->seq[t].step[s];
    if (!x->flags && !x->micro && !x->cond && !x->retrig && !x->rsv) { bn = x->note; bv = x->vel; bl = x->len; }
  }
  fprintf(f, "\nblank %d %d %d\n", bn, bv, bl);
  for (int t = 0; t < RP_TRACKS; t++) {
    const rp_track_seq *q = &p->seq[t];
    fprintf(f, "\ntrack %d length %d scale %d\n", t + 1, q->length, q->scale);
    for (int s = 0; s < RP_STEPS; s++) {
      const rp_step *x = &q->step[s];
      if (!x->flags && x->note == bn && x->vel == bv && x->len == bl && !x->micro && !x->cond && !x->retrig) continue;
      char fs[8]; flag_str(x->flags, fs);
      fprintf(f, "step %d %d %s %d %d %d %d %d %d\n", t + 1, s + 1, fs, x->note, x->vel, x->len, x->micro, x->cond, x->retrig);
    }
    for (int l = 0; l < RP_LOCK_LANES; l++) {
      if (q->lock_param[l] >= RP_P_COUNT) continue;
      fprintf(f, "lane %d %d %s\n", t + 1, l + 1, RP_PARAM[q->lock_param[l]].id);
      for (int s = 0; s < RP_STEPS; s++) if (q->lock_val[l][s]) fprintf(f, "lock %d %d %d %d\n", t + 1, l + 1, s + 1, q->lock_val[l][s]);
    }
  }
}
