# ADR 0016 – The wavefolder is a flat-shouldered trapezoid, not the 259 curve

> **Summary.** The folder has a flat-shouldered trapezoid transfer curve with 2x anti-aliasing. It replaces the first design, a 259-style resistor-ratio zigzag, because that curve made the sound duller as FOLD rose.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | OSC; reviewed by the integrator |
| Relates to | `rp_osc.c`; `notes/osc.md`; S1.3.1.1; OI-22 |

## Context

The first folder copied the shape of a Buchla 259 transfer curve (a zigzag built from resistor ratios). Its deadbands meant that turning FOLD up could lower the spectral centroid by 35 % and the energy above the 8th harmonic by 4.2 dB. A player expects "more fold, brighter". The SRS asked for brightness that rises monotonically.

## Decision

The folder is a trapezoid with period 5, flat shoulders at 1.5, slopes of 2 and a drive of 0.9 to 12. It runs with 2x ADAA (anti-derivative anti-aliasing), a Thiran allpass and a half-band filter. At FOLD 0 it adds no harmonics (-133 dB). The acceptance criterion became "monotonic within a tolerance" (centroid at most 15 % and energy at most 2.5 dB below a lower setting). Measured: 6 % and 11 % (sine and 1/k spectra), 1.6 dB. The brightness rises in steps. `notes/osc.md` says the old curve is "a constant table away".

## Consequences

| Good | Bad or costly |
|---|---|
| Brightness follows FOLD; bounded output; low aliasing (-54.9 / -42.5 dB at 44.1 kHz, FOLD 1) | The sound differs from the original Buchla curve; it was chosen by measurement, not by ear (OI-22) |
| Cost is known: 14.2 / 35.7 / 45.9 ns per sample per voice for the three folder settings measured | The criterion is a tolerance, not strict monotony |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Keep the 259 curve and accept the dip | It fails the stated criterion by a wide margin (35 % and 4.2 dB against 15 % and 2.5 dB) |
| A plain tanh or sine fold | Less character; no flat shoulders; still needs anti-aliasing |
| Run the folder at 4x oversampling | Too costly for 8 voices; ADAA and a half-band filter were enough |
