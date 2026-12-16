# SEQ – rp_seq.c + rp_edit.c

## What is built
- `firmware/red-panel/rp_seq.c` – the engine (audio flow): clock, host follow, steps, conditions, locks, retrigs,
  mutes, pattern changes, song mode, preview.
- `firmware/red-panel/rp_edit.c` – the editing API (control flow): everything in the rp_edit.c section of rp.h.
- Tests: `tests/native/test_seq.c`, `test_edit.c`, stub `stub_voice_for_seq.c` (voice log, `vibe_transport`, factory).

```
sh tests/native/run.sh tests/native/test_seq.c  firmware/red-panel/rp_seq.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_core.c tests/native/stub_voice_for_seq.c
sh tests/native/run.sh tests/native/test_edit.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_core.c tests/native/stub_voice_for_seq.c
sh tests/native/wasmcheck.sh firmware/red-panel/rp_seq.c firmware/red-panel/rp_edit.c
```
Both PASS (ASan + UBSan clean), wasmcheck warning-free.

## Decisions (and why)
- **One clock, unit = base tick = 1/6 of a 1x tick** (144 per 1/16, 576 per quarter). Every speed of the scale table
  is a whole number of base ticks per tick (48 24 12 8 6 4 3), so polymeter never rounds. A double countdown carries
  the fraction: at 120 bpm / 48 k the downbeats of 10 minutes land on exactly `bar * 96000`.
- **Look-ahead**: `rp_seq_run(frames)` runs the logic of the ticks inside the offered frames and returns early only
  when a tick produced voice calls; those are made at the top of the next call, on their frame. Chunks stay 32 frames
  except where notes start / end. The event list is identical for blocks of 1, 32, 256, random (tested).
  ST (step, tick, pattern, song row) can therefore run up to 31 frames ahead of the sound – display only.
- **Contract of rp_seq_run**: the clock moves on by the value returned (main.c does exactly this). Safety net: if a
  caller rendered less, `rp_seq_block` gives the surplus back at the next block, so the tempo cannot drift.
- **Host**: on the host's start edge the engine locates itself from `beat` (also inside the song: row and repeat are
  computed from the position). Every block the error is measured: < 1e-4 tick nothing, < 4 base ticks the phase is
  slaved (a MIDI clock's wobble, tempo ramps), more = a jump or loop: notes released, relocated. Host stop = STOP.
  While the host plays a PLAY command joins it at its position (never free-runs against it); STOP is obeyed.
  **Host loops** (review A1, 17 Dec): with `loop` set, the engine wraps from `loop_end` to `loop_start` itself, on the
  exact frame (`loop_wrap`), whatever the host's block size: no tick at / past the loop end runs, no early trig of a
  step beyond it fires, the step on the loop start fires on its frame, ringing notes ring on. A host that cuts its
  block at the loop end is recognised at the block start (it is already back at the start). Without loop fields (a MIDI
  clock, Link) a jump is still a relocation measured at the block start.
- **RETRIG_DIV** (ticks of the track between strikes, 24 = one step): `{48, 32, 24, 16, 12, 8, 6, 4}` =
  1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T, 1/64, 1/64T for `retrig` 1..8. Strikes repeat for the note's length (INF: until
  the next trig). Each strike is a `note_on` with the same note / velocity / locks; one `note_off` at the end.
  `const char *rp_retrig_name(int)` gives the display string (not in rp.h).
- **Conditions**: evaluated even when the track is muted (PRE / NEI and the dice do not depend on mutes). PRE / NEI
  are not results themselves. NEI on track 1 is false. 1ST and A:B count the track's own restarts (its own length in
  per-track mode, and every master wrap); the counts start over on PLAY from the top and on every pattern / row change.
  Own xorshift PRNG, `rp_seq_seed(uint32_t)` for tests.
- **Notes**: a non-slide trig over a sounding note sends `note_off(old)` then `note_on(new)` on the same frame; a
  SLIDE trig sends only `note_on(slide = 1)`. ACCENT = velocity + 0.25 (clamped to 1).
- **Micro + swing**: counted in base ticks; swing delays odd steps by (swing - 50) % of two steps. The sum is clamped
  so a trig never passes the next step's place. A negative micro on step 1 plays at the end of the previous round –
  of the pattern that plays NEXT (a cued pattern, the next song row with its mutes), looked ahead at the wrap. Where
  that moment has passed (PLAY from the top, a cue that comes in the last ticks, a relocation onto a round's start)
  it fires on the round's first tick instead (late, clamped), never twice (`S.ep[t]`). Review A3, 17 Dec – this
  replaces the old decision "not before the very first start, not when another pattern takes over", which lost
  downbeats.
- **Bulk edits** (review A6): paste / rotate / clear bump a per-track generation (`rp_edit_gen`, a seqlock); each
  tick copies the steps and locks it reads and drops the copy (the track sits that tick out) when an edit was in
  progress or came in between. Pastes copy whole 32-bit words, so the voice sees whole floats. Single-step edits keep
  their ordered writes, now with `VIBE_RELEASE()` between data and announcement.
- **Same tick** (review A8): queued voice events carry their own copy of the locks; a second trig of one track on one
  tick supersedes the first (no zero-length strike).
- **Mutes**: `rp_track_muted` or the song row's bit; a held note of a muted track gets its note off on the next tick.
- **Pattern change**: b = 1 switches at once and keeps the position (stays in time); b = 0 cues for the master wrap;
  stopped: at once + rewind. Cueing the current pattern cancels the cue. INF notes are released at a change.
- **PLAY / STOP**: STOP pauses (notes off, `ST.step = -1`, `ST.tick` keeps the place); PLAY a = 1 continues, a = 0
  starts from the top. A second STOP rewinds (song: to row 1).
- **Song**: PLAY a = 0 starts at the song cursor row (row 1 after a rewind; `RP_CMD_SONG_ROW` while stopped moves the
  cursor and selects the row's pattern). Rows advance at the master wrap after `repeats` loops; END or the last row
  loops to row 1 (`song_loop`) or stops. A jump while playing happens at the wrap. Choosing a pattern by hand
  (`RP_CMD_PATTERN`) while the song plays leaves the song until the next PLAY. Switching `RP.song_mode` on while
  playing takes effect at the next PLAY; switching it off leaves the song at the next wrap. `ST.song_row` shows the
  cursor while stopped in song mode, -1 otherwise outside the song.
- **Edit**: step toggle on a trig OR a lock trig clears the step with its locks. A lock trig whose last lock is
  cleared stops being a trig. `rp_edit_rec_note` only records while `ST.playing` (the caller checks `RP.rec`), keeps
  an existing step's length / condition, and derives a per-track position from `ST.tick` and the two scales.
  New song rows: the current pattern, 1 repeat. Writes are ordered so the audio flow never sees a half-made lane.
  An insert / delete sends `RP_CMD_SONG_SHIFT`, so the engine's row index follows the rows it plays (review A7).

## Known gaps
- Retrigs have no velocity ramp; no note-length recording (recorded trigs are one step long, overdubs keep the length).
- A freshly recorded step that lies just ahead (negative micro) is also played by the sequencer once (double strike).
- STOP in the 0-31 frames between a tick's look-ahead and its frame plays that tick's notes and releases them at once.
- Swing resolution is one base tick (about 2 % at 1x); micro + swing is clamped to under one step.
- main.c pops commands before `rp_seq_block`, so a PLAY under a playing host locates from the previous block's beat;
  the next block's check corrects it (inaudible).
- (fixed) the metronome: `rp_seq_beat_phase` counts quarters since PLAY (host: its song position), running on across
  pattern wraps – any pattern length, any scale (review A4).

## CPU
Per base tick (1152 / s at 120 bpm): 8 tracks x 2 candidate steps x a handful of integer compares, one double
division. No per-sample work at all. Static memory: about 2.5 KB engine state + 12 KB edit clipboards.
