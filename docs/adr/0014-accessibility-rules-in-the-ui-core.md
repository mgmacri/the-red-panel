# ADR 0014 – Accessibility rules are built into the UI core, not left to each page

> **Summary.** Colour is always paired with a shape or text, lettering is cream or white on red or black (or black on cream), blinking comes from one helper at 1.25 Hz, and every widget registers itself with FOCUS. Pages get this by using the core's widgets.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | UI-CORE; Integrator |
| Relates to | `rp_ui.h` widgets; `notes/ui-core.md`; NFR-A11Y-001 to -013; SRS 8.1; S2.3.4.1 |

## Context

The owner builds accessibility software for neurodivergent users and asked for accessibility as a first-class requirement. The VIBE Box has no pads, keys or ENTER. Two agents write pages. Rules that each page must remember are rules that one page will forget.

## Decision

We will put the rules where pages cannot miss them. Widgets marked (F) in `rp_ui.h` register FOCUS and encoder rings themselves. State cues are fixed pairs: a lock is a frame plus an 'L' tag; an open tab is inverted plus underlined; a lit soft key is inverted plus a dot; a mute is an X plus a strike-through; transport is triangle / square / disc. Text is never drawn on a track colour. One helper gives the only blink rate (1.25 Hz, below the 2 Hz limit). Nothing moves when there is no sound. Soft keys keep their places across pages; F4 STRIKE plays the selected track so a device without pads or keys can always make a sound.

## Consequences

| Good | Bad or costly |
|---|---|
| A page built from the widgets is accessible by default | Less freedom for page designers |
| Colour-blind and greyscale use is covered by construction | Pairs of cues take screen space on a 480 × 320 display |
| One blink rate, well below the limit | A custom drawing (the SEQ grid, the matrix) must still follow the rules by hand: review needed |
| Calm when silent: nothing animates | The still screen is now a setting: MOTION CALM (ADR 0018; OI-07 closed) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| A per-page accessibility checklist only | Relies on every agent remembering every rule |
| A high-contrast mode as an option | Better to make the one mode pass; an option is easily forgotten and untested |
| Colour-only state with a legend | Fails colour-blind players and the greyscale test |
