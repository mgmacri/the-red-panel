# notes/project.md – song slots, NEW, the big clears and the hold to confirm (19 Dec 2026, ADR 0028)

## What was built
- `rp_store.c`: slots `rp/s<k>a|b/` (same files and loader as the working project), the head's META block (slot, changed,
  generation, name), `rp_store_slot_info / _save / _read`, `rp_store_files_read`, the working project's identity.
- `rp_edit.c`: `rp_edit_changes` (content edits only) and `rp_edit_touch_view`; `rp_edit_project_blank / _clear_notes /
  _clear_kits` (on a copy) and `rp_edit_project_apply` (one bulk edit, seqlocks odd for the whole copy).
- `rp_proj.c`: NEW, LOAD, LOAD FACTORY, SAVE, SAVE AS, CLEAR ALL PATTERNS / TRACKS, UNDO (a RAM copy; a second UNDO = REDO).
- `rp_ui_hold.c`: the one warning + hold panel. `rp_ui_proj.c`: the PROJECT tab (list, SAVE AS name editor, LOAD list).
- `rp_ui.c`: the warning takes events first and covers the page; the UNSAVED chip; `view_sync` no longer counts as a change.
- `rp_ui_pages.c`: SHIFT + F1 on PLAY = PROJECT. `rp_ui_seq.c`: the fifth tab.
- `rp_factory.c`: `rp_factory_read` (the factory project into a separate project, for LOAD › FACTORY DEMO).
- Phone player: a refused localStorage write is a failed write; DELETE EVERYTHING SAVED with the hold; help text.
- `tools/factory/factory.py`: `verify-export` compares the head without its META block (identity, not content).

## Measured
- Pattern file 10,848 bytes, head 368 (349 before META), factory demo 217,309 bytes (20 patterns), full song 694,621.
- Phone budget (strictest localStorage reading) 2,621,440 characters -> RP_SLOTS 7 (rp.h).
- Fuzz (test_project, the vibe-check mix from an open warning, 1000 x 3 s): the warning closes after ~8 ms on average,
  the longest hold seen 32 ms of 1500, 0 confirms.
- Tour audio: when NEW stops a playing song the largest sample step in the next 0.25 s is 0.027 (0.198 while playing).

## Gaps
- The owner has not tried it (SRS OI-45). Two confirm behaviours remain (OI-46).
- UNDO is RAM only. Not tried on a VIBE Box or in a DAW; the DAW keeps slots because they are store files (vibe.h).
- If the host's audio clock stands still (a DAW that suspends processing), a hold does not complete: its time is audio
  time. The DATA-then-press way needs no time and still works.
- `rp_edit_project_blank` sets "empty" values in C (no song rows, song mode / tempo-per-pattern / loop off); ADR 0028.

## CPU
Nothing on the audio flow: the bulk copy (about 700 KB) runs in the control flow once per action. Draw max ~3.5 ms in the tour.
