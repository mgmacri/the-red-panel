# ADR 0002 – Normalised 0..1 parameters with one descriptor table

> **Summary.** Every track parameter is stored as a float from 0 to 1. One table, `RP_PARAM[]`, describes all of them. The order is append-only.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator |
| Relates to | `enum rp_param`, `rp_param_desc`, `RP_PARAM[]` in `rp.h`; S1.6.2.1; CON-006; NFR-A11Y-013 |

## Context

Forty-eight parameters per track are used by the voice, the matrix, the sequencer's parameter locks, the display, storage, the DAW and the manual. Ten agents write these parts at the same time. If each part had its own idea of a parameter's range or name, they would not fit.

## Decision

We will store every parameter normalised (0..1; bipolar ones centre at 0.5). The voice alone maps to natural units. `RP_PARAM[]` holds id, name, abbreviation (7 characters or fewer), default, steps, bipolar flag, group, DAW flag and choice names. `rp_param_format()` prints the natural value. The enum order is permanent: storage and DAW ids depend on it, so new parameters are appended.

## Consequences

| Good | Bad or costly |
|---|---|
| Parameter locks are trivial: one byte per step per lane for any parameter | Resolution of a lock is 1/254; fine for sound parameters, coarse for tuning |
| Display, DAW, storage and manual read one table: one name per thing (accessibility) | The table must be right; one wrong row is wrong everywhere |
| The matrix can add to any destination in the same units | Natural-unit mapping lives in the voice; the UI needs the formatter to show real values |
| Stored projects survive new parameters (append-only + defaults) | A parameter can never be removed or reordered, only retired |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Natural units in storage (Hz, ms, dB) | Every consumer needs every range; locks need per-parameter scaling |
| Integer parameters 0..127 (MIDI style) | Zipper noise; too coarse for scan and fold sweeps |
| Separate tables per consumer | Ten agents, ten tables: names and ranges drift apart |
