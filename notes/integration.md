# INTEGRATION – notes (contract consolidation + integration fixes, 16 Dec)

Scope: rp.h, rp_ui.h, ARCHITECTURE.md, tools/test.sh plus small, listed changes in the modules. Not touched (other
agents' work in progress): rp_osc.c, test_osc.c, rp_factory.c, docs/. Nothing committed.

## 1. Contract consolidation

Cross-module functions that were declared by local prototypes / a private header now live in the contracts:

| declaration | now in | flow | was |
|---|---|---|---|
| `rp_param_format_snd(param, p, buf)` | rp.h (TRACK SOUND PARAMETERS) | [*] | rp_map.h |
| `rp_voice_frames()` | rp.h (rp_voice.c) | [A] | rp_map.h |
| `rp_retrig_name(r)`, `RETRIG_DIV[8]`, `rp_seq_seed(seed)` | rp.h (rp_seq.c) | [*] / [*] / [I] | rp_ui_seq.c, test_seq.c |
| `rpui_ms rpui_blink rpui_steps rpui_trig rpui_fill rpui_mute_toggle rpui_app` | rp_ui.h (core services) | [C] | rp_ui.c, rp_ui_pages.c, rp_ui_seq.c |

Local duplicates removed (rp_ui.c, rp_ui_pages.c, rp_ui_seq.c, test_seq.c); rp_map.h keeps only VOICE's mappings. A grep for
non-static prototypes in firmware/red-panel/*.c finds none left. `rp_osc_life` (rp_osc.c ↔ test_osc.c) is a test hook of
OSC's – left alone (rp_osc.c is off limits).

The voice notes' request is folded in: `rpw_param` (rp_ui.c) and the SOURCES tab (rp_ui_matrix.c) now print RP_MOD_RATE /
RP_PULSE_RATE with `rp_param_format_snd`, so a SYNC pulser shows "1/8T" and a HIGH mod osc a ratio, not Hz.

Stale comments fixed in rp.h: A:B block = 35 entries; rp_seq_run "advances the sequencer's clock by the value it returns";
rp_keys_run keeps time on rp_voice_frames(); RP.keys.octave says main.c calls `vibe_notes(VIBE_NOTES | VIBE_NOTES_OWN_OCTAVE)`;
RP.keys.preset / rp_voice_preset say the PRESET source reads RP.keys.preset every chunk; RETRIG_DIV indexing. rp.h / rp_ui.h
now say "every function used by more than one module is declared here". ARCHITECTURE.md's file table: rp_map.h, rp_mascot.c
(ART), tests/stubs*, tools/test.sh, tools/private-build.sh, art/.

## 2. Metronome at every pattern scale (bug)

`float rp_seq_beat_phase(void)` [A] (rp_seq.c, rp.h): quarters since the pattern began at the sequencer's clock (end of the
span rp_seq_run returned) = `(mpos − rem / ticklen) / 576`; base ticks are real time at every scale. −1 when stopped.
main.c: `click_check(n, q_end_of_chunk, quarters_per_frame)` clicks when a new quarter begins, ON ITS FRAME inside the chunk
(it used to start at the chunk's top, i.e. up to 31 frames early), restarts the count when the pattern wraps (a pattern
shorter than a quarter now clicks every loop), and stays quiet when switched on mid-quarter. `TICKS_PER_BEAT` is gone.
Test: test_seq.c `t_beat_phase` – all 7 scales, 5 positions each, 32-frame and random blocks, stopped = −1
(mutation-checked: a 577 instead of 576 fails 29 checks).

## 3. A dropped cue kept blinking (bug)

rp_ui.c header: the DATA request (`cue_want`) is shown only for a grace period (250 ms audio time or 15 draws, whichever
first) or until the audio flow reflects it (`ST.cued == want` or `ST.pattern == want`); after that only `ST.cued >= 0` shows a
cue. A cue the sequencer drops or cancels disappears within a frame.

## 4. rp_edit_touch split + autosave (bug / semantics)

- `rp_edit_touch_global()` (rp.h, rp_edit.c): dirty only. Used for RP.fx, mute, solo, bpm, keys (octave, arp, hold, preset,
  MIDI mode), metronome, tempo-per-pattern, song rows / mode / loop / END, RP.view – in main.c, rp_daw.c (mute / solo / fx /
  tempo; track params, level, pan still mark the kit's pattern), rp_ui.c, rp_ui_pages.c, rp_ui_seq.c. Still `rp_edit_touch()`:
  everything in a pattern or its kit (steps, locks, sounds, routes, preset voltages, length / scale / swing, a pattern's own
  tempo). rp_edit.c's song insert / delete use the global one too.
- `rp_edit_dirty()` is now a COUNT of edits since `rp_edit_clean()` (same signature; 0 = clean). rp_store.c no longer clears
  it on first sight: it notes the count when a walk starts and cleans only when the walk completed without a write error AND
  the count is unchanged. An edit during the walk keeps the project dirty and brings another walk ~3 s later; a refused write
  (full card) is retried ~3 s later (before, the file was skipped until the next edit). `rp_edit_dirty()` can now drive an
  "unsaved" light.
- Side fix: SEQ · PATTERN's TEMPO encoder never marked the project dirty (it returned before the touch).
- Tests: test_store.c §3b (stays dirty until saved; an edit behind the walk is saved by the next walk; a refused write is
  retried; touch_global does not mark the pattern used). Stubs updated: tests/stubs/stub_factory.c (counts),
  tests/stubs_ui/stub_engine.c, tests/stubs_uiseq/stub_edit.c.

## 5. The player's place is saved

`rp_view RP.view { track, seq_follow, mtx_row, mtx_col }` (rp.h). rp_ui.c keeps it in step each draw (`view_sync`, a change =
`rp_edit_touch_global`) and restores it in `rp_ui_init` (runs after rp_store_init). Tiny accessors in rp_ui.h:
`rpui_seq_follow(v)` (rp_ui_seq.c) and `rpui_matrix_window(v)` (rp_ui_matrix.c); v < 0 only asks.
Storage: head.bin gets a trailing, length-prefixed view block (`[n][track follow row col]`). Format version stays 1 on
purpose: a head without the block (all existing files) loads with a fresh view; a longer block from a newer firmware is read
and the rest skipped; older firmware simply stops before the block (a version bump would make older firmware reject the whole
project). A CRC-valid but cut-off view block costs only the view. Tests: test_store.c §6b (old head, newer longer block,
layout) + view / MIDI mode in the round trip and in `valid_project`.
**Not saved:** the SEQ bank (seq_enter resets it to the playing pattern's bank on every entry, so saving it changes nothing)
and the open page (boot on PLAY is the house rule and what vibe-check sees).

## 6. SVS stage in ST

`int32_t ST.svs_stage[RP_TRACKS]` (0..4), `rp_mod_out.svs_stage` (rp_mod.c), copied by rp_voice.c every chunk. The SVS tab's
lamp reads it (the slider-matching guess and its state are gone). Tests: test_mod.c checks svs_stage per note; the ui-seq test
drives it incl. out-of-range values; the ui-seq toy engine (stubs_uiseq/stub_seq.c) fills it.

## 7. Soft-key dot

rpw_softkeys: a lit key's dot has its own column (x+6..12, vertically centred, r = 3) and the caption is centred in
x+18..68 (`text_fit` falls back to the small face if a 7-character caption does not fit). Checked on
build/out/int/14-seq-pattern-pertrack.png (`PER TRK`), 28-mtx-sources-pulser.png (`PULSER`) and the KEYS page (`MIDI`).

## 8. MIDI OMNI / MULTI

`RP.keys.midi_mode` (`enum rp_midi_mode`: 0 OMNI default, 1 MULTI) – took one rsv byte of rp_keys_cfg; stored as keys byte
10 of the head (written as 0 before, so old files load as OMNI). main.c `track_of_channel`: MULTI → channels 1–8 = tracks
1–8, else the selected track; held notes remember their track, so switching mid-note never hangs one. KEYS · KEYBOARD: F6
becomes `MIDI` (lit = MULTI, toast "MIDI OMNI: ALL CH" / "MIDI MULTI: CH 1-8"), the panel line shows "MIDI OMNI / MULTI";
on ARP / PRESETS F6 is still PRESET (on KEYBOARD, encoder 4 and pads 1–4 choose the preset). HOME text updated.

## 9. tools/test.sh

Runs `tests/native/test_*.c` AND `tests/stubs_*/test_*.c` (ART's test_art from its header line, UI-SEQ's test_uiseq from a
native_table line with `-Itests/stubs_uiseq`). Prints a SUMMARY with passed / total per section (native, wasm32 check, build
+ vibe-check, scripts); the build step also requires "PASSED" in vibe-check's output. Skeleton stubs got
`rp_seq_beat_phase` (tests/stubs/stub_seq.c) and `rp_param_format_snd` (tests/stubs_ui/stub_params.c),
tests/stubs_ui/stub_pages.c the two view accessors – the private builds (skeleton, rp-ui-core, rp-ui-seq stub) link.

## 10. Results – see the end of this file

## Decided not to do / for the orchestrator

- docs/SRS.md (~line 2538) still says `vibe_notes(VIBE_NOTES)`; docs/ is off limits here.
- rp_osc_life stays a test-only extern of OSC's.
- No `rp_spring_reset` / `rp_comp_reset` [A] (platform issue 3) and no `rp_master_gain` (fx issue 1): behaviour changes in FX
  files, not asked.
- DAW automation of track params still addresses the open pattern's kit (platform issue 11) – a design question.
- Concurrency note: while this ran, other agents edited rp.h (RP.keys.motion took the last rsv byte, so rp_keys_cfg has no
  reserve left), rp_ui.c, rp_ui_pages.c, rp_store.c, rp_factory.c and added test_factory.c. Their edits were built on top of
  these changes; nothing of theirs was reverted.

## Results (16 Dec, 19:08, final run)

`sh tools/test.sh`: native 13 / 14 (incl. test_art, test_uiseq, and test_main / test_factory that other agents added
meanwhile), wasm32 check 1 / 1 (21 files, no warnings), build + vibe-check PASSED, scripts 9 / 9. test_osc now passes (OSC's
fix landed). The one failure is test_factory (`FOLD LEAD: peak -15.7 dBFS outside -15 .. -4`): the factory / sound-QA
agent's level window against the new rp_osc.c, edited minutes before the run – not touched here.
`sh tools/build.sh check`: PASSED. Screenshots read: uiseq-tour 14 / 28 / 29 (soft keys, SVS lamp), KEYS · KEYBOARD (MIDI).
