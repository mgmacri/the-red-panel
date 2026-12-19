/* SPDX-License-Identifier: GPL-3.0-or-later
 * THE RED PANEL – rp_proj.c: the PROJECT menu's actions (ADR 0028). Control flow only. No drawing, no content.
 *
 * What it models: an Elektron-style project menu (inspiration only) – NEW, SAVE, SAVE AS, LOAD, plus CLEAR ALL
 * PATTERNS / CLEAR ALL TRACKS – over this instrument's two kinds of project: the WORKING project (RP, autosaved by
 * rp_store.c, back after a restart) and the SLOTS (copies the player saves on purpose and goes back to).
 *
 * How every action that replaces or erases works, the same way each time:
 *   1. the new project is built in `stage`, a whole project of its own (a slot read and checked, the factory's files,
 *      the blank project's data (new-project.txt), or a copy of RP with the notes / kits cleared) – RP is not touched, so a damaged slot or a
 *      failed read changes nothing;
 *   2. the working project is copied into `kept`: the ONE undo (RAM: lost at a restart, as the R05 UNDO);
 *   3. STOP and ALL OFF go through the command ring (critical: never dropped). The sequencer stops; the notes that
 *      sound are released and ring out through their gates – no click (rp_voice_all_off);
 *   4. rp_edit_project_apply hands `stage` over in one bulk edit (seqlocked tracks, whole words), the open pattern
 *      follows through the ring, the keyboard is reset (KEYS_RESET), and rp_store.c learns the project's slot / name.
 * UNDO swaps `kept` and RP the same way, so a second UNDO brings back what the first replaced: nothing is ever lost
 * by these actions until the next one replaces the undo copy or the instrument restarts.
 * Memory: two static projects, 2 x sizeof(rp_project) (about 1.4 MB of the wasm's 64 MB; zero-filled, so the .wasm
 * file does not grow).
 */
#include "rp.h"

static rp_project stage;               /* the project an action is about to hand over */
static rp_project kept;                /* the one it replaced (UNDO) */
static int  kept_what, kept_redo, kept_open, kept_slot, kept_changed;
static char kept_name[RP_NAME_LEN + 1];

static int open_pattern(void) { return ST.pattern < 0 || ST.pattern >= RP_PATTERNS ? 0 : ST.pattern; }
static void name_set(char *d, const char *s) { int i = 0; for (; s && s[i] && i < RP_NAME_LEN; i++) d[i] = s[i]; d[i] = 0; }

/* steps 2-4 above: `stage` becomes the working project */
static void hand_over(int what, int slot, const char *name, int changed, int open)
{
  memcpy(&kept, &RP, sizeof kept);
  kept_open = open_pattern(); kept_slot = rp_store_proj_slot(); kept_changed = rp_store_proj_changed();
  name_set(kept_name, rp_store_proj_name());
  kept_what = what; kept_redo = 0;
  rp_send(RP_CMD_STOP, 0, 0, 0, 0.0f);
  rp_send(RP_CMD_ALL_OFF, 0xFF, 0, 0, 0.0f);
  rp_edit_project_apply(&stage);
  rp_send(RP_CMD_PATTERN, 0, open < 0 || open >= RP_PATTERNS ? 0 : open, 1, 0.0f);   /* stopped: it opens at once */
  rp_send(RP_CMD_KEYS_RESET, 0, 0, 0, 0.0f);
  rp_store_proj_set(slot, name, changed);
}

int rp_proj_new(void)
{
  if (rp_factory_new(&stage) != 0) return RP_SLOT_DAMAGED;     /* the blank project is data (new-project.txt) */
  hand_over(RP_PROJ_NEW, 0, "", 0, 0);
  return 0;
}

int rp_proj_load(int slot)
{
  char name[RP_NAME_LEN + 1];
  int open = 0, r = rp_store_slot_read(slot, &stage, &open);
  if (r) return r;
  if (rp_store_slot_info(slot, name, 0) != RP_SLOT_USED) name[0] = 0;
  hand_over(RP_PROJ_LOAD, slot, name, 0, open);
  return 0;
}

int rp_proj_load_factory(void)
{
  int open = 0;
  if (rp_factory_read(&stage, &open) != 0) return RP_SLOT_DAMAGED;
  hand_over(RP_PROJ_FACTORY, 0, "", 0, open);
  return 0;
}

int rp_proj_save(void)
{
  int slot = rp_store_proj_slot();
  if (slot < 1) return -2;
  return rp_store_slot_save(slot, rp_store_proj_name());
}

int rp_proj_save_as(int slot, const char *name) { return rp_store_slot_save(slot, name); }

static int clear_all(int what)
{
  char name[RP_NAME_LEN + 1];
  memcpy(&stage, &RP, sizeof stage);
  if (what == RP_PROJ_CLEAR_PATTERNS) rp_edit_project_clear_notes(&stage); else rp_edit_project_clear_kits(&stage);
  name_set(name, rp_store_proj_name());
  hand_over(what, rp_store_proj_slot(), name, 1, open_pattern());   /* still that slot's project, now changed */
  return 0;
}
int rp_proj_clear_patterns(void) { return clear_all(RP_PROJ_CLEAR_PATTERNS); }
int rp_proj_clear_tracks(void) { return clear_all(RP_PROJ_CLEAR_TRACKS); }

int rp_proj_undo(void)
{
  char name[RP_NAME_LEN + 1];
  int what = kept_what, redo = kept_redo, slot = kept_slot, changed = kept_changed, open = kept_open;
  if (!what) return -1;
  memcpy(&stage, &kept, sizeof stage);
  name_set(name, kept_name);
  hand_over(what, slot, name, changed, open);   /* the project UNDO replaces is kept in turn */
  kept_redo = !redo;
  return 0;
}
int rp_proj_undo_what(void) { return kept_what; }
int rp_proj_undo_redo(void) { return kept_redo; }
