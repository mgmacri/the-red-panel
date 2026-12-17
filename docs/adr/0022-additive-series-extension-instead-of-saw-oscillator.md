# ADR 0022 – Additive SERIES extension partials instead of a conventional sawtooth oscillator

> **Summary.** To give the low pass gate a full sawtooth to sweep, the harmonic oscillator gets an extra parameter, SERIES, that adds sine partials 9 to 512 continuing the 1/k series. We did not add a band-limited saw oscillator. The owner chose this: it keeps the instrument additive, "even though it will be a little funky".

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-17 |
| Deciders | Owner (the direction); OSC (the design) |
| Relates to | `rp_osc.c` (`RP_SERIES`); `notes/acid-tuning.md` 2 and 5; `notes/reference-analysis.md` 3; F1.6.4, S1.6.4.2, REQ-OSC-016; OI-01 |

## Context

The reference recording is a sawtooth through a resonant low pass gate. The measured source has every harmonic, falling about 1/k, with the fundamental 4 to 5 dB high (`notes/reference-analysis.md` 3). The oscillator has eight harmonic sliders. On a 46 Hz note eight harmonics end at 370 Hz, so a filter sweeping from 300 Hz to 11 kHz has nothing to open onto. The first acid pass used the wavefolder as a bandwidth extender (FOLD 0.42). That kept the sliders within about 3 dB rms of a saw, but the folds rode 4 to 9 dB above the 1/k line on harmonics 10 to 16, and the harmonic profile of harmonics 2 to 24 was 10.6 dB rms from the reference (target: 2). The owner's view, said on 17 Dec 2026: "I believe he's running a sawtooth into it. I think we should stick to our west coast guns and use additive synthesis to produce our sawtooth even though it will be a little funky."

## Decision

We add one per-track parameter, `RP_SERIES` (appended at the end of `enum rp_param`; default 0 = off). When on, the oscillator adds true sine partials 9 to 512 that continue the series the sliders define: the odd ones from H7's amplitude, the even ones from H8's, each falling as 1/k. They are read from six shared tables of exact sines (N = 16 x 2^j, built at init, no heap) with a cubic interpolation. The voice uses the largest table whose top partial stays below 0.40 of the sample rate and fades in the next one up to 0.47, the same band-limit as the eight. TILT continues into the series. At 0 the output is bit-identical to the output without it. The panel gets a SERIES control on SOUND · SCAN, F2 (S1.6.4.5).

## Consequences

| Good | Bad or costly |
|---|---|
| The oscillator stays additive: every partial is a sine the player can think of as a harmonic (the West Coast way) | A saw made this way is a little funky: it sums sines, it is not an analogue ramp, and it can sound slightly different from a plain saw |
| Measured: partials 9 to 200 follow 1/k within 0.03 dB; off the harmonic lines at most -80.6 dB (233 Hz to 7 kHz); -132 dB above 0.47 fs; a 6-octave glide has no step bigger than the static waveform's | Six tables of 2048 samples are held for ever (static, shared by all voices) |
| The harmonic profile k2 to 24 fell from 10.6 dB to 1.2 dB rms from the reference (target 2) | Not an automation parameter in the DAW when decided (`daw` 0; it became one on 17 Dec 2026, ADR 0023); one more value to set per sound |
| Cheap: about 10 ns per sample per voice; MOTM ACID with SERIES takes 0.24 s per minute of sound against 0.31 s for ACID 292 with the folder | The 15 kHz limit of the reference's recording cannot confirm the top partials by ear |
| Old projects and sounds are unchanged (default 0; the loader tolerates the appended parameter) | |

## Alternatives considered

| Alternative | Why not |
|---|---|
| A conventional band-limited saw oscillator (a BLEP or polyBLEP ramp, or a wavetable of saws) as a second source | The owner chose to stay with additive synthesis. It would add a second oscillator model beside the harmonic one, and the sliders would not shape it |
| A fold-only extender (the first acid pass: FOLD 0.42) | Measured: the folder digs holes in harmonics 2 to 4 at some settings, rides 4 to 9 dB above the 1/k line on harmonics 10 to 16, and the profile stayed 10.6 dB rms off. It also fixes the amount to one FOLD value, which the sound cannot then use for anything else |
| More sliders (a 16- or 32-harmonic bank) | Too many controls for a four-encoder panel; the 1/k law needs no individual levels |
| FM or AM to add upper partials | Richer, but not a saw (`notes/acid.md` 2: FM 1:1 gave 54 of 72 harmonics within 30 dB at 46 Hz, with sideband structure) |
