# ADR 0015 – MIDI channels 1 – 8 address tracks 1 – 8; device keys play the selected track

> **Summary.** Notes from the device's own keys go to the selected track. MIDI and DAW notes on channel n (1 to 8) go to track n. Channels 9 to 16 go to the selected track.

| | |
|---|---|
| Status | superseded by [ADR 0020](0020-midi-omni-by-default.md) (MULTI mode keeps this rule) |
| Date | 2026-12-16 |
| Deciders | PLATFORM; Owner |
| Relates to | `main.c` `track_of_channel()`; `notes/platform.md` contract issue 9; S5.1.1.1; OI-14 |

## Context

The firmware has eight tracks. A DAW user wants to sequence all eight from separate MIDI channels. A live player with one keyboard on channel 1 wants to play whichever track is selected – and on the VIBE Box, MIDI is the only way to play notes at all.

## Decision

For now: device keys and pads play the selected track. MIDI and DAW notes on channels 1 to 8 play tracks 1 to 8. Channels 9 to 16 play the selected track (`track_of_channel()` in `main.c`). A note-off always goes to the track its note-on went to, even if the selection changed.

## Consequences

| Good | Bad or costly |
|---|---|
| A DAW can drive all eight tracks | **A Box player with a keyboard on channel 1 (the usual default) plays only track 1.** To follow the selected track, the keyboard must send on channel 9 or higher. The manual must say this clearly |
| No setting to explain | Differs from what a keyboard player may expect |
| One line to change |  |

## Alternatives considered

| Alternative | Why not |
|---|---|
| All channels play the selected track | A DAW cannot address tracks separately |
| A setting: 'MIDI follows selection' on / off, or an 'auto channel' (one chosen channel follows the selection, the rest are fixed) | Best for both users; needs one project field and a place on the KEYS page. Recommended once the owner agrees |
| Channel 1 follows the selection, channels 2 to 8 are fixed | Simple, but track 1 is then unreachable by channel |
