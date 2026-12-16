# ADR 0004 – The kit lives in the pattern

> **Summary.** Each pattern stores its own eight sounds (the kit) together with its steps. A never-used pattern inherits the kit of the pattern the player comes from.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator |
| Relates to | `rp_pattern.sound[]`, `rp_pattern.used` in `rp.h`; S3.2.1.1; REQ-SEQ-015 |

## Context

The owner wants the sequencer 'as close to a Digitakt as possible'. On that instrument a pattern carries its sounds, so changing pattern can change the whole sound set, and editing a sound in one pattern does not disturb another. The alternative is a global sound pool that patterns point to.

## Decision

We will store `rp_sound sound[8]` inside `rp_pattern`. All edits go to the pattern that is playing (`RP.pat[ST.pattern]`). Selecting a pattern whose `used` flag is 0 first copies the current kit into it, so an empty pattern is never silent and a new pattern starts as a variation.

## Consequences

| Good | Bad or costly |
|---|---|
| Matches the workflow the owner asked for | A sound improved in one pattern is not improved in the others; copy / paste of tracks is the tool for that |
| A pattern is self-contained: copy, paste, save and song rows need no reference tracking | Storage is larger: 64 patterns x 8 sounds. Mitigated by storing only used patterns |
| No dangling references, no 'which patterns use this sound' question | DAW automation addresses the open pattern's kit: changing pattern moves what a lane controls (noted by PLATFORM) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| A global pool of sounds; patterns hold indexes | Edits leak between patterns; needs pool management UI; not the requested workflow |
| One global kit for the whole project | Song mode could not change sounds between sections |
