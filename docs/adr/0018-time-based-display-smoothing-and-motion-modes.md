# ADR 0018 – Time-based display smoothing and MOTION FULL / CALM

> **Summary.** Every animated part of the screen follows one time-based smoother, and the player can switch the animation to a calm still pose (MOTION FULL / CALM).

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | UI-CORE; the owner (accessibility); found by the UI review (R02) |
| Relates to | `rp_ui.c` `rpui_calm`, `rpui_lamp`, `rpui_glow`; `RP.keys.motion`; S2.3.4.2; REQ-UI-025; NFR-A11Y-003, -010; OI-07 |

## Context

The mascot and the vactrol lamp followed the sound level frame by frame, so a fast hi-hat pattern made them flash. WCAG 2.3.1 limits flashing to three per second; the house rule is 2 Hz. A frame-based smoother also behaves differently at 30, 60 and 120 fps.

## Decision

One smoother, driven by time and not by frames: attack 180 ms, release 350 ms, and a reversal at most every 300 ms. The mascot, the lamp and the glow use it. PLAY F3 MOTION switches between FULL (smoothed) and CALM (still pose). The choice is stored in `RP.keys.motion` (the 12th keys byte). `tests/a11y/flash-check.sh` measures the result: FULL at most 2 cycles in any second; CALM at most 1 in the run.

## Consequences

| Good | Bad or costly |
|---|---|
| Flash rate is bounded by construction and by measurement; the same at every frame rate | The mascot reacts a little late to sharp hits |
| Closes OI-07: a still pose exists | `rp_keys_cfg` has no reserve byte left; `test_store` has no check for `motion` yet |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Calm by design with no switch (the old default) | Some players need a fully still screen |
| A frame-count smoother | Frame-rate dependent |
| Remove the mascot motion | The owner wants the mascot to react |
