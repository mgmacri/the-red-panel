# ADR 0005 – The envelope reaches the gate only through the matrix

> **Summary.** There is no hard-wired envelope-to-gate path. The gate's control is its LEVEL plus whatever the matrix sends to destination LPG. A note also sends a strike impulse to the vactrol.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator |
| Relates to | `rp_lpg_in` (`cv`, `strike`) in `rp.h`; S2.1.1.2; REQ-MOD-008; `notes/lpg.md` |

## Context

In an East Coast synthesiser an envelope is wired to the amplifier. In the West Coast tradition, and on the Music Easel, the gate is opened by whatever the player patches to it: an envelope, a pulser, pressure, a random voltage. The owner asked for a matrix router and for Easel behaviour. The low pass gate with a slow vactrol is the star of the instrument: its own decay should be heard, not masked by an envelope.

## Decision

We will build the gate's control as `cv = RP_LPG_LEVEL + matrix(LPG)`. The envelope is just source ENV; it reaches the gate only if the route ENV → LPG is ON. Separately, every note or pulse gives the gate a `strike`: a charge poured into the vactrol, scaled by velocity and `RP_LPG_VEL`. So a note with nothing routed is a pure vactrol pluck.

## Consequences

| Good | Bad or costly |
|---|---|
| The default sound of a note is the vactrol's own ring: the character the owner wants | A newcomer may expect ENV DECAY to shorten a note and hear no change until ENV → LPG is ON. Factory sounds and the manual must make this plain |
| Anything can open the gate: pressure swells, pulser rhythms, random | One of the 64 routes is 'spent' on what other synthesisers give for free |
| Strike on top of a slow envelope gives the classic 'ping + swell' | If the routed envelope decays slower than the vactrol, it masks the vactrol (LPG note) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Hard-wire ENV to the gate with a depth parameter | Hides the vactrol; not West Coast; uses a parameter slot for what the matrix already does |
| No strike; require a routed source for any sound | Breaks 'it plays at once' and makes simple plucks need a patch |
