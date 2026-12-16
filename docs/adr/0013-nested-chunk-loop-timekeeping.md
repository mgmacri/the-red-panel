# ADR 0013 – Nested chunk loop: the sequencer owns the span, the keyboard subdivides it

> **Summary.** In the audio callback, `rp_seq_run` returns a span that is always rendered in full. Inside that span, `rp_keys_run` may cut shorter chunks for arpeggiator events.

| | |
|---|---|
| Status | accepted (implemented in `main.c`; written into `rp.h`; confirmed by the integration pass) |
| Date | 2026-12-16 |
| Deciders | PLATFORM; Integrator |
| Relates to | `main.c`; `notes/platform.md` contract issue 1; ADR 0011; S3.1.1.1; S2.2.1.1; EF-32 |

## Context

The contract gives two event sources with the same shape: `rp_seq_run(frames)` and `rp_keys_run(frames, bpm)` each fire what is due and return how many frames may be rendered before their next event. The obvious loop renders `min(seq, keys)` frames. But the sequencer advances its own clock by the value it returns. If the keyboard cuts the chunk shorter, the sequencer has already moved further than the audio: the tempo drifts whenever the arpeggiator runs.

## Decision

We will nest the loops. The outer loop asks the sequencer for a span and renders all of it. The inner loop asks the keyboard for sub-spans within it and renders chunk by chunk. The sequencer advances by what it returned; the keyboard advances by the frames the voices actually rendered. This rule is to be stated in `rp.h` next to both functions.

## Consequences

| Good | Bad or costly |
|---|---|
| No drift, whatever the arpeggiator does | The two functions look alike but keep time differently: a trap until the contract says so |
| Both event sources stay sample-accurate | `main.c` depends on `rp_voice_frames()`, which is not yet in `rp.h` |
|  | A keyboard event that falls exactly on a sequencer event is ordered by the nesting (sequencer first) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Flat `min(seq, keys)` loop | Sequencer runs ahead of the audio: drift |
| Both functions take 'frames rendered' and neither advances by its return value | Cleaner; needs a contract change and a change in `rp_seq.c`. A good follow-up after the release |
| Merge the arpeggiator into the sequencer | Couples two modules owned by different agents |
