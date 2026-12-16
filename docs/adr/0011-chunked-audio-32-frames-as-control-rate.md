# ADR 0011 – Chunked audio at 32 frames or fewer as the control rate

> **Summary.** Audio is rendered in chunks of at most 32 frames. Parameters, modulation sources and the matrix are computed once per chunk. Chunks are cut at sequencer and keyboard events, so events stay sample-accurate.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator |
| Relates to | `RP_MAX_CHUNK` in `rp.h`; `ARCHITECTURE.md` signal flow; S5.1.1.1; S3.1.1.1; NFR-PERF-001; NFR-RT-004; CON-005 |

## Context

The host's block size varies from 1 to 256 frames. Eight voices must fit a Cortex-A53; the guideline is about 150 instructions per voice per sample. Mapping 48 parameters, running four modulation sources and 64 matrix routes per sample would cost far more than the audio itself. But the sequencer must be accurate to the sample, and parameters must not step audibly.

## Decision

We will split each host block into chunks of at most 32 frames (0.67 ms at 48 kHz). `rp_seq_run()` and `rp_keys_run()` say how many frames may be rendered before their next event; the chunk ends there. Per chunk: locks, modulation, matrix and coefficient maths run once. Per sample: only oscillators, folder, body and gate, which interpolate or smooth towards the chunk's targets.

## Consequences

| Good | Bad or costly |
|---|---|
| Heavy maths (`vd_pow`, `vd_exp2`, `vd_tanh`) leaves the per-sample path | Modulation is band-limited to about 750 Hz at 48 kHz: no audio-rate modulation through the matrix (audio-rate FM / AM are inside the oscillator instead) |
| Events land on their exact sample for any host block size | The control rate in Hz depends on the sample rate; times are computed from frames so behaviour stays the same |
| Modules get a simple promise: `frames` is 1..32 | Every module must smooth per chunk steps itself (the gate smooths its control over 0.4 ms) |
| Results are identical for any chunking if smoothing is per sample (measured by LPG: identical to -126 dB) | A short chunk before an event costs a full control computation |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Control rate = host block | Block size is the host's and varies: behaviour would change between hosts |
| Everything per sample | Too expensive for 8 voices |
| Fixed chunks, events quantised to chunk starts | Up to 0.67 ms of timing jitter: fails the ±1 sample requirement |
