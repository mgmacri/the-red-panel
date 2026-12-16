# ADR 0001 – Eight monophonic tracks

> **Summary.** The instrument has eight tracks. Each track is one monophonic voice. There is no polyphony inside a track.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator |
| Relates to | `RP_TRACKS` in `rp.h`; S1.6.1.1; REQ-OSC-013; NFR-PERF-001 |

## Context

The owner wants a West Coast instrument with a Digitakt-style sequencer. A Digitakt has eight tracks, one sound each. The instruments that inspire the voice (a harmonic oscillator into a low pass gate, the Music Easel) are monophonic. The device is a Cortex-A53; each voice carries 8 partials, a wavefolder, a body resonator and a gate.

## Decision

We will have `RP_TRACKS = 8`. One voice per track. A new note on a track replaces the old one (with glide if legato or slide is on). Polyphony comes from using several tracks.

## Consequences

| Good | Bad or costly |
|---|---|
| Matches the sequencer model the owner asked for: 8 tracks, 16 pads show them | No chords from one track; a chord needs several tracks |
| The CPU cost is fixed and known: always at most 8 voices | A pad sound with long tails cannot overlap itself: a new note cuts the old tail |
| Monophonic behaviour is authentic for a low pass gate: one vactrol, restruck |  |
| Status for the display is simple: one glow, one note, one gate per track |  |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Polyphonic tracks (for example 4 voices x 4 tracks) | Voice stealing, per-voice vactrol state and unknown peak CPU; not what the inspirations do |
| One paraphonic voice (many oscillators, one gate) | Loses per-track sequencing and per-track gates |
| 16 tracks | Twice the CPU; the pads could no longer show tracks and mutes together |
