# ADR 0003 – Two-flow model: RP is control-written, ST is audio-written, requests use a command ring

> **Summary.** The control flow is the only writer of the project `RP`. The audio flow is the only writer of the status `ST`. Requests from control to audio go through one single-writer / single-reader ring.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator |
| Relates to | Top of `rp.h`; `rp_core.c`; S0.2.3.1; NFR-RT-002; SDK README 'Two flows'; R-04 |

## Context

The platform runs `vibe_on_audio` in a real-time flow and everything else in a control flow, possibly on different cores. `vibe-check` fails a firmware that does not declare this. The SDK's rules: shared values of 32 bits or less with one writer; anything bigger through a single-writer / single-reader queue; the control flow never waits for audio. Races would show only on the device, which we do not have.

## Decision

We will split all shared state into two structs. `RP` (patterns, kits, song, keyboard, effects, tempo) is written only by the control flow and read by both. `ST` (playing position, glow, harmonic levels, source values, meters) is written only by the audio flow and read by the display. Every field is 32 bits or less. Notes, transport and pattern changes are commands pushed with `rp_send()` into a 256-entry ring that uses `VIBE_RELEASE()` / `VIBE_ACQUIRE()`. Every function in `rp.h` is tagged [A], [C], [I] or [*].

## Consequences

| Good | Bad or costly |
|---|---|
| No locks, no waiting, no priority inversion | The audio flow can read a pattern while it is being edited: one step may be seen half-changed for one chunk. We accept this; values are clamped on use |
| The rule is simple enough to put in every brief and to review by tag | Editing does not take effect at a musically chosen moment (no swap at the bar) |
| The display gets everything it needs from `ST` without touching audio state | A nearly full ring refuses ordinary commands (callers must handle the 0 return); critical ones are never dropped (amended by [ADR 0017](0017-undroppable-critical-commands.md)) |
| Works unchanged when a host uses one flow | `ST.pattern` is also written by storage at init (allowed: init runs alone) – a special case to remember |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Copy-and-swap of whole patterns with an acknowledge (SDK rule 3) | A pattern with its kit is about 10 kB; safest, but adds a hand-shake to every edit. Kept as the fall-back if mixed reads ever prove audible |
| A mutex | Forbidden in practice: the audio flow must never wait |
| Everything through commands (audio owns the project) | Storage and the UI would need a second copy of the whole project |
