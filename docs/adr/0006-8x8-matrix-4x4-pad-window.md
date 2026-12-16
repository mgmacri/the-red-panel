# ADR 0006 – An 8 × 8 matrix with a 4 × 4 pad window

> **Summary.** Each track has 8 modulation sources and 8 destinations: 64 routes, each ON or OFF with a bipolar amount. The 16 pads show a movable 4 × 4 window of the grid and toggle the routes under them.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator |
| Relates to | `enum rp_src`, `enum rp_dst`, `mtx_on`, `mtx_amt` in `rp.h`; S2.1.2.1; S2.1.3.1; REQ-UI-002 |

## Context

The owner asked for a matrix router whose routes are toggled with the keyboard's pads. The device has 16 pads in a 4 × 4 grid. Eight sources and eight destinations cover the Easel's set (envelope, modulation oscillator, random, pulser, pressure, key, sequential voltage, preset) and the main timbre controls. That is 64 routes for 16 pads.

## Decision

We will store, per track, one byte per source (`mtx_on`: one bit per destination) and one signed amount per route (`mtx_amt`, -100..+100). ON / OFF and amount are separate, so a route can be switched off and on again without losing its depth. The pads show a 4 × 4 window that the player moves across the 8 × 8 grid; the display always shows the whole grid with the window marked. Every route is also reachable by cursor, by FOCUS and by touch.

## Consequences

| Good | Bad or costly |
|---|---|
| A pad press is a patch cable: the gesture the owner asked for | Only a quarter of the matrix is under the fingers at once |
| Toggling is separate from depth: fast A/B of a route while playing | Two things to learn: toggle on pads, amount on an encoder |
| 64 bits + 64 bytes per sound: small, lockable later | Fixed at 8 × 8: a ninth source or destination is a format change (see `FUTURE-MODULES.md` section 4) |
| Works without pads (VIBE Box) |  |

## Alternatives considered

| Alternative | Why not |
|---|---|
| A 4 × 4 matrix (16 routes, one per pad) | Too few sources for the Easel set |
| A list of free modulation slots (source, destination, amount) | No pad toggling; not a matrix; harder to read at a glance |
| 8 × 8 with pads paging by rows | A window keeps neighbours together and is easier to show on the screen |
