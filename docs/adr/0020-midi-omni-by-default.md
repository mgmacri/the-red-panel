# ADR 0020 – MIDI is OMNI by default, with a MULTI mode

> **Summary.** Every MIDI channel plays the selected track unless the player chooses MULTI, in which channels 1 to 8 play tracks 1 to 8. This replaces ADR 0015.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | PLATFORM; the integrator (the owner may veto) |
| Relates to | `main.c` `track_of_channel()`; `RP.keys.midi_mode`; S5.1.1.2; REQ-PLATFORM-019; supersedes ADR 0015; OI-14 |

## Context

ADR 0015 mapped channels 1 to 8 to tracks 1 to 8. A VIBE Box player with a keyboard on channel 1 (the usual default) could then play only track 1, and MIDI is the only way to play notes on the Box. The ADR listed "a setting" as the best alternative.

## Decision

The setting exists: `RP.keys.midi_mode`, OMNI by default and MULTI by choice (keys byte 10, stored with the project). In OMNI every channel plays the selected track. In MULTI the old rule holds. The KEYS page shows a chip `MIDI OMNI` or `MIDI MULTI`. A note-off still goes to the track of its note-on. `main.c` calls `vibe_notes(VIBE_NOTES | VIBE_NOTES_OWN_OCTAVE)`.

## Consequences

| Good | Bad or costly |
|---|---|
| A keyboard on any channel plays at once; a DAW can still drive eight tracks in MULTI | One more setting to explain in the manual |
| Stored with the project | OMNI routing has no direct unit test yet (T5.1.1.2.c) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Keep ADR 0015 | Surprising for a single keyboard |
| Channel 1 follows the selection | Track 1 becomes unreachable by channel |
