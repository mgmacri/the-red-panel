# PLATFORM – notes (main.c, rp_store.c, rp_daw.c, tooling)

## What was built

| File | What |
|---|---|
| `firmware/red-panel/main.c` | `VIBE_PARALLEL_AUDIO` + the four callbacks; event routing; the output chain |
| `firmware/red-panel/rp_store.c` | the project on `vibe_store_*`: versioned, CRC'd, clamped, autosave |
| `firmware/red-panel/rp_daw.c` | `vibe_params` (tracks, SDK 11 mixer, fx, tempo), groups, Editor cards, both-way sync |
| `tests/native/test_store.c` | round trip, autosave, truncation, versions, clamping, param-count compatibility, 1000-case fuzz |
| `tests/stubs/*.c` | stand-ins for every other module (beeping voice, 16th-note seq, pass-through fx, a text UI) |
| `tests/scripts/{boot,play,tour,torture}.json` | wasmtest scripts, each with an `"expect"` that `tools/test.sh` checks |
| `tools/test.sh` | native tests → warning check → build + vibe-check → all scripts; `--skeleton`, `--native`, `--gen-torture` |
| `.github/workflows/ci.yml`, `README.md` | CI (SDK pinned at bf4b58f) and the front page |

## Results (16 Dec)

- `wasmcheck.sh` on main.c / rp_store.c / rp_daw.c + stubs: no warnings.
- Skeleton (`sh tools/test.sh --skeleton`): vibe-check **PASSED**; boot / play / tour / torture ok.
  vibe-check on a private build needs `--manifest firmware/red-panel/firmware.json` (test.sh passes it).
- `test_store`: PASS under ASan/UBSan (~5 s). Mutation check: removing one clamp makes the fuzz fail at iteration 7.
- A private build of ALL real modules as they stood at 18:05 (`private-build.sh rp-platform-full firmware/red-panel/*.c`,
  not `tools/build.sh`) linked and passed vibe-check and the four scripts (torture peak 0.999, no NaN). Not a substitute
  for the integrator's run.
- Not run: the GitHub workflow itself (no runner here), and `tools/test.sh` in full mode (it calls `tools/build.sh`).

## Decisions, and why

**main.c**
- `vibe_notes(VIBE_NOTES | VIBE_NOTES_OWN_OCTAVE)`, not plain `VIBE_NOTES` as briefed: the UI moves `RP.keys.octave`
  on OCT −/+, and without OWN_OCTAVE the SDK shifts its own octave on the same press – every press would count twice.
- The chunk loop is NESTED, not `min(seq, keys)`: `rp_seq_run` moves its clock on by what it returns, so its span must be
  rendered in full; `rp_keys_run` is called inside it for sub-spans. With a flat `min()` the sequencer would run ahead
  of the audio whenever the arpeggiator cut a chunk short (tempo drift).
- Device keys remember their shifted note and track per key; MIDI/DAW notes remember their track per channel + note, so
  a note-off always finds its note-on even if octave, transpose or the selected track moved in between.
- Output: master (square law, 20 ms smoothing) → metronome click (after the master, so it keeps its level) → clipper
  that is the identity below 0.9 and a tanh shoulder landing at exactly ±1 above.
- NaN net, once per block, with a bit test (`-ffast-math` folds `x != x` away). A bad block is zeroed and
  `rp_voice_all_off(-1)` called; a 2nd bad block in a row also resets osc / lpg / mod of every track; the 4th calls
  `rp_spring_init` / `rp_comp_init` (see contract issue 3).
- STOP also calls `rp_voice_all_off(-1)`; ALL_OFF goes to keys and voices. Commands per block are capped at 256.

**rp_store.c**
- `rp/head.bin` + `rp/p<NN>.bin` per used pattern. Frame: magic `RPNL`, version (1), kind, payload length, CRC32.
- Written field by field with the dimensions up front (param count, steps, lanes, fx count …): a file with fewer
  parameters gets `RP_PARAM[].def` for the rest, one with more is read and the extras skipped. Both are tested.
- A pattern is parsed into a scratch copy and only copied into RP when the whole file was good. A bad pattern file keeps
  the factory content of that slot; a bad or newer head keeps the whole factory project.
- Writes are skipped when the store is known to hold the same bytes, so `VIBE_EV_SAVE` normally writes 1–2 files.
  Worst case (64 used patterns, nothing stored yet) is 64 × 10.6 KB in one call.
- Autosave: 3 s after the last edit by `vibe_frames()`, or 300 draws if the audio clock stands still; at most one write
  and six comparisons per draw. Stale files of patterns no longer used are deleted by the full save only.
- `RP.rec` is never restored as 1.

**rp_daw.c**
- Order: `t<n>_<id>` (tracks 1–8), `mix_<n>_level/pan/mute/solo`, `mix_select`, `fx_<id>`, `tempo`.
  `RP_LEVEL` and `RP_PAN` appear only as the mixer ids, never as `t<n>_level`.
- Ranges: continuous 0..1, bipolar −1..+1, stepped 0..n−1 with choices. Defaults are the project as loaded, so the
  host starts in step without a burst of "changed" flags.
- Editor: tabs T1..T8 (coloured from `RPC_TRACK`) and MASTER (SPRING, LEVELLER, OUTPUT). Only groups that own a
  parameter are listed as cards – vibe-check fails a card without parameters.
- The host takes 256 parameters: 43 are fixed, which leaves 26 per track. More `daw = 1` flags than that are cut off
  from the end (a log line says so).
- Sync sends at most 16 changes per draw, round robin.

## Contract issues (for the integrator)

1. **rp.h should say how `rp_seq_run` / `rp_keys_run` keep time.** As implemented: the sequencer advances by its return
   value, the keyboard by the frames the voices rendered (`rp_voice_frames()`, which is not in rp.h). main.c depends on it.
2. **`vibe_notes` flags** – see above; rp.h / the brief say `VIBE_NOTES`.
3. **No audio-flow reset for the effects.** `rp_spring_init` / `rp_comp_init` are tagged [I] but main.c calls them from the
   audio flow as a last resort after four silenced blocks. A cheap `rp_spring_reset()` / `rp_comp_reset()` [A] would be right.
4. **`ST.pattern` is written by rp_store_init** (init runs alone) and followed by `RP_CMD_PATTERN(now)` so the sequencer
   agrees from the first block. If `rp_seq_cmd(PATTERN)` has side effects while stopped, check them.
5. **`rp_edit_dirty` is one flag and the store clears it as soon as it sees it** (to time the 3 s), not when the save is
   done. Nobody else can use it as an "unsaved" light.
6. **`rp_edit_touch()` marks the open pattern used.** rp_daw_event calls it for every host change, including mutes, fx
   and tempo, so automation makes the open pattern "used". A project-level `rp_edit_touch_project()` would avoid that.
7. **The selected track is not saved**: the store loads before `rp_ui_init`, and there is no setter that survives it.
   **Superseded (correction 2026-12-16):** `RP.view` (track, FOLLOW, the router's pad window) is saved with the project
   and `rp_ui_init` restores the selected track from it.
8. **rp_daw.c includes rp_ui.h** for `rpui_set_track` (mix_select) and `RPC_TRACK`.
9. ~~**MIDI channels 1–8 always address tracks 1–8**~~ – **superseded (correction 2026-12-16):** `RP.keys.midi_mode`
   (KEYS · KEYBOARD **F6**) chooses: **OMNI** (the default) = every channel plays the selected track; **MULTI** =
   channels 1–8 address tracks 1–8 (main.c `track_of_channel()`).
10. **Hold has two writers of intent**: the UI's HOLD and CC64 / the pedal switch both set `RP.keys.hold`; pedal up
    clears a latch set from the panel.
11. **Track parameters address the open pattern's kit.** Changing pattern reports the whole new kit to the host as
    firmware changes (a DAW in write mode records them); automation written for one pattern moves another's kit.
12. **`tempo` and a playing host**: the parameter writes `RP.bpm`; whether the host's tempo wins is the sequencer's rule.
13. Live recording (`rp_edit_rec_note`) is called for MIDI and DAW notes too, not only the device's keys.
14. Other agents have put scripts into `tests/scripts/` (`art-*.json`, `ui-tour.json`, `uiseq-tour.json`); test.sh runs every file there.

## Known gaps

- main.c and rp_daw.c have no native unit test; they are covered by vibe-check and the scripts only.
- Pitch bend is fixed at ±2 semitones (`BEND_RANGE_ST`); ±12 needs a project setting and a place in the head file.
- Poly aftertouch is folded into the track's one pressure value.
- No migration code yet: version 1 is the only version. A layout change that the dimensions cannot express needs version 2.
- The torture script is one fixed seed (20261218); `--gen-torture <seed>` makes another.
- `mix_<n>_arm` is not reported (recording is not per track).

## CPU

main.c per sample: two multiplies, the master smoother, two compares; `vd_tanh` only above 0.9 of full scale; the click
only while it rings. Per block: one scan for the meters and the NaN net. Store and DAW never run in the audio flow;
a draw's share is ≤ 6 pattern serialisations + CRC (~60 KB touched) and ~200 float compares.
