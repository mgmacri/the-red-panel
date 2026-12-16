# ADR 0007 – Exactly two effects

> **Summary.** The firmware has a spring reverb and an optical levelling amplifier, and no other effect. The master soft clip is a safety stage, not an effect.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator; Owner (product decision) |
| Relates to | `enum rp_fx` in `rp.h`; S4.2.3.1; CON-009; REQ-FX-007; `FUTURE-MODULES.md` section 3 |

## Context

The owner's brief says: effects are **only** a spring reverb (Buchla style) and an LA-2A compressor clone. West Coast instruments are sparse in effects; the spring is the traditional one. Two days is not enough for a full effect section, and each extra effect costs CPU on a device already carrying eight heavy voices.

## Decision

We will have one send bus into one spring reverb, and one stereo levelling amplifier on the mix. `enum rp_fx` holds their parameters and the master level. Nothing else processes the mix except a soft clip that keeps the output within ±1 and has no control. Ideas for delays, echoes or filter banks on the master go to `FUTURE-MODULES.md` as out of scope.

## Consequences

| Good | Bad or costly |
|---|---|
| The scope is fixed and small: one agent builds both | No delay or chorus: some players will miss them |
| CPU for effects is bounded | The spring must carry all sense of space alone, so it must be good |
| The FX page stays simple: SPRING, LEVELER, MIXER |  |
| True to the tradition the instrument follows |  |

## Alternatives considered

| Alternative | Why not |
|---|---|
| A general effect rack | Against the brief; time and CPU |
| Per-track effects | Eight times the cost; the gate and wood already shape each track |
| Tape echo as a third effect | Explicitly out unless the owner changes the rule |
