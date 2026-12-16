# ADR 0017 – Critical commands are never dropped from the ring

> **Summary.** The command ring keeps 32 slots and a pending list for note-off, all-off, stop and pedal-up. Bend and pressure are coalesced. Only ordinary commands can be refused.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | PLATFORM; found by the audio review (finding A1) |
| Relates to | `rp_core.c`; ADR 0003; S0.2.3.2; REQ-PLATFORM-020 |

## Context

ADR 0003 says the ring drops and reports when it is full. The audio review found that a dropped NOTE_OFF leaves a note stuck for ever, and that a burst of PRESSURE or BEND messages (one per control tick) can fill the ring and cause exactly that.

## Decision

Ordinary commands leave `Q_RESERVE` (32) slots free, so 224 are accepted before a refusal. Critical commands (NOTE_OFF, ALL_OFF, STOP, pedal-up) use the reserve; if even that is full they wait in a pending list of 16 (`PN`) that `rp_cmd_retry` empties at every push and from `vibe_on_draw`. If the pending list overflows it collapses to ALL_OFF (and STOP). PRESSURE and BEND are coalesced (the newest wins) and enter only while the ring is at most half full.

## Consequences

| Good | Bad or costly |
|---|---|
| A note never sticks because the ring was busy | Ring capacity for ordinary commands is 224, not 256 |
| Still single-writer / single-reader; no locks | Collapse to ALL_OFF silences notes that should have lasted (rare, by design) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| A bigger ring | Only moves the problem |
| Block the control flow until there is room | The control flow must never wait on the audio flow |
| Drop the oldest command | Could drop a NOTE_OFF |
